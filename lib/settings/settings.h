// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// User settings: model, defaults, validation and persistence through a thin
// key-value interface. Pure C++; the NVS implementation lives in nvs_store.h.

#include <cstdint>

#include "exposure.h"
#include "i18n.h"

namespace settings {

constexpr int32_t kSchemaVersion = 1;

struct Settings {
    exposure::Mode mode;
    int isoIdx;
    int apertureIdx;
    int shutterIdx;
    int compThirds;              // exposure compensation in 1/3 EV
    exposure::Diffuser diffuser;
    int calTenths[2];            // calibration offset in 0.1 EV, indexed by Diffuser
    int timeoutIdx;              // index into config::kTimeoutOptionsS
    int brightnessIdx;           // index into config::kBrightnessOptionsPct
    i18n::Lang language;         // screen language
};

bool operator==(const Settings& a, const Settings& b);
inline bool operator!=(const Settings& a, const Settings& b) { return !(a == b); }

Settings defaults();

// Returns a copy where every out-of-range field is reset to its default;
// valid fields are kept untouched.
Settings validate(const Settings& s);

// ---- Derived values ----

float compensationEv(const Settings& s);
float calibrationEv(const Settings& s);  // offset of the active diffuser
int timeoutSeconds(const Settings& s);    // 0 = never
uint32_t timeoutMs(const Settings& s);    // 0 = never
int brightnessPercent(const Settings& s);
uint8_t brightnessLevel(const Settings& s);  // 0..255 for the display driver

// ---- Persistence ----

class IKeyValueStore {
public:
    virtual ~IKeyValueStore() = default;
    // Returns false when the key does not exist.
    virtual bool getInt(const char* key, int32_t& out) = 0;
    virtual bool putInt(const char* key, int32_t value) = 0;
};

// Loads settings. Missing keys get defaults; invalid values are reset to defaults;
// a different schema version discards everything stored and returns defaults.
Settings load(IKeyValueStore& store);

// Saves settings, writing only keys whose stored value differs (saves flash wear).
// Returns false if any write failed.
bool save(IKeyValueStore& store, const Settings& s);

}  // namespace settings
