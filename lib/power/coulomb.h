// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// AXP192 coulomb counter, pure part: register counts to mAh, average current
// over a deep sleep, and the Debug screen lines. The register access lives in
// src/main.cpp.

#include <cstddef>
#include <cstdint>
#include <optional>

#include "i18n.h"

namespace power {

// mAh for a raw 32-bit coulomb count (AXP192 datasheet:
// 65536 * 0.5 mA * count / 3600 s / ADC rate).
float coulombCountsToMah(uint32_t counts, int adcRateHz);

// ADC sample rate (25, 50, 100 or 200 Hz) from AXP192 register 0x84.
int adcRateHz(uint8_t reg84);

// Average discharge current (mA, positive = drawn from the battery) between two
// discharge-counter readings `seconds` apart. Empty when the interval is
// shorter than `minSeconds` (one count is ~0.36 mAh, too coarse for short
// sleeps) or the counter went backwards (it was cleared).
std::optional<float> averageDischargeMa(float mahBefore, float mahAfter, int64_t seconds,
                                        int64_t minSeconds);

// "SONO 0.42 mA 8.2 h" or "SONO --".
char* formatSleepLine(std::optional<float> ma, int64_t seconds, i18n::Lang lang, char* buf,
                      size_t size);
// "DESC 12.3 mAh" (discharged since the last charge) or "DESC --".
char* formatDischargeLine(std::optional<float> mah, i18n::Lang lang, char* buf, size_t size);

}  // namespace power
