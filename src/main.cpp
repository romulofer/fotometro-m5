// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

// Hardware glue: reads buttons, sensor and battery, feeds lib/app, executes the
// actions it requests and redraws through lib/ui when the state changes.

#include <M5Unified.h>
#include <Wire.h>
#include <esp_sleep.h>
#include <sys/time.h>

#include <optional>

#include "app.h"
#include "battery_smoother.h"
#include "bh1750.h"
#include "config.h"
#include "coulomb.h"
#include "inactivity_timer.h"
#include "light_sensor.h"
#include "nvs_store.h"
#include "pin_detect.h"
#include "rotation.h"
#include "settings.h"
#include "theme.h"
#include "ui.h"
#include "wire_bus.h"

#if defined(FOTOMETRO_TEST_HOOKS)
#include "hooks.h"
#endif

// Last reading kept in RTC memory across deep sleep (lost on power-off/reset).
// The whole sensor reading is kept, so the Debug screen can show it after wake.
struct RtcReading {
    uint32_t magic;
    bh1750::Reading reading;
};
constexpr uint32_t kRtcMagic = 0x464F5431u;  // "FOT1" (layout version 1)
RTC_DATA_ATTR RtcReading rtcReading{};

// Discharge counter and clock when deep sleep started, to show the average
// current of the last sleep on the Debug screen.
struct RtcSleep {
    uint32_t magic;
    float dischargedMah;
    int64_t startSeconds;
};
constexpr uint32_t kRtcSleepMagic = 0x464F5332u;  // "FOT2"
RTC_DATA_ATTR RtcSleep rtcSleep{};

// Index into config::kI2cCandidates where the sensor was found, kept across
// deep sleep so a wake-up probes the right pins first. -1 = not found yet.
RTC_DATA_ATTR int rtcSensorPins = -1;

namespace {

bh1750::WireBus bus(Wire);
bh1750::Bh1750 sensor(bus, config::kBh1750Address);
bh1750::ILightSensor* activeSensor = &sensor;  // the test hooks may swap in a fixed one
settings::NvsStore store;
app::App* appState = nullptr;  // created in setup() once settings are loaded
ui::Renderer renderer;
power::BatterySmoother battery;
power::InactivityTimer inactivity;

bh1750::Reading lastReading{};
bool hasReading = false;
uint32_t lastRevision = UINT32_MAX;
int lastBatteryShown = power::BatterySmoother::kNoValue - 1;
bool lastCharging = false;
uint32_t lastBatteryPoll = 0;
uint32_t lastDebugDraw = 0;
bool charging = false;
int rawBatteryLevel = -1;
app::RotationTracker rotation(config::kRotationLandscapeA, config::kRotationLandscapeA,
                              config::kRotationLandscapeB);
uint32_t lastImuPoll = 0;
bool dimmed = false;  // screen dimmed as the warning before deep sleep
uint32_t lastButtonMs = 0;
std::optional<float> lastSleepMa;  // average current of the last deep sleep
int64_t lastSleepSeconds = 0;

bool hasAxp192() { return M5.Power.getType() == m5::Power_Class::pmic_axp192; }

// Seconds of the RTC clock, which keeps running in deep sleep.
int64_t rtcSeconds() {
    timeval tv{};
    gettimeofday(&tv, nullptr);
    return tv.tv_sec;
}

void coulombEnable() {
    if (!hasAxp192()) return;
    const uint8_t ctrl = M5.Power.Axp192.readRegister8(config::kAxpRegCoulombCtrl);
    if ((ctrl & config::kAxpCoulombEnable) == 0) {
        M5.Power.Axp192.writeRegister8(config::kAxpRegCoulombCtrl, config::kAxpCoulombEnable);
    }
}

// Restarts the count, so it means "discharged since the last charge".
void coulombClear() {
    if (!hasAxp192()) return;
    M5.Power.Axp192.writeRegister8(config::kAxpRegCoulombCtrl,
                                   config::kAxpCoulombEnable | config::kAxpCoulombClear);
}

std::optional<float> dischargedMah() {
    if (!hasAxp192()) return std::nullopt;
    uint8_t b[4] = {};
    if (!M5.Power.Axp192.readRegister(config::kAxpRegDischargeCount, b, sizeof b)) {
        return std::nullopt;
    }
    const uint32_t counts = static_cast<uint32_t>(b[0]) << 24 | static_cast<uint32_t>(b[1]) << 16 |
                            static_cast<uint32_t>(b[2]) << 8 | b[3];
    const int rate = power::adcRateHz(M5.Power.Axp192.readRegister8(config::kAxpRegAdcRate));
    return power::coulombCountsToMah(counts, rate);
}

void applyBrightness() {
    uint8_t level = settings::brightnessLevel(appState->settings());
    if (dimmed) {
        level = static_cast<uint8_t>(level / config::kSleepWarnBrightnessDivisor);
        if (level == 0) level = 1;
    }
    M5.Display.setBrightness(level);
}

[[noreturn]] void goToSleep() {
    sensor.powerDown();
    if (appState->lux() && hasReading) rtcReading = RtcReading{kRtcMagic, lastReading};
    if (const std::optional<float> mah = dischargedMah()) {
        rtcSleep = RtcSleep{kRtcSleepMagic, *mah, rtcSeconds()};
    } else {
        rtcSleep.magic = 0;
    }
    Serial.println("EVT sleep");
    Serial.flush();
    M5.Imu.sleep();                // the MPU6886 would draw a few mA all night
    M5.Power.setExtOutput(false);  // cuts the Grove 5 V (GY-302 on the Grove port)
    M5.Display.setBrightness(0);
    M5.Display.sleep();
    M5.Display.waitDisplay();
    esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(config::kButtonAPin), 0);
    esp_deep_sleep_start();
}

