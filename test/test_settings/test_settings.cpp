// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include <unity.h>

#include <map>
#include <string>

#include "config.h"
#include "settings.h"

using namespace settings;
using exposure::Diffuser;
using exposure::Mode;

namespace {

class FakeStore : public IKeyValueStore {
public:
    bool getInt(const char* key, int32_t& out) override {
        auto it = data.find(key);
        if (it == data.end()) return false;
        out = it->second;
        return true;
    }
    bool putInt(const char* key, int32_t value) override {
        if (failWrites) return false;
        ++writes;
        data[key] = value;
        return true;
    }
    std::map<std::string, int32_t> data;
    int writes = 0;
    bool failWrites = false;
};

Settings custom() {
    Settings s = defaults();
    s.mode = Mode::Iso;
    s.isoIdx = 27;
    s.apertureIdx = 15;
    s.shutterIdx = 39;
    s.compThirds = -2;
    s.diffuser = Diffuser::Dome;
    s.calTenths[0] = 3;
    s.calTenths[1] = -7;
    s.timeoutIdx = 5;
    s.brightnessIdx = 4;
    s.language = i18n::Lang::Pt;  // not the default
    return s;
}

}  // namespace

void setUp() {}
void tearDown() {}

// ---- Defaults ----

static void test_defaults() {
    Settings s = defaults();
    TEST_ASSERT_EQUAL(static_cast<int>(Mode::Shutter), static_cast<int>(s.mode));
    TEST_ASSERT_EQUAL_STRING("400", exposure::isoLabel(s.isoIdx));
    TEST_ASSERT_EQUAL_STRING("8", exposure::apertureLabel(s.apertureIdx));
    TEST_ASSERT_EQUAL_STRING("1/125", exposure::shutterLabel(s.shutterIdx));
    TEST_ASSERT_EQUAL(0, s.compThirds);
    TEST_ASSERT_EQUAL(static_cast<int>(Diffuser::Flat), static_cast<int>(s.diffuser));
    TEST_ASSERT_EQUAL(0, s.calTenths[0]);
    TEST_ASSERT_EQUAL(0, s.calTenths[1]);
    TEST_ASSERT_EQUAL(10, timeoutSeconds(s));
    TEST_ASSERT_EQUAL(10000u, timeoutMs(s));
    TEST_ASSERT_EQUAL(50, brightnessPercent(s));
    TEST_ASSERT_EQUAL(static_cast<int>(i18n::Lang::En), static_cast<int>(s.language));
}

static void test_defaults_are_valid() { TEST_ASSERT_TRUE(validate(defaults()) == defaults()); }

// ---- Validation ----

static void test_validate_keeps_valid_values() { TEST_ASSERT_TRUE(validate(custom()) == custom()); }

static void test_validate_accepts_range_limits() {
    Settings s = defaults();
    s.isoIdx = 0;
    s.apertureIdx = exposure::kApertureCount - 1;
    s.shutterIdx = exposure::kShutterCount - 1;
    s.compThirds = config::kCompThirdsMin;
    s.calTenths[0] = config::kCalTenthsMax;
    s.calTenths[1] = config::kCalTenthsMin;
    s.timeoutIdx = config::kTimeoutOptionCount - 1;
    s.brightnessIdx = config::kBrightnessOptionCount - 1;
    TEST_ASSERT_TRUE(validate(s) == s);
}

