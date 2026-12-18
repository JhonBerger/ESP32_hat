#include <stdio.h>
#include <unity.h>
#include <string.h>
#include "config.h"
#include "protocol.h"

void setUp() {}
void tearDown() {}

static bool parse(const char* s, Command& c) { return parse_command(s, strlen(s), c); }

void test_parse_light_full() {
  Command c{};
  TEST_ASSERT_TRUE(parse("{\"t\":\"light\",\"mode\":\"chase\",\"color\":\"#FF8000\",\"bri\":120,\"speed\":5}", c));
  TEST_ASSERT_EQUAL(CmdType::Light, c.type);
  TEST_ASSERT_TRUE(c.has_mode && c.has_color && c.has_bri && c.has_speed);
  TEST_ASSERT_EQUAL(LightMode::Chase, c.mode);
  TEST_ASSERT_EQUAL_UINT8(255, c.color.r);
  TEST_ASSERT_EQUAL_UINT8(128, c.color.g);
  TEST_ASSERT_EQUAL_UINT8(0, c.color.b);
  TEST_ASSERT_EQUAL_UINT8(120, c.bri);
  TEST_ASSERT_EQUAL_UINT8(5, c.speed);
}

void test_parse_light_clamps_and_partial() {
  Command c{};
  TEST_ASSERT_TRUE(parse("{\"t\":\"light\",\"bri\":999,\"speed\":0}", c));
  TEST_ASSERT_FALSE(c.has_mode);
  TEST_ASSERT_FALSE(c.has_color);
  TEST_ASSERT_EQUAL_UINT8(255, c.bri);
  TEST_ASSERT_EQUAL_UINT8(1, c.speed);
  TEST_ASSERT_TRUE(parse("{\"t\":\"light\",\"speed\":42}", c));
  TEST_ASSERT_EQUAL_UINT8(10, c.speed);
}

void test_parse_pixel() {
  Command c{};
  TEST_ASSERT_TRUE(parse("{\"t\":\"pixel\",\"i\":3,\"color\":\"#00ff00\"}", c));
  TEST_ASSERT_EQUAL(CmdType::Pixel, c.type);
  TEST_ASSERT_EQUAL_UINT16(3, c.pixel);
  TEST_ASSERT_EQUAL_UINT8(255, c.color.g);
  char out_of_range[64];
  snprintf(out_of_range, sizeof(out_of_range), "{\"t\":\"pixel\",\"i\":%d,\"color\":\"#00ff00\"}", LED_COUNT);
  TEST_ASSERT_FALSE(parse(out_of_range, c));
  TEST_ASSERT_FALSE(parse("{\"t\":\"pixel\",\"i\":-1,\"color\":\"#00ff00\"}", c));
}

void test_parse_drive_clamps() {
  Command c{};
  TEST_ASSERT_TRUE(parse("{\"t\":\"drive\",\"en\":true,\"speed\":100}", c));
  TEST_ASSERT_EQUAL(CmdType::Drive, c.type);
  TEST_ASSERT_TRUE(c.drive_en);
  TEST_ASSERT_EQUAL_FLOAT(100.0f, c.drive_speed);
  TEST_ASSERT_TRUE(parse("{\"t\":\"drive\",\"en\":true,\"speed\":-100}", c));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, c.drive_speed);  // negative speeds are clamped to 0
  TEST_ASSERT_TRUE(parse("{\"t\":\"drive\",\"en\":true,\"speed\":-0.5}", c));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, c.drive_speed);
}

void test_parse_stop_ping() {
  Command c{};
  TEST_ASSERT_TRUE(parse("{\"t\":\"stop\"}", c));
  TEST_ASSERT_EQUAL(CmdType::Stop, c.type);
  TEST_ASSERT_TRUE(parse("{\"t\":\"ping\"}", c));
  TEST_ASSERT_EQUAL(CmdType::Ping, c.type);
}

