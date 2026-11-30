// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "app.h"

#include <cmath>

#include "config.h"

namespace app {

using exposure::Mode;

namespace {

int clampInt(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

int& paramIndex(settings::Settings& s, Param p) {
    switch (p) {
        case Param::Iso: return s.isoIdx;
        case Param::Aperture: return s.apertureIdx;
        case Param::Shutter:
        default: return s.shutterIdx;
    }
}

}  // namespace

void fixedParams(Mode mode, Param out[2]) {
    int n = 0;
    for (Param p : {Param::Iso, Param::Aperture, Param::Shutter}) {
        if (p != mode) out[n++] = p;
    }
}

Mode nextMode(Mode mode) {
    switch (mode) {
        case Mode::Shutter: return Mode::Aperture;
        case Mode::Aperture: return Mode::Iso;
        case Mode::Iso:
        default: return Mode::Shutter;
    }
}

std::optional<Param> menuParam(MenuItem item) {
    switch (item) {
        case MenuItem::Iso: return Param::Iso;
        case MenuItem::Aperture: return Param::Aperture;
        case MenuItem::Shutter: return Param::Shutter;
        default: return std::nullopt;
    }
}

App::App(const settings::Settings& s) : settings_(settings::validate(s)), beforeEdit_(settings_) {}

// ---- Measurements ----

void App::onMeasureDone(float lux, bool saturated) {
    lux_ = lux;
    saturated_ = saturated;
    measureState_ = MeasureState::Valid;
    restored_ = false;
    ++revision_;
}

void App::onMeasureError() {
    // The previous result belongs to other light: do not keep showing it.
    lux_.reset();
    saturated_ = false;
    restored_ = false;
    measureState_ = MeasureState::NoSensor;
    ++revision_;
}

void App::restoreReading(float lux, bool saturated) {
    onMeasureDone(lux, saturated);
    restored_ = true;
}

Actions App::onSleep() {
    Actions a;
    if (editing_) a = confirmEdit();
    if (quickSlot_ >= 0) a = endQuickEdit();
    ++revision_;
    return a;
}

Actions App::onQuickEditTimeout() {
    if (quickSlot_ < 0) return Actions{};
    ++revision_;
    return endQuickEdit();
}

std::optional<Param> App::quickParam() const {
    if (quickSlot_ < 0) return std::nullopt;
    Param fixed[2];
    fixedParams(settings_.mode, fixed);
    return fixed[quickSlot_];
}

Actions App::endQuickEdit() {
    quickSlot_ = -1;
    Actions a;
    a.saveSettings = settings_ != beforeEdit_;
    return a;
}

void App::stepParam(Param p, int delta) {
    int& idx = paramIndex(settings_, p);
    idx = exposure::clampIndex(p, idx + delta);
}

float App::effectiveEvFor(float lux) const {
    const std::optional<float> ev = exposure::ev100FromLux(lux, settings_.diffuser);
    if (!ev) return -INFINITY;  // dark: UNDER at the scale limit
    return exposure::effectiveEv100(*ev, settings::calibrationEv(settings_),
                                    settings::compensationEv(settings_));
}

std::optional<float> App::ev100ef() const {
    if (!lux_) return std::nullopt;
    const float ev = effectiveEvFor(*lux_);
    if (!std::isfinite(ev)) return std::nullopt;
    return ev;
}

std::optional<exposure::Solution> App::solution() const {
    if (!lux_) return std::nullopt;
    return exposure::solve(settings_.mode, effectiveEvFor(*lux_), settings_.isoIdx,
                           settings_.apertureIdx, settings_.shutterIdx);
}

// ---- Buttons ----

Actions App::onButton(Button b, Press p) {
    Actions a;
    switch (screen_) {
        case Screen::Measure:
            a = quickSlot_ >= 0 ? onQuickEditButton(b, p) : onMeasureButton(b, p);
            break;
        case Screen::Menu: a = editing_ ? onEditButton(b, p) : onMenuButton(b, p); break;
        case Screen::Support:
            if (b == Button::A && p == Press::Click) {
                screen_ = Screen::Menu;
            } else if (b == Button::B && p == Press::Click) {
                supportPage_ = (supportPage_ + 1) % kSupportPageCount;
            }
            break;
        case Screen::About:
        case Screen::Debug:
            if (b == Button::A && p == Press::Click) screen_ = Screen::Menu;
            break;
    }
    ++revision_;
    return a;
}

void App::switchMode() {
    // The parameter that stops being calculated keeps the last calculated value.
    const std::optional<float> ev = ev100ef();
    if (ev) {
        const exposure::Solution sol = *solution();
        paramIndex(settings_, settings_.mode) = sol.index;
    }
    settings_.mode = nextMode(settings_.mode);
}

Actions App::onQuickEditButton(Button b, Press p) {
    if (p == Press::Click && (b == Button::A || b == Button::B)) {
        stepParam(*quickParam(), b == Button::A ? +1 : -1);
        return Actions{};
    }
    if (b == Button::Pwr && p == Press::Click) {
        if (quickSlot_ == 0) {
            quickSlot_ = 1;  // next fixed parameter
            return Actions{};
        }
        return endQuickEdit();  // past the last one: back to normal
    }
    if (b == Button::B && p == Press::Long) {  // menu: keep what was changed
        Actions a = endQuickEdit();
        screen_ = Screen::Menu;
        menuIndex_ = 0;
        editing_ = false;
        return a;
    }
    if (b == Button::A && p == Press::Long) {
        // Brightness shortcut still works; it leaves the quick edit and its save
        // covers what was changed.
        endQuickEdit();
        return onMeasureButton(b, p);
    }
    return Actions{};
}

Actions App::onMeasureButton(Button b, Press p) {
    Actions a;
    if (b == Button::Pwr && p == Press::Click) {
        quickSlot_ = 0;  // select the first fixed parameter
        beforeEdit_ = settings_;
    } else if (b == Button::A && p == Press::Click) {
        if (measureState_ != MeasureState::Measuring) {
            measureState_ = MeasureState::Measuring;
            a.startMeasurement = true;
        }
    } else if (b == Button::A && p == Press::Long) {
        // Brightness shortcut (e.g. stepping out into the sun).
        settings_.brightnessIdx = (settings_.brightnessIdx + 1) % config::kBrightnessOptionCount;
        a.applyBrightness = true;
        a.saveSettings = true;
    } else if (b == Button::B && p == Press::Click) {
        switchMode();
        a.saveSettings = true;
    } else if (b == Button::B && p == Press::Long) {
        screen_ = Screen::Menu;
        menuIndex_ = 0;
        editing_ = false;
    }
    return a;
}

Actions App::onMenuButton(Button b, Press p) {
    if (b == Button::B && p == Press::Long) {
        screen_ = Screen::Measure;
    } else if (b == Button::B && p == Press::Click) {
        menuIndex_ = (menuIndex_ + 1) % kMenuItemCount;
    } else if (b == Button::Pwr && p == Press::Click) {
        menuIndex_ = (menuIndex_ + kMenuItemCount - 1) % kMenuItemCount;
    } else if (b == Button::A && p == Press::Long) {
        if (menuItem() == MenuItem::PowerOff) {
            Actions a;
            a.powerOff = true;
            return a;
        }
    } else if (b == Button::A && p == Press::Click) {
        switch (menuItem()) {
            case MenuItem::Support:
                screen_ = Screen::Support;
                supportPage_ = 0;
                break;
            case MenuItem::About: screen_ = Screen::About; break;
            case MenuItem::Debug: screen_ = Screen::Debug; break;
            case MenuItem::Exit: screen_ = Screen::Measure; break;
            case MenuItem::PowerOff: break;  // needs a long A
            default:
                // The calculated parameter is not editable: switch the mode with B.
                if (menuParam(menuItem()) == settings_.mode) break;
                editing_ = true;
                beforeEdit_ = settings_;
                break;
        }
    }
    return Actions{};
}

Actions App::onEditButton(Button b, Press p) {
    if (b == Button::A && p == Press::Click) return step(+1);
    if (b == Button::Pwr && p == Press::Click) return step(-1);
    if (b == Button::B) {
        Actions a = confirmEdit();
        if (p == Press::Long) screen_ = Screen::Measure;
        return a;
    }
    return Actions{};
}

Actions App::confirmEdit() {
    editing_ = false;
    Actions a;
    a.saveSettings = settings_ != beforeEdit_;
    return a;
}

Actions App::step(int delta) {
    Actions a;
    settings::Settings& s = settings_;
    switch (menuItem()) {
        case MenuItem::Iso:
        case MenuItem::Aperture:
        case MenuItem::Shutter: {
            const Param p = *menuParam(menuItem());
            if (p != s.mode) stepParam(p, delta);
            break;
        }
        case MenuItem::Compensation:
            s.compThirds =
                clampInt(s.compThirds + delta, config::kCompThirdsMin, config::kCompThirdsMax);
            break;
        case MenuItem::Diffuser:  // two options: any step toggles
            s.diffuser = s.diffuser == exposure::Diffuser::Flat ? exposure::Diffuser::Dome
                                                                : exposure::Diffuser::Flat;
            break;
        case MenuItem::Calibration: {
            int& cal = s.calTenths[s.diffuser == exposure::Diffuser::Dome ? 1 : 0];
            cal = clampInt(cal + delta, config::kCalTenthsMin, config::kCalTenthsMax);
            break;
        }
        case MenuItem::Timeout:
            s.timeoutIdx = clampInt(s.timeoutIdx + delta, 0, config::kTimeoutOptionCount - 1);
            a.applyTimeout = true;
            break;
        case MenuItem::Brightness:
            s.brightnessIdx =
                clampInt(s.brightnessIdx + delta, 0, config::kBrightnessOptionCount - 1);
            a.applyBrightness = true;  // preview while editing
            break;
        case MenuItem::Language:  // two options: any step toggles
            s.language = s.language == i18n::Lang::En ? i18n::Lang::Pt : i18n::Lang::En;
            break;
        default: break;
    }
    return a;
}

}  // namespace app
