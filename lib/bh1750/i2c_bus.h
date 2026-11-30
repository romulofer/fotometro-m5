// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Thin I2C interface so drivers can be tested with a fake bus. Pure C++.

#include <cstddef>
#include <cstdint>

namespace bh1750 {

class II2cBus {
public:
    virtual ~II2cBus() = default;
    // Each call is one complete transaction. Return false on NACK or bus error.
    virtual bool write(uint8_t address, const uint8_t* data, size_t len) = 0;
    virtual bool read(uint8_t address, uint8_t* data, size_t len) = 0;
};

}  // namespace bh1750
