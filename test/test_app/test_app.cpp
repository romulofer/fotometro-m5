// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include <unity.h>

#include <cmath>
#include <cstring>

#include "app.h"
#include "config.h"
#include "exposure.h"
#include "menu_text.h"
#include "settings.h"

using namespace app;
using exposure::Diffuser;
using exposure::Flag;
using exposure::Mode;

namespace {

// Lux giving EV100 = 15 with the flat diffuser (C = 250): 2^15 * 250 / 100.
constexpr float kSunnyLux = 32768.0f * 2.5f;

settings::Settings iso100f16() {
    settings::Settings s = settings::defaults();
    s.isoIdx = exposure::kIsoHundredIndex;
    s.apertureIdx = 24;  // f/16
    return s;
}

settings::Settings withMode(Mode m) {
    settings::Settings s = settings::defaults();
    s.mode = m;
    return s;
}

Actions click(App& a, Button b) { return a.onButton(b, Press::Click); }
Actions hold(App& a, Button b) { return a.onButton(b, Press::Long); }

void openMenuAt(App& a, MenuItem item) {
    hold(a, Button::B);
    for (int i = 0; i < static_cast<int>(item); ++i) click(a, Button::B);
    TEST_ASSERT_EQUAL(static_cast<int>(item), static_cast<int>(a.menuItem()));
}

#define ASSERT_SCREEN(expected, app) \
    TEST_ASSERT_EQUAL(static_cast<int>(expected), static_cast<int>((app).screen()))

}  // namespace

void setUp() {}
void tearDown() {}

// ---- Measurement ----

static void test_starts_on_measure_screen_without_reading() {
    App a(settings::defaults());
    ASSERT_SCREEN(Screen::Measure, a);
    TEST_ASSERT_EQUAL(static_cast<int>(MeasureState::None), static_cast<int>(a.measureState()));
    TEST_ASSERT_FALSE(a.solution().has_value());
    TEST_ASSERT_FALSE(a.ev100ef().has_value());
}

static void test_a_starts_measurement_once() {
    App a(settings::defaults());
    TEST_ASSERT_TRUE(click(a, Button::A).startMeasurement);
    TEST_ASSERT_EQUAL(static_cast<int>(MeasureState::Measuring),
                      static_cast<int>(a.measureState()));
    TEST_ASSERT_FALSE(click(a, Button::A).startMeasurement);  // already measuring
    a.onMeasureDone(1000.0f, false);
    TEST_ASSERT_TRUE(click(a, Button::A).startMeasurement);
}

static void test_sunny16_result() {
    App a(iso100f16());
    click(a, Button::A);
    a.onMeasureDone(kSunnyLux, false);
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, 15.0f, *a.ev100ef());
    TEST_ASSERT_EQUAL_STRING("1/125", exposure::shutterLabel(a.solution()->index));
}

static void test_measure_error_shows_no_sensor() {
    App a(settings::defaults());
    click(a, Button::A);
    a.onMeasureError();
    TEST_ASSERT_EQUAL(static_cast<int>(MeasureState::NoSensor), static_cast<int>(a.measureState()));
    TEST_ASSERT_TRUE(click(a, Button::A).startMeasurement);  // can retry
}

// Regression: a failed measurement used to keep showing the previous result.
static void test_measure_error_clears_previous_result() {
    App a(iso100f16());
    a.onMeasureDone(kSunnyLux, true);
    click(a, Button::A);
    a.onMeasureError();
    TEST_ASSERT_FALSE(a.solution().has_value());
    TEST_ASSERT_FALSE(a.ev100ef().has_value());
    TEST_ASSERT_FALSE(a.lux().has_value());
    TEST_ASSERT_FALSE(a.saturated());
}

static void test_dark_reading_is_under_without_ev() {
    App a(settings::defaults());
    a.onMeasureDone(0.0f, false);
    TEST_ASSERT_FALSE(a.ev100ef().has_value());
    TEST_ASSERT_EQUAL(static_cast<int>(Flag::Under), static_cast<int>(a.solution()->flag));
}

static void test_restore_reading() {
    App a(iso100f16());
    a.restoreReading(kSunnyLux, false);
    TEST_ASSERT_EQUAL(static_cast<int>(MeasureState::Valid), static_cast<int>(a.measureState()));
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, 15.0f, *a.ev100ef());
    TEST_ASSERT_TRUE(a.restored());
}

static void test_new_measurement_clears_restored_mark() {
    App a(iso100f16());
    a.restoreReading(kSunnyLux, false);
    click(a, Button::A);
    TEST_ASSERT_TRUE(a.restored());  // still the old reading while measuring
    a.onMeasureDone(1000.0f, false);
    TEST_ASSERT_FALSE(a.restored());

    a.restoreReading(kSunnyLux, false);
    a.onMeasureError();
    TEST_ASSERT_FALSE(a.restored());
}

