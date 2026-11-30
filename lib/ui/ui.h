// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Screen drawing with M5GFX. Reads the app state and draws one full frame into
// an off-screen sprite, then pushes it (no flicker). Target only.

#if defined(ARDUINO)

#include <M5GFX.h>

#include <cstdint>
#include <optional>

#include "app.h"
#include "i18n.h"

namespace ui {

struct BatteryStatus {
    int percent;  // -1 = unknown
    bool charging;
    bool low;
};

struct DebugInfo {
    int16_t batteryMv;
    int32_t batteryMa;  // + charging, - discharging
    int rawLevel;
    int smoothLevel;
    bool charging;
    bool hasReading;
    uint16_t raw;
    uint8_t mtreg;
    bool hres2;
    float lux;
    std::optional<float> sleepMa;  // average of the last deep sleep
    int64_t sleepSeconds;
    std::optional<float> dischargedMah;  // since the last charge
};

class Renderer {
public:
    // Allocates the frame sprite once. Returns false if out of memory.
    bool begin(M5GFX& display);
    void draw(const app::App& app, const BatteryStatus& battery, const DebugInfo& debug);

private:
    void drawMeasure(const app::App& app, const BatteryStatus& battery);
    void drawMenu(const app::App& app);
    void drawSupport(const app::App& app);
    void drawAbout(i18n::Lang lang);
    void drawDebug(const DebugInfo& d, i18n::Lang lang);
    void drawBattery(const BatteryStatus& b, int32_t right, int32_t y);
    void drawInverted(const char* text, int32_t x, int32_t y, const lgfx::IFont* font);

    M5GFX* display_ = nullptr;
    M5Canvas canvas_;
};

}  // namespace ui

#endif  // ARDUINO
