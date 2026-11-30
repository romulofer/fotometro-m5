// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include <unity.h>

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "exposure.h"
#include "format.h"

using namespace exposure;

namespace {

// Scale indices used in the reference cases.
constexpr int kIso100 = 12;
constexpr int kIso400 = 18;
constexpr int kIso3200 = 27;
constexpr int kIso6 = 0;
constexpr int kIso6400 = 30;
constexpr int kF1 = 0;
constexpr int kF16 = 24;
constexpr int kF32 = 30;
constexpr int kT30s = 0;
constexpr int kT1s = 15;
constexpr int kT60 = 33;
constexpr int kT125 = 36;
constexpr int kT500 = 42;
constexpr int kT4000 = 51;

constexpr float kEps = 1e-3f;

// Parses a shutter label ("1/250", "2.5\"") into seconds.
float parseShutter(const char* s) {
    if (std::strncmp(s, "1/", 2) == 0) return 1.0f / std::strtof(s + 2, nullptr);
    return std::strtof(s, nullptr);
}

}  // namespace

void setUp() {}
void tearDown() {}

// ---- Scales ----------------------------------------------------------------

static void test_scale_counts() {
    TEST_ASSERT_EQUAL(31, scaleCount(Mode::Aperture));
    TEST_ASSERT_EQUAL(52, scaleCount(Mode::Shutter));
    TEST_ASSERT_EQUAL(31, scaleCount(Mode::Iso));
}

static void test_scale_endpoints() {
    TEST_ASSERT_EQUAL_STRING("1", apertureLabel(0));
    TEST_ASSERT_EQUAL_STRING("32", apertureLabel(kApertureCount - 1));
    TEST_ASSERT_EQUAL_STRING("30\"", shutterLabel(0));
    TEST_ASSERT_EQUAL_STRING("1\"", shutterLabel(kShutterOneSecondIndex));
    TEST_ASSERT_EQUAL_STRING("1/4000", shutterLabel(kShutterCount - 1));
    TEST_ASSERT_EQUAL_STRING("6", isoLabel(0));
    TEST_ASSERT_EQUAL_STRING("100", isoLabel(kIsoHundredIndex));
    TEST_ASSERT_EQUAL_STRING("6400", isoLabel(kIsoCount - 1));
}

static void test_reference_indices() {
    TEST_ASSERT_EQUAL_STRING("16", apertureLabel(kF16));
    TEST_ASSERT_EQUAL_STRING("1/125", shutterLabel(kT125));
    TEST_ASSERT_EQUAL_STRING("1/60", shutterLabel(kT60));
    TEST_ASSERT_EQUAL_STRING("400", isoLabel(kIso400));
    TEST_ASSERT_EQUAL_STRING("3200", isoLabel(kIso3200));
}

static void test_exact_values_are_powers_of_two() {
    TEST_ASSERT_FLOAT_WITHIN(kEps, 16.0f, apertureValue(kF16));
    TEST_ASSERT_FLOAT_WITHIN(kEps, 32.0f, apertureValue(kF32));
    TEST_ASSERT_FLOAT_WITHIN(kEps, 1.0f, shutterValue(kT1s));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f / 128.0f, shutterValue(kT125));
    TEST_ASSERT_FLOAT_WITHIN(kEps, 32.0f, shutterValue(kT30s));
    TEST_ASSERT_FLOAT_WITHIN(kEps, 100.0f, isoValue(kIso100));
    TEST_ASSERT_FLOAT_WITHIN(kEps, 6.25f, isoValue(kIso6));
}