static void test_long_a_cycles_brightness_and_saves() {
    App a(settings::defaults());
    const int first = a.settings().brightnessIdx;
    const Actions ac = hold(a, Button::A);
    TEST_ASSERT_TRUE(ac.applyBrightness);
    TEST_ASSERT_TRUE(ac.saveSettings);
    TEST_ASSERT_FALSE(ac.startMeasurement);
    TEST_ASSERT_EQUAL((first + 1) % config::kBrightnessOptionCount, a.settings().brightnessIdx);
    for (int i = 1; i < config::kBrightnessOptionCount; ++i) hold(a, Button::A);
    TEST_ASSERT_EQUAL(first, a.settings().brightnessIdx);  // wraps around
}

// Regression: sleeping in the middle of an edit used to drop it.
static void test_sleep_confirms_edit_in_progress() {
    App a(settings::defaults());
    openMenuAt(a, MenuItem::Iso);
    click(a, Button::A);  // edit ISO
    click(a, Button::A);
    const Actions ac = a.onSleep();
    TEST_ASSERT_TRUE(ac.saveSettings);
    TEST_ASSERT_FALSE(a.editing());
    TEST_ASSERT_EQUAL(settings::defaults().isoIdx + 1, a.settings().isoIdx);
}

static void test_sleep_without_edit_saves_nothing() {
    App a(settings::defaults());
    TEST_ASSERT_FALSE(a.onSleep().saveSettings);
    openMenuAt(a, MenuItem::Iso);
    click(a, Button::A);  // editing, but nothing changed
    TEST_ASSERT_FALSE(a.onSleep().saveSettings);
}

static void test_revision_changes_on_events() {
    App a(settings::defaults());
    const uint32_t r0 = a.revision();
    click(a, Button::A);
    const uint32_t r1 = a.revision();
    TEST_ASSERT_TRUE(r1 != r0);
    a.onMeasureDone(10.0f, false);
    TEST_ASSERT_TRUE(a.revision() != r1);
}

static void test_menu_works_without_sensor() {
    App a(settings::defaults());
    a.onMeasureError();  // boot probe found no sensor
    hold(a, Button::B);
    ASSERT_SCREEN(Screen::Menu, a);
    click(a, Button::A);
    click(a, Button::A);
    TEST_ASSERT_TRUE(hold(a, Button::B).saveSettings);
    TEST_ASSERT_EQUAL(settings::defaults().isoIdx + 1, a.settings().isoIdx);
    TEST_ASSERT_TRUE(click(a, Button::B).saveSettings);  // mode switch too
}

// ---- Mode switch ----

static void test_b_cycles_modes_and_saves() {
    App a(settings::defaults());
    TEST_ASSERT_TRUE(click(a, Button::B).saveSettings);
    TEST_ASSERT_EQUAL(static_cast<int>(Mode::Aperture), static_cast<int>(a.settings().mode));
    click(a, Button::B);
    TEST_ASSERT_EQUAL(static_cast<int>(Mode::Iso), static_cast<int>(a.settings().mode));
    click(a, Button::B);
    TEST_ASSERT_EQUAL(static_cast<int>(Mode::Shutter), static_cast<int>(a.settings().mode));
}

static void test_mode_switch_without_reading_keeps_values() {
    const settings::Settings s0 = settings::defaults();
    App a(s0);
    click(a, Button::B);
    TEST_ASSERT_EQUAL(s0.isoIdx, a.settings().isoIdx);
    TEST_ASSERT_EQUAL(s0.apertureIdx, a.settings().apertureIdx);
    TEST_ASSERT_EQUAL(s0.shutterIdx, a.settings().shutterIdx);
}

static void test_mode_switch_fixes_last_calculated_value() {
    App a(iso100f16());
    a.onMeasureDone(kSunnyLux, false);
    const int calcShutter = a.solution()->index;
    click(a, Button::B);  // now calculates aperture; shutter becomes fixed
    TEST_ASSERT_EQUAL(calcShutter, a.settings().shutterIdx);
    TEST_ASSERT_EQUAL(exposure::kIsoHundredIndex, a.settings().isoIdx);
    // Same light, same fixed values: aperture comes back to f/16.
    TEST_ASSERT_EQUAL(24, a.solution()->index);

    click(a, Button::B);  // now calculates ISO; aperture becomes fixed
    TEST_ASSERT_EQUAL(24, a.settings().apertureIdx);
    TEST_ASSERT_EQUAL(calcShutter, a.settings().shutterIdx);
    TEST_ASSERT_EQUAL(exposure::kIsoHundredIndex, a.solution()->index);
}

