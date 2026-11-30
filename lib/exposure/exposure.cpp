// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "exposure.h"

#include <cmath>

#include "config.h"

namespace exposure {

namespace {

const char* const kApertureLabels[kApertureCount] = {
    "1",  "1.1", "1.2", "1.4", "1.6", "1.8", "2",  "2.2", "2.5", "2.8", "3.2",
    "3.5", "4",  "4.5", "5",   "5.6", "6.3", "7.1", "8",  "9",   "10",  "11",
    "13", "14",  "16",  "18",  "20",  "22",  "25",  "29", "32"};

const char* const kShutterLabels[kShutterCount] = {
    "30\"",   "25\"",   "20\"",   "15\"",   "13\"",   "10\"",   "8\"",    "6\"",    "5\"",
    "4\"",    "3.2\"",  "2.5\"",  "2\"",    "1.6\"",  "1.3\"",  "1\"",    "0.8\"",  "0.6\"",
    "0.5\"",  "0.4\"",  "0.3\"",  "1/4",    "1/5",    "1/6",    "1/8",    "1/10",   "1/13",
    "1/15",   "1/20",   "1/25",   "1/30",   "1/40",   "1/50",   "1/60",   "1/80",   "1/100",
    "1/125",  "1/160",  "1/200",  "1/250",  "1/320",  "1/400",  "1/500",  "1/640",  "1/800",
    "1/1000", "1/1250", "1/1600", "1/2000", "1/2500", "1/3200", "1/4000"};

const char* const kIsoLabels[kIsoCount] = {
    "6",   "8",   "10",  "12",  "16",   "20",   "25",   "32",   "40",   "50",   "64",
    "80",  "100", "125", "160", "200",  "250",  "320",  "400",  "500",  "640",  "800",
    "1000", "1250", "1600", "2000", "2500", "3200", "4000", "5000", "6400"};

constexpr float kTieEpsilon = 1e-4f;

// APEX values (in EV) of an index.
float av(int i) { return i / 3.0f; }
float tv(int i) { return (i - kShutterOneSecondIndex) / 3.0f; }
float sv(int i) { return (i - kIsoHundredIndex) / 3.0f; }

// Rounds a fractional index; on a tie picks floor or ceil as requested.
int roundIndex(float x, bool tieUp) {
    float fl = std::floor(x);
    float frac = x - fl;
    if (std::fabs(frac - 0.5f) < kTieEpsilon) {
        return static_cast<int>(tieUp ? fl + 1.0f : fl);
    }
    return static_cast<int>(std::lround(x));
}

}  // namespace

int scaleCount(Mode param) {
    switch (param) {
        case Mode::Aperture:
            return kApertureCount;
        case Mode::Shutter:
            return kShutterCount;
        case Mode::Iso:
            return kIsoCount;
    }
    return 0;
}

int clampIndex(Mode param, int index) {
    int n = scaleCount(param);
    if (index < 0) return 0;
    if (index >= n) return n - 1;
    return index;
}

float apertureValue(int index) {
    return std::exp2(clampIndex(Mode::Aperture, index) / 6.0f);
}

float shutterValue(int index) { return std::exp2(-tv(clampIndex(Mode::Shutter, index))); }

float isoValue(int index) { return 100.0f * std::exp2(sv(clampIndex(Mode::Iso, index))); }

const char* apertureLabel(int index) {
    return kApertureLabels[clampIndex(Mode::Aperture, index)];
}

const char* shutterLabel(int index) { return kShutterLabels[clampIndex(Mode::Shutter, index)]; }

const char* isoLabel(int index) { return kIsoLabels[clampIndex(Mode::Iso, index)]; }

float calibrationConstant(Diffuser d) {
    return d == Diffuser::Dome ? config::kCalibrationDome : config::kCalibrationFlat;
}

std::optional<float> ev100FromLux(float lux, Diffuser d) {
    if (!(lux > 0.0f) || !std::isfinite(lux)) return std::nullopt;
    return std::log2(lux * 100.0f / calibrationConstant(d));
}

float effectiveEv100(float ev100, float calibrationOffsetEv, float compensationEv) {
    return ev100 + calibrationOffsetEv - compensationEv;
}

Solution solve(Mode mode, float ev100ef, int isoIdx, int apertureIdx, int shutterIdx) {
    isoIdx = clampIndex(Mode::Iso, isoIdx);
    apertureIdx = clampIndex(Mode::Aperture, apertureIdx);
    shutterIdx = clampIndex(Mode::Shutter, shutterIdx);

    // Fractional index of the computed parameter, plus the direction in which a
    // higher index means more exposure (+1) or less exposure (-1).
    float x = 0.0f;
    int moreExposureDir = -1;
    switch (mode) {
        case Mode::Shutter:  // Tv = EV + Sv - Av; slower (lower index) = more exposure
            x = 3.0f * (ev100ef + sv(isoIdx) - av(apertureIdx)) + kShutterOneSecondIndex;
            moreExposureDir = -1;
            break;
        case Mode::Aperture:  // Av = EV + Sv - Tv; wider (lower index) = more exposure
            x = 3.0f * (ev100ef + sv(isoIdx) - tv(shutterIdx));
            moreExposureDir = -1;
            break;
        case Mode::Iso:  // Sv = Av + Tv - EV; higher ISO suggested = more exposure
            x = 3.0f * (av(apertureIdx) + tv(shutterIdx) - ev100ef) + kIsoHundredIndex;
            moreExposureDir = +1;
            break;
    }

    const int last = scaleCount(mode) - 1;
    Solution s{};

    if (std::isnan(x)) {  // garbage in: report as dark
        x = moreExposureDir > 0 ? INFINITY : -INFINITY;
    }

    // Exact value of the fractional index.
    switch (mode) {
        case Mode::Shutter:
            s.exact = std::exp2(-(x - kShutterOneSecondIndex) / 3.0f);
            break;
        case Mode::Aperture:
            s.exact = std::exp2(x / 6.0f);
            break;
        case Mode::Iso:
            s.exact = 100.0f * std::exp2((x - kIsoHundredIndex) / 3.0f);
            break;
    }

    // Below index 0 / above the last index: which side means too little light?
    // Needing more exposure than the scale offers = Under.
    const Flag belowFlag = moreExposureDir < 0 ? Flag::Under : Flag::Over;
    const Flag aboveFlag = moreExposureDir < 0 ? Flag::Over : Flag::Under;

    if (!std::isfinite(x)) {
        s.flag = x < 0 ? belowFlag : aboveFlag;
        s.index = x < 0 ? 0 : last;
        s.roundErrEv = 0.0f;
        s.outOfRangeEv = INFINITY;
        return s;
    }

    int r = roundIndex(x, moreExposureDir > 0);
    if (r < 0) {
        s.index = 0;
        s.flag = belowFlag;
        s.outOfRangeEv = (0.0f - x) / 3.0f;
        s.roundErrEv = 0.0f;
    } else if (r > last) {
        s.index = last;
        s.flag = aboveFlag;
        s.outOfRangeEv = (x - last) / 3.0f;
        s.roundErrEv = 0.0f;
    } else {
        s.index = r;
        s.flag = Flag::None;
        s.outOfRangeEv = 0.0f;
        s.roundErrEv = moreExposureDir * (r - x) / 3.0f;
    }
    return s;
}

}  // namespace exposure