// Every nominal label is within 1/6 stop of its exact value and scales are monotonic.
static void test_labels_match_exact_values() {
    for (int i = 0; i < kApertureCount; ++i) {
        float label = std::strtof(apertureLabel(i), nullptr);
        TEST_ASSERT_TRUE_MESSAGE(std::fabs(2.0f * std::log2(label / apertureValue(i))) < 1.0f / 6,
                                 apertureLabel(i));
        if (i > 0) TEST_ASSERT_TRUE(apertureValue(i) > apertureValue(i - 1));
    }
    for (int i = 0; i < kShutterCount; ++i) {
        float label = parseShutter(shutterLabel(i));
        TEST_ASSERT_TRUE_MESSAGE(std::fabs(std::log2(label / shutterValue(i))) < 1.0f / 6,
                                 shutterLabel(i));
        if (i > 0) TEST_ASSERT_TRUE(shutterValue(i) < shutterValue(i - 1));
    }
    for (int i = 0; i < kIsoCount; ++i) {
        float label = std::strtof(isoLabel(i), nullptr);
        TEST_ASSERT_TRUE_MESSAGE(std::fabs(std::log2(label / isoValue(i))) < 1.0f / 6,
                                 isoLabel(i));
        if (i > 0) TEST_ASSERT_TRUE(isoValue(i) > isoValue(i - 1));
    }
}

static void test_out_of_range_indices_are_clamped() {
    TEST_ASSERT_EQUAL(0, clampIndex(Mode::Shutter, -3));
    TEST_ASSERT_EQUAL(51, clampIndex(Mode::Shutter, 99));
    TEST_ASSERT_EQUAL_STRING("32", apertureLabel(100));
    TEST_ASSERT_EQUAL_STRING("6", isoLabel(-1));
}

// ---- EV --------------------------------------------------------------------

static void test_ev100_flat_and_dome() {
    // lux that gives exactly EV100 = 15 with the flat constant.
    float lux = 250.0f * 32768.0f / 100.0f;
    TEST_ASSERT_FLOAT_WITHIN(kEps, 15.0f, *ev100FromLux(lux, Diffuser::Flat));
    TEST_ASSERT_FLOAT_WITHIN(kEps, 15.0f - std::log2(330.0f / 250.0f),
                             *ev100FromLux(lux, Diffuser::Dome));
    TEST_ASSERT_EQUAL_FLOAT(250.0f, calibrationConstant(Diffuser::Flat));
    TEST_ASSERT_EQUAL_FLOAT(330.0f, calibrationConstant(Diffuser::Dome));
}

static void test_ev100_zero_at_c_over_100() {
    TEST_ASSERT_FLOAT_WITHIN(kEps, 0.0f, *ev100FromLux(2.5f, Diffuser::Flat));
}

static void test_ev100_no_light() {
    TEST_ASSERT_FALSE(ev100FromLux(0.0f, Diffuser::Flat).has_value());
    TEST_ASSERT_FALSE(ev100FromLux(-1.0f, Diffuser::Dome).has_value());
    TEST_ASSERT_FALSE(ev100FromLux(NAN, Diffuser::Flat).has_value());
}

static void test_effective_ev_signs() {
    TEST_ASSERT_FLOAT_WITHIN(kEps, 15.5f, effectiveEv100(15.0f, 0.5f, 0.0f));
    // +1 EV compensation = more exposure = lower effective EV
    TEST_ASSERT_FLOAT_WITHIN(kEps, 14.0f, effectiveEv100(15.0f, 0.0f, 1.0f));
}

// ---- Solver: reference cases -----------------------------------------------

static void test_sunny16_shutter_iso100() {
    Solution s = solve(Mode::Shutter, 15.0f, kIso100, kF16, 0);
    TEST_ASSERT_EQUAL(kT125, s.index);
    TEST_ASSERT_EQUAL(Flag::None, s.flag);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 0.0f, s.roundErrEv);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f / 128.0f, s.exact);
}

static void test_sunny16_shutter_iso400_and_3200() {
    TEST_ASSERT_EQUAL(kT500, solve(Mode::Shutter, 15.0f, kIso400, kF16, 0).index);
    Solution s = solve(Mode::Shutter, 15.0f, kIso3200, kF16, 0);
    TEST_ASSERT_EQUAL(kT4000, s.index);  // exactly at the limit, not flagged
    TEST_ASSERT_EQUAL(Flag::None, s.flag);
}

static void test_sunny16_aperture_mode() {
    Solution s = solve(Mode::Aperture, 15.0f, kIso100, 0, kT125);
    TEST_ASSERT_EQUAL(kF16, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 16.0f, s.exact);
    // ISO 400 at 1/500 is the same exposure
    TEST_ASSERT_EQUAL(kF16, solve(Mode::Aperture, 15.0f, kIso400, 0, kT500).index);
}

