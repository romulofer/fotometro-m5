// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include <unity.h>

#include <cstdint>
#include <deque>
#include <vector>

#include "bh1750.h"
#include "bh1750_math.h"
#include "config.h"
#include "light_sensor.h"
#include "pin_detect.h"

using namespace bh1750;

namespace {

constexpr uint8_t kAddr = config::kBh1750Address;

class FakeBus : public II2cBus {
public:
    bool write(uint8_t address, const uint8_t* data, size_t len) override {
        if (nack || failWrites || address != kAddr) return false;
        for (size_t i = 0; i < len; ++i) writes.push_back(data[i]);
        return true;
    }
    bool read(uint8_t address, uint8_t* data, size_t len) override {
        ++readCount;
        if (nack || address != kAddr || len != 2 || raws.empty()) return false;
        const uint16_t r = raws.front();
        raws.pop_front();
        data[0] = static_cast<uint8_t>(r >> 8);
        data[1] = static_cast<uint8_t>(r & 0xFF);
        return true;
    }
    std::vector<uint8_t> writes;
    std::deque<uint16_t> raws;
    int readCount = 0;
    bool nack = false;        // device absent: everything fails
    bool failWrites = false;  // only writes fail
};

uint8_t mtHigh(uint8_t mt) { return static_cast<uint8_t>(kCmdMtregHigh | (mt >> 5)); }
uint8_t mtLow(uint8_t mt) { return static_cast<uint8_t>(kCmdMtregLow | (mt & 0x1F)); }

std::vector<uint8_t> startSequence(uint8_t mt, uint8_t mode) {
    return {kCmdPowerOn, mtHigh(mt), mtLow(mt), mode};
}

void assertBytes(const std::vector<uint8_t>& expected, const std::vector<uint8_t>& actual) {
    TEST_ASSERT_EQUAL(expected.size(), actual.size());
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected.data(), actual.data(), expected.size());
}

// Raw count the probe (H-Res, MTreg 69) would give for `lux`.
uint16_t probeRawFor(float lux) { return static_cast<uint16_t>(lux * 1.2f + 0.5f); }

}  // namespace

void setUp() {}
void tearDown() {}

// ---- Conversion ----

static void test_raw_to_lux_hres_default() {
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, 100.0f, rawToLux(120, Resolution::High, 69));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 54612.5f, rawToLux(65535, Resolution::High, 69));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, rawToLux(0, Resolution::High, 69));
}

static void test_raw_to_lux_scales_with_mtreg() {
    // Shorter MTreg: each count is worth more lux. Full scale at MTreg 31 ~ 121.5 klx.
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 121556.0f, rawToLux(65535, Resolution::High, 31));
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, 100.0f * 69 / 138, rawToLux(120, Resolution::High, 138));
}

static void test_raw_to_lux_hres2_halves() {
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, 50.0f, rawToLux(120, Resolution::High2, 69));
    // H-Res2 at MTreg 254: about 0.11 lx per count.
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, 0.5f / 1.2f * 69 / 254, rawToLux(1, Resolution::High2, 254));
}

static void test_raw_to_lux_rejects_zero_mtreg() {
    TEST_ASSERT_EQUAL_FLOAT(0.0f, rawToLux(1000, Resolution::High, 0));
}

static void test_measurement_time() {
    TEST_ASSERT_EQUAL_UINT32(180, measurementTimeMs(69));
    TEST_ASSERT_EQUAL_UINT32(81, measurementTimeMs(31));    // 80.9 rounded up
    TEST_ASSERT_EQUAL_UINT32(663, measurementTimeMs(254));  // 662.6 rounded up
}

// ---- Auto-range decision ----

static void test_range_normal_light_keeps_probe() {
    TEST_ASSERT_TRUE(decideRange(probeRawFor(500.0f)) == kProbeConfig);
    TEST_ASSERT_TRUE(decideRange(config::kBh1750SaturationRaw) == kProbeConfig);
    TEST_ASSERT_TRUE(decideRange(probeRawFor(config::kBh1750LowLightLux)) == kProbeConfig);
}

