// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

// On-target BH1750 tests. The pins are found as the firmware does (HAT header in
// either order, or Grove). Tests that need the sensor are ignored, not failed,
// when it is not connected.

#include <M5Unified.h>
#include <Wire.h>
#include <unity.h>

#include "bh1750.h"
#include "config.h"
#include "pin_detect.h"
#include "wire_bus.h"

using namespace bh1750;

namespace {
WireBus bus(Wire);
Bh1750 sensor(bus, config::kBh1750Address);
bool present = false;
bool busFree = false;
int foundPins = -1;
uint32_t detectMs = 0;

// printf-style TEST_MESSAGE (this Unity build has no TEST_PRINTF).
template <typename... Args>
void message(const char* fmt, Args... args) {
    char buf[96];
    snprintf(buf, sizeof buf, fmt, args...);
    TEST_MESSAGE(buf);
}

// Runs the non-blocking measurement to completion (bounded wait).
Status measure(Reading& r) {
    const uint32_t t0 = millis();
    if (!sensor.start(t0)) return Status::Error;
    for (;;) {
        const Status st = sensor.poll(millis(), r);
        if (st != Status::Busy) return st;
        if (millis() - t0 > 2000) return Status::Error;
        delay(5);
    }
}
}  // namespace

void setUp() {}
void tearDown() {}

static void test_bus_scan_reports_devices() {
    int found = 0;
    for (uint8_t a = 0x08; a < 0x78; ++a) {
        if (bus.present(a)) {
            message("I2C device at 0x%02X", a);
            ++found;
        }
    }
    message("%d device(s) on the I2C bus", found);
    TEST_PASS();
}

static void test_missing_device_fails_fast() {
    // 0x5C is the BH1750 alternate address (ADDR high); not used on this board.
    const uint32_t t0 = millis();
    Bh1750 other(bus, 0x5C);
    TEST_ASSERT_FALSE(other.probe());
    TEST_ASSERT_LESS_THAN_UINT32(50, millis() - t0);
}

static void test_sensor_responds() {
    if (!present) TEST_IGNORE_MESSAGE("SEM SENSOR: BH1750 not found at 0x23");
    TEST_ASSERT_TRUE(sensor.probe());
}

static void test_measurement_is_plausible() {
    if (!present) TEST_IGNORE_MESSAGE("SEM SENSOR");
    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Done), static_cast<int>(measure(r)));
    message("lux=%.2f raw=%u mtreg=%u hres2=%d", static_cast<double>(r.lux), r.raw, r.mtreg,
            r.resolution == Resolution::High2);
    TEST_ASSERT_TRUE(r.lux >= 0.0f && r.lux < 130000.0f);
    // The chosen range must match the light level. The range comes from a
    // separate probe reading, so the final one can land a little across the
    // switching point (noise, a passing cloud): allow a margin.
    if (r.mtreg == config::kBh1750MtregMax) {
        TEST_ASSERT_TRUE(r.lux < 2.0f * config::kBh1750LowLightLux);
    }
    if (r.mtreg == config::kBh1750MtregMin) TEST_ASSERT_TRUE(r.lux > 40000.0f);
}

static void test_lit_room_gives_positive_lux() {
    if (!present) TEST_IGNORE_MESSAGE("SEM SENSOR");
    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Done), static_cast<int>(measure(r)));
    TEST_ASSERT_TRUE_MESSAGE(r.lux > 0.0f, "run this test with the sensor uncovered");
}

static void test_power_down_acknowledged() {
    if (!present) TEST_IGNORE_MESSAGE("SEM SENSOR");
    TEST_ASSERT_TRUE(sensor.powerDown());
}

// After recovery the bus must be idle (SDA high), with or without the sensor.
static void test_bus_recovery_leaves_sda_high() { TEST_ASSERT_TRUE(busFree); }

// Auto-detection: cheap enough to run at every boot and after a failed
// measurement (all candidates, sensor or not, well under 100 ms).
static void test_pin_detection_is_fast() {
    message("pin detection took %lu ms", static_cast<unsigned long>(detectMs));
    TEST_ASSERT_LESS_THAN_UINT32(100, detectMs);
    if (foundPins < 0) TEST_IGNORE_MESSAGE("SEM SENSOR: not found on any candidate pins");
    const config::I2cPins& p = config::kI2cCandidates[foundPins];
    message("sensor found on SDA G%d, SCL G%d", p.sda, p.scl);
}

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    M5.Power.setExtOutput(true);  // Grove 5 V, in case the sensor is there
    delay(config::kSensorPowerUpMs);
    const uint32_t t0 = millis();
    const auto found = bh1750::detectPins(config::kI2cCandidates, config::kI2cCandidateCount, -1,
                                          [](const config::I2cPins& p) {
                                              Wire.end();
                                              bh1750::recoverBus(p.sda, p.scl);
                                              Wire.begin(p.sda, p.scl, config::kI2cClockHz);
                                              return sensor.probe();
                                          });
    detectMs = millis() - t0;
    foundPins = found ? static_cast<int>(*found) : -1;
    const config::I2cPins& pins = config::kI2cCandidates[found ? *found : 0];
    Wire.end();
    busFree = bh1750::recoverBus(pins.sda, pins.scl);
    Wire.begin(pins.sda, pins.scl, config::kI2cClockHz);
    present = sensor.probe();
    delay(2000);

    UNITY_BEGIN();
    RUN_TEST(test_bus_recovery_leaves_sda_high);
    RUN_TEST(test_pin_detection_is_fast);
    RUN_TEST(test_bus_scan_reports_devices);
    RUN_TEST(test_missing_device_fails_fast);
    RUN_TEST(test_sensor_responds);
    RUN_TEST(test_measurement_is_plausible);
    RUN_TEST(test_lit_room_gives_positive_lux);
    RUN_TEST(test_power_down_acknowledged);
    UNITY_END();
}

void loop() {}
