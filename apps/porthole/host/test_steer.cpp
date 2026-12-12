// Self-check for the shared tilt steering (os/steer.h): one spike never reaches a game, the smoother follows a real
// turn, the grip is read from the neutral, the wheel's roll and the hand's tip read back in degrees from any grip, the
// curve has its dead zone and saturates, and the neutral settles only on a still hold. What each game does with a
// steer is in its own test.
// Run: make test
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <algorithm>
#include "host/grip.h"
#include "steer.h"

using namespace grip;
static int checks = 0;
static constexpr float RAD = 3.14159265f / 180;

static Grav turned(float deg) {   // upright, turned `deg` about the screen's normal (+ the right edge down)
  return {(int)lroundf(1000 * sinf(deg * RAD)), (int)lroundf(1000 * cosf(deg * RAD)), 0};
}

static void filter() {
  steer::Filter f;
  CHECK(!f.ready());
  for (int i = 0; i < 10; i++) f.add(UPRIGHT, 16);
  const Grav still = f.get();
  f.add({900, 400, 0}, 16);   // one plausible spike, then back
  CHECK(f.get().x == still.x && f.get().y == still.y);
  f.add(UPRIGHT, 16);
  CHECK(f.get().x == still.x);
  f.add({3000, 3000, 3000}, 16);   // a bump past 1.2 g, and a dead sensor: not fed
  f.add({0, 0, 0}, 16);
  CHECK(f.get().x == still.x && f.get().y == still.y);
  // A real turn to 30 degrees: the quick move opens the filter, so it is there within about 130 ms.
  const Grav to = turned(30);
  int frames = 0;
  while (fabsf(steer::roll(f.get(), UPRIGHT) - 30) > 1.5f && frames < 100) { f.add(to, 16); frames++; }
  CHECK(frames <= 8);
  // Held still with tremor (+-4 mg) the output barely moves: the cutoff stays low.
  int lo = 9999, hi = -9999;
  for (int i = 0; i < 200; i++) { f.add({to.x + (i % 3 - 1) * 4, to.y + (i % 2) * 4, 0}, 16); if (i > 50) { lo = std::min(lo, f.get().x); hi = std::max(hi, f.get().x); } }
  CHECK(hi - lo <= 3);
}

static void grips() {
  CHECK(steer::grip(UPRIGHT) == steer::WHEEL);
  CHECK(steer::grip(turned(-40)) == steer::WHEEL);
  CHECK(steer::grip(LEANED) == steer::WHEEL);   // leaned back 45 degrees: still turned like a wheel
  CHECK(steer::grip(FLAT) == steer::HAND);
  CHECK(steer::grip({0, 500, -866}) == steer::HAND);   // tipped toward the player 30 degrees
}

static void wheel() {
  for (float d = -80; d <= 80; d += 10) CHECK(fabsf(steer::roll(turned(d), UPRIGHT) - d) < 0.3f);
  const Grav from = turned(25);   // a neutral that was itself crooked reads from there
  CHECK(fabsf(steer::roll(turned(40), from) - 15) < 0.3f);
  CHECK(steer::roll(FLAT, UPRIGHT) == 0);   // nothing in the screen's plane to compare
}

static void handHeld() {
  static const Grav HOLDS[] = {FLAT, LEANED, {0, 500, -866}};
  for (Grav n : HOLDS)
    for (float d = -40; d <= 40; d += 10) {
      const int mg = (int)lroundf(1000 * sinf(d * RAD));
      const steer::Tip x = steer::hand(gravityFor(mg, 0, n), n), y = steer::hand(gravityFor(0, mg, n), n);
      CHECK(fabsf(x.x - d) < 0.5f && fabsf(x.y) < 0.5f && fabsf(y.y - d) < 0.5f && fabsf(y.x) < 0.5f);
    }
}

static void curves() {
  CHECK(steer::curve(1.9f, 2, 25, 0.4f) == 0);
  CHECK(steer::curve(-1, 2, 25, 0.4f) == 0);
  CHECK(steer::curve(25, 2, 25, 0.4f) == 1 && steer::curve(-60, 2, 25, 0.4f) == -1);
  CHECK(fabsf(steer::curve(13.5f, 2, 25, 0) - 0.5f) < 1e-4f);   // expo 0: a straight line
  const float fine = steer::curve(13.5f, 2, 25, 0.4f);
  CHECK(fine < 0.5f && fine > 0.25f);   // expo: gentler near centre
  float last = 0;
  for (float d = 2; d <= 25; d += 0.5f) { const float c = steer::curve(d, 2, 25, 0.4f); CHECK(c >= last); last = c; }
  CHECK(steer::curve(-10, 2, 25, 0.4f) == -steer::curve(10, 2, 25, 0.4f));
}

static void neutral() {
  steer::Neutral n;
  uint32_t ms = 1000;
  for (int i = 0; i < 10; i++, ms += 16) n.add(UPRIGHT, ms);
  Grav got;
  CHECK(!n.get(&got) && n.progress() > 0 && n.progress() < 1);
  for (int i = 0; i < 20; i++, ms += 16) n.add(UPRIGHT, ms);
  CHECK(n.get(&got) && got.y == 1000 && n.progress() == 1);
  n.add({3000, 0, 0}, ms);   // a jolt starts it over
  CHECK(!n.get(&got) && n.progress() == 0);
  n.reset();   // re-armed for the next round
  CHECK(n.progress() == 0 && !n.get(&got));
}

int main() {
  filter(); grips(); wheel(); handHeld(); curves(); neutral();
  printf("test_steer: %d checks passed\n", checks);
  return 0;
}
