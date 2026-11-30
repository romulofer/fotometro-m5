// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "hooks.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "exposure.h"
#include "settings.h"

namespace hooks {

namespace {

constexpr size_t kMaxLine = 48;

bool parseButton(const char* s, app::Button& out) {
    if (std::strcmp(s, "A") == 0) {
        out = app::Button::A;
    } else if (std::strcmp(s, "B") == 0) {
        out = app::Button::B;
    } else if (std::strcmp(s, "PWR") == 0) {
        out = app::Button::Pwr;
    } else {
        return false;
    }
    return true;
}

const char* modeName(exposure::Mode m) {
    switch (m) {
        case exposure::Mode::Aperture: return "aperture";
        case exposure::Mode::Iso: return "iso";
        case exposure::Mode::Shutter:
        default: return "shutter";
    }
}

const char* flagName(exposure::Flag f) {
    switch (f) {
        case exposure::Flag::Over: return "over";
        case exposure::Flag::Under: return "under";
        case exposure::Flag::None:
        default: return "none";
    }
}

const char* screenName(app::Screen s) {
    switch (s) {
        case app::Screen::Menu: return "menu";
        case app::Screen::Support: return "support";
        case app::Screen::About: return "about";
        case app::Screen::Debug: return "debug";
        case app::Screen::Measure:
        default: return "measure";
    }
}

const char* measureName(app::MeasureState m) {
    switch (m) {
        case app::MeasureState::Measuring: return "measuring";
        case app::MeasureState::Valid: return "valid";
        case app::MeasureState::NoSensor: return "nosensor";
        case app::MeasureState::None:
        default: return "none";
    }
}

// Writes the exact value of `p`, or null when it is the calculated parameter and
// there is no reading.
void writeParam(char* out, size_t size, const app::App& a, app::Param p, int savedIdx) {
    const std::optional<exposure::Solution> sol = a.solution();
    int idx = savedIdx;
    if (a.settings().mode == p) {
        if (!sol) {
            snprintf(out, size, "null");
            return;
        }
        idx = sol->index;
    }
    const float v = p == app::Param::Iso        ? exposure::isoValue(idx)
                    : p == app::Param::Aperture ? exposure::apertureValue(idx)
                                                : exposure::shutterValue(idx);
    snprintf(out, size, "%.6g", static_cast<double>(v));
}

}  // namespace

Command parseCommand(const char* line) {
    Command c;
    char buf[kMaxLine];
    if (line == nullptr) return c;
    // Trim leading/trailing whitespace (the host may send CR LF).
    while (*line == ' ' || *line == '\t') ++line;
    size_t n = std::strlen(line);
    while (n > 0 && (line[n - 1] == '\r' || line[n - 1] == '\n' || line[n - 1] == ' ' ||
                     line[n - 1] == '\t')) {
        --n;
    }
    if (n == 0) {
        c.type = CommandType::Empty;
        return c;
    }
    if (n >= sizeof buf) return c;
    std::memcpy(buf, line, n);
    buf[n] = '\0';

    if (std::strcmp(buf, "state?") == 0) {
        c.type = CommandType::State;
    } else if (std::strcmp(buf, "reset-settings") == 0) {
        c.type = CommandType::ResetSettings;
    } else if (std::strcmp(buf, "lux real") == 0) {
        c.type = CommandType::LuxReal;
    } else if (std::strncmp(buf, "lux ", 4) == 0) {
        char* end = nullptr;
        const float v = std::strtof(buf + 4, &end);
        if (end != buf + 4 && *end == '\0' && std::isfinite(v) && v >= 0.0f) {
            c.type = CommandType::Lux;
            c.lux = v;
        }
    } else if (std::strncmp(buf, "press ", 6) == 0 || std::strncmp(buf, "long ", 5) == 0) {
        const bool isLong = buf[0] == 'l';
        if (parseButton(buf + (isLong ? 5 : 6), c.button)) {
            c.type = CommandType::Press;
            c.press = isLong ? app::Press::Long : app::Press::Click;
        }
    }
    return c;
}

size_t formatStateJson(const app::App& a, int batteryPct, char* buf, size_t size) {
    const settings::Settings& s = a.settings();
    const std::optional<exposure::Solution> sol = a.solution();
    const std::optional<float> ev = a.ev100ef();

    char iso[16], n[16], t[16], evText[16], battery[12];
    writeParam(iso, sizeof iso, a, app::Param::Iso, s.isoIdx);
    writeParam(n, sizeof n, a, app::Param::Aperture, s.apertureIdx);
    writeParam(t, sizeof t, a, app::Param::Shutter, s.shutterIdx);
    if (ev) {
        snprintf(evText, sizeof evText, "%.3f", static_cast<double>(*ev));
    } else {
        snprintf(evText, sizeof evText, "null");
    }
    if (batteryPct >= 0) {
        snprintf(battery, sizeof battery, "%d", batteryPct);
    } else {
        snprintf(battery, sizeof battery, "null");
    }

    char focus[12];
    if (const std::optional<app::Param> q = a.quickParam()) {
        snprintf(focus, sizeof focus, "\"%s\"", modeName(*q));
    } else {
        snprintf(focus, sizeof focus, "null");
    }

    const int written = snprintf(
        buf, size,
        "{\"mode\":\"%s\",\"iso\":%s,\"n\":%s,\"t\":%s,\"ev\":%s,\"flag\":\"%s\","
        "\"diffuser\":\"%s\",\"battery\":%s,\"brightness\":%d,\"timeout\":%d,"
        "\"comp\":%d,\"screen\":\"%s\",\"menu\":%d,\"editing\":%s,\"measure\":\"%s\","
        "\"focus\":%s,\"lang\":\"%s\"}",
        modeName(s.mode), iso, n, t, evText, flagName(sol ? sol->flag : exposure::Flag::None),
        s.diffuser == exposure::Diffuser::Dome ? "dome" : "flat", battery,
        settings::brightnessPercent(s), settings::timeoutSeconds(s), s.compThirds,
        screenName(a.screen()), static_cast<int>(a.menuItem()), a.editing() ? "true" : "false",
        measureName(a.measureState()), focus, s.language == i18n::Lang::Pt ? "pt" : "en");
    if (written < 0) return 0;
    return static_cast<size_t>(written) < size ? static_cast<size_t>(written) : size - 1;
}

}  // namespace hooks