void pollRotation(uint32_t now) {
    if (now - lastImuPoll < config::kImuPollMs) return;
    lastImuPoll = now;
    float ax = 0, ay = 0, az = 0;
    if (!M5.Imu.getAccel(&ax, &ay, &az)) return;
    const uint8_t before = rotation.rotation();
    // Landscape: the device rests on a long side, so gravity is on the short (X) axis.
    if (rotation.update(now, ax) != before) {
        M5.Display.setRotation(rotation.rotation());
        Serial.printf("EVT rotation %u ax=%.2f\n", rotation.rotation(), static_cast<double>(ax));
        lastRevision = UINT32_MAX;  // force a full redraw
    }
}

// DESLIGAR in the menu: the same full power-off as holding PWR for 6 s. The
// settings are already in NVS (saved on every confirm); the reading is lost.
[[noreturn]] void powerOff() {
    sensor.powerDown();
    Serial.println("EVT poweroff");
    Serial.flush();
    M5.Display.setBrightness(0);
    M5.Display.sleep();
    M5.Display.waitDisplay();
    M5.Power.powerOff();
    for (;;) delay(1000);  // not reached on battery; with USB the AXP192 may keep us powered
}

// Finds the pins the BH1750 is on (HAT header in either order, or Grove) and
// leaves Wire running on them. On failure Wire is left on the last candidate.
bool connectSensor() {
    const std::optional<size_t> found = bh1750::detectPins(
        config::kI2cCandidates, config::kI2cCandidateCount, rtcSensorPins,
        [](const config::I2cPins& p) {
            Wire.end();
            bh1750::recoverBus(p.sda, p.scl);  // a sensor stuck mid-transfer lets go
            Wire.begin(p.sda, p.scl, config::kI2cClockHz);
            return sensor.probe();
        });
    // Pins probed but not in use go back to inputs with pull-up: G0 must never
    // be left driven low, or the next reset starts in download mode.
    const config::I2cPins* active = found ? &config::kI2cCandidates[*found] : nullptr;
    for (const config::I2cPins& c : config::kI2cCandidates) {
        for (const int pin : {c.sda, c.scl}) {
            if (active == nullptr || (pin != active->sda && pin != active->scl)) {
                pinMode(pin, INPUT_PULLUP);
            }
        }
    }
    if (!found) {
        Wire.end();
        rtcSensorPins = -1;
        Serial.println("ERR sensor not found");
        return false;
    }
    rtcSensorPins = static_cast<int>(*found);
    const config::I2cPins& p = *active;
    Serial.printf("EVT sensor sda=%d scl=%d\n", p.sda, p.scl);
    return true;
}

// Starts a measurement; if the sensor does not answer, looks for it again
// (it may have been plugged in or moved) and retries once.
bool startMeasurement(uint32_t now) {
    if (activeSensor->start(now)) return true;
    return activeSensor == &sensor && connectSensor() && sensor.start(now);
}

void execute(const app::Actions& a, uint32_t now) {
    const settings::Settings& s = appState->settings();
    if (a.startMeasurement && !startMeasurement(now)) appState->onMeasureError();
    if (a.applyBrightness) applyBrightness();
    if (a.applyTimeout) inactivity.setTimeout(settings::timeoutMs(s), now);
    if (a.saveSettings && !settings::save(store, s)) Serial.println("ERR settings save");
    if (a.powerOff) powerOff();
}