static void test_mode_switch_in_dark_keeps_saved_value() {
    App a(iso100f16());
    a.onMeasureDone(0.0f, false);
    click(a, Button::B);
    TEST_ASSERT_EQUAL(settings::defaults().shutterIdx, a.settings().shutterIdx);
}

// ---- Menu navigation ----

static void test_long_b_opens_and_closes_menu() {
    App a(settings::defaults());
    hold(a, Button::B);
    ASSERT_SCREEN(Screen::Menu, a);
    TEST_ASSERT_EQUAL(static_cast<int>(MenuItem::Iso), static_cast<int>(a.menuItem()));
    TEST_ASSERT_FALSE(a.editing());
    hold(a, Button::B);
    ASSERT_SCREEN(Screen::Measure, a);
}

static void test_menu_next_and_previous_wrap() {
    App a(settings::defaults());
    hold(a, Button::B);
    click(a, Button::Pwr);
    TEST_ASSERT_EQUAL(static_cast<int>(MenuItem::Exit), static_cast<int>(a.menuItem()));
    click(a, Button::B);
    TEST_ASSERT_EQUAL(static_cast<int>(MenuItem::Iso), static_cast<int>(a.menuItem()));
    for (int i = 0; i < kMenuItemCount; ++i) click(a, Button::B);
    TEST_ASSERT_EQUAL(static_cast<int>(MenuItem::Iso), static_cast<int>(a.menuItem()));
}

static void test_menu_reopens_at_first_item() {
    App a(settings::defaults());
    openMenuAt(a, MenuItem::Brightness);
    hold(a, Button::B);
    hold(a, Button::B);
    TEST_ASSERT_EQUAL(static_cast<int>(MenuItem::Iso), static_cast<int>(a.menuItem()));
}

static void test_buttons_do_not_measure_in_menu() {
    App a(settings::defaults());
    openMenuAt(a, MenuItem::Compensation);
    TEST_ASSERT_FALSE(click(a, Button::A).startMeasurement);
}

// ---- Editing ----

static void test_edit_fixed_values_follow_mode() {
    App a(settings::defaults());  // calculates shutter: fixed ISO, aperture
    // The three parameters are always listed, whatever the mode.
    for (Mode m : {Mode::Shutter, Mode::Aperture, Mode::Iso}) {
        TEST_ASSERT_EQUAL_STRING("ISO", menuLabel(MenuItem::Iso, withMode(m)));
        TEST_ASSERT_EQUAL_STRING("APERTURE", menuLabel(MenuItem::Aperture, withMode(m)));
        TEST_ASSERT_EQUAL_STRING("SHUTTER", menuLabel(MenuItem::Shutter, withMode(m)));
    }

    openMenuAt(a, MenuItem::Iso);
    click(a, Button::A);  // edit ISO
    TEST_ASSERT_TRUE(a.editing());
    click(a, Button::A);
    click(a, Button::A);
    click(a, Button::Pwr);
    TEST_ASSERT_EQUAL(settings::defaults().isoIdx + 1, a.settings().isoIdx);
    const Actions ac = click(a, Button::B);  // confirm
    TEST_ASSERT_TRUE(ac.saveSettings);
    TEST_ASSERT_FALSE(a.editing());
    ASSERT_SCREEN(Screen::Menu, a);

    click(a, Button::B);  // aperture
    click(a, Button::A);
    click(a, Button::Pwr);
    TEST_ASSERT_EQUAL(settings::defaults().apertureIdx - 1, a.settings().apertureIdx);
}

static void test_edit_shutter_in_iso_mode() {
    settings::Settings s = settings::defaults();
    s.mode = Mode::Iso;
    App a(s);
    openMenuAt(a, MenuItem::Shutter);
    click(a, Button::A);
    click(a, Button::A);
    TEST_ASSERT_EQUAL(s.shutterIdx + 1, a.settings().shutterIdx);
    TEST_ASSERT_EQUAL(s.isoIdx, a.settings().isoIdx);
}

static void test_edit_clamps_at_scale_limits() {
    settings::Settings s = settings::defaults();
    s.isoIdx = exposure::kIsoCount - 1;
    App a(s);
    openMenuAt(a, MenuItem::Iso);
    click(a, Button::A);
    click(a, Button::A);
    TEST_ASSERT_EQUAL(exposure::kIsoCount - 1, a.settings().isoIdx);
}

static void test_confirm_without_change_does_not_save() {
    App a(settings::defaults());
    openMenuAt(a, MenuItem::Compensation);
    click(a, Button::A);
    click(a, Button::A);
    click(a, Button::Pwr);  // back to the original value
    TEST_ASSERT_FALSE(click(a, Button::B).saveSettings);
}

