// Self-check for Sand Jar's physics (games/sand-jar/physics.h): the jar keeps every grain, one per cell and all inside
// the glass; at 0 g nothing at rest moves; water levels out at any angle; a small change of tilt never lifts sand; the
// finger clears its disc; Orbits' bodies stay on the glass; the same inputs replay the same jar. And its renderer
// (game.cpp): drawing only the cells that changed shows exactly what a full redraw would.
// Run: make test
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <initializer_list>
#include "fastmem.h"
#include "games/sand-jar/game.h"
#include "games/sand-jar/physics.h"
#include "gfx565.h"

using namespace sandjar;
// A kid who has been shown the card: the renderer's tests see the jar alone.
struct Taught final : Teach { bool due() const override { return false; } void done() override {} } taught;
static Jar a, b;   // ~153 KB each: static, like the game's

static int cellOf(const Jar& j, int i) { return (j.g.at[i].y >> 8) * G + (j.g.at[i].x >> 8); }
static float along(const Jar& j, int i, float gx, float gy) {   // height below the middle, along gravity (cells)
  return (Jar::pos(j.g.at[i].x) - G / 2) * gx + (Jar::pos(j.g.at[i].y) - G / 2) * gy;
}
static void lean(Jar& j, float degrees, float g = 1) {   // 0 = upright (down the screen), positive = toward +x
  j.tiltX = g * sinf(degrees * 3.14159265f / 180); j.tiltY = g * cosf(degrees * 3.14159265f / 180);
}
static void run(Jar& j, int steps) { for (int s = 0; s < steps; s++) j.step(); }

// Every grain owns exactly its own cell, every cell it owns is inside the glass, and the kinds add up.
static void consistent(const Jar& j, int sand, int liquid) {
  int owned = 0, s = 0, l = 0;
  for (int c = 0; c < G * G; c++) if (j.occ[c] > 0) owned++;
  assert(owned == j.n);
  for (int i = 0; i < j.n; i++) {
    const int c = cellOf(j, i);
    assert(j.occ[c] == i + 1);
    const float dx = c % G + 0.5f - G / 2, dy = c / G + 0.5f - G / 2;
    assert(dx * dx + dy * dy <= 78.5f * 78.5f);
    (kindOf(j.g.look[i]) == SAND ? s : l)++;
  }
  assert(s == sand && l == liquid);
}

static void filled() {
  const int want[MODE_COUNT] = {34, 42, 46, 3};
  for (int m = 0; m < MODE_COUNT; m++) {
    lean(a, 0);
    a.reset((Mode)m, 7);
    assert(a.inside > 19000 && a.inside < 19700);
    assert(a.n == a.inside * want[m] / 100);
    if (m == MODE_ORBITS) continue;
    const int sand = m == MODE_BEACH ? (int)lroundf(a.n * BEACH_SAND) : a.n;
    consistent(a, sand, a.n - sand);
    run(a, 200);
    consistent(a, sand, a.n - sand);   // conserved while it flows, sinks and bubbles
  }
  lean(a, 0);
  a.reset(MODE_RAINBOW, 7);   // six strata, the first (pink) at the bottom
  int bottom = 0;
  for (int i = 0; i < a.n; i++) if (shadeOf(a.g.look[i]) == 0) bottom = a.g.at[i].y > a.g.at[bottom].y ? i : bottom;
  assert(shadeOf(a.g.look[bottom]) == 0 && (a.g.at[bottom].y >> 8) >= 150);
  puts("fill: every mode's count, strata, conserved while flowing");
}