void dispatch(app::Button which, app::Press press, uint32_t now) {
    const app::Actions a = appState->onButton(which, press);
    static const char* const kNames[] = {"A", "B", "PWR"};
    Serial.printf("EVT button %s %s screen=%d\n", kNames[static_cast<int>(which)],
                  press == app::Press::Long ? "long" : "click",
                  static_cast<int>(appState->screen()));
    inactivity.onActivity(now);
    lastButtonMs = now;
    execute(a, now);
}

void handleButton(const m5::Button_Class& btn, app::Button which, uint32_t now) {
    if (btn.wasHold()) {
        dispatch(which, app::Press::Long, now);
    } else if (btn.wasClicked()) {
        dispatch(which, app::Press::Click, now);
    }
}

#if defined(FOTOMETRO_TEST_HOOKS)
bh1750::FixedLightSensor fixedSensor;

void swapSensor(bh1750::ILightSensor* next, uint32_t now) {
    if (next == activeSensor) return;
    activeSensor = next;
    // A measurement in progress belongs to the old sensor, which is no longer
    // polled: restart it on the new one, or the app would stay in Measuring.
    if (appState->measureState() == app::MeasureState::Measuring && !startMeasurement(now)) {
        appState->onMeasureError();
    }
}

void runCommand(const char* line, uint32_t now) {
    const hooks::Command c = hooks::parseCommand(line);
    switch (c.type) {
        case hooks::CommandType::Empty: return;
        case hooks::CommandType::Invalid: Serial.printf("ERR unknown command: %s\n", line); return;
        case hooks::CommandType::Press: dispatch(c.button, c.press, now); break;
        case hooks::CommandType::Lux:
            fixedSensor.setLux(c.lux);
            swapSensor(&fixedSensor, now);
            break;
        case hooks::CommandType::LuxReal: swapSensor(&sensor, now); break;
        case hooks::CommandType::State: {
            char json[384];
            hooks::formatStateJson(*appState, battery.displayPct(), json, sizeof json);
            Serial.println(json);
            return;
        }
        case hooks::CommandType::ResetSettings: {
            const settings::Settings d = settings::defaults();
            if (!store.clear() || !settings::save(store, d)) Serial.println("ERR settings reset");
            *appState = app::App(d);
            lastRevision = UINT32_MAX;  // the new App starts again at revision 0
            app::Actions a;
            a.applyBrightness = a.applyTimeout = true;
            execute(a, now);
            break;
        }
    }
    Serial.println("OK");
}

void pollSerialCommands(uint32_t now) {
    static char line[64];
    static size_t len = 0;
    static bool overflow = false;
    while (Serial.available() > 0) {
        const char ch = static_cast<char>(Serial.read());
        if (ch == '\n') {
            line[len] = '\0';
            if (overflow) {
                Serial.println("ERR line too long");
            } else {
                runCommand(line, now);
            }
            len = 0;
            overflow = false;
        } else if (len < sizeof line - 1) {
            line[len++] = ch;
        } else {
            overflow = true;
        }
    }
}
#endif  // FOTOMETRO_TEST_HOOKS

void pollSensor(uint32_t now) {
    bh1750::Reading r{};
    switch (activeSensor->poll(now, r)) {
        case bh1750::Status::Done:
            lastReading = r;
            hasReading = true;
            appState->onMeasureDone(r.lux, r.saturated);
            Serial.printf("EVT measure lux=%.2f raw=%u mtreg=%u\n", static_cast<double>(r.lux),
                          r.raw, r.mtreg);
            break;
        case bh1750::Status::Error: appState->onMeasureError(); break;
        default: break;
    }
}

void pollBattery(uint32_t now) {
    if (now - lastBatteryPoll < config::kBatterySampleMs && lastBatteryPoll != 0) return;
    lastBatteryPoll = now;
    rawBatteryLevel = M5.Power.getBatteryLevel();
    charging = M5.Power.isCharging() == m5::Power_Class::is_charging;
    if (charging) coulombClear();
    battery.update(now, rawBatteryLevel,
                   appState->measureState() == app::MeasureState::Measuring);
}

