// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include <unity.h>

#include "coulomb.h"

using namespace power;

void setUp() {}
void tearDown() {}

static void test_counts_to_mah_at_25_hz() {
    // One count at 25 Hz: 65536 * 0.5 / 3600 / 25 = 0.3641 mAh.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.3641f, coulombCountsToMah(1, 25));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 36.41f, coulombCountsToMah(100, 25));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, coulombCountsToMah(0, 25));
}

static void test_counts_scale_with_adc_rate() {
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, coulombCountsToMah(100, 25) / 8.0f,
                             coulombCountsToMah(100, 200));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, coulombCountsToMah(100, 0));  // never divides by zero
}

static void test_adc_rate_from_register() {
    TEST_ASSERT_EQUAL(25, adcRateHz(0x00));
    TEST_ASSERT_EQUAL(50, adcRateHz(0x40));
    TEST_ASSERT_EQUAL(100, adcRateHz(0x80));
    TEST_ASSERT_EQUAL(200, adcRateHz(0xC3));  // low bits ignored
}

static void test_average_discharge_over_a_night() {
    // 4 mAh in 8 h = 0.5 mA.
    const auto ma = averageDischargeMa(10.0f, 14.0f, 8 * 3600, 600);
    TEST_ASSERT_TRUE(ma.has_value());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.5f, *ma);
}

static void test_average_needs_a_long_enough_sleep() {
    TEST_ASSERT_FALSE(averageDischargeMa(10.0f, 10.4f, 599, 600).has_value());
    TEST_ASSERT_TRUE(averageDischargeMa(10.0f, 10.4f, 600, 600).has_value());
    TEST_ASSERT_FALSE(averageDischargeMa(10.0f, 10.4f, 0, 0).has_value());
}

static void test_average_rejects_a_cleared_counter() {
    // Charging clears the counter: the "after" reading is then smaller.
    TEST_ASSERT_FALSE(averageDischargeMa(12.0f, 1.0f, 8 * 3600, 600).has_value());
}

using i18n::Lang;

static void test_sleep_line() {
    char buf[32];
    TEST_ASSERT_EQUAL_STRING("SLEEP --",
                             formatSleepLine(std::nullopt, 0, Lang::En, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("SLEEP 0.42 mA 8.2 h",
                             formatSleepLine(0.4213f, 8 * 3600 + 720, Lang::En, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("SONO --", formatSleepLine(std::nullopt, 0, Lang::Pt, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("SONO 0.42 mA 8.2 h",
                             formatSleepLine(0.4213f, 8 * 3600 + 720, Lang::Pt, buf, sizeof buf));
}

static void test_discharge_line() {
    char buf[32];
    TEST_ASSERT_EQUAL_STRING("USED --", formatDischargeLine(std::nullopt, Lang::En, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("USED 12.3 mAh", formatDischargeLine(12.34f, Lang::En, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("DESC --", formatDischargeLine(std::nullopt, Lang::Pt, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("DESC 12.3 mAh", formatDischargeLine(12.34f, Lang::Pt, buf, sizeof buf));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_counts_to_mah_at_25_hz);
    RUN_TEST(test_counts_scale_with_adc_rate);
    RUN_TEST(test_adc_rate_from_register);
    RUN_TEST(test_average_discharge_over_a_night);
    RUN_TEST(test_average_needs_a_long_enough_sleep);
    RUN_TEST(test_average_rejects_a_cleared_counter);
    RUN_TEST(test_sleep_line);
    RUN_TEST(test_discharge_line);
    return UNITY_END();
}