// The bug the user hit: rolling and spilling must scale with gravity's strength. A heap settled at 25 degrees, then the
// jar laid flat (0 g) while the last direction it saw points elsewhere: nothing may avalanche toward that direction.
static void restsAtZeroG() {
  for (Mode m : {MODE_SAND, MODE_RAINBOW}) {
    lean(a, 25);
    a.reset(m, 11);
    run(a, 700);
    static uint16_t before[MAX_GRAINS];
    for (int i = 0; i < a.n; i++) before[i] = (uint16_t)cellOf(a, i);
    lean(a, 0, 0);
    a.gxn = 1; a.gyn = 0;
    run(a, 400);
    int moved = 0;
    for (int i = 0; i < a.n; i++) moved += cellOf(a, i) != before[i];
    assert(moved == 0);
  }
  puts("rest: at 0 g a settled heap stays put");
}

// Water spreads along the true level line (the Bresenham walk between the two grid directions around it), so its
// surface ends up level along gravity at any angle, not in grid-aligned steps. Tipped 30 degrees from a level heap it
// takes the prototype's own ~2500 steps to settle within 8 cells (a stuck walk leaves ~40); 45 is a grid diagonal.
static float surfaceSpread(float degrees) {
  lean(a, degrees);
  a.reset(MODE_BEACH, 3);
  for (int i = 0; i < a.n; i++) a.g.look[i] = makeLook(WATER, 0, 0);
  run(a, 2500);
  const int up = DY[a.upDir] * G + DX[a.upDir];
  float lo = 1e9f, hi = -1e9f;
  for (int i = 0; i < a.n; i++) {
    if (a.occ[cellOf(a, i) + up] != EMPTY) continue;   // under water, or against the glass
    const float h = along(a, i, a.gxn, a.gyn);
    lo = fminf(lo, h); hi = fmaxf(hi, h);
  }
  return hi - lo;
}
static void waterLevels() {
  for (float deg : {30.0f, 45.0f, -60.0f}) {
    const float spread = surfaceSpread(deg);
    printf("level: water at %.0f degrees, surface within %.1f cells\n", deg, spread);
    assert(spread < 8);
  }
}

// Grains never move uphill: settle, tip the jar a little, and no grain may end higher along the new gravity.
static void neverClimbs() {
  for (float deg : {0.0f, 20.0f, -40.0f}) {
    lean(a, deg);
    a.reset(MODE_SAND, 5);
    run(a, 700);
    lean(a, deg + 6);
    static float before[MAX_GRAINS];
    for (int i = 0; i < a.n; i++) before[i] = along(a, i, a.tiltX, a.tiltY);
    run(a, 400);
    float worst = 0;
    for (int i = 0; i < a.n; i++) worst = fmaxf(worst, before[i] - along(a, i, a.tiltX, a.tiltY));
    assert(worst < 1);   // within a cell: a roll lands on the next cell's center
    consistent(a, a.n, 0);
  }
  puts("climb: a small tilt never lifts a grain");
}

// A grain sleeps only while it has nowhere to go: one asleep with room beside it hangs there until a neighbor happens
// to move. The case that broke it: sand rolling over a neighbor into water two cells away left that water asleep in the
// sand's old cell, beside the room the sand had just rolled across.
static void sleepersHaveNoRoom() {
  static const int AROUND[8] = {-G - 1, -G, -G + 1, -1, 1, G - 1, G, G + 1};
  lean(a, 0);
  a.reset(MODE_BEACH, 7);
  for (int s = 0; s < 2400; s++) {
    if (s % 300 == 0) lean(a, (float)(s / 300 * 67 % 360));
    a.step();
    for (int i = 0; i < a.n; i++) {
      if (a.awake[i >> 5] >> (i & 31) & 1) continue;
      const int most = i < a.sand ? a.sand : INT16_MAX;   // sand may sink into water: the grains above this
      for (int off : AROUND) {
        const int o = a.occ[cellOf(a, i) + off];
        assert(o != EMPTY && o <= most);
      }
    }
  }
  puts("sleep: in Beach no grain sleeps beside room to move");
}

