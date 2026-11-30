// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "battery_smoother.h"

namespace power {

bool BatterySmoother::update(uint32_t now, int rawPct, bool measuring) {
    bool taken = false;
    const bool valid = rawPct >= 0 && rawPct <= 100;
    const bool due = count_ == 0 || now - lastSample_ >= config::kBatterySampleMs;
    if (valid && !measuring && due) {
        samples_[next_] = rawPct;
        next_ = (next_ + 1) % config::kBatteryWindow;
        if (count_ < config::kBatteryWindow) ++count_;
        lastSample_ = now;
        taken = true;
    }

    if (count_ > 0 &&
        (display_ == kNoValue || now - lastDisplay_ >= config::kBatteryDisplayMs)) {
        display_ = averagePct();
        lastDisplay_ = now;
    }
    return taken;
}

int BatterySmoother::averagePct() const {
    if (count_ == 0) return kNoValue;
    int sum = 0;
    for (int i = 0; i < count_; ++i) sum += samples_[i];
    return (sum + count_ / 2) / count_;  // rounded to nearest
}

bool BatterySmoother::low() const {
    return display_ != kNoValue && display_ < config::kBatteryLowPct;
}

}  // namespace power
