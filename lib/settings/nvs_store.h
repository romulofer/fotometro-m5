// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// IKeyValueStore backed by the ESP32 NVS (Arduino Preferences). Target only.

#if defined(ARDUINO)

#include <Preferences.h>

#include "settings.h"

namespace settings {

class NvsStore : public IKeyValueStore {
public:
    // Opens the namespace read-write. Returns false on failure.
    bool begin(const char* nvsNamespace);
    void end();
    // Erases every key in the namespace (used by the reset-settings test hook).
    bool clear();

    bool getInt(const char* key, int32_t& out) override;
    bool putInt(const char* key, int32_t value) override;

private:
    Preferences prefs_;
    bool open_ = false;
};

}  // namespace settings

#endif  // ARDUINO