// Roll-over: a level heap tipped 45 degrees flows (the prototype's heap held any tilt under ~65); buried grains that
// fell asleep while the heap was level wake as the surface above them moves.
static const float ROLL_MIN_DROP = 3;   // ~10.7 with roll-over, ~0.1 without
static void rollsAt45() {
  lean(a, 0);
  a.reset(MODE_SAND, 5);
  run(a, 700);
  lean(a, 45);
  float h0 = 0, h1 = 0;
  for (int i = 0; i < a.n; i++) h0 += along(a, i, a.tiltX, a.tiltY);
  run(a, 1500);
  for (int i = 0; i < a.n; i++) h1 += along(a, i, a.tiltX, a.tiltY);
  const float drop = (h1 - h0) / a.n;
  printf("roll: a level heap tipped 45 degrees drops %.1f cells on average\n", drop);
  assert(drop > ROLL_MIN_DROP);
  consistent(a, a.n, 0);
}

// The finger is solid: after one step nothing is left inside its disc, and every grain it pushed is still in the jar.
static void fingerClears() {
  for (Mode m : {MODE_SAND, MODE_BEACH}) {
    lean(a, 0);
    a.reset(m, 9);
    run(a, 300);
    const int sand = m == MODE_BEACH ? (int)lroundf(a.n * BEACH_SAND) : a.n;
    a.finger = {true, 80.5f, 138.5f, 0.3f, -0.4f};
    for (int s = 0; s < 30; s++) {
      a.finger.x += 0.4f;
      a.step();
      for (int i = 0; i < a.n; i++) {
        const float dx = (cellOf(a, i) % G) + 0.5f - a.finger.x, dy = (cellOf(a, i) / G) + 0.5f - a.finger.y;
        assert(dx * dx + dy * dy > FINGER_R * FINGER_R);
      }
    }
    consistent(a, sand, a.n - sand);
    a.finger.on = false;
    a.step();
    for (int c = 0; c < G * G; c++) assert(a.occ[c] != FINGER);   // lifted: its cells are free again
  }
  puts("finger: its disc is cleared and nothing is lost");
}

// Sand sinks through water, and slides under it, and bubbles keep rising: Beach poured with gravity to the left heaps its sand on the left,
// water on it; tipped to straight down, the sand has to end up under the water, not stand beside it as a wall.
static void sandSinks() {
  lean(a, -90);
  a.reset(MODE_BEACH, 6);
  lean(a, 0);
  run(a, 2500);   // ~15 cells apart by now, ~23 (fully layered) by 5000; without sliding under, water ends deeper
  double sand = 0, water = 0;
  int ns = 0, nw = 0, bubbles = 0;
  for (int i = 0; i < a.n; i++) {
    const float h = along(a, i, 0, 1);
    if (kindOf(a.g.look[i]) == SAND) { sand += h; ns++; } else { water += h; nw++; }
    bubbles += kindOf(a.g.look[i]) == BUBBLE;
  }
  printf("sink: mean depth of sand %.1f, of water %.1f cells, %d bubbles\n", sand / ns, water / nw, bubbles);
  assert(sand / ns > water / nw + 10);
  assert(bubbles > 20);   // still rising long after the pour: each popped one starts again deep in the water
  consistent(a, ns, nw);
}

static void shakeScatters() {
  lean(a, 0);
  a.reset(MODE_BEACH, 4);
  run(a, 200);
  const int sand = (int)lroundf(a.n * BEACH_SAND);
  a.shake();
  run(a, 60);
  consistent(a, sand, a.n - sand);
  puts("shake: grains scatter, none lost");
}

static void orbitsStayOnGlass() {
  lean(a, 30, 0.5f);
  a.reset(MODE_ORBITS, 8);
  a.finger = {true, 100, 60, 0, 0};
  for (int s = 0; s < 600; s++) {
    if (s == 300) { a.finger.on = false; a.shake(); }
    a.step();
    for (int i = 0; i < a.n; i++) {
      const float dx = a.sky.body[i].x - 240, dy = a.sky.body[i].y - 240;
      assert(dx * dx + dy * dy <= 232.5f * 232.5f && a.sky.body[i].vx == a.sky.body[i].vx);
    }
  }
  puts("orbits: every body stays on the glass");
}

