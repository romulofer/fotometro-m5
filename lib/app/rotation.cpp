// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "rotation.h"

#include "config.h"

namespace app {

RotationTracker::RotationTracker(uint8_t initial, uint8_t positiveRotation,
                                 uint8_t negativeRotation)
    : rotation_(initial), positive_(positiveRotation), negative_(negativeRotation) {}

uint8_t RotationTracker::update(uint32_t nowMs, float accelG) {
    uint8_t wanted = rotation_;
    if (accelG > config::kRotationThresholdG) {
        wanted = positive_;
    } else if (accelG < -config::kRotationThresholdG) {
        wanted = negative_;
    }
    // Inside the dead band (flat or portrait) or already there: nothing pending.
    if (wanted == rotation_) {
        pending_ = false;
        return rotation_;
    }
    if (!pending_ || candidate_ != wanted) {
        pending_ = true;
        candidate_ = wanted;
        since_ = nowMs;
    } else if (nowMs - since_ >= config::kRotationHoldMs) {
        rotation_ = wanted;
        pending_ = false;
    }
    return rotation_;
}

}  // namespace app
