// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5

#include <unity.h>

#include <cstring>

#include "app.h"
#include "hooks.h"
#include "settings.h"

using namespace hooks;

void setUp() {}
void tearDown() {}

static void assertType(CommandType expected, const char* line) {
    TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(expected), static_cast<int>(parseCommand(line).type),
                              line);
}

static void test_parse_simple_commands() {
    assertType(CommandType::State, "state?");
    assertType(CommandType::ResetSettings, "reset-settings");
    assertType(CommandType::LuxReal, "lux real");
    assertType(CommandType::Empty, "");
    assertType(CommandType::Empty, "  \r\n");
    assertType(CommandType::State, "  state?\r\n");
}

static void test_parse_press() {
    Command c = parseCommand("press A");
    TEST_ASSERT_EQUAL(static_cast<int>(CommandType::Press), static_cast<int>(c.type));
    TEST_ASSERT_EQUAL(static_cast<int>(app::Button::A), static_cast<int>(c.button));
    TEST_ASSERT_EQUAL(static_cast<int>(app::Press::Click), static_cast<int>(c.press));
    c = parseCommand("long B");
    TEST_ASSERT_EQUAL(static_cast<int>(app::Button::B), static_cast<int>(c.button));
    TEST_ASSERT_EQUAL(static_cast<int>(app::Press::Long), static_cast<int>(c.press));
    c = parseCommand("press PWR");
    TEST_ASSERT_EQUAL(static_cast<int>(app::Button::Pwr), static_cast<int>(c.button));
}

static void test_parse_lux() {
    Command c = parseCommand("lux 1234.5");
    TEST_ASSERT_EQUAL(static_cast<int>(CommandType::Lux), static_cast<int>(c.type));
    TEST_ASSERT_EQUAL_FLOAT(1234.5f, c.lux);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, parseCommand("lux 0").lux);
    TEST_ASSERT_EQUAL_FLOAT(1e6f, parseCommand("lux 1e6").lux);
}

static void test_parse_rejects_garbage() {
    assertType(CommandType::Invalid, "press C");
    assertType(CommandType::Invalid, "press");
    assertType(CommandType::Invalid, "lux");
    assertType(CommandType::Invalid, "lux abc");
    assertType(CommandType::Invalid, "lux 12x");
    assertType(CommandType::Invalid, "lux -1");
    assertType(CommandType::Invalid, "lux nan");
    assertType(CommandType::Invalid, "lux inf");
    assertType(CommandType::Invalid, "STATE?");
    assertType(CommandType::Invalid, "hello");
    char longLine[128];
    std::memset(longLine, 'x', sizeof longLine - 1);
    longLine[sizeof longLine - 1] = '\0';
    assertType(CommandType::Invalid, longLine);
    assertType(CommandType::Invalid, nullptr);
}

static void test_state_json_without_reading() {
    app::App a(settings::defaults());
    char buf[384];
    formatStateJson(a, -1, buf, sizeof buf);
    TEST_ASSERT_EQUAL_STRING(
        "{\"mode\":\"shutter\",\"iso\":400,\"n\":8,\"t\":null,\"ev\":null,\"flag\":\"none\","
        "\"diffuser\":\"flat\",\"battery\":null,\"brightness\":50,\"timeout\":10,"
        "\"comp\":0,\"screen\":\"measure\",\"menu\":0,\"editing\":false,\"measure\":\"none\","
        "\"focus\":null,\"lang\":\"en\"}",
        buf);
}

static void test_state_json_with_reading() {
    settings::Settings s = settings::defaults();
    s.isoIdx = 12;       // ISO 100
    s.apertureIdx = 24;  // f/16
    app::App a(s);
    a.onMeasureDone(32768.0f * 2.5f, false);  // EV100 15
    char buf[384];
    formatStateJson(a, 87, buf, sizeof buf);
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"iso\":100,"));
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"n\":16,"));
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"t\":0.0078125,"));
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"ev\":15.000,"));
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"battery\":87,"));
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"measure\":\"valid\""));
}

static void test_state_json_flags_and_dark() {
    app::App a(settings::defaults());
    a.onMeasureDone(0.0f, false);
    char buf[384];
    formatStateJson(a, 50, buf, sizeof buf);
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"ev\":null,"));
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"flag\":\"under\","));
    a.onMeasureDone(1e7f, false);
    formatStateJson(a, 50, buf, sizeof buf);
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"flag\":\"over\","));
}

static void test_state_json_truncates_safely() {
    app::App a(settings::defaults());
    char buf[20];
    const size_t n = formatStateJson(a, 1, buf, sizeof buf);
    TEST_ASSERT_EQUAL(sizeof buf - 1, n);
    TEST_ASSERT_EQUAL('\0', buf[sizeof buf - 1]);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_parse_simple_commands);
    RUN_TEST(test_parse_press);
    RUN_TEST(test_parse_lux);
    RUN_TEST(test_parse_rejects_garbage);
    RUN_TEST(test_state_json_without_reading);
    RUN_TEST(test_state_json_with_reading);
    RUN_TEST(test_state_json_flags_and_dark);
    RUN_TEST(test_state_json_truncates_safely);
    return UNITY_END();
}
