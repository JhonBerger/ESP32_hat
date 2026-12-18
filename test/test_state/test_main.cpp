#include <unity.h>
#include <string.h>
#include "hat_state.h"
#include "status.h"
#include "effects.h"

void setUp() {}
void tearDown() {}

static Command drive_cmd(bool en, float sp) {
  Command c{};
  c.type = CmdType::Drive;
  c.drive_en = en;
  c.drive_speed = sp;
  return c;
}

void test_defaults() {
  HatState s;
  state_init(s);
  TEST_ASSERT_EQUAL(LightMode::Rainbow, s.light.mode);
  TEST_ASSERT_EQUAL_UINT8(255, s.light.color.r);
  TEST_ASSERT_EQUAL_UINT8(140, s.light.color.g);
  TEST_ASSERT_EQUAL_UINT8(0, s.light.color.b);
  TEST_ASSERT_EQUAL_UINT8(80, s.light.bri);
  TEST_ASSERT_EQUAL_UINT8(5, s.light.speed);
  TEST_ASSERT_EQUAL_UINT8(0, s.light.pixels[LED_COUNT - 1].r);
  TEST_ASSERT_FALSE(s.drive.en);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, s.drive.speed);
}

void test_apply_light_partial() {
  HatState s;
  state_init(s);
  Command c{};
  c.type = CmdType::Light;
  c.has_bri = true;
  c.bri = 10;
  state_apply(s, c, 100);
  TEST_ASSERT_EQUAL_UINT8(10, s.light.bri);
  TEST_ASSERT_EQUAL(LightMode::Rainbow, s.light.mode);
  TEST_ASSERT_EQUAL_UINT8(5, s.light.speed);
  TEST_ASSERT_EQUAL_UINT32(100, s.last_rx_ms);
}

void test_pixel_sets_custom() {
  HatState s;
  state_init(s);
  Command c{};
  c.type = CmdType::Pixel;
  c.pixel = 7;
  c.color = {1, 2, 3};
  state_apply(s, c, 5);
  TEST_ASSERT_EQUAL(LightMode::Custom, s.light.mode);
  TEST_ASSERT_EQUAL_UINT8(2, s.light.pixels[7].g);
  TEST_ASSERT_TRUE(s.pixels_dirty);
}

void test_stop_disables() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 3.0f), 0);
  Command c{};
  c.type = CmdType::Stop;
  state_apply(s, c, 10);
  TEST_ASSERT_FALSE(s.drive.en);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, s.drive.speed);
}

void test_watchdog_stops_drive() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 3.0f), 0);
  TEST_ASSERT_FALSE(state_watchdog(s, 1999));
  TEST_ASSERT_TRUE(s.drive.en);
  TEST_ASSERT_TRUE(state_watchdog(s, 2001));
  TEST_ASSERT_FALSE(s.drive.en);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, s.drive.speed);
  TEST_ASSERT_FALSE(state_watchdog(s, 2500));
}

void test_ping_feeds_watchdog() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 3.0f), 0);
  Command p{};
  p.type = CmdType::Ping;
  state_apply(s, p, 1500);
  TEST_ASSERT_FALSE(state_watchdog(s, 3000));
  TEST_ASSERT_TRUE(s.drive.en);
}

void test_last_command_wins() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 3.0f), 0);
  state_apply(s, drive_cmd(true, 2.0f), 1);
  TEST_ASSERT_EQUAL_FLOAT(2.0f, s.drive.speed);
}

void test_uint32_wrap() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 1.0f), 0xFFFFFF00u);
  TEST_ASSERT_FALSE(state_watchdog(s, 0x00000100u));
  TEST_ASSERT_TRUE(s.drive.en);
}

void test_encode_status() {
  HatState s;
  state_init(s);
  DriveStatus d{false, 0.0f, 0.0f, 3.7f};
  static char buf[2048];
  size_t n = encode_status(s, d, false, 2, buf, sizeof buf, 0);
  TEST_ASSERT_GREATER_THAN(0, n);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"t\":\"status\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"mode\":\"rainbow\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"color\":\"#FF8C00\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"en\":false"));
  TEST_ASSERT_NULL(strstr(buf, "\"pixels\""));
  size_t n2 = encode_status(s, d, true, 2, buf, sizeof buf, 0);
  TEST_ASSERT_GREATER_THAN(n, n2);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"pixels\":[\"#000000\""));
  TEST_ASSERT_EQUAL_UINT32(0, encode_status(s, d, false, 2, buf, 10, 0));
}