static void test_long_b_confirms_and_leaves_menu() {
    App a(settings::defaults());
    openMenuAt(a, MenuItem::Compensation);
    click(a, Button::A);
    click(a, Button::A);
    const Actions ac = hold(a, Button::B);
    TEST_ASSERT_TRUE(ac.saveSettings);
    ASSERT_SCREEN(Screen::Measure, a);
    TEST_ASSERT_FALSE(a.editing());
    TEST_ASSERT_EQUAL(1, a.settings().compThirds);
}

static void test_compensation_limits_and_effect() {
    App a(iso100f16());
    a.onMeasureDone(kSunnyLux, false);
    const int before = a.solution()->index;
    openMenuAt(a, MenuItem::Compensation);
    click(a, Button::A);
    for (int i = 0; i < 3; ++i) click(a, Button::A);  // +1 EV
    TEST_ASSERT_EQUAL(before - 3, a.solution()->index);  // one stop slower
    for (int i = 0; i < 20; ++i) click(a, Button::A);
    TEST_ASSERT_EQUAL(config::kCompThirdsMax, a.settings().compThirds);
    for (int i = 0; i < 40; ++i) click(a, Button::Pwr);
    TEST_ASSERT_EQUAL(config::kCompThirdsMin, a.settings().compThirds);
}

static void test_diffuser_toggles_and_changes_ev() {
    App a(iso100f16());
    a.onMeasureDone(kSunnyLux, false);
    openMenuAt(a, MenuItem::Diffuser);
    click(a, Button::A);
    click(a, Button::A);
    TEST_ASSERT_EQUAL(static_cast<int>(Diffuser::Dome), static_cast<int>(a.settings().diffuser));
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, 15.0f - std::log2(330.0f / 250.0f), *a.ev100ef());
    click(a, Button::Pwr);
    TEST_ASSERT_EQUAL(static_cast<int>(Diffuser::Flat), static_cast<int>(a.settings().diffuser));
}

static void test_calibration_edits_active_diffuser_only() {
    settings::Settings s = settings::defaults();
    s.diffuser = Diffuser::Dome;
    App a(s);
    a.onMeasureDone(kSunnyLux, false);
    const float ev0 = *a.ev100ef();
    openMenuAt(a, MenuItem::Calibration);
    click(a, Button::A);
    click(a, Button::A);
    click(a, Button::A);
    TEST_ASSERT_EQUAL(2, a.settings().calTenths[1]);
    TEST_ASSERT_EQUAL(0, a.settings().calTenths[0]);
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, ev0 + 0.2f, *a.ev100ef());
    for (int i = 0; i < 50; ++i) click(a, Button::A);
    TEST_ASSERT_EQUAL(config::kCalTenthsMax, a.settings().calTenths[1]);
}

static void test_timeout_and_brightness_request_apply() {
    App a(settings::defaults());
    openMenuAt(a, MenuItem::Timeout);
    click(a, Button::A);
    TEST_ASSERT_TRUE(click(a, Button::A).applyTimeout);
    for (int i = 0; i < 10; ++i) click(a, Button::A);
    TEST_ASSERT_EQUAL(0, settings::timeoutSeconds(a.settings()));  // "never" is the last
    click(a, Button::B);

    click(a, Button::B);  // Brightness
    click(a, Button::A);
    const Actions ac = click(a, Button::A);
    TEST_ASSERT_TRUE(ac.applyBrightness);
    TEST_ASSERT_EQUAL(75, settings::brightnessPercent(a.settings()));
}

// ---- Other screens ----

static void test_support_screen_toggles_and_returns() {
    App a(settings::defaults());
    openMenuAt(a, MenuItem::Support);
    click(a, Button::A);
    ASSERT_SCREEN(Screen::Support, a);
    TEST_ASSERT_EQUAL(0, a.supportPage());
    click(a, Button::B);
    TEST_ASSERT_EQUAL(1, a.supportPage());
    click(a, Button::B);
    TEST_ASSERT_EQUAL(0, a.supportPage());
    click(a, Button::A);
    ASSERT_SCREEN(Screen::Menu, a);
    TEST_ASSERT_EQUAL(static_cast<int>(MenuItem::Support), static_cast<int>(a.menuItem()));
}

static void test_about_and_debug_return_with_a() {
    App a(settings::defaults());
    openMenuAt(a, MenuItem::About);
    click(a, Button::A);
    ASSERT_SCREEN(Screen::About, a);
    click(a, Button::B);  // ignored
    ASSERT_SCREEN(Screen::About, a);
    click(a, Button::A);
    ASSERT_SCREEN(Screen::Menu, a);
    click(a, Button::B);
    click(a, Button::A);
    ASSERT_SCREEN(Screen::Debug, a);
    click(a, Button::A);
    ASSERT_SCREEN(Screen::Menu, a);
}