static void test_sunny16_iso_mode() {
    Solution s = solve(Mode::Iso, 15.0f, 0, kF16, kT125);
    TEST_ASSERT_EQUAL(kIso100, s.index);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, s.exact);
    TEST_ASSERT_EQUAL(kIso400, solve(Mode::Iso, 15.0f, 0, kF16, kT500).index);
    TEST_ASSERT_EQUAL(kIso3200, solve(Mode::Iso, 15.0f, 0, kF16, kT4000).index);
}

static void test_ev0_f1_one_second() {
    Solution s = solve(Mode::Shutter, 0.0f, kIso100, kF1, 0);
    TEST_ASSERT_EQUAL(kT1s, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 1.0f, s.exact);
    TEST_ASSERT_EQUAL(kF1, solve(Mode::Aperture, 0.0f, kIso100, 0, kT1s).index);
    TEST_ASSERT_EQUAL(kIso100, solve(Mode::Iso, 0.0f, 0, kF1, kT1s).index);
}

static void test_ignores_index_of_computed_parameter() {
    Solution a = solve(Mode::Shutter, 15.0f, kIso100, kF16, 0);
    Solution b = solve(Mode::Shutter, 15.0f, kIso100, kF16, 40);
    TEST_ASSERT_EQUAL(a.index, b.index);
}

// ---- Solver: rounding --------------------------------------------------------

static void test_round_error_sign_shutter() {
    // 0.1 EV more light than sunny 16: exact is slightly faster than 1/125,
    // suggesting 1/125 exposes more -> positive error.
    Solution s = solve(Mode::Shutter, 15.1f, kIso100, kF16, 0);
    TEST_ASSERT_EQUAL(kT125, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 0.1f, s.roundErrEv);
    s = solve(Mode::Shutter, 14.9f, kIso100, kF16, 0);
    TEST_ASSERT_EQUAL(kT125, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, -0.1f, s.roundErrEv);
}

static void test_round_error_sign_aperture() {
    // More light -> exact aperture slightly smaller than f/16; f/16 exposes more.
    Solution s = solve(Mode::Aperture, 15.1f, kIso100, 0, kT125);
    TEST_ASSERT_EQUAL(kF16, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 0.1f, s.roundErrEv);
}

static void test_round_error_sign_iso() {
    // More light -> exact ISO slightly below 100; suggesting 100 = more exposure.
    Solution s = solve(Mode::Iso, 15.1f, 0, kF16, kT125);
    TEST_ASSERT_EQUAL(kIso100, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 0.1f, s.roundErrEv);
}

static void test_rounds_to_nearest_third() {
    // +0.2 EV is closer to the next third (+0.333) than to 0
    Solution s = solve(Mode::Shutter, 15.2f, kIso100, kF16, 0);
    TEST_ASSERT_EQUAL(kT125 + 1, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, -(1.0f / 3 - 0.2f), s.roundErrEv);
}

static void test_tie_goes_to_more_exposure() {
    const float half = 1.0f / 6.0f;  // half a third
    // Shutter: tie -> slower (lower index)
    TEST_ASSERT_EQUAL(kT125, solve(Mode::Shutter, 15.0f + half, kIso100, kF16, 0).index);
    // Aperture: tie -> wider (lower index)
    TEST_ASSERT_EQUAL(kF16, solve(Mode::Aperture, 15.0f + half, kIso100, 0, kT125).index);
    // ISO: tie -> higher ISO (higher index)
    TEST_ASSERT_EQUAL(kIso100 + 1, solve(Mode::Iso, 15.0f - half, 0, kF16, kT125).index);
}

// ---- Solver: compensation and calibration --------------------------------------

static void test_compensation_plus_one_means_more_exposure() {
    float ev = effectiveEv100(15.0f, 0.0f, +1.0f);
    TEST_ASSERT_EQUAL(kT60, solve(Mode::Shutter, ev, kIso100, kF16, 0).index);  // slower
    TEST_ASSERT_TRUE(solve(Mode::Aperture, ev, kIso100, 0, kT125).index < kF16);  // wider
    TEST_ASSERT_TRUE(solve(Mode::Iso, ev, 0, kF16, kT125).index > kIso100);       // higher ISO
}