void test_encode_status_vbat_unknown() {
  HatState s;
  state_init(s);
  DriveStatus d{false, 0.0f, 0.0f, NAN};
  char buf[1024];
  TEST_ASSERT_GREATER_THAN(0, encode_status(s, d, false, 0, buf, sizeof buf, 0));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"vbat\":null"));
}

static Command turbo_cmd() {
  Command c{};
  c.type = CmdType::Turbo;
  return c;
}

void test_turbo_ignored_when_drive_off() {
  HatState s;
  state_init(s);
  state_apply(s, turbo_cmd(), 100);
  TEST_ASSERT_FALSE(state_turbo_active(s, 101));
  TEST_ASSERT_EQUAL_UINT32(0, s.turbo_until_ms);
  TEST_ASSERT_EQUAL_UINT32(100, s.last_rx_ms);  // still feeds the watchdog
}

void test_turbo_target_is_2x() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 20.0f), 0);
  TEST_ASSERT_EQUAL_FLOAT(20.0f, state_drive_target(s, 10));
  state_apply(s, turbo_cmd(), 10);
  TEST_ASSERT_TRUE(state_turbo_active(s, 11));
  TEST_ASSERT_EQUAL_FLOAT(40.0f, state_drive_target(s, 11));
}

void test_turbo_clamped() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 60.0f), 0);
  state_apply(s, turbo_cmd(), 0);
  TEST_ASSERT_EQUAL_FLOAT(100.0f, state_drive_target(s, 1));  // 2 x 60 capped at 100 %
  state_apply(s, drive_cmd(true, 100.0f), 2);
  TEST_ASSERT_EQUAL_FLOAT(100.0f, state_drive_target(s, 3));
}

void test_turbo_ends_after_turbo_ms() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 20.0f), 0);
  state_apply(s, turbo_cmd(), 1000);
  TEST_ASSERT_TRUE(state_turbo_active(s, 1000 + TURBO_MS - 1));
  TEST_ASSERT_FALSE(state_turbo_active(s, 1000 + TURBO_MS));
  TEST_ASSERT_EQUAL_FLOAT(20.0f, state_drive_target(s, 1000 + TURBO_MS));
}

void test_stop_ends_turbo() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 2.0f), 0);
  state_apply(s, turbo_cmd(), 0);
  Command c{};
  c.type = CmdType::Stop;
  state_apply(s, c, 10);
  TEST_ASSERT_FALSE(state_turbo_active(s, 11));
}

void test_drive_off_ends_turbo() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 2.0f), 0);
  state_apply(s, turbo_cmd(), 0);
  state_apply(s, drive_cmd(false, 2.0f), 10);
  TEST_ASSERT_FALSE(state_turbo_active(s, 11));
}

void test_watchdog_ends_turbo() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 2.0f), 0);
  state_apply(s, turbo_cmd(), 0);
  TEST_ASSERT_TRUE(state_watchdog(s, 2001));
  TEST_ASSERT_FALSE(state_turbo_active(s, 2002));
}

void test_turbo_repress_restarts() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 2.0f), 0);
  state_apply(s, turbo_cmd(), 1000);
  state_apply(s, turbo_cmd(), 3500);
  TEST_ASSERT_TRUE(state_turbo_active(s, 1000 + TURBO_MS + 100));
  TEST_ASSERT_FALSE(state_turbo_active(s, 3500 + TURBO_MS));
}

void test_negative_speed_clamped_to_zero() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, -30.0f), 0);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, s.drive.speed);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, state_drive_target(s, 1));
  state_apply(s, turbo_cmd(), 2);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, state_drive_target(s, 3));
}