static void test_calculated_parameter_is_not_editable_in_menu() {
    App a(settings::defaults());  // calculates shutter
    openMenuAt(a, MenuItem::Shutter);
    click(a, Button::A);
    TEST_ASSERT_FALSE(a.editing());
    TEST_ASSERT_EQUAL(settings::defaults().shutterIdx, a.settings().shutterIdx);
    click(a, Button::B);  // the next item still works
    TEST_ASSERT_EQUAL(static_cast<int>(MenuItem::Compensation), static_cast<int>(a.menuItem()));
}

// ---- Quick edit on the measurement screen ----

static void test_pwr_selects_fixed_parameters_in_order() {
    App a(settings::defaults());  // calculates shutter: ISO, aperture fixed
    TEST_ASSERT_FALSE(a.quickParam().has_value());
    click(a, Button::Pwr);
    TEST_ASSERT_EQUAL(static_cast<int>(Mode::Iso), static_cast<int>(*a.quickParam()));
    click(a, Button::Pwr);
    TEST_ASSERT_EQUAL(static_cast<int>(Mode::Aperture), static_cast<int>(*a.quickParam()));
    click(a, Button::Pwr);
    TEST_ASSERT_FALSE(a.quickParam().has_value());
    ASSERT_SCREEN(Screen::Measure, a);

    App b(withMode(Mode::Aperture));  // ISO, shutter fixed
    click(b, Button::Pwr);
    click(b, Button::Pwr);
    TEST_ASSERT_EQUAL(static_cast<int>(Mode::Shutter), static_cast<int>(*b.quickParam()));
}

static void test_quick_edit_a_plus_b_minus_saves_on_leave() {
    App a(settings::defaults());
    const int iso0 = a.settings().isoIdx;
    click(a, Button::Pwr);  // ISO
    TEST_ASSERT_FALSE(click(a, Button::A).startMeasurement);  // A is +, not measure
    click(a, Button::A);
    click(a, Button::A);
    const Actions minus = click(a, Button::B);  // B is -, not mode switch
    TEST_ASSERT_FALSE(minus.saveSettings);
    TEST_ASSERT_EQUAL(static_cast<int>(Mode::Shutter), static_cast<int>(a.settings().mode));
    TEST_ASSERT_EQUAL(iso0 + 2, a.settings().isoIdx);
    click(a, Button::Pwr);  // aperture
    click(a, Button::B);
    TEST_ASSERT_EQUAL(settings::defaults().apertureIdx - 1, a.settings().apertureIdx);
    TEST_ASSERT_TRUE(click(a, Button::Pwr).saveSettings);  // leaves, saves
    TEST_ASSERT_FALSE(a.quickParam().has_value());
    TEST_ASSERT_TRUE(click(a, Button::A).startMeasurement);  // A measures again
}

static void test_quick_edit_updates_result_at_once() {
    App a(iso100f16());
    a.onMeasureDone(kSunnyLux, false);
    const int t0 = a.solution()->index;  // 1/125
    click(a, Button::Pwr);                // ISO
    for (int i = 0; i < 3; ++i) click(a, Button::A);  // ISO 200: +1 EV
    TEST_ASSERT_EQUAL(t0 + 3, a.solution()->index);   // one stop faster
}

static void test_quick_edit_timeout_saves_only_changes() {
    App a(settings::defaults());
    click(a, Button::Pwr);
    TEST_ASSERT_FALSE(a.onQuickEditTimeout().saveSettings);  // nothing changed
    TEST_ASSERT_FALSE(a.quickParam().has_value());
    click(a, Button::Pwr);
    click(a, Button::A);
    TEST_ASSERT_TRUE(a.onQuickEditTimeout().saveSettings);
    TEST_ASSERT_FALSE(a.onQuickEditTimeout().saveSettings);  // not editing any more
}

static void test_quick_edit_clamps_at_scale_limits() {
    settings::Settings s = settings::defaults();
    s.isoIdx = 0;
    App a(s);
    click(a, Button::Pwr);
    click(a, Button::B);
    TEST_ASSERT_EQUAL(0, a.settings().isoIdx);
}

