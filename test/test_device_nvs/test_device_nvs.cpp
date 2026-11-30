// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

// On-target test of the NVS-backed settings store. Uses its own namespace so the
// device's real settings are never touched.

#include <Arduino.h>
#include <unity.h>

#include "nvs_store.h"
#include "settings.h"

using namespace settings;

namespace {
constexpr const char* kTestNamespace = "fotometro_test";
NvsStore store;
}  // namespace

void setUp() {
    TEST_ASSERT_TRUE(store.begin(kTestNamespace));
    TEST_ASSERT_TRUE(store.clear());
}

void tearDown() {
    store.clear();
    store.end();
}

static void test_missing_key_reports_absent() {
    int32_t v = 123;
    TEST_ASSERT_FALSE(store.getInt("nothing", v));
    TEST_ASSERT_EQUAL(123, v);
}

static void test_put_get_int() {
    TEST_ASSERT_TRUE(store.putInt("answer", -42));
    int32_t v = 0;
    TEST_ASSERT_TRUE(store.getInt("answer", v));
    TEST_ASSERT_EQUAL(-42, v);
}

static void test_empty_namespace_loads_defaults() { TEST_ASSERT_TRUE(load(store) == defaults()); }

static void test_settings_round_trip_survives_reopen() {
    Settings s = defaults();
    s.mode = exposure::Mode::Aperture;
    s.isoIdx = 27;
    s.compThirds = 3;
    s.diffuser = exposure::Diffuser::Dome;
    s.calTenths[1] = -5;
    s.timeoutIdx = 5;
    s.brightnessIdx = 4;  // not the default (2), so a lost value shows
    s.language = i18n::Lang::Pt;  // not the default either
    TEST_ASSERT_TRUE(save(store, s));

    store.end();
    TEST_ASSERT_TRUE(store.begin(kTestNamespace));
    TEST_ASSERT_TRUE(load(store) == s);
}

static void test_invalid_stored_value_falls_back() {
    TEST_ASSERT_TRUE(save(store, defaults()));
    TEST_ASSERT_TRUE(store.putInt("iso", 999));
    TEST_ASSERT_EQUAL(defaults().isoIdx, load(store).isoIdx);
}

void setup() {
    delay(2000);  // let the host open the serial port
    UNITY_BEGIN();
    RUN_TEST(test_missing_key_reports_absent);
    RUN_TEST(test_put_get_int);
    RUN_TEST(test_empty_namespace_loads_defaults);
    RUN_TEST(test_settings_round_trip_survives_reopen);
    RUN_TEST(test_invalid_stored_value_falls_back);
    UNITY_END();
}

void loop() {}
