// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Serial test hooks (E2E build only): command parsing and the `state?` JSON.
// Pure C++. src/main.cpp uses this only under FOTOMETRO_TEST_HOOKS, so none of
// it is linked into the normal firmware.

#include <cstddef>

#include "app.h"

namespace hooks {

enum class CommandType {
    Invalid,
    Empty,          // blank line: ignored
    Press,          // "press A|B|PWR" (click) / "long A|B|PWR"
    Lux,            // "lux <value>": inject a fixed lux
    LuxReal,        // "lux real": back to the BH1750
    State,          // "state?"
    ResetSettings,  // "reset-settings"
};

struct Command {
    CommandType type = CommandType::Invalid;
    app::Button button = app::Button::A;
    app::Press press = app::Press::Click;
    float lux = 0.0f;
};

Command parseCommand(const char* line);

// One-line JSON with the measurement state and settings. `batteryPct` < 0 is
// written as null. Returns the length written (truncated output if too small).
size_t formatStateJson(const app::App& a, int batteryPct, char* buf, size_t size);

}  // namespace hooks
