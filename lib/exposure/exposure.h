// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Exposure math for an incident light meter. Pure C++, no Arduino.
//
// All scales are stored as integer indices in 1/3-stop steps. Each index has an
// exact power-of-two value (used for all math) and a nominal label (display only).
// Math is done in the APEX domain:  Av + Tv = EV100 + Sv
//   Av = 2 * log2(N),  Tv = -log2(t),  Sv = log2(ISO / 100)

#include <optional>

namespace exposure {

enum class Diffuser { Flat, Dome };

// Which parameter is computed; the other two are fixed by the user.
enum class Mode { Shutter, Aperture, Iso };

enum class Flag { None, Over, Under };

// ---- Scales ----------------------------------------------------------------

// Aperture: N = 2^(i/6), i = 0..30  (f/1 .. f/32)
constexpr int kApertureCount = 31;
// Shutter: t = 2^(-(i-15)/3) s, i = 0..51  (30" .. 1/4000)
constexpr int kShutterCount = 52;
constexpr int kShutterOneSecondIndex = 15;
// ISO: 100 * 2^((i-12)/3), i = 0..30  (6 .. 6400)
constexpr int kIsoCount = 31;
constexpr int kIsoHundredIndex = 12;

int scaleCount(Mode param);

float apertureValue(int index);  // exact f-number
float shutterValue(int index);   // exact seconds
float isoValue(int index);       // exact ISO

const char* apertureLabel(int index);  // "5.6"
const char* shutterLabel(int index);   // "1/250", "2.5\""
const char* isoLabel(int index);       // "400"

// Clamp an index into the valid range of the scale of `param`.
int clampIndex(Mode param, int index);

// ---- EV --------------------------------------------------------------------

float calibrationConstant(Diffuser d);

// EV100 = log2(lux * 100 / C). Empty when lux <= 0 (no usable reading).
std::optional<float> ev100FromLux(float lux, Diffuser d);

// EV100_ef = EV100 + offset - comp. Positive compensation means more exposure.
float effectiveEv100(float ev100, float calibrationOffsetEv, float compensationEv);

// ---- Solver ----------------------------------------------------------------

struct Solution {
    int index;           // index of the computed parameter (rounded, clamped)
    float exact;         // exact computed value (N, seconds or ISO) before rounding/clamping
    float roundErrEv;    // suggested minus exact, in EV of exposure; > 0 = suggestion exposes
                         // more. 0 when flagged.
    Flag flag;           // Over = too much light, Under = too little
    float outOfRangeEv;  // EV beyond the scale limit (> 0 only when flagged; +inf when dark)
};

// Computes the parameter selected by `mode` from the two fixed indices (the index
// of the computed parameter is ignored). `ev100ef` may be -infinity for "no light".
// Rounds to the nearest 1/3 stop; ties go to the side with more exposure.
Solution solve(Mode mode, float ev100ef, int isoIdx, int apertureIdx, int shutterIdx);

}  // namespace exposure