static void test_quick_edit_then_menu_or_sleep_keeps_changes() {
    App a(settings::defaults());
    click(a, Button::Pwr);
    click(a, Button::A);
    const Actions ac = hold(a, Button::B);
    TEST_ASSERT_TRUE(ac.saveSettings);
    ASSERT_SCREEN(Screen::Menu, a);
    TEST_ASSERT_FALSE(a.quickParam().has_value());
    hold(a, Button::B);  // back to measure

    click(a, Button::Pwr);
    click(a, Button::A);
    TEST_ASSERT_TRUE(a.onSleep().saveSettings);
    TEST_ASSERT_EQUAL(settings::defaults().isoIdx + 2, a.settings().isoIdx);
}

static void test_quick_edit_long_a_still_changes_brightness() {
    App a(settings::defaults());
    click(a, Button::Pwr);
    click(a, Button::A);
    const Actions ac = hold(a, Button::A);
    TEST_ASSERT_TRUE(ac.applyBrightness);
    TEST_ASSERT_TRUE(ac.saveSettings);
    TEST_ASSERT_FALSE(a.quickParam().has_value());
    TEST_ASSERT_EQUAL(settings::defaults().isoIdx + 1, a.settings().isoIdx);
}

static void test_exit_item_returns_to_measure() {
    App a(settings::defaults());
    openMenuAt(a, MenuItem::Exit);
    TEST_ASSERT_FALSE(click(a, Button::A).saveSettings);
    ASSERT_SCREEN(Screen::Measure, a);
    TEST_ASSERT_FALSE(a.editing());
}

// DESLIGAR: a long A powers off (a click does nothing, so stepping through the
// menu with PWR and confirming by habit does not switch the device off).
static void test_power_off_item_needs_long_a() {
    App a(settings::defaults());
    openMenuAt(a, MenuItem::PowerOff);
    TEST_ASSERT_FALSE(click(a, Button::A).powerOff);
    ASSERT_SCREEN(Screen::Menu, a);
    TEST_ASSERT_FALSE(a.editing());
    TEST_ASSERT_TRUE(hold(a, Button::A).powerOff);
}

static void test_long_a_elsewhere_in_menu_does_not_power_off() {
    App a(settings::defaults());
    openMenuAt(a, MenuItem::Exit);
    TEST_ASSERT_FALSE(hold(a, Button::A).powerOff);
    hold(a, Button::B);  // back to measure
    TEST_ASSERT_FALSE(hold(a, Button::A).powerOff);  // brightness shortcut there
}

static settings::Settings inPortuguese() {
    settings::Settings s = settings::defaults();
    s.language = i18n::Lang::Pt;
    return s;
}

static void test_power_off_item_text() {
    char buf[kTextBufSize];
    settings::Settings s = settings::defaults();
    TEST_ASSERT_EQUAL_STRING("POWER OFF", menuLabel(MenuItem::PowerOff, s));
    TEST_ASSERT_EQUAL_STRING("hold A", menuValue(MenuItem::PowerOff, s, buf, sizeof buf));
    s = inPortuguese();
    TEST_ASSERT_EQUAL_STRING("DESLIGAR", menuLabel(MenuItem::PowerOff, s));
    TEST_ASSERT_EQUAL_STRING("A longo", menuValue(MenuItem::PowerOff, s, buf, sizeof buf));
}

static void test_calibration_label_names_diffuser() {
    settings::Settings s = settings::defaults();
    s.diffuser = Diffuser::Flat;
    TEST_ASSERT_EQUAL_STRING("CALIB FLAT", menuLabel(MenuItem::Calibration, s));
    s.diffuser = Diffuser::Dome;
    TEST_ASSERT_EQUAL_STRING("CALIB DOME", menuLabel(MenuItem::Calibration, s));
    TEST_ASSERT_EQUAL_STRING("EXIT", menuLabel(MenuItem::Exit, s));
    s = inPortuguese();
    TEST_ASSERT_EQUAL_STRING("CALIB PLANO", menuLabel(MenuItem::Calibration, s));
    s.diffuser = Diffuser::Dome;
    TEST_ASSERT_EQUAL_STRING("CALIB DOMO", menuLabel(MenuItem::Calibration, s));
    TEST_ASSERT_EQUAL_STRING("SAIR", menuLabel(MenuItem::Exit, s));
}

static void test_param_short_names() {
    TEST_ASSERT_EQUAL_STRING("ISO", paramShortName(Mode::Iso, i18n::Lang::En));
    TEST_ASSERT_EQUAL_STRING("APERT", paramShortName(Mode::Aperture, i18n::Lang::En));
    TEST_ASSERT_EQUAL_STRING("SPEED", paramShortName(Mode::Shutter, i18n::Lang::En));
    TEST_ASSERT_EQUAL_STRING("ABERT", paramShortName(Mode::Aperture, i18n::Lang::Pt));
    TEST_ASSERT_EQUAL_STRING("VELOC", paramShortName(Mode::Shutter, i18n::Lang::Pt));
}

