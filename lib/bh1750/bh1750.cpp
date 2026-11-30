// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "bh1750.h"

#include "config.h"

namespace bh1750 {

bool Bh1750::command(uint8_t cmd) { return bus_.write(address_, &cmd, 1); }

bool Bh1750::probe() { return command(kCmdPowerOn); }

bool Bh1750::powerDown() {
    phase_ = Phase::Idle;
    return command(kCmdPowerDown);
}

bool Bh1750::startMeasurement(RangeConfig cfg, uint32_t nowMs) {
    // One-time modes power the chip down after each reading, so power it on again.
    const uint8_t mode = cfg.resolution == Resolution::High2 ? kCmdOneTimeHRes2 : kCmdOneTimeHRes;
    const bool ok = command(kCmdPowerOn) &&
                    command(static_cast<uint8_t>(kCmdMtregHigh | (cfg.mtreg >> 5))) &&
                    command(static_cast<uint8_t>(kCmdMtregLow | (cfg.mtreg & 0x1F))) &&
                    command(mode);
    if (!ok) return false;
    config_ = cfg;
    startedAt_ = nowMs;
    waitMs_ = measurementTimeMs(cfg.mtreg);
    return true;
}

bool Bh1750::start(uint32_t nowMs) {
    if (!startMeasurement(kProbeConfig, nowMs)) {
        phase_ = Phase::Idle;
        return false;
    }
    phase_ = Phase::Probe;
    return true;
}

bool Bh1750::readRaw(uint16_t& raw) {
    uint8_t buf[2] = {0, 0};
    if (!bus_.read(address_, buf, sizeof buf)) return false;
    raw = static_cast<uint16_t>((buf[0] << 8) | buf[1]);
    return true;
}

Status Bh1750::fail() {
    phase_ = Phase::Idle;
    return Status::Error;
}

Status Bh1750::poll(uint32_t nowMs, Reading& out) {
    if (phase_ == Phase::Idle) return Status::Idle;
    if (nowMs - startedAt_ < waitMs_) return Status::Busy;

    uint16_t raw = 0;
    if (!readRaw(raw)) return fail();

    if (phase_ == Phase::Probe) {
        const RangeConfig next = decideRange(raw);
        if (!(next == kProbeConfig)) {
            if (!startMeasurement(next, nowMs)) return fail();
            phase_ = Phase::Final;
            return Status::Busy;
        }
    }

    phase_ = Phase::Idle;
    const bool saturated =
        config_.mtreg == config::kBh1750MtregMin && raw > config::kBh1750SaturationRaw;
    out = Reading{rawToLux(raw, config_.resolution, config_.mtreg), raw, config_.mtreg,
                  config_.resolution, saturated};
    return Status::Done;
}

}  // namespace bh1750
