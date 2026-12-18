#include <unity.h>
#include <math.h>
#include "config.h"
#include "drive_api.h"

void setUp() { drive_begin(); }
void tearDown() {}

void test_stub_ramps() {
  drive_enable(true);
  drive_set_speed(4.0f);
  drive_update(0);
  drive_update(500);
  DriveStatus s = drive_get_status();
  TEST_ASSERT_TRUE(s.en);
  TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, s.act_rad_s);
  TEST_ASSERT_LESS_THAN_FLOAT(4.0f, s.act_rad_s);
  drive_update(3000);
  s = drive_get_status();
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 4.0f, s.act_rad_s);
  TEST_ASSERT_EQUAL_FLOAT(4.0f, s.set_rad_s);
}

void test_stub_disable_ramps_to_zero() {
  drive_enable(true);
  drive_set_speed(4.0f);
  drive_update(0);
  drive_update(3000);
  drive_enable(false);
  drive_update(3500);
  DriveStatus s = drive_get_status();
  TEST_ASSERT_FALSE(s.en);
  TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, s.act_rad_s);
  drive_update(6000);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, drive_get_status().act_rad_s);
}

void test_stub_duty_slews() {
  drive_enable(true);
  drive_set_duty(0.5f);
  drive_update(0);
  drive_update(100);  // 2.0 /s * 0.1 s = 0.2
  DriveStatus s = drive_get_status();
  TEST_ASSERT_EQUAL(DRIVE_MODE_DUTY, s.mode);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.2f, s.duty);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f * DRIVE_MAX_RAD_S, s.act_rad_s);
  drive_update(1000);
  s = drive_get_status();
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.5f, s.duty);
  drive_enable(false);
  drive_update(1100);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.3f, drive_get_status().duty);
  drive_update(2000);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, drive_get_status().duty);
}

void test_stub_speed_call_leaves_duty_mode() {
  drive_enable(true);
  drive_set_duty(0.5f);
  drive_update(0);
  drive_update(1000);
  drive_set_speed(0.0f);
  DriveStatus s = drive_get_status();
  TEST_ASSERT_EQUAL(DRIVE_MODE_SPEED, s.mode);
  drive_update(1500);
  s = drive_get_status();
  TEST_ASSERT_LESS_THAN_FLOAT(3.0f, s.act_rad_s);  // ramps down from 3 rad/s
  TEST_ASSERT_FLOAT_WITHIN(0.001f, s.act_rad_s / DRIVE_MAX_RAD_S, s.duty);
}

void test_stub_vbat_nan() { TEST_ASSERT_TRUE(isnan(drive_get_status().vbat)); }

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_stub_ramps);
  RUN_TEST(test_stub_disable_ramps_to_zero);
  RUN_TEST(test_stub_vbat_nan);
  RUN_TEST(test_stub_duty_slews);
  RUN_TEST(test_stub_speed_call_leaves_duty_mode);
  return UNITY_END();
}
