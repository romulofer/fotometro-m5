// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Chooses between the two landscape rotations from the acceleration along the
// device's short (X) axis, which carries gravity in landscape, with hysteresis:
// the reading must stay beyond the threshold on the other side for
// config::kRotationHoldMs before the screen flips. Pure C++.

#include <cstdint>

namespace app {

class RotationTracker {
public:
    // `positiveRotation` is the rotation used when the acceleration is positive.
    RotationTracker(uint8_t initial, uint8_t positiveRotation, uint8_t negativeRotation);

    // `accelG`: acceleration along the short (X) axis, in g. Returns the rotation.
    uint8_t update(uint32_t nowMs, float accelG);
    uint8_t rotation() const { return rotation_; }

private:
    uint8_t rotation_;
    uint8_t positive_;
    uint8_t negative_;
    bool pending_ = false;
    uint8_t candidate_ = 0;
    uint32_t since_ = 0;
};

}  // namespace app