static void test_validate_resets_each_invalid_field_alone() {
    const Settings d = defaults();
    const Settings c = custom();

    Settings s = c;
    s.isoIdx = exposure::kIsoCount;
    Settings v = validate(s);
    TEST_ASSERT_EQUAL(d.isoIdx, v.isoIdx);
    TEST_ASSERT_EQUAL(c.apertureIdx, v.apertureIdx);  // others untouched

    s = c;
    s.apertureIdx = -1;
    TEST_ASSERT_EQUAL(d.apertureIdx, validate(s).apertureIdx);

    s = c;
    s.shutterIdx = 52;
    TEST_ASSERT_EQUAL(d.shutterIdx, validate(s).shutterIdx);

    s = c;
    s.compThirds = config::kCompThirdsMax + 1;
    TEST_ASSERT_EQUAL(0, validate(s).compThirds);

    s = c;
    s.calTenths[1] = config::kCalTenthsMin - 1;
    v = validate(s);
    TEST_ASSERT_EQUAL(0, v.calTenths[1]);
    TEST_ASSERT_EQUAL(c.calTenths[0], v.calTenths[0]);

    s = c;
    s.timeoutIdx = config::kTimeoutOptionCount;
    TEST_ASSERT_EQUAL(d.timeoutIdx, validate(s).timeoutIdx);

    s = c;
    s.brightnessIdx = -3;
    TEST_ASSERT_EQUAL(d.brightnessIdx, validate(s).brightnessIdx);

    s = c;
    s.mode = static_cast<Mode>(7);
    TEST_ASSERT_EQUAL(static_cast<int>(d.mode), static_cast<int>(validate(s).mode));

    s = c;
    s.diffuser = static_cast<Diffuser>(2);
    TEST_ASSERT_EQUAL(static_cast<int>(d.diffuser), static_cast<int>(validate(s).diffuser));

    s = c;
    s.language = static_cast<i18n::Lang>(5);
    v = validate(s);
    TEST_ASSERT_EQUAL(static_cast<int>(d.language), static_cast<int>(v.language));
    TEST_ASSERT_EQUAL(c.isoIdx, v.isoIdx);
}

// ---- Derived values ----

static void test_compensation_and_calibration_ev() {
    Settings s = custom();
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -2.0f / 3.0f, compensationEv(s));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.7f, calibrationEv(s));  // dome is active
    s.diffuser = Diffuser::Flat;
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.3f, calibrationEv(s));
}

static void test_timeout_options() {
    Settings s = defaults();
    const int expected[] = {5, 10, 20, 30, 60, 0};
    for (int i = 0; i < config::kTimeoutOptionCount; ++i) {
        s.timeoutIdx = i;
        TEST_ASSERT_EQUAL(expected[i], timeoutSeconds(s));
    }
    s.timeoutIdx = config::kTimeoutOptionCount - 1;
    TEST_ASSERT_EQUAL(0u, timeoutMs(s));  // never
}

static void test_brightness_levels() {
    Settings s = defaults();
    TEST_ASSERT_EQUAL(128, brightnessLevel(s));  // 50 %
    s.brightnessIdx = config::kBrightnessOptionCount - 1;
    TEST_ASSERT_EQUAL(100, brightnessPercent(s));
    TEST_ASSERT_EQUAL(255, brightnessLevel(s));
}

static void test_derived_values_tolerate_invalid_indices() {
    Settings s = defaults();
    s.timeoutIdx = 99;
    s.brightnessIdx = -1;
    TEST_ASSERT_EQUAL(10, timeoutSeconds(s));
    TEST_ASSERT_EQUAL(50, brightnessPercent(s));
}

// ---- Persistence ----

static void test_load_empty_store_gives_defaults() {
    FakeStore store;
    TEST_ASSERT_TRUE(load(store) == defaults());
}

static void test_save_load_round_trip() {
    FakeStore store;
    TEST_ASSERT_TRUE(save(store, custom()));
    TEST_ASSERT_TRUE(load(store) == custom());
}

static void test_save_writes_only_changed_keys() {
    FakeStore store;
    save(store, custom());
    int first = store.writes;
    TEST_ASSERT_TRUE(first > 0);

    save(store, custom());
    TEST_ASSERT_EQUAL(first, store.writes);  // nothing changed

    Settings s = custom();
    s.isoIdx = 18;
    save(store, s);
    TEST_ASSERT_EQUAL(first + 1, store.writes);
}

static void test_save_validates_before_writing() {
    FakeStore store;
    Settings s = custom();
    s.isoIdx = 999;
    save(store, s);
    TEST_ASSERT_EQUAL(defaults().isoIdx, store.data["iso"]);
}