static void test_portuguese_labels() {
    const settings::Settings s = inPortuguese();
    TEST_ASSERT_EQUAL_STRING("ABERTURA", menuLabel(MenuItem::Aperture, s));
    TEST_ASSERT_EQUAL_STRING("VELOCIDADE", menuLabel(MenuItem::Shutter, s));
    TEST_ASSERT_EQUAL_STRING("COMPENSACAO", menuLabel(MenuItem::Compensation, s));
    TEST_ASSERT_EQUAL_STRING("BRILHO", menuLabel(MenuItem::Brightness, s));
    TEST_ASSERT_EQUAL_STRING("IDIOMA", menuLabel(MenuItem::Language, s));
    TEST_ASSERT_EQUAL_STRING("APOIE", menuLabel(MenuItem::Support, s));
    TEST_ASSERT_EQUAL_STRING("SOBRE", menuLabel(MenuItem::About, s));
}

// Every label and value fits the menu row in both languages (ASCII only:
// the fonts have no accented glyphs).
static void test_menu_text_fits_and_is_ascii() {
    for (const i18n::Lang lang : {i18n::Lang::En, i18n::Lang::Pt}) {
        settings::Settings s = settings::defaults();
        s.language = lang;
        for (int i = 0; i < kMenuItemCount; ++i) {
            const auto item = static_cast<MenuItem>(i);
            char value[kTextBufSize];
            const char* label = menuLabel(item, s);
            menuValue(item, s, value, sizeof value);
            TEST_ASSERT_TRUE(std::strlen(label) > 0);
            TEST_ASSERT_TRUE(std::strlen(label) + std::strlen(value) <= kMenuRowChars);
            for (const char* p : {label, static_cast<const char*>(value)}) {
                for (; *p != '\0'; ++p) TEST_ASSERT_TRUE(*p >= 0x20 && *p < 0x7F);
            }
        }
    }
}

static void test_language_item_toggles_and_saves() {
    App a(settings::defaults());
    char b[kTextBufSize];
    TEST_ASSERT_EQUAL_STRING("LANGUAGE", menuLabel(MenuItem::Language, a.settings()));
    TEST_ASSERT_EQUAL_STRING("ENGLISH", menuValue(MenuItem::Language, a.settings(), b, sizeof b));
    openMenuAt(a, MenuItem::Language);
    click(a, Button::A);  // edit
    TEST_ASSERT_TRUE(a.editing());
    click(a, Button::A);  // the menu switches language at once
    TEST_ASSERT_EQUAL(static_cast<int>(i18n::Lang::Pt), static_cast<int>(a.settings().language));
    TEST_ASSERT_EQUAL_STRING("IDIOMA", menuLabel(MenuItem::Language, a.settings()));
    TEST_ASSERT_EQUAL_STRING("PORTUGUES",
                             menuValue(MenuItem::Language, a.settings(), b, sizeof b));
    TEST_ASSERT_TRUE(click(a, Button::B).saveSettings);  // still on LANGUAGE
    TEST_ASSERT_EQUAL(static_cast<int>(MenuItem::Language), static_cast<int>(a.menuItem()));
    click(a, Button::A);
    click(a, Button::Pwr);  // the other direction toggles too
    TEST_ASSERT_EQUAL(static_cast<int>(i18n::Lang::En), static_cast<int>(a.settings().language));
}

static void test_invalid_settings_are_validated() {
    settings::Settings s = settings::defaults();
    s.isoIdx = 999;
    App a(s);
    TEST_ASSERT_EQUAL(settings::defaults().isoIdx, a.settings().isoIdx);
}

// ---- Text ----

