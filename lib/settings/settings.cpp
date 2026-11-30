// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "settings.h"

#include <cmath>

#include "config.h"

namespace settings {

namespace {

// NVS keys (max 15 chars).
constexpr const char* kKeySchema = "schema";
constexpr const char* kKeyMode = "mode";
constexpr const char* kKeyIso = "iso";
constexpr const char* kKeyAperture = "aperture";
constexpr const char* kKeyShutter = "shutter";
constexpr const char* kKeyComp = "comp";
constexpr const char* kKeyDiffuser = "diffuser";
constexpr const char* kKeyCalFlat = "calFlat";
constexpr const char* kKeyCalDome = "calDome";
constexpr const char* kKeyTimeout = "timeout";
constexpr const char* kKeyBrightness = "brightness";
constexpr const char* kKeyLanguage = "lang";

constexpr int kModeCount = 3;
constexpr int kDiffuserCount = 2;

bool inRange(int v, int lo, int hi) { return v >= lo && v <= hi; }

int diffuserIndex(exposure::Diffuser d) { return d == exposure::Diffuser::Dome ? 1 : 0; }

// Reads `key` into `out` only when present.
void readInt(IKeyValueStore& store, const char* key, int& out) {
    int32_t v = 0;
    if (store.getInt(key, v)) out = static_cast<int>(v);
}

bool writeIfChanged(IKeyValueStore& store, const char* key, int value) {
    int32_t current = 0;
    if (store.getInt(key, current) && current == value) return true;
    return store.putInt(key, value);
}

}  // namespace

bool operator==(const Settings& a, const Settings& b) {
    return a.mode == b.mode && a.isoIdx == b.isoIdx && a.apertureIdx == b.apertureIdx &&
           a.shutterIdx == b.shutterIdx && a.compThirds == b.compThirds &&
           a.diffuser == b.diffuser && a.calTenths[0] == b.calTenths[0] &&
           a.calTenths[1] == b.calTenths[1] && a.timeoutIdx == b.timeoutIdx &&
           a.brightnessIdx == b.brightnessIdx && a.language == b.language;
}

Settings defaults() {
    Settings s{};
    s.mode = exposure::Mode::Shutter;
    s.isoIdx = config::kDefaultIsoIdx;
    s.apertureIdx = config::kDefaultApertureIdx;
    s.shutterIdx = config::kDefaultShutterIdx;
    s.compThirds = 0;
    s.diffuser = exposure::Diffuser::Flat;
    s.calTenths[0] = 0;
    s.calTenths[1] = 0;
    s.timeoutIdx = config::kDefaultTimeoutIdx;
    s.brightnessIdx = config::kDefaultBrightnessIdx;
    s.language = i18n::kDefaultLang;
    return s;
}

Settings validate(const Settings& in) {
    const Settings d = defaults();
    Settings s = in;
    if (!inRange(static_cast<int>(s.mode), 0, kModeCount - 1)) s.mode = d.mode;
    if (!inRange(s.isoIdx, 0, exposure::kIsoCount - 1)) s.isoIdx = d.isoIdx;
    if (!inRange(s.apertureIdx, 0, exposure::kApertureCount - 1)) s.apertureIdx = d.apertureIdx;
    if (!inRange(s.shutterIdx, 0, exposure::kShutterCount - 1)) s.shutterIdx = d.shutterIdx;
    if (!inRange(s.compThirds, config::kCompThirdsMin, config::kCompThirdsMax)) {
        s.compThirds = d.compThirds;
    }
    if (!inRange(static_cast<int>(s.diffuser), 0, kDiffuserCount - 1)) s.diffuser = d.diffuser;
    for (int i = 0; i < kDiffuserCount; ++i) {
        if (!inRange(s.calTenths[i], config::kCalTenthsMin, config::kCalTenthsMax)) {
            s.calTenths[i] = d.calTenths[i];
        }
    }
    if (!inRange(s.timeoutIdx, 0, config::kTimeoutOptionCount - 1)) s.timeoutIdx = d.timeoutIdx;
    if (!inRange(s.brightnessIdx, 0, config::kBrightnessOptionCount - 1)) {
        s.brightnessIdx = d.brightnessIdx;
    }
    if (!inRange(static_cast<int>(s.language), 0, i18n::kLangCount - 1)) s.language = d.language;
    return s;
}

float compensationEv(const Settings& s) { return s.compThirds / 3.0f; }

float calibrationEv(const Settings& s) {
    return s.calTenths[diffuserIndex(s.diffuser)] / 10.0f;
}

int timeoutSeconds(const Settings& s) { return config::kTimeoutOptionsS[validate(s).timeoutIdx]; }

uint32_t timeoutMs(const Settings& s) { return static_cast<uint32_t>(timeoutSeconds(s)) * 1000u; }

int brightnessPercent(const Settings& s) {
    return config::kBrightnessOptionsPct[validate(s).brightnessIdx];
}

uint8_t brightnessLevel(const Settings& s) {
    return static_cast<uint8_t>(std::lround(brightnessPercent(s) * 255 / 100.0));
}

Settings load(IKeyValueStore& store) {
    Settings s = defaults();
    int32_t schema = 0;
    if (!store.getInt(kKeySchema, schema) || schema != kSchemaVersion) return s;

    int mode = static_cast<int>(s.mode);
    int diffuser = static_cast<int>(s.diffuser);
    int language = static_cast<int>(s.language);
    readInt(store, kKeyMode, mode);
    readInt(store, kKeyIso, s.isoIdx);
    readInt(store, kKeyAperture, s.apertureIdx);
    readInt(store, kKeyShutter, s.shutterIdx);
    readInt(store, kKeyComp, s.compThirds);
    readInt(store, kKeyDiffuser, diffuser);
    readInt(store, kKeyCalFlat, s.calTenths[0]);
    readInt(store, kKeyCalDome, s.calTenths[1]);
    readInt(store, kKeyTimeout, s.timeoutIdx);
    readInt(store, kKeyBrightness, s.brightnessIdx);
    readInt(store, kKeyLanguage, language);

    // Enums are range-checked as plain ints before the cast.
    const Settings d = defaults();
    s.mode = inRange(mode, 0, kModeCount - 1) ? static_cast<exposure::Mode>(mode) : d.mode;
    s.diffuser = inRange(diffuser, 0, kDiffuserCount - 1)
                     ? static_cast<exposure::Diffuser>(diffuser)
                     : d.diffuser;
    s.language = inRange(language, 0, i18n::kLangCount - 1) ? static_cast<i18n::Lang>(language)
                                                            : d.language;
    return validate(s);
}

bool save(IKeyValueStore& store, const Settings& in) {
    const Settings s = validate(in);
    bool ok = true;
    ok &= writeIfChanged(store, kKeySchema, kSchemaVersion);
    ok &= writeIfChanged(store, kKeyMode, static_cast<int>(s.mode));
    ok &= writeIfChanged(store, kKeyIso, s.isoIdx);
    ok &= writeIfChanged(store, kKeyAperture, s.apertureIdx);
    ok &= writeIfChanged(store, kKeyShutter, s.shutterIdx);
    ok &= writeIfChanged(store, kKeyComp, s.compThirds);
    ok &= writeIfChanged(store, kKeyDiffuser, static_cast<int>(s.diffuser));
    ok &= writeIfChanged(store, kKeyCalFlat, s.calTenths[0]);
    ok &= writeIfChanged(store, kKeyCalDome, s.calTenths[1]);
    ok &= writeIfChanged(store, kKeyTimeout, s.timeoutIdx);
    ok &= writeIfChanged(store, kKeyBrightness, s.brightnessIdx);
    ok &= writeIfChanged(store, kKeyLanguage, static_cast<int>(s.language));
    return ok;
}

}  // namespace settings
