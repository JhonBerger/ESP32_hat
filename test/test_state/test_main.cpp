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
  state_apply(s, drive_cmd(true, -2.0f), 1);
  TEST_ASSERT_EQUAL_FLOAT(-2.0f, s.drive.speed);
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
  state_apply(s, drive_cmd(true, 2.0f), 0);
  TEST_ASSERT_EQUAL_FLOAT(2.0f, state_drive_target(s, 10));
  state_apply(s, turbo_cmd(), 10);
  TEST_ASSERT_TRUE(state_turbo_active(s, 11));
  TEST_ASSERT_EQUAL_FLOAT(4.0f, state_drive_target(s, 11));
}

void test_turbo_clamped() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 5.0f), 0);
  state_apply(s, turbo_cmd(), 0);
  TEST_ASSERT_EQUAL_FLOAT(6.0f, state_drive_target(s, 1));
}

void test_turbo_ends_after_turbo_ms() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, 2.0f), 0);
  state_apply(s, turbo_cmd(), 1000);
  TEST_ASSERT_TRUE(state_turbo_active(s, 1000 + TURBO_MS - 1));
  TEST_ASSERT_FALSE(state_turbo_active(s, 1000 + TURBO_MS));
  TEST_ASSERT_EQUAL_FLOAT(2.0f, state_drive_target(s, 1000 + TURBO_MS));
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

void test_turbo_negative_speed() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, -2.0f), 0);
  state_apply(s, turbo_cmd(), 0);
  TEST_ASSERT_EQUAL_FLOAT(-4.0f, state_drive_target(s, 1));
  state_apply(s, drive_cmd(true, -5.0f), 2);
  TEST_ASSERT_EQUAL_FLOAT(-6.0f, state_drive_target(s, 3));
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

void test_chase_follows_drive_direction_without_jump() {
  HatState s;
  state_init(s);
  s.light.mode = LightMode::Chase;
  state_apply(s, drive_cmd(true, 2.0f), 0);
  state_follow_drive(s, 0);
  TEST_ASSERT_EQUAL_INT8(1 * CHASE_DIR_SIGN, s.light.chase_dir);
  int32_t before = effects_chase_pos(s.light, 300, LED_COUNT);
  state_apply(s, drive_cmd(true, -2.0f), 300);
  state_follow_drive(s, 300);
  TEST_ASSERT_EQUAL_INT8(-1 * CHASE_DIR_SIGN, s.light.chase_dir);
  TEST_ASSERT_EQUAL_INT32(before, effects_chase_pos(s.light, 300, LED_COUNT));  // no jump
  int32_t later = effects_chase_pos(s.light, 400, LED_COUNT);
  int32_t span = LED_COUNT * 100;
  int32_t step = ((later - before) % span + span) % span;
  TEST_ASSERT_EQUAL_INT32(CHASE_DIR_SIGN > 0 ? span - 500 : 500, step);  // 100 ms * speed 5
}

void test_chase_keeps_direction_when_stopped() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, -1.0f), 0);
  state_follow_drive(s, 0);
  Command stop{};
  stop.type = CmdType::Stop;
  state_apply(s, stop, 10);
  state_follow_drive(s, 10);
  TEST_ASSERT_EQUAL_INT8(-1 * CHASE_DIR_SIGN, s.light.chase_dir);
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
  state_apply(s, drive_cmd(true, 2.0f), 0);
  state_follow_drive(s, 0);
  int8_t normal = s.light.chase_dir;
  int32_t before = effects_chase_pos(s.light, 300, LED_COUNT);
  state_apply(s, config_cmd(true), 300);
  TEST_ASSERT_TRUE(s.chase_rev);
  TEST_ASSERT_EQUAL_INT8(-normal, s.light.chase_dir);                            // turned at once
  TEST_ASSERT_EQUAL_INT32(before, effects_chase_pos(s.light, 300, LED_COUNT));  // no jump
  state_follow_drive(s, 310);
  TEST_ASSERT_EQUAL_INT8(-normal, s.light.chase_dir);  // stays inverted while driving forward
  state_apply(s, drive_cmd(true, -2.0f), 320);
  state_follow_drive(s, 320);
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

static Command duty_cmd(bool en, float d) {
  Command c{};
  c.type = CmdType::Duty;
  c.drive_en = en;
  c.drive_duty = d;
  return c;
}