static void test_compensation_text() {
    char b[kTextBufSize];
    TEST_ASSERT_EQUAL_STRING("0", formatCompensation(0, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("+1/3", formatCompensation(1, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("-2/3", formatCompensation(-2, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("+1", formatCompensation(3, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("-1 1/3", formatCompensation(-4, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("+3", formatCompensation(9, b, sizeof b));
}

static void test_calibration_text() {
    char b[kTextBufSize];
    TEST_ASSERT_EQUAL_STRING("0.0", formatCalibration(0, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("+0.3", formatCalibration(3, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("-1.2", formatCalibration(-12, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("+3.0", formatCalibration(30, b, sizeof b));
}

static void test_menu_values() {
    settings::Settings s = settings::defaults();
    char b[kTextBufSize];
    TEST_ASSERT_EQUAL_STRING("ISO 400", menuValue(MenuItem::Iso, s, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("f/8", menuValue(MenuItem::Aperture, s, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("CALC", menuValue(MenuItem::Shutter, s, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("FLAT", menuValue(MenuItem::Diffuser, s, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("10 s", menuValue(MenuItem::Timeout, s, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("50%", menuValue(MenuItem::Brightness, s, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("", menuValue(MenuItem::About, s, b, sizeof b));
    s.timeoutIdx = config::kTimeoutOptionCount - 1;
    TEST_ASSERT_EQUAL_STRING("NEVER", menuValue(MenuItem::Timeout, s, b, sizeof b));
    s.language = i18n::Lang::Pt;
    TEST_ASSERT_EQUAL_STRING("NUNCA", menuValue(MenuItem::Timeout, s, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("PLANO", menuValue(MenuItem::Diffuser, s, b, sizeof b));
    s.language = i18n::Lang::En;
    s.mode = Mode::Aperture;
    TEST_ASSERT_EQUAL_STRING("1/125", menuValue(MenuItem::Shutter, s, b, sizeof b));
    TEST_ASSERT_EQUAL_STRING("CALC", menuValue(MenuItem::Aperture, s, b, sizeof b));
    s.diffuser = Diffuser::Dome;
    s.calTenths[1] = -5;
    TEST_ASSERT_EQUAL_STRING("-0.5", menuValue(MenuItem::Calibration, s, b, sizeof b));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_starts_on_measure_screen_without_reading);
    RUN_TEST(test_a_starts_measurement_once);
    RUN_TEST(test_sunny16_result);
    RUN_TEST(test_measure_error_shows_no_sensor);
    RUN_TEST(test_measure_error_clears_previous_result);
    RUN_TEST(test_dark_reading_is_under_without_ev);
    RUN_TEST(test_restore_reading);
    RUN_TEST(test_new_measurement_clears_restored_mark);
    RUN_TEST(test_long_a_cycles_brightness_and_saves);
    RUN_TEST(test_sleep_confirms_edit_in_progress);
    RUN_TEST(test_sleep_without_edit_saves_nothing);
    RUN_TEST(test_revision_changes_on_events);
    RUN_TEST(test_menu_works_without_sensor);
    RUN_TEST(test_b_cycles_modes_and_saves);
    RUN_TEST(test_mode_switch_without_reading_keeps_values);
    RUN_TEST(test_mode_switch_fixes_last_calculated_value);
    RUN_TEST(test_mode_switch_in_dark_keeps_saved_value);
    RUN_TEST(test_long_b_opens_and_closes_menu);
    RUN_TEST(test_menu_next_and_previous_wrap);
    RUN_TEST(test_menu_reopens_at_first_item);
    RUN_TEST(test_buttons_do_not_measure_in_menu);
    RUN_TEST(test_edit_fixed_values_follow_mode);
    RUN_TEST(test_edit_shutter_in_iso_mode);
    RUN_TEST(test_edit_clamps_at_scale_limits);
    RUN_TEST(test_confirm_without_change_does_not_save);
    RUN_TEST(test_long_b_confirms_and_leaves_menu);
    RUN_TEST(test_compensation_limits_and_effect);
    RUN_TEST(test_diffuser_toggles_and_changes_ev);
    RUN_TEST(test_calibration_edits_active_diffuser_only);
    RUN_TEST(test_timeout_and_brightness_request_apply);
    RUN_TEST(test_support_screen_toggles_and_returns);
    RUN_TEST(test_about_and_debug_return_with_a);
    RUN_TEST(test_calculated_parameter_is_not_editable_in_menu);
    RUN_TEST(test_pwr_selects_fixed_parameters_in_order);
    RUN_TEST(test_quick_edit_a_plus_b_minus_saves_on_leave);
    RUN_TEST(test_quick_edit_updates_result_at_once);
    RUN_TEST(test_quick_edit_timeout_saves_only_changes);
    RUN_TEST(test_quick_edit_clamps_at_scale_limits);
    RUN_TEST(test_quick_edit_then_menu_or_sleep_keeps_changes);
    RUN_TEST(test_quick_edit_long_a_still_changes_brightness);
    RUN_TEST(test_exit_item_returns_to_measure);
    RUN_TEST(test_power_off_item_needs_long_a);
    RUN_TEST(test_long_a_elsewhere_in_menu_does_not_power_off);
    RUN_TEST(test_power_off_item_text);
    RUN_TEST(test_calibration_label_names_diffuser);
    RUN_TEST(test_param_short_names);
    RUN_TEST(test_portuguese_labels);
    RUN_TEST(test_menu_text_fits_and_is_ascii);
    RUN_TEST(test_language_item_toggles_and_saves);
    RUN_TEST(test_invalid_settings_are_validated);
    RUN_TEST(test_compensation_text);
    RUN_TEST(test_calibration_text);
    RUN_TEST(test_menu_values);
    return UNITY_END();
}
