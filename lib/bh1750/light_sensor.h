// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Non-blocking light sensor interface: start() a measurement, then call poll()
// from the main loop until it returns Done or Error. Pure C++.

#include <cstdint>

namespace bh1750 {

enum class Resolution : uint8_t { High, High2 };  // H-Res (1 lx) / H-Res2 (0.5 lx)

struct Reading {
    float lux;
    uint16_t raw;        // 0 for sensors without a raw count
    uint8_t mtreg;       // 0 for sensors without MTreg
    Resolution resolution;
    bool saturated;      // raw at the top of the scale even at the shortest MTreg
};

enum class Status : uint8_t {
    Idle,   // no measurement running
    Busy,   // still integrating
    Done,   // `out` holds a new reading
    Error,  // bus error (sensor missing or disconnected)
};

class ILightSensor {
public:
    virtual ~ILightSensor() = default;
    // Starts a measurement. Returns false if the sensor did not acknowledge.
    virtual bool start(uint32_t nowMs) = 0;
    virtual Status poll(uint32_t nowMs, Reading& out) = 0;
};

// Sensor that returns a fixed lux value at once (test hooks and E2E).
class FixedLightSensor : public ILightSensor {
public:
    explicit FixedLightSensor(float lux = 0.0f) : lux_(lux) {}
    void setLux(float lux) { lux_ = lux; }
    float lux() const { return lux_; }

    bool start(uint32_t /*nowMs*/) override {
        pending_ = true;
        return true;
    }
    Status poll(uint32_t /*nowMs*/, Reading& out) override {
        if (!pending_) return Status::Idle;
        pending_ = false;
        out = Reading{lux_, 0, 0, Resolution::High, false};
        return Status::Done;
    }

private:
    float lux_;
    bool pending_ = false;
};

}  // namespace bh1750