static void test_dome_reads_lower_ev_than_flat() {
    float lux = 250.0f * 32768.0f / 100.0f;
    Solution flat = solve(Mode::Shutter, *ev100FromLux(lux, Diffuser::Flat), kIso100, kF16, 0);
    Solution dome = solve(Mode::Shutter, *ev100FromLux(lux, Diffuser::Dome), kIso100, kF16, 0);
    TEST_ASSERT_EQUAL(kT125, flat.index);
    TEST_ASSERT_EQUAL(kT125 - 1, dome.index);  // 0.4 EV less -> one third slower
}

// ---- Solver: limits ------------------------------------------------------------

static void test_shutter_over_and_under() {
    Solution s = solve(Mode::Shutter, 20.0f, kIso100, kF1, 0);  // Tv = 20 -> way past 1/4000
    TEST_ASSERT_EQUAL(Flag::Over, s.flag);
    TEST_ASSERT_EQUAL(kT4000, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 8.0f, s.outOfRangeEv);  // (75 - 51) / 3
    TEST_ASSERT_FLOAT_WITHIN(kEps, 0.0f, s.roundErrEv);

    s = solve(Mode::Shutter, -5.0f, kIso100, kF32, 0);  // Tv = -15 -> 32768 s
    TEST_ASSERT_EQUAL(Flag::Under, s.flag);
    TEST_ASSERT_EQUAL(kT30s, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 10.0f, s.outOfRangeEv);
}

static void test_aperture_over_and_under() {
    Solution s = solve(Mode::Aperture, 20.0f, kIso100, 0, kT1s);  // Av = 20 > 10
    TEST_ASSERT_EQUAL(Flag::Over, s.flag);
    TEST_ASSERT_EQUAL(kF32, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 10.0f, s.outOfRangeEv);

    s = solve(Mode::Aperture, -2.0f, kIso100, 0, kT1s);  // Av = -2
    TEST_ASSERT_EQUAL(Flag::Under, s.flag);
    TEST_ASSERT_EQUAL(kF1, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 2.0f, s.outOfRangeEv);
}

static void test_iso_over_and_under() {
    Solution s = solve(Mode::Iso, 20.0f, 0, kF1, kT1s);  // Sv = -20: ISO far below 6
    TEST_ASSERT_EQUAL(Flag::Over, s.flag);
    TEST_ASSERT_EQUAL(kIso6, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 16.0f, s.outOfRangeEv);  // (0 - (-48)) / 3

    s = solve(Mode::Iso, -5.0f, 0, kF32, kT4000);  // Sv = 27: ISO far above 6400
    TEST_ASSERT_EQUAL(Flag::Under, s.flag);
    TEST_ASSERT_EQUAL(kIso6400, s.index);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 21.0f, s.outOfRangeEv);  // (93 - 30) / 3
}

static void test_just_outside_rounds_into_range_without_flag() {
    // 0.1 EV past 1/4000 still rounds to 1/4000
    Solution s = solve(Mode::Shutter, 20.1f, kIso100, kF16, 0);
    TEST_ASSERT_EQUAL(kT4000, s.index);
    TEST_ASSERT_EQUAL(Flag::None, s.flag);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 0.1f, s.roundErrEv);
    // 0.2 EV past it is flagged
    s = solve(Mode::Shutter, 20.2f, kIso100, kF16, 0);
    TEST_ASSERT_EQUAL(Flag::Over, s.flag);
    TEST_ASSERT_FLOAT_WITHIN(kEps, 0.2f, s.outOfRangeEv);
}