void test_turbo_wrap() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 2.0f), 0xFFFFFF00u);
  state_apply(s, turbo_cmd(), 0xFFFFFF00u);
  TEST_ASSERT_TRUE(state_turbo_active(s, 0x00000100u));
  TEST_ASSERT_FALSE(state_turbo_active(s, 0xFFFFFF00u + TURBO_MS));
}

void test_status_has_turbo() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 2.0f), 0);
  DriveStatus d{true, 2.0f, 2.0f, 3.7f};
  char buf[1024];
  encode_status(s, d, false, 1, buf, sizeof buf, 5);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"turbo\":false"));
  state_apply(s, turbo_cmd(), 10);
  encode_status(s, d, false, 1, buf, sizeof buf, 20);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"turbo\":true"));
}

void test_chase_follows_chase_dir_sign_without_jump() {
  HatState s;
  state_init(s);
  s.light.mode = LightMode::Chase;
  s.light.chase_dir = -1 * CHASE_DIR_SIGN;  // light runs the wrong way
  state_apply(s, drive_cmd(true, 20.0f), 300);
  int32_t before = effects_chase_pos(s.light, 300, LED_COUNT);
  state_follow_drive(s, 300);
  TEST_ASSERT_EQUAL_INT8(1 * CHASE_DIR_SIGN, s.light.chase_dir);
  TEST_ASSERT_EQUAL_INT32(before, effects_chase_pos(s.light, 300, LED_COUNT));  // no jump
  int32_t later = effects_chase_pos(s.light, 400, LED_COUNT);
  int32_t span = LED_COUNT * 100;
  int32_t step = ((later - before) % span + span) % span;
  TEST_ASSERT_EQUAL_INT32(CHASE_DIR_SIGN > 0 ? 500 : span - 500, step);  // 100 ms * speed 5
}

void test_chase_keeps_direction_when_stopped() {
  HatState s;
  state_init(s);
  s.light.chase_dir = -1;
  state_apply(s, drive_cmd(true, 0.0f), 0);
  state_follow_drive(s, 0);
  TEST_ASSERT_EQUAL_INT8(-1, s.light.chase_dir);
}

void test_chase_speed_change_no_jump() {
  HatState s;
  state_init(s);
  int32_t before = effects_chase_pos(s.light, 1234, LED_COUNT);
  Command c{};
  c.type = CmdType::Light;
  c.has_speed = true;
  c.speed = 9;
  state_apply(s, c, 1234);
  TEST_ASSERT_EQUAL_INT32(before, effects_chase_pos(s.light, 1234, LED_COUNT));
}

static Command config_cmd(bool rev) {
  Command c{};
  c.type = CmdType::Config;
  c.has_chase_rev = true;
  c.chase_rev = rev;
  return c;
}

void test_chase_rev_turns_light_at_once_and_inverts_follow() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 20.0f), 0);
  state_follow_drive(s, 0);
  int8_t normal = s.light.chase_dir;
  int32_t before = effects_chase_pos(s.light, 300, LED_COUNT);
  state_apply(s, config_cmd(true), 300);
  TEST_ASSERT_TRUE(s.chase_rev);
  TEST_ASSERT_EQUAL_INT8(-normal, s.light.chase_dir);                            // turned at once
  TEST_ASSERT_EQUAL_INT32(before, effects_chase_pos(s.light, 300, LED_COUNT));  // no jump
  state_follow_drive(s, 310);
  TEST_ASSERT_EQUAL_INT8(-normal, s.light.chase_dir);  // stays inverted while driving forward
  state_apply(s, config_cmd(false), 320);  // setting back to normal turns it again
  state_follow_drive(s, 330);
  TEST_ASSERT_EQUAL_INT8(normal, s.light.chase_dir);
}

void test_status_has_config() {
  HatState s;
  state_init(s);
  state_apply(s, config_cmd(true), 0);
  char buf[1024];
  DriveStatus d{false, 0.0f, 0.0f, 3.7f, true};
  TEST_ASSERT_TRUE(encode_status(s, d, false, 1, buf, sizeof(buf), 0) > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"config\":{\"chase_rev\":true}"));
}