static void replays() {
  for (Jar* j : {&a, &b}) {
    lean(*j, 35);
    j->reset(MODE_BEACH, 21);
    j->finger = {true, 70, 120, 1, 0};
    run(*j, 50);
    j->finger.on = false;
    j->shake();
    run(*j, 50);
  }
  assert(!memcmp(a.g.at, b.g.at, sizeof a.g.at) && !memcmp(a.occ, b.occ, sizeof a.cells) && !memcmp(a.g.look, b.g.look, sizeof a.g.look));
  puts("replay: the same inputs make the same jar");
}

// The jar after a fixed script, as one number per mode. A change that is meant to keep the physics (how the grains are
// laid out in memory, a faster loop) must keep these; a change to the rules changes them on purpose: put the printed
// values here and say why in the commit. Only exact float steps are in it: the tilt is set without sin or cos.
static void sameAsEver() {
  const uint32_t want[] = {0x4a6d2f4eu, 0x6de8263du, 0x5d268289u};   // sand, rainbow, beach
  int k = 0, bad = 0;
  for (Mode m : {MODE_SAND, MODE_RAINBOW, MODE_BEACH}) {
    a.tiltX = 0.5f; a.tiltY = 0.8f; a.finger.on = false;
    a.reset(m, 21);
    for (int s = 0; s < 300; s++) {
      const int t = s % 120;
      a.tiltX = ((t < 60 ? t : 120 - t) - 30.5f) * (1.0f / 64); a.tiltY = 0.8f;   // to and fro, never level
      a.finger = {s % 100 > 60, 40.0f + s % 70, 110, 1, 0.5f};
      if (s % 90 == 45) a.shake();
      a.step();
    }
    uint32_t h = 2166136261u;
    auto mix = [&h](uint32_t v) { h = (h ^ v) * 16777619u; };
    for (int i = 0; i < a.n; i++) { mix(a.g.at[i].x); mix(a.g.at[i].y); mix((uint16_t)a.g.v[i].vx); mix((uint16_t)a.g.v[i].vy); mix(a.g.look[i]); }
    for (int c = 0; c < G * G; c++) mix((uint16_t)a.occ[c]);
    if (h != want[k]) fprintf(stderr, "sameAsEver: mode %d is 0x%08x\n", m, (unsigned)h);
    bad += h != want[k++];
  }
  assert(!bad);
  a.finger.on = false;
  puts("pinned: a fixed script leaves the same jar as ever");
}