static void test_no_light_is_under_in_all_modes() {
    Solution s = solve(Mode::Shutter, -INFINITY, kIso100, kF16, 0);
    TEST_ASSERT_EQUAL(Flag::Under, s.flag);
    TEST_ASSERT_EQUAL(kT30s, s.index);
    TEST_ASSERT_TRUE(std::isinf(s.outOfRangeEv));

    s = solve(Mode::Aperture, -INFINITY, kIso100, 0, kT125);
    TEST_ASSERT_EQUAL(Flag::Under, s.flag);
    TEST_ASSERT_EQUAL(kF1, s.index);

    s = solve(Mode::Iso, -INFINITY, 0, kF16, kT125);
    TEST_ASSERT_EQUAL(Flag::Under, s.flag);
    TEST_ASSERT_EQUAL(kIso6400, s.index);

    s = solve(Mode::Shutter, NAN, kIso100, kF16, 0);
    TEST_ASSERT_EQUAL(Flag::Under, s.flag);
}

// ---- Formatting ----------------------------------------------------------------

static void test_format_values() {
    char buf[kFormatBufSize];
    TEST_ASSERT_EQUAL_STRING("f/5.6", formatAperture(15, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("ISO 400", formatIso(kIso400, buf, sizeof buf));
}

static void test_format_ev_delta() {
    char buf[kFormatBufSize];
    TEST_ASSERT_EQUAL_STRING("+0.2", formatEvDelta(0.2f, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("-0.1", formatEvDelta(-0.1f, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("", formatEvDelta(0.04f, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("", formatEvDelta(-0.04f, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("", formatEvDelta(NAN, buf, sizeof buf));
}

static void test_format_ev100() {
    char buf[kFormatBufSize];
    TEST_ASSERT_EQUAL_STRING("EV100 12.3", formatEv100(12.34f, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("EV100 -1.5", formatEv100(-1.5f, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("EV100 0.0", formatEv100(-0.01f, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("EV100 --", formatEv100(std::nullopt, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("EV100 --", formatEv100(-INFINITY, buf, sizeof buf));
}

static void test_format_flag() {
    char buf[kFormatBufSize];
    TEST_ASSERT_EQUAL_STRING("", formatFlag(Flag::None, 0.0f, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("OVER 1.7", formatFlag(Flag::Over, 1.66f, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("UNDER 2.0", formatFlag(Flag::Under, 2.0f, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING("UNDER", formatFlag(Flag::Under, INFINITY, buf, sizeof buf));
}

static void test_format_truncates_safely() {
    char buf[4];
    formatIso(kIso3200, buf, sizeof buf);
    TEST_ASSERT_EQUAL_STRING("ISO", buf);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_scale_counts);
    RUN_TEST(test_scale_endpoints);
    RUN_TEST(test_reference_indices);
    RUN_TEST(test_exact_values_are_powers_of_two);
    RUN_TEST(test_labels_match_exact_values);
    RUN_TEST(test_out_of_range_indices_are_clamped);
    RUN_TEST(test_ev100_flat_and_dome);
    RUN_TEST(test_ev100_zero_at_c_over_100);
    RUN_TEST(test_ev100_no_light);
    RUN_TEST(test_effective_ev_signs);
    RUN_TEST(test_sunny16_shutter_iso100);
    RUN_TEST(test_sunny16_shutter_iso400_and_3200);
    RUN_TEST(test_sunny16_aperture_mode);
    RUN_TEST(test_sunny16_iso_mode);
    RUN_TEST(test_ev0_f1_one_second);
    RUN_TEST(test_ignores_index_of_computed_parameter);
    RUN_TEST(test_round_error_sign_shutter);
    RUN_TEST(test_round_error_sign_aperture);
    RUN_TEST(test_round_error_sign_iso);
    RUN_TEST(test_rounds_to_nearest_third);
    RUN_TEST(test_tie_goes_to_more_exposure);
    RUN_TEST(test_compensation_plus_one_means_more_exposure);
    RUN_TEST(test_dome_reads_lower_ev_than_flat);
    RUN_TEST(test_shutter_over_and_under);
    RUN_TEST(test_aperture_over_and_under);
    RUN_TEST(test_iso_over_and_under);
    RUN_TEST(test_just_outside_rounds_into_range_without_flag);
    RUN_TEST(test_no_light_is_under_in_all_modes);
    RUN_TEST(test_format_values);
    RUN_TEST(test_format_ev_delta);
    RUN_TEST(test_format_ev100);
    RUN_TEST(test_format_flag);
    RUN_TEST(test_format_truncates_safely);
    return UNITY_END();
}