void test_status_percent_without_mode_or_duty() {
  HatState s;
  state_init(s);
  char buf[1024];
  DriveStatus d{true, 42.46f, 30.5f, NAN, true};
  TEST_ASSERT_TRUE(encode_status(s, d, false, 1, buf, sizeof(buf), 0) > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"set\":42.5"));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"act\":30.5"));
  TEST_ASSERT_NULL(strstr(buf, "\"duty\""));
  TEST_ASSERT_NULL(strstr(buf, "\"mode\":\"speed\""));
  TEST_ASSERT_NULL(strstr(buf, "\"mode\":\"duty\""));
}

static Command motor_cmd(uint8_t m) {
  Command c{};
  c.type = CmdType::Motor;
  c.motor = m;
  return c;
}

void test_motor_default_dc() {
  HatState s;
  state_init(s);
  TEST_ASSERT_EQUAL(MOTOR_DC, s.motor);
}

void test_motor_change_stops_drive_and_turbo() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 60.0f), 0);
  Command t{};
  t.type = CmdType::Turbo;
  state_apply(s, t, 10);
  TEST_ASSERT_TRUE(state_turbo_active(s, 20));
  state_apply(s, motor_cmd(MOTOR_BLDC), 30);
  TEST_ASSERT_EQUAL(MOTOR_BLDC, s.motor);
  TEST_ASSERT_FALSE(s.drive.en);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, s.drive.speed);
  TEST_ASSERT_FALSE(state_turbo_active(s, 40));
}

void test_motor_same_selection_keeps_drive() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 60.0f), 0);
  state_apply(s, motor_cmd(MOTOR_DC), 10);
  TEST_ASSERT_TRUE(s.drive.en);
  TEST_ASSERT_EQUAL_FLOAT(60.0f, s.drive.speed);
}

void test_status_has_motor() {
  HatState s;
  state_init(s);
  char buf[1024];
  DriveStatus d{false, 0.0f, 0.0f, NAN, true, MOTOR_BLDC};
  TEST_ASSERT_TRUE(encode_status(s, d, false, 1, buf, sizeof(buf), 0) > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"motor\":\"bldc\""));
  d.motor = MOTOR_DC;
  TEST_ASSERT_TRUE(encode_status(s, d, false, 1, buf, sizeof(buf), 0) > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"motor\":\"dc\""));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_motor_default_dc);
  RUN_TEST(test_motor_change_stops_drive_and_turbo);
  RUN_TEST(test_motor_same_selection_keeps_drive);
  RUN_TEST(test_status_has_motor);
  RUN_TEST(test_defaults);
  RUN_TEST(test_apply_light_partial);
  RUN_TEST(test_pixel_sets_custom);
  RUN_TEST(test_stop_disables);
  RUN_TEST(test_watchdog_stops_drive);
  RUN_TEST(test_ping_feeds_watchdog);
  RUN_TEST(test_last_command_wins);
  RUN_TEST(test_uint32_wrap);
  RUN_TEST(test_encode_status);
  RUN_TEST(test_encode_status_vbat_unknown);
  RUN_TEST(test_turbo_ignored_when_drive_off);
  RUN_TEST(test_turbo_target_is_2x);
  RUN_TEST(test_turbo_clamped);
  RUN_TEST(test_turbo_ends_after_turbo_ms);
  RUN_TEST(test_stop_ends_turbo);
  RUN_TEST(test_drive_off_ends_turbo);
  RUN_TEST(test_watchdog_ends_turbo);
  RUN_TEST(test_turbo_repress_restarts);
  RUN_TEST(test_negative_speed_clamped_to_zero);
  RUN_TEST(test_turbo_wrap);
  RUN_TEST(test_status_has_turbo);
  RUN_TEST(test_chase_follows_chase_dir_sign_without_jump);
  RUN_TEST(test_chase_keeps_direction_when_stopped);
  RUN_TEST(test_chase_speed_change_no_jump);
  RUN_TEST(test_chase_rev_turns_light_at_once_and_inverts_follow);
  RUN_TEST(test_status_has_config);
  RUN_TEST(test_status_percent_without_mode_or_duty);
  return UNITY_END();
}
