#include <math.h>
#include <string.h>
#include <unity.h>

#include "link_msg.h"

void setUp() {}
void tearDown() {}

void test_cmd_roundtrip() {
  uint8_t buf[64];
  size_t n = link_encode_cmd(7, true, MOTOR_BLDC, 35.5f, buf, sizeof(buf));
  TEST_ASSERT_EQUAL(sizeof(LinkFrame), n);
  LinkFrame f;
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL(LINK_CMD, f.type);
  TEST_ASSERT_EQUAL(LINK_VERSION, f.version);
  TEST_ASSERT_EQUAL(4, LINK_VERSION);
  TEST_ASSERT_EQUAL(MOTOR_BLDC, f.motor);
  TEST_ASSERT_EQUAL(7, f.seq);
  TEST_ASSERT_EQUAL(1, f.en);
  TEST_ASSERT_EQUAL_FLOAT(35.5f, f.set_pct);
}

void test_status_roundtrip_keeps_nan_vbat() {
  uint8_t buf[64];
  DriveStatus d{true, 60.0f, 45.5f, NAN, true, MOTOR_BLDC};
  size_t n = link_encode_status(1, d, buf, sizeof(buf));
  LinkFrame f;
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL(LINK_STATUS, f.type);
  TEST_ASSERT_EQUAL_FLOAT(60.0f, f.set_pct);
  TEST_ASSERT_EQUAL_FLOAT(45.5f, f.act_pct);
  TEST_ASSERT_TRUE(isnan(f.vbat));
  TEST_ASSERT_EQUAL(MOTOR_BLDC, f.motor);
}

void test_status_sanitizes_non_finite() {
  uint8_t buf[64];
  DriveStatus d{true, NAN, INFINITY, 7.4f, true};
  size_t n = link_encode_status(1, d, buf, sizeof(buf));
  LinkFrame f;
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, f.set_pct);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, f.act_pct);
  TEST_ASSERT_EQUAL_FLOAT(7.4f, f.vbat);
}

void test_encode_needs_room() {
  uint8_t buf[4];
  TEST_ASSERT_EQUAL(0, link_encode_cmd(0, true, MOTOR_DC, 10.0f, buf, sizeof(buf)));
}

void test_reject_wrong_length_magic_version_type() {
  uint8_t buf[64];
  size_t n = link_encode_cmd(0, true, MOTOR_DC, 10.0f, buf, sizeof(buf));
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
  bad[4] = 3;  // old frame version
  TEST_ASSERT_FALSE(link_decode(bad, n, f));
  memcpy(bad, buf, n);
  bad[5] = 9;
  TEST_ASSERT_FALSE(link_decode(bad, n, f));
}

void test_cmd_nan_rejected_and_speed_clamped() {
  uint8_t buf[64];
  LinkFrame f;
  size_t n = link_encode_cmd(0, true, MOTOR_DC, NAN, buf, sizeof(buf));
  TEST_ASSERT_FALSE(link_decode(buf, n, f));
  n = link_encode_cmd(0, true, MOTOR_DC, INFINITY, buf, sizeof(buf));
  TEST_ASSERT_FALSE(link_decode(buf, n, f));
  n = link_encode_cmd(0, true, MOTOR_DC, 250.0f, buf, sizeof(buf));
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL_FLOAT(DRIVE_MAX_PCT, f.set_pct);
}

void test_cmd_negative_speed_clamped_to_zero() {
  uint8_t buf[64];
  LinkFrame f;
  size_t n = link_encode_cmd(0, true, MOTOR_DC, -40.0f, buf, sizeof(buf));
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, f.set_pct);
}

void test_cmd_disabled_forces_zero_speed() {
  uint8_t buf[64];
  LinkFrame f;
  size_t n = link_encode_cmd(0, false, MOTOR_DC, 40.0f, buf, sizeof(buf));
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL(0, f.en);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, f.set_pct);
}

void test_cmd_unknown_motor_rejected() {
  uint8_t buf[64];
  LinkFrame f;
  size_t n = link_encode_cmd(0, true, MOTOR_BLDC + 1, 10.0f, buf, sizeof(buf));
  TEST_ASSERT_FALSE(link_decode(buf, n, f));
  DriveStatus d{true, 10.0f, 10.0f, 7.4f, true, uint8_t(MOTOR_BLDC + 1)};
  n = link_encode_status(0, d, buf, sizeof(buf));
  TEST_ASSERT_FALSE(link_decode(buf, n, f));
}

void test_motor_follows_en_in_layout() {
  uint8_t buf[64];
  size_t n = link_encode_cmd(0, true, MOTOR_DC, 10.0f, buf, sizeof(buf));
  LinkFrame f;
  TEST_ASSERT_TRUE(link_decode(buf, n, f));
  TEST_ASSERT_EQUAL(MOTOR_DC, f.motor);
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
  RUN_TEST(test_status_sanitizes_non_finite);
  RUN_TEST(test_encode_needs_room);
  RUN_TEST(test_reject_wrong_length_magic_version_type);
  RUN_TEST(test_cmd_nan_rejected_and_speed_clamped);
  RUN_TEST(test_cmd_negative_speed_clamped_to_zero);
  RUN_TEST(test_cmd_disabled_forces_zero_speed);
  RUN_TEST(test_cmd_unknown_motor_rejected);
  RUN_TEST(test_motor_follows_en_in_layout);
  RUN_TEST(test_watch_not_alive_before_first_frame);
  RUN_TEST(test_watch_timeout_and_wrap);
  return UNITY_END();
}
