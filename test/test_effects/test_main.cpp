#include <unity.h>
#include "effects.h"

void setUp() {}
void tearDown() {}

static LightState make(LightMode m, uint8_t speed = 5) {
  LightState l{};
  l.mode = m;
  l.color = {200, 100, 50};
  l.bri = 255;
  l.speed = speed;
  return l;
}

static int head_index(const Rgb* o, int n) {
  for (int i = 0; i < n; i++)
    if (o[i].r == 200 && o[i].g == 100 && o[i].b == 50) return i;
  return -1;
}

void test_solid_all_equal() {
  Rgb out[LED_COUNT];
  effects_render(make(LightMode::Solid), 1234, out, LED_COUNT);
  for (int i = 0; i < LED_COUNT; i++) {
    TEST_ASSERT_EQUAL_UINT8(200, out[i].r);
    TEST_ASSERT_EQUAL_UINT8(100, out[i].g);
    TEST_ASSERT_EQUAL_UINT8(50, out[i].b);
  }
}

void test_off_all_dark() {
  Rgb out[LED_COUNT];
  effects_render(make(LightMode::Off), 1234, out, LED_COUNT);
  for (int i = 0; i < LED_COUNT; i++) {
    TEST_ASSERT_EQUAL_UINT8(0, out[i].r);
    TEST_ASSERT_EQUAL_UINT8(0, out[i].g);
    TEST_ASSERT_EQUAL_UINT8(0, out[i].b);
  }
}

void test_chase_reverse_moves_the_other_way() {
  LightState f = make(LightMode::Chase, 5), r = make(LightMode::Chase, 5);
  r.chase_dir = -1;
  // 200 ms at speed 5 = 10 LEDs
  TEST_ASSERT_EQUAL_INT32(1000, effects_chase_pos(f, 200, LED_COUNT));
  TEST_ASSERT_EQUAL_INT32(LED_COUNT * 100 - 1000, effects_chase_pos(r, 200, LED_COUNT));
  Rgb out[LED_COUNT];
  effects_render(r, 200, out, LED_COUNT);
  int h = head_index(out, LED_COUNT);
  TEST_ASSERT_EQUAL(LED_COUNT - 10, h);
  // tail is ahead of the head in index order when running in reverse
  TEST_ASSERT_TRUE(out[(h + 1) % LED_COUNT].r > 0);
  TEST_ASSERT_EQUAL_UINT8(0, out[(h + LED_COUNT - 1) % LED_COUNT].r);
}

void test_custom_copies_pixels() {
  LightState l = make(LightMode::Custom);
  l.pixels[4] = {9, 8, 7};
  Rgb out[LED_COUNT];
  effects_render(l, 0, out, LED_COUNT);
  TEST_ASSERT_EQUAL_UINT8(9, out[4].r);
  TEST_ASSERT_EQUAL_UINT8(0, out[3].r);
}

void test_chase_moves() {
  LightState l = make(LightMode::Chase, 5);
  Rgb a[LED_COUNT], b[LED_COUNT];
  effects_render(l, 0, a, LED_COUNT);
  effects_render(l, 1000 / 5, b, LED_COUNT);
  int ha = head_index(a, LED_COUNT), hb = head_index(b, LED_COUNT);
  TEST_ASSERT_TRUE(ha >= 0 && hb >= 0);
  TEST_ASSERT_NOT_EQUAL(ha, hb);
  int full = 0, lit = 0;
  for (int i = 0; i < LED_COUNT; i++) {
    if (a[i].r == 200 && a[i].g == 100 && a[i].b == 50) full++;
    if (a[i].r || a[i].g || a[i].b) lit++;
  }
  TEST_ASSERT_EQUAL(1, full);
  TEST_ASSERT_EQUAL(5, lit);  // head + tail of 4
}

void test_rainbow_spread() {
  Rgb out[LED_COUNT];
  effects_render(make(LightMode::Rainbow), 500, out, LED_COUNT);
  bool same = out[0].r == out[LED_COUNT / 2].r && out[0].g == out[LED_COUNT / 2].g &&
              out[0].b == out[LED_COUNT / 2].b;
  TEST_ASSERT_FALSE(same);
}

void test_pulse_bounded() {
  LightState l = make(LightMode::Pulse, 5);
  uint32_t period = 4000 / 5;
  Rgb out[LED_COUNT];
  for (uint32_t t = 0; t < period; t += 7) {
    effects_render(l, t, out, LED_COUNT);
    TEST_ASSERT_TRUE(out[0].r <= 200 && out[0].g <= 100 && out[0].b <= 50);
    TEST_ASSERT_TRUE(out[0].r > 0);
  }
}

static int brightest(const Rgb* o, int n) {
  int best = 0, bv = -1;
  for (int i = 0; i < n; i++) {
    int v = o[i].r + o[i].g + o[i].b;
    if (v > bv) { bv = v; best = i; }
  }
  return best;
}

void test_turbo_comet_moves_and_stays_inside() {
  Rgb a[LED_COUNT], b[LED_COUNT];
  effects_render_turbo(0, a, LED_COUNT);
  effects_render_turbo(40, b, LED_COUNT);
  int ha = brightest(a, LED_COUNT), hb = brightest(b, LED_COUNT);
  TEST_ASSERT_TRUE(ha >= 0 && ha < LED_COUNT);
  TEST_ASSERT_NOT_EQUAL(ha, hb);
  TEST_ASSERT_EQUAL_UINT8(255, a[ha].r);
  TEST_ASSERT_EQUAL_UINT8(255, a[ha].g);
  TEST_ASSERT_EQUAL_UINT8(255, a[ha].b);
  // 3 turns per second: after 1/3 s the head is back.
  Rgb c[LED_COUNT];
  effects_render_turbo(1000, c, LED_COUNT);
  TEST_ASSERT_EQUAL(ha, brightest(c, LED_COUNT));
  for (uint32_t t = 0; t < 700; t += 13) {
    effects_render_turbo(t, a, LED_COUNT);
    int h = brightest(a, LED_COUNT);
    TEST_ASSERT_TRUE(h >= 0 && h < LED_COUNT);
  }
}

void test_turbo_background_dim_red() {
  Rgb a[LED_COUNT];
  effects_render_turbo(0, a, LED_COUNT);
  int h = brightest(a, LED_COUNT);
  int far = (h + LED_COUNT / 2) % LED_COUNT;
  TEST_ASSERT_EQUAL_UINT8(25, a[far].r);
  TEST_ASSERT_EQUAL_UINT8(0, a[far].g);
  TEST_ASSERT_EQUAL_UINT8(0, a[far].b);
  int lit = 0;
  for (int i = 0; i < LED_COUNT; i++) if (a[i].r > 25 || a[i].g || a[i].b) lit++;
  TEST_ASSERT_EQUAL(8, lit);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_solid_all_equal);
  RUN_TEST(test_off_all_dark);
  RUN_TEST(test_chase_reverse_moves_the_other_way);
  RUN_TEST(test_custom_copies_pixels);
  RUN_TEST(test_chase_moves);
  RUN_TEST(test_rainbow_spread);
  RUN_TEST(test_pulse_bounded);
  RUN_TEST(test_turbo_comet_moves_and_stays_inside);
  RUN_TEST(test_turbo_background_dim_red);
  return UNITY_END();
}