void redrawIfNeeded(uint32_t now) {
    const bool debugTick = appState->screen() == app::Screen::Debug &&
                           now - lastDebugDraw >= config::kDebugRefreshMs;
    if (appState->revision() == lastRevision && battery.displayPct() == lastBatteryShown &&
        charging == lastCharging && !debugTick) {
        return;
    }
    lastRevision = appState->revision();
    lastBatteryShown = battery.displayPct();
    lastCharging = charging;
    lastDebugDraw = now;

    const ui::BatteryStatus bs{battery.displayPct(), charging, battery.low()};
    ui::DebugInfo dbg{};
    if (appState->screen() == app::Screen::Debug) {
        dbg.batteryMv = M5.Power.getBatteryVoltage();
        dbg.batteryMa = M5.Power.getBatteryCurrent();
        dbg.rawLevel = rawBatteryLevel;
        dbg.smoothLevel = battery.averagePct();
        dbg.charging = charging;
        dbg.hasReading = hasReading;
        dbg.raw = lastReading.raw;
        dbg.mtreg = lastReading.mtreg;
        dbg.hres2 = lastReading.resolution == bh1750::Resolution::High2;
        dbg.lux = lastReading.lux;
        dbg.sleepMa = lastSleepMa;
        dbg.sleepSeconds = lastSleepSeconds;
        dbg.dischargedMah = dischargedMah();
    }
    renderer.draw(*appState, bs, dbg);
}

}  // namespace

void setup() {
    // Wi-Fi and BT stay off: their stacks are never initialised (nor linked).
    setCpuFrequencyMhz(config::kCpuFrequencyMhz);

    auto cfg = M5.config();
    M5.begin(cfg);
    Serial.begin(config::kSerialBaud);
    Serial.printf("Fotometro M5 v%s\n", config::kVersion);

    const bool woke = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0;
    if (woke) {
        Serial.println("EVT wake");
        // The press that woke the device only wakes it: wait for the release so
        // it is not seen as a click (bounded, in case the button is held).
        const uint32_t t0 = millis();
        while (digitalRead(config::kButtonAPin) == LOW &&
               millis() - t0 < config::kWakeReleaseTimeoutMs) {
            delay(5);
        }
    }

    coulombEnable();
    if (woke && rtcSleep.magic == kRtcSleepMagic) {
        lastSleepSeconds = rtcSeconds() - rtcSleep.startSeconds;
        if (const std::optional<float> mah = dischargedMah()) {
            lastSleepMa = power::averageDischargeMa(rtcSleep.dischargedMah, *mah, lastSleepSeconds,
                                                    config::kSleepAverageMinSeconds);
        }
        if (lastSleepMa) {
            Serial.printf("EVT sleep-current %.2f mA %lld s\n", static_cast<double>(*lastSleepMa),
                          static_cast<long long>(lastSleepSeconds));
        }
    }
    rtcSleep.magic = 0;  // one sleep, one average

    settings::Settings s = settings::defaults();
    if (store.begin(config::kNvsNamespace)) {
        s = settings::load(store);
    } else {
        Serial.println("ERR nvs open");
    }
    static app::App instance(s);
    appState = &instance;

    M5.Display.setRotation(rotation.rotation());
    applyBrightness();
    M5.Display.fillScreen(theme::kBackground);
    if (!renderer.begin(M5.Display)) Serial.println("ERR sprite alloc");

    M5.BtnA.setHoldThresh(config::kLongPressMs);
    M5.BtnB.setHoldThresh(config::kLongPressMs);
    M5.BtnPWR.setHoldThresh(config::kLongPressMs);

    M5.Power.setExtOutput(true);  // Grove 5 V, in case the sensor is on the Grove port
    delay(config::kSensorPowerUpMs);
    const bool sensorFound = connectSensor();
    if (woke && rtcReading.magic == kRtcMagic) {
        lastReading = rtcReading.reading;
        hasReading = true;
        appState->restoreReading(lastReading.lux, lastReading.saturated);
    } else if (!sensorFound) {
        appState->onMeasureError();
    }

    const uint32_t now = millis();
    inactivity.setTimeout(settings::timeoutMs(appState->settings()), now);
    pollBattery(now);
    Serial.println("EVT boot");
}

void loop() {
    M5.update();
    const uint32_t now = millis();
    handleButton(M5.BtnA, app::Button::A, now);
    handleButton(M5.BtnB, app::Button::B, now);
    handleButton(M5.BtnPWR, app::Button::Pwr, now);
#if defined(FOTOMETRO_TEST_HOOKS)
    pollSerialCommands(now);
#endif
    pollSensor(now);
    pollBattery(now);
    pollRotation(now);
    if (appState->quickParam() && now - lastButtonMs >= config::kQuickEditTimeoutMs) {
        execute(appState->onQuickEditTimeout(), now);
    }
    redrawIfNeeded(now);

    const bool measuring = appState->measureState() == app::MeasureState::Measuring;
    const bool warn = !measuring && inactivity.inWarning(now, config::kSleepWarnMs);
    if (warn != dimmed) {  // dims before sleep; any press restores it
        dimmed = warn;
        applyBrightness();
    }
    if (inactivity.expired(now) && !measuring) {
        execute(appState->onSleep(), now);  // an edit in progress is kept
        goToSleep();
    }
    delay(5);
}
