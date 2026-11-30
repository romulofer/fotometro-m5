// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include <unity.h>

#include <cstring>

#include "config.h"
#include "theme.h"

void setUp() {}
void tearDown() {}

static void test_bh1750_address_is_addr_low() { TEST_ASSERT_EQUAL_HEX8(0x23, config::kBh1750Address); }

// The firmware finds the sensor on any of these, in this order.
static void test_i2c_pin_candidates() {
    TEST_ASSERT_EQUAL(3, config::kI2cCandidateCount);
    TEST_ASSERT_EQUAL(26, config::kI2cCandidates[0].sda);  // GY-302 board on the HAT header
    TEST_ASSERT_EQUAL(0, config::kI2cCandidates[0].scl);
    TEST_ASSERT_EQUAL(0, config::kI2cCandidates[1].sda);  // official Hat DLight
    TEST_ASSERT_EQUAL(26, config::kI2cCandidates[1].scl);
    TEST_ASSERT_EQUAL(32, config::kI2cCandidates[2].sda);  // Grove port
    TEST_ASSERT_EQUAL(33, config::kI2cCandidates[2].scl);
}

static void test_theme_is_black_and_green() {
    TEST_ASSERT_EQUAL_HEX16(0x0000, theme::kBackground);
    TEST_ASSERT_EQUAL_HEX16(0x07E0, theme::kPrimary);
    TEST_ASSERT_EQUAL_HEX16(0x03E0, theme::kSecondary);
}

static void test_version_is_defined() { TEST_ASSERT_TRUE(std::strlen(config::kVersion) > 0); }

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_bh1750_address_is_addr_low);
    RUN_TEST(test_i2c_pin_candidates);
    RUN_TEST(test_theme_is_black_and_green);
    RUN_TEST(test_version_is_defined);
    return UNITY_END();
}
