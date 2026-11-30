// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Display formatting for exposure values. Writes into caller buffers (no heap).
// Every function returns `buf` and always NUL-terminates when size > 0.

#include <cstddef>

#include "exposure.h"

namespace exposure {

constexpr size_t kFormatBufSize = 16;

// "f/5.6"
char* formatAperture(int index, char* buf, size_t size);

// "ISO 400"
char* formatIso(int index, char* buf, size_t size);

// "+0.2" / "-0.1"; empty string when the value rounds to 0.0.
char* formatEvDelta(float ev, char* buf, size_t size);

// "EV100 12.3" or "EV100 --" when the reading is missing / not finite.
char* formatEv100(std::optional<float> ev, char* buf, size_t size);

// "OVER 1.7" / "UNDER 2.0" / "UNDER" (infinite) / "" when flag is None.
char* formatFlag(Flag flag, float outOfRangeEv, char* buf, size_t size);

}  // namespace exposure