void test_reject_bad_input() {
  Command c{};
  TEST_ASSERT_FALSE(parse("{\"t\":\"light\",\"color\":\"#zzz\"}", c));
  TEST_ASSERT_FALSE(parse("{\"t\":\"light\",\"color\":\"#12345\"}", c));
  TEST_ASSERT_FALSE(parse("not json", c));
  TEST_ASSERT_FALSE(parse("{\"t\":\"fly\"}", c));
  TEST_ASSERT_FALSE(parse("{}", c));
  TEST_ASSERT_FALSE(parse("{\"t\":\"light\",\"mode\":\"disco\"}", c));
  TEST_ASSERT_TRUE(parse("{\"t\":\"light\",\"mode\":\"off\"}", c));
  TEST_ASSERT_EQUAL(LightMode::Off, c.mode);
  TEST_ASSERT_EQUAL_STRING("off", light_mode_name(LightMode::Off));
  TEST_ASSERT_TRUE(parse("{\"t\":\"config\",\"chase_rev\":true}", c));
  TEST_ASSERT_EQUAL(CmdType::Config, c.type);
  TEST_ASSERT_TRUE(c.has_chase_rev && c.chase_rev);
  TEST_ASSERT_FALSE(parse("{\"t\":\"config\",\"chase_rev\":1}", c));
}

void test_hex_color_roundtrip() {
  Rgb c{};
  TEST_ASSERT_TRUE(parse_hex_color("#0A0b0C", c));
  char out[8];
  format_hex_color(c, out);
  TEST_ASSERT_EQUAL_STRING("#0A0B0C", out);
}

void test_parse_turbo() {
  Command c{};
  const char* j = "{\"t\":\"turbo\"}";
  TEST_ASSERT_TRUE(parse_command(j, strlen(j), c));
  TEST_ASSERT_EQUAL(CmdType::Turbo, c.type);
}

void test_duty_command_is_gone() {
  Command c{};
  TEST_ASSERT_FALSE(parse("{\"t\":\"duty\",\"en\":true,\"duty\":40}", c));
}

void test_parse_drive_percent() {
  Command c{};
  TEST_ASSERT_TRUE(parse("{\"t\":\"drive\",\"en\":true,\"speed\":42.5}", c));
  TEST_ASSERT_EQUAL_FLOAT(42.5f, c.drive_speed);
}

void test_parse_motor() {
  Command c{};
  TEST_ASSERT_TRUE(parse("{\"t\":\"motor\",\"sel\":\"bldc\"}", c));
  TEST_ASSERT_EQUAL(int(CmdType::Motor), int(c.type));
  TEST_ASSERT_EQUAL(MOTOR_BLDC, c.motor);
  TEST_ASSERT_TRUE(parse("{\"t\":\"motor\",\"sel\":\"dc\"}", c));
  TEST_ASSERT_EQUAL(MOTOR_DC, c.motor);
}

void test_parse_motor_unknown_rejected() {
  Command c{};
  TEST_ASSERT_FALSE(parse("{\"t\":\"motor\",\"sel\":\"stepper\"}", c));
  TEST_ASSERT_FALSE(parse("{\"t\":\"motor\"}", c));
  TEST_ASSERT_FALSE(parse("{\"t\":\"motor\",\"sel\":1}", c));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_parse_light_full);
  RUN_TEST(test_parse_light_clamps_and_partial);
  RUN_TEST(test_parse_pixel);
  RUN_TEST(test_parse_drive_clamps);
  RUN_TEST(test_parse_stop_ping);
  RUN_TEST(test_reject_bad_input);
  RUN_TEST(test_hex_color_roundtrip);
  RUN_TEST(test_parse_turbo);
  RUN_TEST(test_duty_command_is_gone);
  RUN_TEST(test_parse_drive_percent);
  RUN_TEST(test_parse_motor);
  RUN_TEST(test_parse_motor_unknown_rejected);
  return UNITY_END();
}
