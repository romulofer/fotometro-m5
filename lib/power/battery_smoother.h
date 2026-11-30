// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Smooths the voltage-based battery level reported by the AXP192, which dips
// while the sensor measures and recovers at rest. Pure C++, fixed-size buffer.
//
// - One sample is taken every config::kBatterySampleMs; readings in between,
//   readings taken while the BH1750 is measuring and out-of-range readings
//   (the driver reports -1 or >100 on errors) are ignored.
// - The value shown on the icon is the moving average of the last
//   config::kBatteryWindow samples, refreshed at most every
//   config::kBatteryDisplayMs. The first valid sample is shown right away.

#include <cstdint>

#include "config.h"

namespace power {

class BatterySmoother {
public:
    static constexpr int kNoValue = -1;

    // Feeds a raw reading. Returns true when it was taken as a sample.
    bool update(uint32_t now, int rawPct, bool measuring);

    // Moving average of the samples so far, or kNoValue.
    int averagePct() const;
    // Value for the battery icon, or kNoValue before the first sample.
    int displayPct() const { return display_; }
    // True when the displayed level is below config::kBatteryLowPct.
    bool low() const;

private:
    int samples_[config::kBatteryWindow] = {};
    int count_ = 0;  // valid samples in the buffer (<= kBatteryWindow)
    int next_ = 0;   // ring-buffer write position
    int display_ = kNoValue;
    uint32_t lastSample_ = 0;
    uint32_t lastDisplay_ = 0;
};

}  // namespace power
