// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include <unity.h>

#include <cstdint>

#include "config.h"
#include "rotation.h"

using app::RotationTracker;

namespace {
constexpr uint8_t kPos = 1;
constexpr uint8_t kNeg = 3;
constexpr uint32_t kHold = config::kRotationHoldMs;
RotationTracker make() { return RotationTracker(kPos, kPos, kNeg); }
}  // namespace

void setUp() {}
void tearDown() {}

static void test_keeps_initial_rotation() {
    RotationTracker r = make();
    TEST_ASSERT_EQUAL_UINT8(kPos, r.update(0, 1.0f));
    TEST_ASSERT_EQUAL_UINT8(kPos, r.update(10000, 0.0f));
}

static void test_flips_after_hold_time() {
    RotationTracker r = make();
    TEST_ASSERT_EQUAL_UINT8(kPos, r.update(1000, -1.0f));
    TEST_ASSERT_EQUAL_UINT8(kPos, r.update(1000 + kHold - 1, -1.0f));
    TEST_ASSERT_EQUAL_UINT8(kNeg, r.update(1000 + kHold, -1.0f));
    TEST_ASSERT_EQUAL_UINT8(kNeg, r.rotation());
}

static void test_short_tilt_does_not_flip() {
    RotationTracker r = make();
    r.update(0, -1.0f);
    r.update(kHold / 2, 0.0f);  // back inside the dead band: pending cancelled
    TEST_ASSERT_EQUAL_UINT8(kPos, r.update(kHold / 2 + 10, -1.0f));
    TEST_ASSERT_EQUAL_UINT8(kPos, r.update(kHold + 10, -1.0f));  // restarted count
    TEST_ASSERT_EQUAL_UINT8(kNeg, r.update(kHold / 2 + 10 + kHold, -1.0f));
}

static void test_dead_band_holds_rotation() {
    RotationTracker r = make();
    for (uint32_t t = 0; t < 5000; t += 50) {
        TEST_ASSERT_EQUAL_UINT8(kPos, r.update(t, -config::kRotationThresholdG));  // not beyond
    }
}

static void test_flips_back() {
    RotationTracker r(kNeg, kPos, kNeg);
    r.update(0, 0.9f);
    TEST_ASSERT_EQUAL_UINT8(kPos, r.update(kHold, 0.9f));
}

static void test_survives_millis_wrap() {
    RotationTracker r = make();
    const uint32_t start = UINT32_MAX - 100;
    r.update(start, -1.0f);
    TEST_ASSERT_EQUAL_UINT8(kPos, r.update(start + kHold - 1, -1.0f));
    TEST_ASSERT_EQUAL_UINT8(kNeg, r.update(start + kHold, -1.0f));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_keeps_initial_rotation);
    RUN_TEST(test_flips_after_hold_time);
    RUN_TEST(test_short_tilt_does_not_flip);
    RUN_TEST(test_dead_band_holds_rotation);
    RUN_TEST(test_flips_back);
    RUN_TEST(test_survives_millis_wrap);
    return UNITY_END();
}