static void test_range_saturation_uses_shortest_mtreg() {
    const RangeConfig c = decideRange(config::kBh1750SaturationRaw + 1);
    TEST_ASSERT_EQUAL(static_cast<int>(Resolution::High), static_cast<int>(c.resolution));
    TEST_ASSERT_EQUAL_UINT8(config::kBh1750MtregMin, c.mtreg);
    TEST_ASSERT_TRUE(decideRange(65535) == c);
}

static void test_range_low_light_uses_hres2_longest_mtreg() {
    const RangeConfig expected{Resolution::High2, config::kBh1750MtregMax};
    TEST_ASSERT_TRUE(decideRange(probeRawFor(9.0f)) == expected);
    TEST_ASSERT_TRUE(decideRange(0) == expected);
}

// ---- Driver ----

static void test_probe_and_power_down_commands() {
    FakeBus bus;
    Bh1750 s(bus, kAddr);
    TEST_ASSERT_TRUE(s.probe());
    TEST_ASSERT_TRUE(s.powerDown());
    assertBytes({kCmdPowerOn, kCmdPowerDown}, bus.writes);
}

static void test_missing_sensor_nacks() {
    FakeBus bus;
    bus.nack = true;
    Bh1750 s(bus, kAddr);
    TEST_ASSERT_FALSE(s.probe());
    TEST_ASSERT_FALSE(s.start(0));
    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Idle), static_cast<int>(s.poll(1000, r)));
}

static void test_wrong_address_nacks() {
    FakeBus bus;
    Bh1750 s(bus, 0x5C);
    TEST_ASSERT_FALSE(s.probe());
}

static void test_idle_before_start() {
    FakeBus bus;
    Bh1750 s(bus, kAddr);
    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Idle), static_cast<int>(s.poll(0, r)));
    TEST_ASSERT_EQUAL(0, bus.readCount);
}

static void test_normal_light_single_measurement() {
    FakeBus bus;
    bus.raws = {probeRawFor(500.0f)};
    Bh1750 s(bus, kAddr);
    TEST_ASSERT_TRUE(s.start(1000));
    assertBytes(startSequence(69, kCmdOneTimeHRes), bus.writes);

    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Busy), static_cast<int>(s.poll(1000, r)));
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Busy), static_cast<int>(s.poll(1179, r)));
    TEST_ASSERT_EQUAL(0, bus.readCount);  // never reads before the integration ends

    TEST_ASSERT_EQUAL(static_cast<int>(Status::Done), static_cast<int>(s.poll(1180, r)));
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 500.0f, r.lux);
    TEST_ASSERT_EQUAL_UINT8(69, r.mtreg);
    TEST_ASSERT_EQUAL(static_cast<int>(Resolution::High), static_cast<int>(r.resolution));
    TEST_ASSERT_FALSE(r.saturated);
    TEST_ASSERT_EQUAL(1, bus.readCount);
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Idle), static_cast<int>(s.poll(5000, r)));
}

static void test_bright_light_remeasures_at_min_mtreg() {
    FakeBus bus;
    bus.raws = {65535, 40000};
    Bh1750 s(bus, kAddr);
    s.start(0);
    bus.writes.clear();

    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Busy), static_cast<int>(s.poll(180, r)));
    assertBytes(startSequence(31, kCmdOneTimeHRes), bus.writes);
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Busy), static_cast<int>(s.poll(180 + 80, r)));
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Done), static_cast<int>(s.poll(180 + 81, r)));
    TEST_ASSERT_FLOAT_WITHIN(1.0f, rawToLux(40000, Resolution::High, 31), r.lux);
    TEST_ASSERT_EQUAL_UINT8(31, r.mtreg);
    TEST_ASSERT_FALSE(r.saturated);
}

static void test_saturated_even_at_min_mtreg() {
    FakeBus bus;
    bus.raws = {65535, 65535};
    Bh1750 s(bus, kAddr);
    s.start(0);
    Reading r{};
    s.poll(180, r);
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Done), static_cast<int>(s.poll(1000, r)));
    TEST_ASSERT_TRUE(r.saturated);
}

