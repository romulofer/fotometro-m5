// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Finds which I2C pins the sensor is on. Pure: the probe (bus recovery,
// Wire.begin, BH1750 probe) is passed in, so the order is testable on the host.

#include <cstddef>
#include <optional>

#include "config.h"

namespace bh1750 {

// Tries candidates[preferred] first (the pins found before deep sleep; ignored
// when out of range), then the others in order, each once. Returns the index
// of the first candidate where probe(pins) is true.
template <typename Probe>
std::optional<size_t> detectPins(const config::I2cPins* candidates, size_t count, int preferred,
                                 Probe probe) {
    const bool hasPreferred = preferred >= 0 && static_cast<size_t>(preferred) < count;
    if (hasPreferred && probe(candidates[preferred])) return static_cast<size_t>(preferred);
    for (size_t i = 0; i < count; ++i) {
        if (hasPreferred && i == static_cast<size_t>(preferred)) continue;
        if (probe(candidates[i])) return i;
    }
    return std::nullopt;
}

}  // namespace bh1750
