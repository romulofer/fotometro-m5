// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "inactivity_timer.h"

#include <cstdint>

namespace power {

InactivityTimer::InactivityTimer(uint32_t timeoutMs, uint32_t now)
    : timeoutMs_(timeoutMs), lastActivity_(now) {}

void InactivityTimer::setTimeout(uint32_t timeoutMs, uint32_t now) {
    timeoutMs_ = timeoutMs;
    lastActivity_ = now;
}

void InactivityTimer::onActivity(uint32_t now) { lastActivity_ = now; }

bool InactivityTimer::expired(uint32_t now) const {
    return timeoutMs_ != kNever && now - lastActivity_ >= timeoutMs_;
}

uint32_t InactivityTimer::remainingMs(uint32_t now) const {
    if (timeoutMs_ == kNever) return UINT32_MAX;
    const uint32_t elapsed = now - lastActivity_;
    return elapsed >= timeoutMs_ ? 0 : timeoutMs_ - elapsed;
}

bool InactivityTimer::inWarning(uint32_t now, uint32_t warnMs) const {
    if (timeoutMs_ == kNever || expired(now)) return false;
    return remainingMs(now) <= warnMs;
}

}  // namespace power
