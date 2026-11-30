// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include "donate.h"

#include <cstdio>
#include <cstring>

namespace donate {

namespace {

constexpr size_t kMaxName = 25;
constexpr size_t kMaxCity = 15;
constexpr size_t kMaxField = 99;  // two-digit length
constexpr const char* kStaticTxid = "***";  // static Pix: no transaction id

// Appends "IDLLvalue" at `pos`. Returns false if it does not fit.
bool appendField(char* out, size_t size, size_t& pos, const char* id, const char* value) {
    const size_t len = std::strlen(value);
    if (len > kMaxField || pos + 4 + len >= size) return false;
    std::snprintf(out + pos, size - pos, "%s%02u%s", id, static_cast<unsigned>(len), value);
    pos += 4 + len;
    return true;
}

}  // namespace

uint16_t crc16CcittFalse(const char* data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint16_t>(static_cast<uint8_t>(data[i]) << 8);
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x8000) ? static_cast<uint16_t>((crc << 1) ^ 0x1021)
                                 : static_cast<uint16_t>(crc << 1);
        }
    }
    return crc;
}

size_t buildPixPayload(const char* key, const char* name, const char* city, char* out,
                       size_t size) {
    if (out == nullptr || size == 0) return 0;
    out[0] = '\0';
    if (std::strlen(name) > kMaxName || std::strlen(city) > kMaxCity) return 0;

    // Nested fields: merchant account (26) and additional data (62).
    char account[kMaxField + 1];
    size_t apos = 0;
    if (!appendField(account, sizeof account, apos, "00", "br.gov.bcb.pix") ||
        !appendField(account, sizeof account, apos, "01", key)) {
        return 0;
    }
    char extra[kMaxField + 1];
    size_t epos = 0;
    if (!appendField(extra, sizeof extra, epos, "05", kStaticTxid)) return 0;

    size_t pos = 0;
    const bool ok = appendField(out, size, pos, "00", "01") &&
                    appendField(out, size, pos, "26", account) &&
                    appendField(out, size, pos, "52", "0000") &&
                    appendField(out, size, pos, "53", "986") &&
                    appendField(out, size, pos, "58", "BR") &&
                    appendField(out, size, pos, "59", name) &&
                    appendField(out, size, pos, "60", city) &&
                    appendField(out, size, pos, "62", extra) && pos + 8 < size;
    if (!ok) {
        out[0] = '\0';
        return 0;
    }
    // CRC over the whole payload including its own ID and length ("6304").
    std::memcpy(out + pos, "6304", 4);
    pos += 4;
    std::snprintf(out + pos, size - pos, "%04X", crc16CcittFalse(out, pos));
    return pos + 4;
}

}  // namespace donate