// The renderer writes a cell only when it differs from what that panel buffer already holds (the buffers alternate,
// each two frames behind). After frames of flowing sand and water, a moving finger, a shake and a button held down,
// the buffer on the glass must equal a full redraw of the same state into a fresh buffer, pixel for pixel.
static sandjar::Game game;
static uint16_t panel[3][gfx565::W * gfx565::H];   // the panel's two buffers, and a fresh one for the full redraw
static void matchesFullRedraw(int shown) {   // shown: the buffer the last frame drew into
  for (uint16_t& p : panel[2]) p = 0xF81F;   // magenta: a pixel the full redraw forgets shows up
  gfx565::target(panel[2]);
  game.render();
  int differ = 0;
  for (int k = 0; k < gfx565::W * gfx565::H; k++) differ += panel[shown][k] != panel[2][k];
  assert(differ == 0);
}
// Frame f of 90-frame rounds: a finger sweeps the jar and lifts; then one holds home and slides off it (no tap). The
// first round upright, the second tilting to and fro, the third shaken and turned nearly upside down: grains flow under
// both buttons.
static Input frameInput(InputTracker& touch, int f, uint32_t ms) {
  const int t = f % 90, round = f / 90;
  const bool down = (t >= 10 && t < 50) || (t >= 52 && t < 70);
  Input in = t < 50 ? touch.step(down, 30 + 2 * t, 120 - t / 2, ms) : touch.step(down, 80, t < 60 ? 12 : 40, ms);
  const float deg = round == 0 ? 0 : round == 1 ? 50.0f * sinf(f * 0.07f) : 160;
  in.gx = (int16_t)(1000 * sinf(deg * 3.14159265f / 180)); in.gy = (int16_t)(1000 * cosf(deg * 3.14159265f / 180)); in.gz = 0;
  if (round == 2 && t < 4) { in.gx = t & 1 ? 1800 : -1800; in.gz = 900; }
  return in;
}
static void incrementalIsFull() {
  for (uint16_t* p : {panel[0], panel[1]}) for (int k = 0; k < gfx565::W * gfx565::H; k++) p[k] = 0xF81F;
  uint32_t ms = 1000;
  AppEnter e{}; e.ms = ms; e.teach = &taught;
  game.enter(e);
  InputTracker touch;
  for (const char* mode : {"beach", "sand", "rainbow", "orbits"}) {
    game.debugCmd(mode);
    for (int f = 0; f < 270; f++) {
      ms += 34;   // the board's two vsyncs: two physics steps a frame
      game.update(ms / 1000, ms, frameInput(touch, f, ms));
      gfx565::target(panel[f & 1]);
      game.render();
      if (f % 90 == 58 || f % 90 == 89) matchesFullRedraw(f & 1);   // home held down, and a while after
    }
  }
  puts("render: drawing only what changed shows what a full redraw does");
}

// The grid's internal RAM (fastmem.h) goes back on leave() and when the screen goes dark (a wireless update may need
// it), and is borrowed again once lit: the jar must come back cell for cell each time, so a full redraw equals one from
// before, and the jar keeps flowing while its grid is home in the Jar.
static uint16_t before[gfx565::W * gfx565::H];
static void sameAsBefore() {
  gfx565::target(panel[2]);
  game.render();
  assert(!memcmp(before, panel[2], sizeof before));
}
static void loansComeHome() {
  uint32_t ms = 1000;
  AppEnter e{}; e.ms = ms; e.teach = &taught;
  game.enter(e);
  game.debugCmd("beach");
  InputTracker touch;
  auto play = [&](int frames) { for (int f = 0; f < frames; f++) { ms += 34; game.update(ms / 1000, ms, frameInput(touch, f, ms)); } };
  play(90);
  assert(game.fast());
  gfx565::target(before);
  game.render();
  game.leave();
  assert(!game.fast());
  e.ms = ms;
  game.enter(e);
  sameAsBefore();
  play(1);
  assert(game.fast());
  gfx565::target(before);
  game.render();
  fastmem::setDark(true);   // recalled: home, and nothing lent while dark
  assert(!game.fast());
  sameAsBefore();
  const uint32_t steps = game.steps();
  play(30);
  assert(!game.fast() && game.steps() > steps);
  fastmem::setDark(false);
  play(1);
  assert(game.fast());
  game.leave();
  puts("loans: the jar comes back cell for cell after leave() and the dark");
}

// A late frame (the physics cost more than a frame) takes the jar to one step a frame for SLOW_MS, then back to two:
// two steps on a late frame would only make the next one late too.
static void lateFramesSlowDown() {
  uint32_t ms = 1000;
  AppEnter e{}; e.ms = ms; e.teach = &taught;
  game.enter(e);
  game.debugCmd("sand");
  InputTracker touch;
  auto frame = [&](uint32_t dt) {
    const uint32_t before = game.steps();
    ms += dt;
    Input in = touch.step(false, 0, 0, ms); in.gy = 1000;
    game.update(ms / 1000, ms, in);
    return game.steps() - before;
  };
  for (int f = 0; f < 5; f++) assert(frame(34) == 2);
  assert(frame(60) == 1);
  for (uint32_t t = 34; t < SLOW_MS; t += 34) assert(frame(34) == 1);
  assert(frame(34) == 2);
  assert(frame(5000) == 1);   // a stall (a screenshot on the board) is a late frame too, and never a burst of steps
  puts("pacing: a late frame means one step a frame for a while, then two");
}

