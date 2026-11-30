// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Inactivity timer for the deep-sleep timeout. Pure C++: time comes in as a
// millis()-style counter, and all arithmetic is unsigned so the 49-day wrap of
// millis() is harmless.

#include <cstdint>

namespace power {

class InactivityTimer {
public:
    static constexpr uint32_t kNever = 0;  // timeout value meaning "never expire"

    explicit InactivityTimer(uint32_t timeoutMs = kNever, uint32_t now = 0);

    // Changes the timeout and restarts the count from `now`.
    void setTimeout(uint32_t timeoutMs, uint32_t now);
    // Restarts the count (called on every button press).
    void onActivity(uint32_t now);

    bool expired(uint32_t now) const;
    // Milliseconds left before expiry; UINT32_MAX when the timeout is "never".
    uint32_t remainingMs(uint32_t now) const;
    // True in the last `warnMs` before expiry (the screen dims as a warning).
    // Never true with the "never" timeout, nor once expired.
    bool inWarning(uint32_t now, uint32_t warnMs) const;
    uint32_t timeoutMs() const { return timeoutMs_; }

private:
    uint32_t timeoutMs_;
    uint32_t lastActivity_;
};

}  // namespace power
