// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "bh1750_math.h"

#include "config.h"

namespace bh1750 {

namespace {
constexpr float kCountsPerLux = 1.2f;  // datasheet: H-Res, MTreg 69
}  // namespace

float rawToLux(uint16_t raw, Resolution res, uint8_t mtreg) {
    if (mtreg == 0) return 0.0f;
    float lux = raw / kCountsPerLux * (static_cast<float>(config::kBh1750MtregDefault) / mtreg);
    if (res == Resolution::High2) lux /= 2.0f;
    return lux;
}

uint32_t measurementTimeMs(uint8_t mtreg) {
    const uint32_t def = config::kBh1750MtregDefault;
    return (config::kBh1750MaxTimeMsAtDefault * mtreg + def - 1) / def;
}

bool operator==(const RangeConfig& a, const RangeConfig& b) {
    return a.resolution == b.resolution && a.mtreg == b.mtreg;
}

RangeConfig decideRange(uint16_t probeRaw) {
    if (probeRaw > config::kBh1750SaturationRaw) {
        return RangeConfig{Resolution::High, config::kBh1750MtregMin};
    }
    if (rawToLux(probeRaw, kProbeConfig.resolution, kProbeConfig.mtreg) <
        config::kBh1750LowLightLux) {
        return RangeConfig{Resolution::High2, config::kBh1750MtregMax};
    }
    return kProbeConfig;
}

}  // namespace bh1750