// The how-to card: while due, the jar opens under its line for CARD_MS (or until a tip) with no tap, the mode button
// asleep under it; then the jar, learned. Not due: the jar at once.
struct Due final : Teach { bool on = true; bool due() const override { return on; } void done() override { on = false; } };
static void cardFirst() {
  Due due;
  uint32_t ms = 1000;
  AppEnter e{}; e.ms = ms; e.teach = &due;
  game.enter(e);
  InputTracker touch;
  auto frame = [&](int gx, int gy, bool down, int x, int y) {
    ms += 34;
    Input in = touch.step(down, x, y, ms); in.gx = (int16_t)gx; in.gy = (int16_t)gy; in.gz = 0;
    game.update(ms / 1000, ms, in);
  };
  frame(0, 1000, false, 0, 0);
  assert(game.carding() && !strcmp(game.screenName(), "sandjar_card"));
  frame(0, 1000, true, 67, 129); frame(0, 1000, false, 67, 129);   // a tap where the mode button sits: nothing
  while (ms < 1000 + CARD_MS - 100) frame(0, 1000, false, 0, 0);
  assert(game.carding() && due.on);
  while (ms < 1000 + CARD_MS + 40) frame(0, 1000, false, 0, 0);
  assert(!game.carding() && !due.on && !strcmp(game.screenName(), "sandjar_jar"));
  e.ms = ms; game.enter(e);   // learned: the jar at once
  assert(!game.carding());
  due.on = true; e.ms = ms; game.enter(e);
  frame(0, 1000, false, 0, 0);
  for (int f = 0; f < 10; f++) frame(500, 866, false, 0, 0);   // a tip from how it was held starts it sooner
  assert(!game.carding() && !due.on);
  game.debugCmd("sand");
  puts("card: the line over the jar for two seconds or a tip, once, then the jar");
}

// The mode button: four 24x22 boxes 2 px apart inside the glass; a tap anywhere on it, corners and gaps included,
// pours the mode of the dot nearest it, and never puts a finger in the sand.
static void modeDots() {
  uint32_t ms = 1000;
  AppEnter e{}; e.ms = ms; e.teach = &taught;
  game.enter(e);
  InputTracker touch;
  auto frame = [&](bool down, int x, int y) { ms += 34; game.update(ms / 1000, ms, touch.step(down, x, y, ms)); };
  for (int f = 0; f < 30; f++) frame(false, 0, 0);   // past the fresh-page pause
  for (int m = 0; m < MODE_COUNT; m++) {
    const int x0 = 29 + 26 * m;
    for (int x : {m ? x0 - 1 : x0, x0 + 12, m < MODE_COUNT - 1 ? x0 + 24 : x0 + 23}) {
      for (int y : {118, 139}) {
        assert(hypotf(fabsf(x + 0.5f - 80) + 0.5f, fabsf(y + 0.5f - 80) + 0.5f) <= 80);
        game.debugCmd(m ? "sand" : "orbits");
        frame(true, x, y);
        assert(!game.jar().finger.on);
        frame(false, x, y);
        assert(game.jar().mode == m);
        for (int f = 0; f < 5; f++) frame(false, 0, 0);
      }
    }
  }
  game.debugCmd("sand");
  puts("dots: each mode's 24x22 box picks it, edges and gaps included");
}

int main() {
  filled();
  restsAtZeroG();
  waterLevels();
  neverClimbs();
  sleepersHaveNoRoom();
  rollsAt45();
  fingerClears();
  sandSinks();
  shakeScatters();
  orbitsStayOnGlass();
  replays();
  sameAsEver();
  incrementalIsFull();
  loansComeHome();
  lateFramesSlowDown();
  cardFirst();
  modeDots();
  puts("test_sand_jar: all passed");
  return 0;
}