void test_duty_sets_mode_and_drive_returns_to_speed() {
  HatState s;
  state_init(s);
  state_apply(s, duty_cmd(true, 0.4f), 0);
  TEST_ASSERT_TRUE(s.drive.en);
  TEST_ASSERT_EQUAL(DRIVE_MODE_DUTY, s.drive.mode);
  TEST_ASSERT_EQUAL_FLOAT(0.4f, s.drive.duty);
  TEST_ASSERT_EQUAL_FLOAT(0.4f, state_drive_duty(s));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, state_drive_target(s, 0));
  state_apply(s, drive_cmd(true, 2.0f), 10);
  TEST_ASSERT_EQUAL(DRIVE_MODE_SPEED, s.drive.mode);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, s.drive.duty);
  TEST_ASSERT_EQUAL_FLOAT(2.0f, state_drive_target(s, 10));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, state_drive_duty(s));
}

void test_stop_and_watchdog_zero_duty() {
  HatState s;
  state_init(s);
  state_apply(s, duty_cmd(true, 0.6f), 0);
  Command c{};
  c.type = CmdType::Stop;
  state_apply(s, c, 10);
  TEST_ASSERT_FALSE(s.drive.en);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, s.drive.duty);
  state_apply(s, duty_cmd(true, 0.6f), 20);
  TEST_ASSERT_TRUE(state_watchdog(s, 20 + WATCHDOG_MS + 1));
  TEST_ASSERT_FALSE(s.drive.en);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, s.drive.duty);
}

void test_duty_off_keeps_zero_output() {
  HatState s;
  state_init(s);
  state_apply(s, duty_cmd(false, 0.6f), 0);
  TEST_ASSERT_FALSE(s.drive.en);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, state_drive_duty(s));
}

void test_turbo_no_effect_in_duty_mode() {
  HatState s;
  state_init(s);
  state_apply(s, duty_cmd(true, 0.5f), 0);
  Command t{};
  t.type = CmdType::Turbo;
  state_apply(s, t, 10);
  TEST_ASSERT_FALSE(state_turbo_active(s, 11));
  TEST_ASSERT_EQUAL_FLOAT(0.5f, state_drive_duty(s));
}

void test_chase_ignores_speed_in_duty_mode() {
  HatState s;
  state_init(s);
  state_apply(s, drive_cmd(true, -3.0f), 0);
  state_apply(s, duty_cmd(true, 0.5f), 5);
  s.light.chase_dir = 1;
  state_follow_drive(s, 10);
  TEST_ASSERT_EQUAL_INT8(1, s.light.chase_dir);
}

void test_status_has_duty() {
  HatState s;
  state_init(s);
  char buf[1024];
  DriveStatus d{true, 0.0f, 2.4f, NAN, true, DRIVE_MODE_DUTY, 0.4f};
  TEST_ASSERT_TRUE(encode_status(s, d, false, 1, buf, sizeof(buf), 0) > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"mode\":\"duty\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"duty\":40"));
  d.mode = DRIVE_MODE_SPEED;
  TEST_ASSERT_TRUE(encode_status(s, d, false, 1, buf, sizeof(buf), 0) > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"mode\":\"speed\""));
}

int main(int, char**) {
  UNITY_BEGIN();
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
  RUN_TEST(test_turbo_negative_speed);
  RUN_TEST(test_turbo_wrap);
  RUN_TEST(test_status_has_turbo);
  RUN_TEST(test_chase_follows_drive_direction_without_jump);
  RUN_TEST(test_chase_keeps_direction_when_stopped);
  RUN_TEST(test_chase_speed_change_no_jump);
  RUN_TEST(test_chase_rev_turns_light_at_once_and_inverts_follow);
  RUN_TEST(test_status_has_config);
  RUN_TEST(test_duty_sets_mode_and_drive_returns_to_speed);
  RUN_TEST(test_stop_and_watchdog_zero_duty);
  RUN_TEST(test_duty_off_keeps_zero_output);
  RUN_TEST(test_turbo_no_effect_in_duty_mode);
  RUN_TEST(test_chase_ignores_speed_in_duty_mode);
  RUN_TEST(test_status_has_duty);
  return UNITY_END();
}
