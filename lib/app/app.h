// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// UI state machine: button events and measurement results in, screen state and
// side-effect requests (Actions) out. Pure C++; src/main.cpp does the hardware.
//
// The measured lux is frozen until the next measurement; the exposure result is
// recomputed from it and the current settings every time, so editing ISO,
// compensation, diffuser or calibration updates the result at once.

#include <cstdint>
#include <optional>

#include "exposure.h"
#include "settings.h"

namespace app {

enum class Button : uint8_t { A, B, Pwr };
enum class Press : uint8_t { Click, Long };

enum class Screen : uint8_t { Measure, Menu, Support, About, Debug };

enum class MenuItem : uint8_t {
    Iso,       // the three parameters are always listed; the calculated one
    Aperture,  // shows "CALC" and cannot be edited (switch the mode with B)
    Shutter,
    Compensation,
    Diffuser,
    Calibration,  // offset of the active diffuser
    Timeout,
    Brightness,
    Language,  // ENGLISH / PORTUGUES; the menu switches at once
    Support,
    About,
    Debug,
    PowerOff,  // long A switches the device off (AXP192)
    Exit,      // back to the measurement screen
};
constexpr int kMenuItemCount = 14;

enum class MeasureState : uint8_t {
    None,       // no reading yet
    Measuring,  // sensor integrating
    Valid,      // lux available
    NoSensor,   // sensor missing or bus error
};

constexpr int kSupportPageCount = 2;  // page 0: Pix, page 1: Buy Me a Coffee

// Side effects requested by an event. Several may be set at once.
struct Actions {
    bool startMeasurement = false;
    bool saveSettings = false;
    bool applyBrightness = false;
    bool applyTimeout = false;
    bool powerOff = false;
};

// Parameters (ISO, aperture, shutter) are named by exposure::Mode, the same enum
// that selects which one is calculated.
using Param = exposure::Mode;

// The two parameters that are fixed in `mode`, in the order ISO, aperture, shutter.
void fixedParams(exposure::Mode mode, Param out[2]);
exposure::Mode nextMode(exposure::Mode mode);
// The parameter a menu item edits, if it is one of ISO / aperture / shutter.
std::optional<Param> menuParam(MenuItem item);

class App {
public:
    explicit App(const settings::Settings& s);

    // ---- Inputs ----
    Actions onButton(Button b, Press p);
    void onMeasureDone(float lux, bool saturated);
    void onMeasureError();
    // Shows a reading without measuring (last reading kept across deep sleep).
    // It stays marked as restored until the next measurement.
    void restoreReading(float lux, bool saturated);
    // Called right before deep sleep: an edit in progress (menu or quick edit)
    // is confirmed (the display already shows it, and brightness/timeout were
    // already applied).
    Actions onSleep();
    // Called after config::kQuickEditTimeoutMs without buttons during a quick
    // edit: leaves it, saving what changed.
    Actions onQuickEditTimeout();

    // ---- State ----
    const settings::Settings& settings() const { return settings_; }
    Screen screen() const { return screen_; }
    MenuItem menuItem() const { return static_cast<MenuItem>(menuIndex_); }
    bool editing() const { return editing_; }
    // Quick edit on the measurement screen: the fixed parameter selected with
    // PWR (A = +1/3, B = -1/3). Empty when nothing is selected.
    std::optional<Param> quickParam() const;
    int supportPage() const { return supportPage_; }
    MeasureState measureState() const { return measureState_; }
    bool saturated() const { return saturated_; }
    // True while the reading on screen is the one restored after deep sleep.
    bool restored() const { return restored_; }
    std::optional<float> lux() const { return lux_; }

    // EV100 corrected by calibration and compensation; empty without a reading
    // or in the dark.
    std::optional<float> ev100ef() const;
    // Result for the current reading and settings; empty without a reading.
    std::optional<exposure::Solution> solution() const;

    // Increments on every state change; the UI redraws when it changes.
    uint32_t revision() const { return revision_; }

private:
    Actions onMeasureButton(Button b, Press p);
    Actions onMenuButton(Button b, Press p);
    Actions onEditButton(Button b, Press p);
    Actions onQuickEditButton(Button b, Press p);
    Actions step(int delta);
    void stepParam(Param p, int delta);
    Actions confirmEdit();
    Actions endQuickEdit();
    void switchMode();
    float effectiveEvFor(float lux) const;

    settings::Settings settings_;
    settings::Settings beforeEdit_;
    Screen screen_ = Screen::Measure;
    int menuIndex_ = 0;
    bool editing_ = false;
    int quickSlot_ = -1;  // index into fixedParams() of the quick-edited one, -1 = none
    int supportPage_ = 0;
    MeasureState measureState_ = MeasureState::None;
    std::optional<float> lux_;
    bool saturated_ = false;
    bool restored_ = false;
    uint32_t revision_ = 0;
};

}  // namespace app
