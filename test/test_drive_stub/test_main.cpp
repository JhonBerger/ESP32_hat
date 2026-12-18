#include <unity.h>
#include <math.h>
#include "config.h"
#include "drive_api.h"

void setUp() { drive_begin(); }
void tearDown() {}

void test_stub_ramps_100_pct_per_s() {
  drive_enable(true);
  drive_set_speed(80.0f);
  drive_update(0);
  drive_update(500);  // 100 %/s * 0.5 s = 50 %
  DriveStatus s = drive_get_status();
  TEST_ASSERT_TRUE(s.en);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 50.0f, s.act_pct);
  drive_update(1500);
  s = drive_get_status();
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.0f, s.act_pct);
  TEST_ASSERT_EQUAL_FLOAT(80.0f, s.set_pct);
}

void test_stub_full_range_in_one_second() {
  drive_enable(true);
  drive_set_speed(100.0f);
  drive_update(0);
  drive_update(1000);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, drive_get_status().act_pct);
}

void test_stub_disable_ramps_down_at_same_rate() {
  drive_enable(true);
  drive_set_speed(100.0f);
  drive_update(0);
  drive_update(1000);
  drive_enable(false);
  drive_update(1300);  // 100 - 30
  DriveStatus s = drive_get_status();
  TEST_ASSERT_FALSE(s.en);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 70.0f, s.act_pct);
  drive_update(2300);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, drive_get_status().act_pct);
}

void test_stub_ramps_down_to_lower_set() {
  drive_enable(true);
  drive_set_speed(100.0f);
  drive_update(0);
  drive_update(1000);
  drive_set_speed(40.0f);
  drive_update(1200);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.0f, drive_get_status().act_pct);
  drive_update(2000);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 40.0f, drive_get_status().act_pct);
}

void test_stub_negative_speed_clamped_to_zero() {
  drive_enable(true);
  drive_set_speed(-50.0f);
  drive_update(0);
  drive_update(1000);
  DriveStatus s = drive_get_status();
  TEST_ASSERT_EQUAL_FLOAT(0.0f, s.set_pct);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, s.act_pct);
}

void test_stub_vbat_nan() { TEST_ASSERT_TRUE(isnan(drive_get_status().vbat)); }

void test_stub_motor_select() {
  TEST_ASSERT_EQUAL(MOTOR_DC, drive_get_status().motor);
  drive_select(MOTOR_BLDC);
  TEST_ASSERT_EQUAL(MOTOR_BLDC, drive_get_status().motor);
  drive_select(7);  // ignored
  TEST_ASSERT_EQUAL(MOTOR_BLDC, drive_get_status().motor);
  drive_select(MOTOR_DC);
  TEST_ASSERT_EQUAL(MOTOR_DC, drive_get_status().motor);
}

void test_stub_motor_change_zeroes_speed() {
  drive_enable(true);
  drive_set_speed(80.0f);
  drive_update(0);
  drive_update(1000);
  drive_select(MOTOR_BLDC);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, drive_get_status().act_pct);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_stub_ramps_100_pct_per_s);
  RUN_TEST(test_stub_full_range_in_one_second);
  RUN_TEST(test_stub_disable_ramps_down_at_same_rate);
  RUN_TEST(test_stub_ramps_down_to_lower_set);
  RUN_TEST(test_stub_negative_speed_clamped_to_zero);
  RUN_TEST(test_stub_vbat_nan);
  RUN_TEST(test_stub_motor_select);
  RUN_TEST(test_stub_motor_change_zeroes_speed);
  return UNITY_END();
}
