// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#if defined(ARDUINO)

#include "wire_bus.h"

namespace bh1750 {

namespace {
constexpr uint32_t kHalfClockUs = 5;  // 100 kHz
constexpr int kRecoveryClocks = 9;    // one byte + ACK
}  // namespace

bool recoverBus(int sdaPin, int sclPin) {
    pinMode(sdaPin, INPUT_PULLUP);
    pinMode(sclPin, OUTPUT_OPEN_DRAIN);
    digitalWrite(sclPin, HIGH);
    delayMicroseconds(kHalfClockUs);
    for (int i = 0; i < kRecoveryClocks && digitalRead(sdaPin) == LOW; ++i) {
        digitalWrite(sclPin, LOW);
        delayMicroseconds(kHalfClockUs);
        digitalWrite(sclPin, HIGH);
        delayMicroseconds(kHalfClockUs);
    }
    // STOP: SDA rises while SCL is high.
    pinMode(sdaPin, OUTPUT_OPEN_DRAIN);
    digitalWrite(sdaPin, LOW);
    delayMicroseconds(kHalfClockUs);
    digitalWrite(sclPin, HIGH);
    delayMicroseconds(kHalfClockUs);
    digitalWrite(sdaPin, HIGH);
    delayMicroseconds(kHalfClockUs);
    pinMode(sdaPin, INPUT_PULLUP);
    pinMode(sclPin, INPUT_PULLUP);
    return digitalRead(sdaPin) == HIGH;
}

bool WireBus::write(uint8_t address, const uint8_t* data, size_t len) {
    wire_.beginTransmission(address);
    if (wire_.write(data, len) != len) {
        wire_.endTransmission();
        return false;
    }
    return wire_.endTransmission() == 0;
}

bool WireBus::read(uint8_t address, uint8_t* data, size_t len) {
    const size_t got = wire_.requestFrom(address, len);
    if (got != len) {
        while (wire_.available()) wire_.read();
        return false;
    }
    for (size_t i = 0; i < len; ++i) data[i] = static_cast<uint8_t>(wire_.read());
    return true;
}

bool WireBus::present(uint8_t address) {
    wire_.beginTransmission(address);
    return wire_.endTransmission() == 0;
}

}  // namespace bh1750

#endif  // ARDUINO
