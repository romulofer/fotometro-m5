// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// II2cBus backed by Arduino TwoWire. Target only.

#if defined(ARDUINO)

#include <Wire.h>

#include "i2c_bus.h"

namespace bh1750 {

// Frees a device that holds SDA low after the ESP32 was reset in the middle of
// a transfer: up to 9 clock pulses on SCL, then a STOP. Call before
// Wire.begin(). Returns true when SDA is high (bus idle) at the end.
bool recoverBus(int sdaPin, int sclPin);

class WireBus : public II2cBus {
public:
    explicit WireBus(TwoWire& wire) : wire_(wire) {}
    bool write(uint8_t address, const uint8_t* data, size_t len) override;
    bool read(uint8_t address, uint8_t* data, size_t len) override;
    // True when a device acknowledges `address`.
    bool present(uint8_t address);

private:
    TwoWire& wire_;
};

}  // namespace bh1750

#endif  // ARDUINO
