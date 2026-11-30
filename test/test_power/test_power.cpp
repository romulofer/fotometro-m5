// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include <unity.h>

#include <cstdint>

#include "battery_smoother.h"
#include "config.h"
#include "inactivity_timer.h"

using power::BatterySmoother;
using power::InactivityTimer;

void setUp() {}
void tearDown() {}

// ---- InactivityTimer ----

static void test_timer_expires_after_timeout() {
    InactivityTimer t(10000, 1000);
    TEST_ASSERT_FALSE(t.expired(1000));
    TEST_ASSERT_FALSE(t.expired(10999));
    TEST_ASSERT_TRUE(t.expired(11000));
    TEST_ASSERT_TRUE(t.expired(50000));
}

static void test_timer_restarts_on_activity() {
    InactivityTimer t(10000, 0);
    t.onActivity(9000);
    TEST_ASSERT_FALSE(t.expired(18999));
    TEST_ASSERT_TRUE(t.expired(19000));
    t.onActivity(19000);  // pressing after expiry also restarts
    TEST_ASSERT_FALSE(t.expired(19001));
}

static void test_timer_never_does_not_expire() {
    InactivityTimer t(InactivityTimer::kNever, 0);
    TEST_ASSERT_FALSE(t.expired(0));
    TEST_ASSERT_FALSE(t.expired(UINT32_MAX));
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, t.remainingMs(123));
}

static void test_timer_survives_millis_wrap() {
    const uint32_t start = UINT32_MAX - 2000;  // 2 s before the wrap
    InactivityTimer t(5000, start);
    TEST_ASSERT_FALSE(t.expired(UINT32_MAX));
    TEST_ASSERT_FALSE(t.expired(2998));  // 4999 ms elapsed across the wrap
    TEST_ASSERT_TRUE(t.expired(2999));
    TEST_ASSERT_EQUAL_UINT32(1000, t.remainingMs(1999));
}

static void test_timer_set_timeout_restarts() {
    InactivityTimer t(5000, 0);
    t.setTimeout(20000, 4000);
    TEST_ASSERT_EQUAL_UINT32(20000, t.timeoutMs());
    TEST_ASSERT_FALSE(t.expired(23999));
    TEST_ASSERT_TRUE(t.expired(24000));
    t.setTimeout(InactivityTimer::kNever, 30000);
    TEST_ASSERT_FALSE(t.expired(1000000));
}

static void test_timer_remaining() {
    InactivityTimer t(10000, 0);
    TEST_ASSERT_EQUAL_UINT32(10000, t.remainingMs(0));
    TEST_ASSERT_EQUAL_UINT32(3000, t.remainingMs(7000));
    TEST_ASSERT_EQUAL_UINT32(0, t.remainingMs(10000));
    TEST_ASSERT_EQUAL_UINT32(0, t.remainingMs(99999));
}

// ---- BatterySmoother ----

static void test_timer_warning_window() {
    InactivityTimer t(10000, 0);
    TEST_ASSERT_FALSE(t.inWarning(7999, 2000));
    TEST_ASSERT_TRUE(t.inWarning(8000, 2000));
    TEST_ASSERT_TRUE(t.inWarning(9999, 2000));
    TEST_ASSERT_FALSE(t.inWarning(10000, 2000));  // expired: sleeping, not warning
    t.onActivity(9000);
    TEST_ASSERT_FALSE(t.inWarning(9500, 2000));  // a press cancels the warning
}

static void test_timer_never_has_no_warning() {
    InactivityTimer t(InactivityTimer::kNever, 0);
    TEST_ASSERT_FALSE(t.inWarning(0xFFFFFFF0u, 2000));
}

static void test_battery_no_value_before_first_sample() {
    BatterySmoother b;
    TEST_ASSERT_EQUAL(BatterySmoother::kNoValue, b.displayPct());
    TEST_ASSERT_EQUAL(BatterySmoother::kNoValue, b.averagePct());
    TEST_ASSERT_FALSE(b.low());
}

static void test_battery_first_sample_shown_immediately() {
    BatterySmoother b;
    TEST_ASSERT_TRUE(b.update(0, 80, false));
    TEST_ASSERT_EQUAL(80, b.displayPct());
}

static void test_battery_samples_spaced_by_period() {
    BatterySmoother b;
    b.update(0, 80, false);
    TEST_ASSERT_FALSE(b.update(config::kBatterySampleMs - 1, 10, false));
    TEST_ASSERT_EQUAL(80, b.averagePct());
    TEST_ASSERT_TRUE(b.update(config::kBatterySampleMs, 70, false));
    TEST_ASSERT_EQUAL(75, b.averagePct());
}

