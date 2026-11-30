// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// BH1750 conversions and auto-range decision. Pure C++.

#include <cstdint>

#include "config.h"
#include "light_sensor.h"

namespace bh1750 {

// lux = raw / 1.2 * (69 / MTreg), and / 2 more in H-Res2.
float rawToLux(uint16_t raw, Resolution res, uint8_t mtreg);

// Worst-case integration time: the datasheet maximum (180 ms at MTreg 69)
// scaled by MTreg, rounded up. Same for H-Res and H-Res2.
uint32_t measurementTimeMs(uint8_t mtreg);

struct RangeConfig {
    Resolution resolution;
    uint8_t mtreg;
};
bool operator==(const RangeConfig& a, const RangeConfig& b);

// The probe reading is always H-Res at the default MTreg.
constexpr RangeConfig kProbeConfig{Resolution::High, config::kBh1750MtregDefault};

// Given the probe raw count, returns the config for the final reading. When it
// equals kProbeConfig, the probe is already the final reading.
RangeConfig decideRange(uint16_t probeRaw);

}  // namespace bh1750