static void test_save_reports_write_failure() {
    FakeStore store;
    store.failWrites = true;
    TEST_ASSERT_FALSE(save(store, custom()));
}

static void test_invalid_stored_values_fall_back_to_defaults() {
    FakeStore store;
    save(store, custom());
    store.data["iso"] = 500;
    store.data["mode"] = -1;
    store.data["diffuser"] = 9;
    store.data["calDome"] = 1000;
    store.data["timeout"] = 42;
    store.data["lang"] = 7;
    Settings s = load(store);
    const Settings d = defaults();
    TEST_ASSERT_EQUAL(d.isoIdx, s.isoIdx);
    TEST_ASSERT_EQUAL(static_cast<int>(d.mode), static_cast<int>(s.mode));
    TEST_ASSERT_EQUAL(static_cast<int>(d.diffuser), static_cast<int>(s.diffuser));
    TEST_ASSERT_EQUAL(0, s.calTenths[1]);
    TEST_ASSERT_EQUAL(d.timeoutIdx, s.timeoutIdx);
    TEST_ASSERT_EQUAL(static_cast<int>(d.language), static_cast<int>(s.language));
    // untouched fields survive
    TEST_ASSERT_EQUAL(custom().shutterIdx, s.shutterIdx);
    TEST_ASSERT_EQUAL(custom().calTenths[0], s.calTenths[0]);
}

static void test_language_is_saved_and_loaded() {
    FakeStore store;
    TEST_ASSERT_TRUE(save(store, custom()));
    TEST_ASSERT_EQUAL(static_cast<int>(i18n::Lang::Pt), store.data["lang"]);
    TEST_ASSERT_EQUAL(static_cast<int>(i18n::Lang::Pt), static_cast<int>(load(store).language));
}

// Settings saved before the language option existed load as English.
static void test_missing_language_key_gives_english() {
    FakeStore store;
    save(store, custom());
    store.data.erase("lang");
    const Settings s = load(store);
    TEST_ASSERT_EQUAL(static_cast<int>(i18n::Lang::En), static_cast<int>(s.language));
    TEST_ASSERT_EQUAL(custom().isoIdx, s.isoIdx);
}

static void test_missing_key_uses_default_others_kept() {
    FakeStore store;
    save(store, custom());
    store.data.erase("brightness");
    Settings s = load(store);
    TEST_ASSERT_EQUAL(defaults().brightnessIdx, s.brightnessIdx);
    TEST_ASSERT_EQUAL(custom().isoIdx, s.isoIdx);
}

static void test_schema_mismatch_discards_everything() {
    FakeStore store;
    save(store, custom());
    store.data["schema"] = kSchemaVersion + 1;
    TEST_ASSERT_TRUE(load(store) == defaults());
    store.data.erase("schema");
    TEST_ASSERT_TRUE(load(store) == defaults());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_defaults);
    RUN_TEST(test_defaults_are_valid);
    RUN_TEST(test_validate_keeps_valid_values);
    RUN_TEST(test_validate_accepts_range_limits);
    RUN_TEST(test_validate_resets_each_invalid_field_alone);
    RUN_TEST(test_compensation_and_calibration_ev);
    RUN_TEST(test_timeout_options);
    RUN_TEST(test_brightness_levels);
    RUN_TEST(test_derived_values_tolerate_invalid_indices);
    RUN_TEST(test_load_empty_store_gives_defaults);
    RUN_TEST(test_save_load_round_trip);
    RUN_TEST(test_save_writes_only_changed_keys);
    RUN_TEST(test_save_validates_before_writing);
    RUN_TEST(test_save_reports_write_failure);
    RUN_TEST(test_invalid_stored_values_fall_back_to_defaults);
    RUN_TEST(test_language_is_saved_and_loaded);
    RUN_TEST(test_missing_language_key_gives_english);
    RUN_TEST(test_missing_key_uses_default_others_kept);
    RUN_TEST(test_schema_mismatch_discards_everything);
    return UNITY_END();
}
