// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

// On-target checks of the AXP192 readings used by the battery icon and the
// Debug screen, and of the Grove 5 V switch used before deep sleep.

#include <M5Unified.h>
#include <unity.h>

#include <cmath>
#include <cstdio>

#include "battery_smoother.h"
#include "coulomb.h"
#include "config.h"

namespace {
// printf-style TEST_MESSAGE (this Unity build has no TEST_PRINTF).
template <typename... Args>
void message(const char* fmt, Args... args) {
    char buf[96];
    snprintf(buf, sizeof buf, fmt, args...);
    TEST_MESSAGE(buf);
}

uint32_t readDischargeCounts() {
    uint8_t b[4] = {};
    TEST_ASSERT_TRUE(M5.Power.Axp192.readRegister(config::kAxpRegDischargeCount, b, sizeof b));
    return static_cast<uint32_t>(b[0]) << 24 | static_cast<uint32_t>(b[1]) << 16 |
           static_cast<uint32_t>(b[2]) << 8 | b[3];
}
}  // namespace

void setUp() {}
void tearDown() {}

static void test_pmic_is_axp192() {
    TEST_ASSERT_EQUAL(static_cast<int>(m5::Power_Class::pmic_axp192),
                      static_cast<int>(M5.Power.getType()));
}

static void test_battery_voltage_plausible() {
    const int16_t mv = M5.Power.getBatteryVoltage();
    message("battery %d mV", static_cast<int>(mv));
    TEST_ASSERT_INT_WITHIN(650, 3650, mv);  // 3.0 .. 4.3 V
}

static void test_battery_level_in_range() {
    const int32_t level = M5.Power.getBatteryLevel();
    message("battery level %ld %%", static_cast<long>(level));
    TEST_ASSERT_TRUE(level >= 0 && level <= 100);
}

static void test_battery_current_plausible() {
    const int32_t ma = M5.Power.getBatteryCurrent();
    message("battery current %ld mA (+ = charging)", static_cast<long>(ma));
    TEST_ASSERT_INT_WITHIN(500, 0, ma);  // the 120 mAh cell never sees more
}

static void test_smoother_on_real_readings() {
    power::BatterySmoother b;
    uint32_t now = 0;
    for (int i = 0; i < config::kBatteryWindow; ++i, now += config::kBatterySampleMs) {
        b.update(now, M5.Power.getBatteryLevel(), false);
        delay(20);
    }
    message("smoothed level %d %%", b.displayPct());
    TEST_ASSERT_TRUE(b.displayPct() >= 0 && b.displayPct() <= 100);
}

static void test_grove_5v_switch() {
    M5.Power.setExtOutput(false);
    delay(20);
    TEST_ASSERT_FALSE(M5.Power.getExtOutput());
    M5.Power.setExtOutput(true);
    delay(20);
    TEST_ASSERT_TRUE(M5.Power.getExtOutput());
}

// Regression: the IMU stayed on during deep sleep (a few mA all night).
static void test_imu_sleeps_and_wakes() {
    float ax = 0, ay = 0, az = 0;
    TEST_ASSERT_TRUE(M5.Imu.getAccel(&ax, &ay, &az));
    TEST_ASSERT_TRUE(M5.Imu.sleep());
    TEST_ASSERT_TRUE(M5.Imu.begin());  // what the next boot does after deep sleep
    delay(50);
    TEST_ASSERT_TRUE(M5.Imu.getAccel(&ax, &ay, &az));
    const float g = std::sqrt(ax * ax + ay * ay + az * az);
    message("accel after wake |a| = %.2f g", static_cast<double>(g));
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 1.0f, g);  // at rest: about 1 g
}

// The Debug screen reads the AXP192 coulomb counter: it must enable, count
// up (never backwards) and clear.
static void test_coulomb_counter_enable_and_clear() {
    M5.Power.Axp192.writeRegister8(config::kAxpRegCoulombCtrl,
                                   config::kAxpCoulombEnable | config::kAxpCoulombClear);
    delay(20);
    const uint8_t ctrl = M5.Power.Axp192.readRegister8(config::kAxpRegCoulombCtrl);
    TEST_ASSERT_TRUE((ctrl & config::kAxpCoulombEnable) != 0);
    const uint32_t first = readDischargeCounts();
    delay(1500);
    const uint32_t second = readDischargeCounts();
    const int rate = power::adcRateHz(M5.Power.Axp192.readRegister8(config::kAxpRegAdcRate));
    message("coulomb: rate %d Hz, %lu -> %lu counts (%.2f mAh)", rate,
            static_cast<unsigned long>(first), static_cast<unsigned long>(second),
            static_cast<double>(power::coulombCountsToMah(second, rate)));
    TEST_ASSERT_TRUE(second >= first);
    TEST_ASSERT_TRUE(power::coulombCountsToMah(second, rate) < 5.0f);  // just cleared
}

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    delay(2000);
    UNITY_BEGIN();
    RUN_TEST(test_pmic_is_axp192);
    RUN_TEST(test_battery_voltage_plausible);
    RUN_TEST(test_battery_level_in_range);
    RUN_TEST(test_battery_current_plausible);
    RUN_TEST(test_smoother_on_real_readings);
    RUN_TEST(test_grove_5v_switch);
    RUN_TEST(test_imu_sleeps_and_wakes);
    RUN_TEST(test_coulomb_counter_enable_and_clear);
    UNITY_END();
}

void loop() {}
