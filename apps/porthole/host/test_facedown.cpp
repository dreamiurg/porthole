// Self-check for os/facedown.h: a board laid face down and left still for two seconds asks for sleep once; a hand
// holding it overhead, a flip during play, a finger on the glass, a lone sensor spike and face up never do.
// Run: make test
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "facedown.h"

static int checks = 0;
static const uint32_t FRAME_MS = 16;

static Input g(int x, int y, int z, bool down = false) { Input in{}; in.gx = (int16_t)x; in.gy = (int16_t)y; in.gz = (int16_t)z; in.down = down; return in; }
// Frames for ms milliseconds of the given reading; how many of them said sleep.
template <class F> static int run(FaceDown& f, uint32_t& ms, uint32_t span, F reading) {
  int fired = 0;
  for (uint32_t t = 0; t < span; t += FRAME_MS, ms += FRAME_MS) fired += f.step(reading(t), ms);
  return fired;
}

// On a table: a few mg of noise, once, at about two seconds, and never again while it lies there.
static void onTable() {
  FaceDown f; uint32_t ms = 1000; srand(1);
  auto table = [](uint32_t) { return g(rand() % 21 - 10, rand() % 21 - 10, 1000 + rand() % 21 - 10); };
  CHECK(run(f, ms, 1900, table) == 0);
  CHECK(run(f, ms, 200, table) == 1);
  CHECK(run(f, ms, 60000, table) == 0);
  f.reset();   // woken: lying there two more seconds asks again
  CHECK(run(f, ms, 2100, table) == 1);
}
// A kid on their back holding it overhead: face down, but hands wobble a few tens of mg and drift. Never.
static void overhead() {
  FaceDown f; uint32_t ms = 0; srand(2);
  auto hand = [](uint32_t t) {
    const float s = t / 1000.0f;
    return g((int)(45 * sinf(s * 2.1f) + rand() % 31 - 15), (int)(35 * sinf(s * 1.3f + 1) + rand() % 31 - 15),
             (int)(990 + 10 * sinf(s * 3.7f)));
  };
  CHECK(run(f, ms, 120000, hand) == 0);
}
// Flipped during play and turned back within the two seconds: nothing. Tilted past ~25 degrees: not face down.
static void flips() {
  FaceDown f; uint32_t ms = 0;
  for (int i = 0; i < 20; i++) {
    CHECK(run(f, ms, 1500, [](uint32_t) { return g(0, 0, 1000); }) == 0);
    CHECK(run(f, ms, 300, [](uint32_t) { return g(0, 0, -1000); }) == 0);
  }
  CHECK(run(f, ms, 10000, [](uint32_t) { return g(450, 0, 890); }) == 0);   // propped on an edge
  CHECK(run(f, ms, 10000, [](uint32_t) { return g(0, 0, -1000); }) == 0);   // face up, of course
}
// A finger on the glass during the window starts it over; held there it never sleeps.
static void touch() {
  FaceDown f; uint32_t ms = 0;
  CHECK(run(f, ms, 1500, [](uint32_t) { return g(0, 0, 1000); }) == 0);
  CHECK(run(f, ms, 100, [](uint32_t) { return g(0, 0, 1000, true); }) == 0);
  CHECK(run(f, ms, 1500, [](uint32_t) { return g(0, 0, 1000); }) == 0);      // only 1.5 s since the finger
  CHECK(run(f, ms, 600, [](uint32_t) { return g(0, 0, 1000); }) == 1);
  CHECK(run(f, ms, 10000, [](uint32_t) { return g(0, 0, 1000, true); }) == 0);
}
// A lone spike is forgiven; two in a row start the window over (a bump).
static void spikes() {
  FaceDown f; uint32_t ms = 0;
  auto spiky = [](uint32_t t) { return t / FRAME_MS % 10 == 5 ? g(3000, -3000, 0) : g(0, 0, 1000); };
  CHECK(run(f, ms, 2100, spiky) == 1);
  f.reset();
  CHECK(run(f, ms, 1500, [](uint32_t) { return g(0, 0, 1000); }) == 0);
  CHECK(run(f, ms, 2 * FRAME_MS, [](uint32_t) { return g(200, 0, 980); }) == 0);   // nudged: a new place, a new wait
  CHECK(run(f, ms, 1900, [](uint32_t) { return g(200, 0, 980); }) == 0);
  CHECK(run(f, ms, 200, [](uint32_t) { return g(200, 0, 980); }) == 1);
}

int main() {
  onTable();
  overhead();
  flips();
  touch();
  spikes();
  printf("test_facedown: all %d checks passed\n", checks);
  return 0;
}