static void test_low_light_remeasures_in_hres2() {
    FakeBus bus;
    bus.raws = {probeRawFor(2.0f), 37};
    Bh1750 s(bus, kAddr);
    s.start(0);
    bus.writes.clear();

    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Busy), static_cast<int>(s.poll(200, r)));
    assertBytes(startSequence(254, kCmdOneTimeHRes2), bus.writes);
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Busy), static_cast<int>(s.poll(200 + 662, r)));
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Done), static_cast<int>(s.poll(200 + 663, r)));
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, rawToLux(37, Resolution::High2, 254), r.lux);
    TEST_ASSERT_EQUAL(static_cast<int>(Resolution::High2), static_cast<int>(r.resolution));
}

static void test_dark_gives_zero_lux() {
    FakeBus bus;
    bus.raws = {0, 0};
    Bh1750 s(bus, kAddr);
    s.start(0);
    Reading r{};
    s.poll(180, r);
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Done), static_cast<int>(s.poll(2000, r)));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, r.lux);
}

static void test_read_error_reports_error_then_idle() {
    FakeBus bus;  // no raw queued: read fails
    Bh1750 s(bus, kAddr);
    TEST_ASSERT_TRUE(s.start(0));
    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Error), static_cast<int>(s.poll(180, r)));
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Idle), static_cast<int>(s.poll(400, r)));
}

static void test_disconnect_during_range_switch() {
    // The probe read succeeds, then the cable is pulled before the final command.
    FakeBus bus;
    bus.raws = {65535};
    Bh1750 s(bus, kAddr);
    TEST_ASSERT_TRUE(s.start(0));
    bus.failWrites = true;
    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Error), static_cast<int>(s.poll(180, r)));
    TEST_ASSERT_EQUAL(1, bus.readCount);
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Idle), static_cast<int>(s.poll(2000, r)));
}

static void test_restart_while_busy_starts_over() {
    FakeBus bus;
    bus.raws = {probeRawFor(500.0f)};
    Bh1750 s(bus, kAddr);
    s.start(0);
    s.start(100);
    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Busy), static_cast<int>(s.poll(279, r)));
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Done), static_cast<int>(s.poll(280, r)));
}

static void test_power_down_aborts_measurement() {
    FakeBus bus;
    bus.raws = {probeRawFor(500.0f)};
    Bh1750 s(bus, kAddr);
    s.start(0);
    s.powerDown();
    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Idle), static_cast<int>(s.poll(1000, r)));
    TEST_ASSERT_EQUAL(0, bus.readCount);
}

static void test_timing_survives_millis_wrap() {
    FakeBus bus;
    bus.raws = {probeRawFor(500.0f)};
    Bh1750 s(bus, kAddr);
    const uint32_t start = UINT32_MAX - 100;
    s.start(start);
    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Busy), static_cast<int>(s.poll(start + 179, r)));
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Done), static_cast<int>(s.poll(start + 180, r)));
}

// ---- Fixed sensor ----

static void test_fixed_sensor() {
    FixedLightSensor f(1234.0f);
    Reading r{};
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Idle), static_cast<int>(f.poll(0, r)));
    TEST_ASSERT_TRUE(f.start(0));
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Done), static_cast<int>(f.poll(0, r)));
    TEST_ASSERT_EQUAL_FLOAT(1234.0f, r.lux);
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Idle), static_cast<int>(f.poll(0, r)));
    f.setLux(5.0f);
    f.start(0);
    f.poll(0, r);
    TEST_ASSERT_EQUAL_FLOAT(5.0f, r.lux);
}

// ---- Pin detection ----

