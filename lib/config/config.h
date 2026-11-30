// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

#include <cstddef>
#include <cstdint>

#ifndef FOTOMETRO_VERSION
#define FOTOMETRO_VERSION "0.0.0-dev"
#endif

namespace config {

constexpr const char* kVersion = FOTOMETRO_VERSION;
constexpr const char* kAuthor = "Romulo Fernandes Evangelista";
constexpr const char* kRepoUrl = "https://github.com/romulofer/fotometro-m5";

// I2C pins the sensor may be on. The firmware probes them at boot (and when a
// measurement fails), in this order, and uses the first where the BH1750
// answers; the pins found are kept across deep sleep. A probe that finds
// nothing takes about 1 ms, so this costs nothing in normal use.
//
// - GY-302 board on the HAT header: SDA G26, SCL G0. G0 is a boot strapping
//   pin (low at reset = download mode), so it carries SCL, which only the
//   ESP32 drives; the GY-302 pull-ups keep it high. Power it from 3V3.
// - Official M5Stack Hat DLight: SDA G0, SCL G26 (its pin map).
// - Grove port: SDA G32, SCL G33, 5 V.
struct I2cPins {
    int sda;
    int scl;
};
constexpr I2cPins kI2cCandidates[] = {{26, 0}, {0, 26}, {32, 33}};
constexpr size_t kI2cCandidateCount = sizeof(kI2cCandidates) / sizeof(kI2cCandidates[0]);
constexpr uint8_t kBh1750Address = 0x23;  // ADDR tied to GND
constexpr uint32_t kI2cClockHz = 100000;

// BH1750 measurement time register (MTreg) and auto-range thresholds
constexpr uint8_t kBh1750MtregMin = 31;       // ~121 klx full scale, ~54 ms
constexpr uint8_t kBh1750MtregDefault = 69;   // ~54 klx full scale, ~120 ms
constexpr uint8_t kBh1750MtregMax = 254;      // used with H-Res2 in low light, ~440 ms
constexpr uint16_t kBh1750SaturationRaw = 60000;  // probe above this: switch to MTreg min
constexpr float kBh1750LowLightLux = 10.0f;       // probe below this: H-Res2 + MTreg max
constexpr uint32_t kBh1750MaxTimeMsAtDefault = 180;  // datasheet max at MTreg 69
constexpr uint32_t kSensorPowerUpMs = 10;     // after enabling Grove 5 V, before first command

// Buttons
constexpr int kButtonAPin = 37;  // RTC pin, active low, used for wake-up

// Serial
constexpr uint32_t kSerialBaud = 115200;

// Incident-meter calibration constants (EV100 = log2(lux * 100 / C))
constexpr float kCalibrationFlat = 250.0f;  // bare sensor / flat diffuser
constexpr float kCalibrationDome = 330.0f;  // hemispherical dome

// ---- Settings ranges and defaults ----

// Exposure compensation, in 1/3 EV steps: -3 .. +3 EV
constexpr int kCompThirdsMin = -9;
constexpr int kCompThirdsMax = 9;
// Calibration offset, in 0.1 EV steps: -3.0 .. +3.0 EV
constexpr int kCalTenthsMin = -30;
constexpr int kCalTenthsMax = 30;

// Inactivity timeout options in seconds; 0 = never sleep.
constexpr int kTimeoutOptionsS[] = {5, 10, 20, 30, 60, 0};
constexpr int kTimeoutOptionCount = sizeof(kTimeoutOptionsS) / sizeof(kTimeoutOptionsS[0]);
constexpr int kDefaultTimeoutIdx = 1;  // 10 s

// Display brightness options in percent.
constexpr int kBrightnessOptionsPct[] = {10, 25, 50, 75, 100};
constexpr int kBrightnessOptionCount =
    sizeof(kBrightnessOptionsPct) / sizeof(kBrightnessOptionsPct[0]);
constexpr int kDefaultBrightnessIdx = 2;  // 50 %: readable indoors; the backlight is a big consumer

// Default fixed values (scale indices, see lib/exposure): ISO 400, f/8, 1/125.
constexpr int kDefaultIsoIdx = 18;
constexpr int kDefaultApertureIdx = 18;
constexpr int kDefaultShutterIdx = 36;

// Donations (do not change without Romulo's request)
constexpr const char* kBuyMeACoffeeUrl = "https://buymeacoffee.com/legendaryredfox";
constexpr const char* kPixKey = "rsendoromulo@gmail.com";
constexpr const char* kPixName = "ROMULO F EVANGELISTA";  // BR Code: max 25, no accents
constexpr const char* kPixCity = "ITAPEMA";               // BR Code: max 15

// Buttons and UI timing
constexpr uint32_t kLongPressMs = 700;
constexpr uint32_t kQuickEditTimeoutMs = 4000;  // quick edit ends after this without buttons
constexpr uint32_t kDebugRefreshMs = 1000;

// AXP192 coulomb counter (Debug screen): discharge count since the last charge
// and the average current of the last deep sleep.
constexpr uint8_t kAxpRegAdcRate = 0x84;
constexpr uint8_t kAxpRegDischargeCount = 0xB4;  // 32 bits, big-endian, 0xB4..0xB7
constexpr uint8_t kAxpRegCoulombCtrl = 0xB8;
constexpr uint8_t kAxpCoulombEnable = 0x80;
constexpr uint8_t kAxpCoulombClear = 0x20;
constexpr int64_t kSleepAverageMinSeconds = 600;  // one count is ~0.36 mAh

// Power
constexpr uint32_t kCpuFrequencyMhz = 80;
constexpr uint32_t kWakeReleaseTimeoutMs = 2000;  // wait for the wake-up press to end
constexpr uint32_t kSleepWarnMs = 2000;            // the screen dims this long before sleep
constexpr int kSleepWarnBrightnessDivisor = 4;     // dimmed level = normal level / this

// Display rotation from the IMU (landscape only, with hysteresis)
constexpr uint8_t kRotationLandscapeA = 1;
constexpr uint8_t kRotationLandscapeB = 3;
constexpr float kRotationThresholdG = 0.5f;  // |accel| along the short (X) axis
constexpr uint32_t kRotationHoldMs = 500;    // must persist this long to rotate
constexpr uint32_t kImuPollMs = 50;

// NVS
constexpr const char* kNvsNamespace = "fotometro";

// Battery smoothing and display
constexpr int kBatteryWindow = 8;                    // moving-average samples
constexpr uint32_t kBatterySampleMs = 2000;          // one sample every 2 s
constexpr uint32_t kBatteryDisplayMs = 5000;         // icon refresh period
constexpr int kBatteryLowPct = 10;                   // below this: low-battery warning

}  // namespace config
