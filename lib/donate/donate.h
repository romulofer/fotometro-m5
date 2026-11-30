// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#pragma once

// Static Pix "BR Code" payload (EMV QR Code, Banco Central do Brasil). Pure C++,
// no allocation: the payload is written into a caller buffer.

#include <cstddef>
#include <cstdint>

namespace donate {

// Enough for the 25-character name, 15-character city and a typical key.
constexpr size_t kPixPayloadMax = 200;

// CRC16-CCITT-FALSE: poly 0x1021, init 0xFFFF, no reflection, no final XOR.
uint16_t crc16CcittFalse(const char* data, size_t len);

// Builds the payload with fields 00, 26 (GUI br.gov.bcb.pix + key), 52, 53 (BRL),
// 58, 59, 60, 62 (txid "***": static Pix) and 63 (CRC). Field 54 (amount) is
// left out: the donor types it. Returns the length, or 0 (and an empty string) if `name` is longer
// than 25, `city` longer than 15, a field longer than 99 or `out` too small.
size_t buildPixPayload(const char* key, const char* name, const char* city, char* out,
                       size_t size);

}  // namespace donate