namespace {
const config::I2cPins kPins[] = {{26, 0}, {0, 26}, {32, 33}};
constexpr size_t kPinCount = sizeof kPins / sizeof kPins[0];

struct ProbeLog {
    int answersAt = -1;  // candidate index where the sensor is, -1 = nowhere
    int tried[8] = {};
    int count = 0;
};

std::optional<size_t> detectWith(ProbeLog& log, int preferred) {
    return bh1750::detectPins(kPins, kPinCount, preferred, [&](const config::I2cPins& p) {
        const int i = static_cast<int>(&p - kPins);
        log.tried[log.count++] = i;
        return i == log.answersAt;
    });
}
}  // namespace

static void test_detect_tries_candidates_in_order() {
    ProbeLog log;
    log.answersAt = 1;  // Hat DLight
    const auto found = detectWith(log, -1);
    TEST_ASSERT_TRUE(found.has_value());
    TEST_ASSERT_EQUAL(1, static_cast<int>(*found));
    TEST_ASSERT_EQUAL(2, log.count);  // stops at the first answer
    TEST_ASSERT_EQUAL(0, log.tried[0]);
    TEST_ASSERT_EQUAL(1, log.tried[1]);
}

static void test_detect_tries_the_remembered_pins_first() {
    ProbeLog log;
    log.answersAt = 2;
    const auto found = detectWith(log, 2);  // found there before deep sleep
    TEST_ASSERT_EQUAL(2, static_cast<int>(*found));
    TEST_ASSERT_EQUAL(1, log.count);
}

static void test_detect_falls_back_when_the_remembered_pins_fail() {
    ProbeLog log;
    log.answersAt = 0;  // sensor moved from the Grove port to the HAT header
    const auto found = detectWith(log, 2);
    TEST_ASSERT_EQUAL(0, static_cast<int>(*found));
    TEST_ASSERT_EQUAL(2, log.count);  // 2, then 0; 2 is not tried twice
    TEST_ASSERT_EQUAL(2, log.tried[0]);
    TEST_ASSERT_EQUAL(0, log.tried[1]);
}

static void test_detect_reports_no_sensor() {
    ProbeLog log;
    TEST_ASSERT_FALSE(detectWith(log, -1).has_value());
    TEST_ASSERT_EQUAL(3, log.count);  // each candidate once
    ProbeLog bad;
    TEST_ASSERT_FALSE(detectWith(bad, 99).has_value());  // invalid remembered index: ignored
    TEST_ASSERT_EQUAL(3, bad.count);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_raw_to_lux_hres_default);
    RUN_TEST(test_raw_to_lux_scales_with_mtreg);
    RUN_TEST(test_raw_to_lux_hres2_halves);
    RUN_TEST(test_raw_to_lux_rejects_zero_mtreg);
    RUN_TEST(test_measurement_time);
    RUN_TEST(test_range_normal_light_keeps_probe);
    RUN_TEST(test_range_saturation_uses_shortest_mtreg);
    RUN_TEST(test_range_low_light_uses_hres2_longest_mtreg);
    RUN_TEST(test_probe_and_power_down_commands);
    RUN_TEST(test_missing_sensor_nacks);
    RUN_TEST(test_wrong_address_nacks);
    RUN_TEST(test_idle_before_start);
    RUN_TEST(test_normal_light_single_measurement);
    RUN_TEST(test_bright_light_remeasures_at_min_mtreg);
    RUN_TEST(test_saturated_even_at_min_mtreg);
    RUN_TEST(test_low_light_remeasures_in_hres2);
    RUN_TEST(test_dark_gives_zero_lux);
    RUN_TEST(test_read_error_reports_error_then_idle);
    RUN_TEST(test_disconnect_during_range_switch);
    RUN_TEST(test_restart_while_busy_starts_over);
    RUN_TEST(test_power_down_aborts_measurement);
    RUN_TEST(test_timing_survives_millis_wrap);
    RUN_TEST(test_fixed_sensor);
    RUN_TEST(test_detect_tries_candidates_in_order);
    RUN_TEST(test_detect_tries_the_remembered_pins_first);
    RUN_TEST(test_detect_falls_back_when_the_remembered_pins_fail);
    RUN_TEST(test_detect_reports_no_sensor);
    return UNITY_END();
}
