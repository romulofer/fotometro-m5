// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Non-blocking BH1750 driver with auto-range, on top of II2cBus. Pure C++.
//
// start() sends a probe measurement (H-Res one-time, MTreg 69). poll() returns
// Busy until the worst-case integration time has elapsed, then reads the result.
// If the probe is saturated or the light is low, poll() starts the final
// measurement with the config from decideRange() and returns Busy again.

#include <cstdint>

#include "bh1750_math.h"
#include "i2c_bus.h"
#include "light_sensor.h"

namespace bh1750 {

// Instruction set (datasheet).
constexpr uint8_t kCmdPowerDown = 0x00;
constexpr uint8_t kCmdPowerOn = 0x01;
constexpr uint8_t kCmdOneTimeHRes = 0x20;
constexpr uint8_t kCmdOneTimeHRes2 = 0x21;
constexpr uint8_t kCmdMtregHigh = 0x40;  // | (mtreg >> 5)
constexpr uint8_t kCmdMtregLow = 0x60;   // | (mtreg & 0x1F)

class Bh1750 : public ILightSensor {
public:
    Bh1750(II2cBus& bus, uint8_t address) : bus_(bus), address_(address) {}

    // Sends Power On. Returns false when the sensor does not acknowledge.
    bool probe();
    // Sends Power Down (before deep sleep). Aborts any running measurement.
    bool powerDown();

    bool start(uint32_t nowMs) override;
    Status poll(uint32_t nowMs, Reading& out) override;

    // Config of the measurement in progress (or the last one).
    RangeConfig currentConfig() const { return config_; }

private:
    enum class Phase : uint8_t { Idle, Probe, Final };

    bool command(uint8_t cmd);
    bool startMeasurement(RangeConfig cfg, uint32_t nowMs);
    bool readRaw(uint16_t& raw);
    Status fail();

    II2cBus& bus_;
    uint8_t address_;
    Phase phase_ = Phase::Idle;
    RangeConfig config_ = kProbeConfig;
    uint32_t startedAt_ = 0;
    uint32_t waitMs_ = 0;
};

}  // namespace bh1750