static void test_battery_ignores_samples_while_measuring() {
    BatterySmoother b;
    b.update(0, 80, false);
    TEST_ASSERT_FALSE(b.update(2000, 40, true));  // voltage dip during measurement
    TEST_ASSERT_EQUAL(80, b.averagePct());
    TEST_ASSERT_TRUE(b.update(2100, 78, false));  // next idle reading is taken
    TEST_ASSERT_EQUAL(79, b.averagePct());
}

static void test_battery_ignores_invalid_readings() {
    BatterySmoother b;
    TEST_ASSERT_FALSE(b.update(0, -1, false));
    TEST_ASSERT_FALSE(b.update(0, 101, false));
    TEST_ASSERT_EQUAL(BatterySmoother::kNoValue, b.displayPct());
    TEST_ASSERT_TRUE(b.update(0, 0, false));
    TEST_ASSERT_EQUAL(0, b.displayPct());
}

static void test_battery_moving_average_window() {
    BatterySmoother b;
    uint32_t now = 0;
    for (int i = 0; i < config::kBatteryWindow; ++i, now += config::kBatterySampleMs) {
        b.update(now, 100, false);
    }
    TEST_ASSERT_EQUAL(100, b.averagePct());
    // Fill the whole window with 80: the old 100s must be gone.
    for (int i = 0; i < config::kBatteryWindow; ++i, now += config::kBatterySampleMs) {
        b.update(now, 80, false);
    }
    TEST_ASSERT_EQUAL(80, b.averagePct());
    // One outlier moves the average by only 1/window.
    b.update(now, 0, false);
    TEST_ASSERT_EQUAL(80 - 80 / config::kBatteryWindow, b.averagePct());
}

static void test_battery_average_rounds_to_nearest() {
    BatterySmoother b;
    b.update(0, 80, false);
    b.update(2000, 81, false);  // 80.5 -> 81
    TEST_ASSERT_EQUAL(81, b.averagePct());
    b.update(4000, 81, false);  // 80.67 -> 81
    TEST_ASSERT_EQUAL(81, b.averagePct());
    b.update(6000, 78, false);  // 80.0
    TEST_ASSERT_EQUAL(80, b.averagePct());
}

static void test_battery_display_refresh_period() {
    BatterySmoother b;
    b.update(0, 80, false);
    b.update(2000, 60, false);
    b.update(4000, 40, false);
    TEST_ASSERT_EQUAL(80, b.displayPct());  // not refreshed yet
    b.update(config::kBatteryDisplayMs, 40, false);
    TEST_ASSERT_EQUAL(b.averagePct(), b.displayPct());
    TEST_ASSERT_EQUAL(60, b.displayPct());
}

static void test_battery_low_flag() {
    BatterySmoother b;
    b.update(0, config::kBatteryLowPct, false);
    TEST_ASSERT_FALSE(b.low());
    BatterySmoother c;
    c.update(0, config::kBatteryLowPct - 1, false);
    TEST_ASSERT_TRUE(c.low());
}

static void test_battery_survives_millis_wrap() {
    BatterySmoother b;
    const uint32_t start = UINT32_MAX - 1000;
    b.update(start, 80, false);
    TEST_ASSERT_FALSE(b.update(start + 1500, 70, false));  // only 1.5 s, wraps to 499
    TEST_ASSERT_TRUE(b.update(start + 2000, 70, false));
    TEST_ASSERT_EQUAL(75, b.averagePct());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_timer_expires_after_timeout);
    RUN_TEST(test_timer_restarts_on_activity);
    RUN_TEST(test_timer_never_does_not_expire);
    RUN_TEST(test_timer_survives_millis_wrap);
    RUN_TEST(test_timer_set_timeout_restarts);
    RUN_TEST(test_timer_remaining);
    RUN_TEST(test_timer_warning_window);
    RUN_TEST(test_timer_never_has_no_warning);
    RUN_TEST(test_battery_no_value_before_first_sample);
    RUN_TEST(test_battery_first_sample_shown_immediately);
    RUN_TEST(test_battery_samples_spaced_by_period);
    RUN_TEST(test_battery_ignores_samples_while_measuring);
    RUN_TEST(test_battery_ignores_invalid_readings);
    RUN_TEST(test_battery_moving_average_window);
    RUN_TEST(test_battery_average_rounds_to_nearest);
    RUN_TEST(test_battery_display_refresh_period);
    RUN_TEST(test_battery_low_flag);
    RUN_TEST(test_battery_survives_millis_wrap);
    return UNITY_END();
}
