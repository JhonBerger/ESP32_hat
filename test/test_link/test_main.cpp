#include <math.h>
#include <string.h>
#include <unity.h>

#include "link_msg.h"

void setUp() {}
void tearDown() {}

void test_cmd_roundtrip() {
  uint8_t buf[64];
  size_t n = link_encode_cmd(7, true, DRIVE_MODE_SPEED, -3.5f, 0.0f, buf, sizeof(buf));
  TEST_ASSERT_EQUAL(sizeof(LinkFrame), n);
  LinkFrame f;
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL(LINK_CMD, f.type);
  TEST_ASSERT_EQUAL(7, f.seq);
  TEST_ASSERT_EQUAL(1, f.en);
  TEST_ASSERT_EQUAL_FLOAT(-3.5f, f.set_rad_s);
}

void test_status_roundtrip_keeps_nan_vbat() {
  uint8_t buf[64];
  DriveStatus d{true, 2.0f, 1.5f, NAN, true};
  size_t n = link_encode_status(1, d, buf, sizeof(buf));
  LinkFrame f;
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL(LINK_STATUS, f.type);
  TEST_ASSERT_EQUAL_FLOAT(2.0f, f.set_rad_s);
  TEST_ASSERT_EQUAL_FLOAT(1.5f, f.act_rad_s);
  TEST_ASSERT_TRUE(isnan(f.vbat));
}

void test_encode_needs_room() {
  uint8_t buf[4];
  TEST_ASSERT_EQUAL(0, link_encode_cmd(0, true, DRIVE_MODE_SPEED, 1.0f, 0.0f, buf, sizeof(buf)));
}

void test_reject_wrong_length_magic_version_type() {
  uint8_t buf[64];
  size_t n = link_encode_cmd(0, true, DRIVE_MODE_SPEED, 1.0f, 0.0f, buf, sizeof(buf));
  LinkFrame f;
  TEST_ASSERT_FALSE(link_decode(buf, n - 1, f));
  TEST_ASSERT_FALSE(link_decode(nullptr, n, f));
  uint8_t bad[64];
  memcpy(bad, buf, n);
  bad[0] ^= 0xFF;
  TEST_ASSERT_FALSE(link_decode(bad, n, f));
  memcpy(bad, buf, n);
  bad[4] = LINK_VERSION + 1;
  TEST_ASSERT_FALSE(link_decode(bad, n, f));
  memcpy(bad, buf, n);
  bad[5] = 9;
  TEST_ASSERT_FALSE(link_decode(bad, n, f));
}

void test_cmd_nan_rejected_and_speed_clamped() {
  uint8_t buf[64];
  LinkFrame f;
  size_t n = link_encode_cmd(0, true, DRIVE_MODE_SPEED, NAN, 0.0f, buf, sizeof(buf));
  TEST_ASSERT_FALSE(link_decode(buf, n, f));
  n = link_encode_cmd(0, true, DRIVE_MODE_SPEED, 100.0f, 0.0f, buf, sizeof(buf));
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL_FLOAT(DRIVE_MAX_RAD_S, f.set_rad_s);
  n = link_encode_cmd(0, true, DRIVE_MODE_SPEED, -100.0f, 0.0f, buf, sizeof(buf));
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL_FLOAT(-DRIVE_MAX_RAD_S, f.set_rad_s);
}

void test_cmd_disabled_forces_zero_speed() {
  uint8_t buf[64];
  LinkFrame f;
  size_t n = link_encode_cmd(0, false, DRIVE_MODE_SPEED, 4.0f, 0.0f, buf, sizeof(buf));
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL(0, f.en);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, f.set_rad_s);
}

void test_cmd_roundtrip_duty_mode() {
  uint8_t buf[64];
  size_t n = link_encode_cmd(3, true, DRIVE_MODE_DUTY, 0.0f, 0.4f, buf, sizeof(buf));
  LinkFrame f;
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL(DRIVE_MODE_DUTY, f.mode);
  TEST_ASSERT_EQUAL_FLOAT(0.4f, f.duty);
}

void test_status_roundtrip_mode_duty() {
  uint8_t buf[64];
  DriveStatus d{true, 0.0f, 2.4f, NAN, true, DRIVE_MODE_DUTY, 0.4f};
  size_t n = link_encode_status(1, d, buf, sizeof(buf));
  LinkFrame f;
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL(DRIVE_MODE_DUTY, f.mode);
  TEST_ASSERT_EQUAL_FLOAT(0.4f, f.duty);
}

void test_cmd_bad_duty_or_mode_rejected_and_duty_clamped() {
  uint8_t buf[64];
  LinkFrame f;
  size_t n = link_encode_cmd(0, true, DRIVE_MODE_DUTY, 0.0f, NAN, buf, sizeof(buf));
  TEST_ASSERT_FALSE(link_decode(buf, n, f));
  n = link_encode_cmd(0, true, DRIVE_MODE_DUTY, 0.0f, INFINITY, buf, sizeof(buf));
  TEST_ASSERT_FALSE(link_decode(buf, n, f));
  n = link_encode_cmd(0, true, 2, 0.0f, 0.5f, buf, sizeof(buf));
  TEST_ASSERT_FALSE(link_decode(buf, n, f));
  n = link_encode_cmd(0, true, DRIVE_MODE_DUTY, 0.0f, 3.0f, buf, sizeof(buf));
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL_FLOAT(1.0f, f.duty);
  n = link_encode_cmd(0, true, DRIVE_MODE_DUTY, 0.0f, -1.0f, buf, sizeof(buf));
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, f.duty);
}

void test_cmd_disabled_forces_zero_duty() {
  uint8_t buf[64];
  LinkFrame f;
  size_t n = link_encode_cmd(0, false, DRIVE_MODE_DUTY, 0.0f, 0.7f, buf, sizeof(buf));
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, f.duty);
}

void test_watch_not_alive_before_first_frame() {
  LinkWatch w{false, 0};
  TEST_ASSERT_FALSE(link_alive(w, 0));
  TEST_ASSERT_FALSE(link_alive(w, 100));
}

void test_watch_timeout_and_wrap() {
  LinkWatch w{false, 0};
  link_watch_rx(w, 1000);
  TEST_ASSERT_TRUE(link_alive(w, 1000 + LINK_TIMEOUT_MS));
  TEST_ASSERT_FALSE(link_alive(w, 1000 + LINK_TIMEOUT_MS + 1));
  link_watch_rx(w, 0xFFFFFF00u);
  TEST_ASSERT_TRUE(link_alive(w, 0x00000010u));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_cmd_roundtrip);
  RUN_TEST(test_status_roundtrip_keeps_nan_vbat);
  RUN_TEST(test_encode_needs_room);
  RUN_TEST(test_reject_wrong_length_magic_version_type);
  RUN_TEST(test_cmd_nan_rejected_and_speed_clamped);
  RUN_TEST(test_cmd_disabled_forces_zero_speed);
  RUN_TEST(test_cmd_roundtrip_duty_mode);
  RUN_TEST(test_status_roundtrip_mode_duty);
  RUN_TEST(test_cmd_bad_duty_or_mode_rejected_and_duty_clamped);
  RUN_TEST(test_cmd_disabled_forces_zero_duty);
  RUN_TEST(test_watch_not_alive_before_first_frame);
  RUN_TEST(test_watch_timeout_and_wrap);
  return UNITY_END();
}
