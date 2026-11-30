// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include <unity.h>

#include <cstdio>
#include <cstring>

#include "config.h"
#include "donate.h"

using donate::buildPixPayload;
using donate::crc16CcittFalse;

namespace {

// Generated independently with Python's binascii.crc_hqx(data, 0xFFFF)
// (CRC16-CCITT-FALSE) from the fields in CLAUDE.md.
constexpr const char* kExpected =
    "00020126440014br.gov.bcb.pix0122rsendoromulo@gmail.com5204000053039865802BR"
    "5920ROMULO F EVANGELISTA6007ITAPEMA62070503***6304124F";

}  // namespace

void setUp() {}
void tearDown() {}

static void test_crc_known_vector() {
    const char* s = "123456789";
    TEST_ASSERT_EQUAL_HEX16(0x29B1, crc16CcittFalse(s, std::strlen(s)));
}

static void test_crc_empty_is_init() { TEST_ASSERT_EQUAL_HEX16(0xFFFF, crc16CcittFalse("", 0)); }

static void test_payload_matches_reference() {
    char buf[donate::kPixPayloadMax];
    const size_t n = buildPixPayload(config::kPixKey, config::kPixName, config::kPixCity, buf,
                                     sizeof buf);
    TEST_ASSERT_EQUAL_STRING(kExpected, buf);
    TEST_ASSERT_EQUAL(std::strlen(kExpected), n);
}

static void test_payload_fields() {
    char buf[donate::kPixPayloadMax];
    buildPixPayload("a@b.co", "FULANO", "RIO", buf, sizeof buf);
    // 00 format, 26 account (inner 0014 GUI + 0106 key = 28), 52, 53, 58, 59, 60, 62, 63.
    TEST_ASSERT_EQUAL(0, std::strncmp(buf, "000201", 6));
    TEST_ASSERT_EQUAL(0, std::strncmp(buf + 6, "26280014br.gov.bcb.pix0106a@b.co", 32));
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "52040000530398658" "02BR5906FULANO6003RIO62070503***6304"));
    // Walk the top-level fields: IDs in order, lengths consistent, no amount (54).
    const char* expectedIds[] = {"00", "26", "52", "53", "58", "59", "60", "62", "63"};
    size_t pos = 0;
    for (const char* id : expectedIds) {
        TEST_ASSERT_EQUAL(0, std::strncmp(buf + pos, id, 2));
        const int len = (buf[pos + 2] - '0') * 10 + (buf[pos + 3] - '0');
        pos += 4 + static_cast<size_t>(len);
    }
    TEST_ASSERT_EQUAL(std::strlen(buf), pos);
    // The CRC covers everything up to and including "6304".
    const size_t len = std::strlen(buf);
    char crc[5];
    std::snprintf(crc, sizeof crc, "%04X", crc16CcittFalse(buf, len - 4));
    TEST_ASSERT_EQUAL_STRING(crc, buf + len - 4);
}

static void test_rejects_long_name_and_city() {
    char buf[donate::kPixPayloadMax];
    TEST_ASSERT_EQUAL(0, buildPixPayload("k", "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "RIO", buf,
                                         sizeof buf));  // 26 > 25
    TEST_ASSERT_EQUAL('\0', buf[0]);
    TEST_ASSERT_EQUAL(0, buildPixPayload("k", "NOME", "CIDADE MUITO LONGA", buf,
                                         sizeof buf));  // 18 > 15
}

static void test_rejects_small_buffer() {
    char buf[64];
    TEST_ASSERT_EQUAL(0, buildPixPayload(config::kPixKey, config::kPixName, config::kPixCity, buf,
                                         sizeof buf));
    TEST_ASSERT_EQUAL('\0', buf[0]);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_crc_known_vector);
    RUN_TEST(test_crc_empty_is_init);
    RUN_TEST(test_payload_matches_reference);
    RUN_TEST(test_payload_fields);
    RUN_TEST(test_rejects_long_name_and_city);
    RUN_TEST(test_rejects_small_buffer);
    return UNITY_END();
}
