// Tangle: the rules (crashes, the hop, the self grace, the closing wall, determinism, round length with four bots),
// the tilt steering from both grips through os/steer.h (signs, dead zone, saturation, pitch ignored), recorded IMU
// traces through the whole game (a still hand on a noisy sensor, spikes, slow drift, a fast flick), a bot that plays by
// tilting the board through the same input path as a player (winnable, not twitchy), the app's flow, and every
// incrementally drawn frame equal to a full repaint.
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include "games/tangle/controls.h"
#include "games/tangle/game.h"
#include "games/tangle/render.h"
#include "gfx565.h"
#include "host/chaos_imu.h"
#include "host/grip.h"

using namespace tangle;
using grip::rolled;
static int checks = 0;
static const bool TRACE = getenv("TRACE") != nullptr;   // per-frame bot log
static const bool SOLO[MAX_PLAYERS] = {true, false, false, false};
static const bool BOTS[MAX_PLAYERS] = {};
static const bool NONE[MAX_PLAYERS] = {};

static tilt::Grav tipped(float right, float down, tilt::Grav n) {   // hand: right edge down, bottom edge down, degrees
  const float d = 3.14159265f / 180;
  return grip::gravityFor((int)lroundf(1000 * sinf(right * d)), (int)lroundf(1000 * sinf(down * d)), n);
}
static float angleTo(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }

// ---- rules ----
static void drive(Round& r, float s, int steps, bool hop = false) {   // every human steers s
  for (int i = 0; i < steps && r.p[0].alive; i++) {
    const float st[MAX_PLAYERS] = {s, s, s, s};
    const bool h[MAX_PLAYERS] = {hop && i == 0};
    step(r, st, h);
  }
}
// Player 0 at `me`, and one other human (so the round runs) at `other`; the rest out.
struct Spot { float x, y, a; };
static void two(Round& r, Spot me, Spot other) {
  start(r, 7, SOLO);
  memset(r.own, -1, sizeof r.own);
  for (int i = 0; i < MAX_PLAYERS; i++) {
    Player& p = r.p[i];
    p = {};
    p.cell = -1; p.nextGapMs = 1000000; p.alive = i < 2;
  }
  r.p[0].x = me.x; r.p[0].y = me.y; r.p[0].a = me.a;
  r.p[1].x = other.x; r.p[1].y = other.y; r.p[1].a = other.a;
}
static void rules() {
  Round r;
  // Straight at the wall: it stops the head at its radius, less half a trail.
  two(r, {CX + 150, CY, 0}, {CX - 150, CY, -1.5708f});
  drive(r, 0, 200);
  CHECK(!r.p[0].alive && r.p[1].alive && r.winner == 1);
  CHECK(r.p[0].x > CX + ARENA_R - TRAIL_HALF - 2 && r.p[0].x < CX + ARENA_R + 1);
  // A line across its path stops it; with a hop, it sails over.
  for (bool hop : {false, true}) {
    two(r, {100, 240, 0}, {240, 400, 0});
    for (int y = 200; y < 280; y += CELL) { const int c = (y / CELL) * GRID + 160 / CELL; r.own[c] = 3; r.at[c] = 0; }
    r.ms = 5000;
    drive(r, 0, 35);   // 43 px: up to x 143, a hop (26 px) from the line
    CHECK(r.p[0].alive);
    drive(r, 0, 40, hop);
    CHECK(r.p[0].alive == hop);
    if (hop) CHECK(r.p[0].hopped && r.p[0].x > 160);
  }
  // Its own newest trail never stops it, even in the tightest circle; its own old trail does.
  two(r, {CX, CY + 60, 0}, {CX, CY - 80, 0});
  drive(r, 1, 50);
  CHECK(r.p[0].alive);   // 1 s of a full turn is less than one circle (2.4 s)
  drive(r, 1, 150);
  CHECK(!r.p[0].alive);  // it came round onto its own line
  // Holes: a trail has gaps that a head can slip through.
  start(r, 3, BOTS);
  int gaps = 0;
  for (int i = 0; i < 400 && !over(r); i++) {
    step(r, nullptr, nullptr);
    gaps += r.p[0].gapMs == GAP_MS - STEP_MS;
  }
  CHECK(gaps >= 1);
  // The wall closes from WALL_AT_MS.
  start(r, 3, BOTS);
  CHECK(wall(r) == ARENA_R);
  r.ms = WALL_AT_MS + (WALL_END_MS - WALL_AT_MS) / 2;
  CHECK(fabsf(wall(r) - (ARENA_R + WALL_MIN) / 2) < 0.5f);
  r.ms = WALL_END_MS + 9000;
  CHECK(wall(r) == WALL_MIN);
}
// The same seed and inputs make the same round.
static void deterministic() {
  Round a, b;
  start(a, 42, BOTS); start(b, 42, BOTS);
  while (!over(a)) { step(a, nullptr, nullptr); step(b, nullptr, nullptr); }
  CHECK(over(b) && a.ms == b.ms && a.winner == b.winner && !memcmp(a.own, b.own, sizeof a.own));
}
// Four bots: every round ends, none stalls past the wall's end, and the rounds are short enough for a quick match.
static void roundLength() {
  std::vector<uint32_t> ms;
  int wins[MAX_PLAYERS + 1] = {};
  for (uint32_t seed = 1; seed <= 300; seed++) {
    Round r;
    start(r, seed, BOTS);
    while (!over(r)) step(r, nullptr, nullptr);
    CHECK(r.ms <= WALL_END_MS + 10000);
    ms.push_back(r.ms);
    wins[r.winner + 1]++;
  }
  std::sort(ms.begin(), ms.end());
  printf("  four bots: round median %.1f s, 90%% %.1f s; no winner %d of 300\n", ms[150] / 1000.0, ms[270] / 1000.0, wins[0]);
  CHECK(ms[150] > 6000 && ms[150] < 25000);
  for (int i = 1; i <= MAX_PLAYERS; i++) CHECK(wins[i] > 40);   // no seat is favoured
}

// ---- steering ----
static void steering() {
  for (tilt::Grav n : {grip::UPRIGHT, tilt::Grav{200, 900, -380}, tilt::Grav{-250, 900, 350}}) {   // wheels
    CHECK(steer::grip(n) == steer::WHEEL);
    CHECK(controls::steerOf(n, n, 0) == 0);
    CHECK(controls::steerOf(rolled(2, n), n, 0) == 0);                       // the dead zone
    CHECK(controls::steerOf(rolled(8, n), n, 0) > 0.05f && controls::steerOf(rolled(8, n), n, 0) < 0.35f);   // fine
    CHECK(controls::steerOf(rolled(-8, n), n, 0) < -0.05f);
    CHECK(controls::steerOf(rolled(STEER_FULL_DEG + 1, n), n, 0) == 1);
    CHECK(controls::steerOf(rolled(-70, n), n, 0) == -1);
    float last = 0;   // steady: more turn never steers less
    for (float d = 0; d < 40; d += 0.5f) { const float s = controls::steerOf(rolled(d, n), n, 0); CHECK(s >= last); last = s; }
  }
  CHECK(controls::steerOf({0, 0, -1000}, grip::UPRIGHT, 0) == 0);   // a wheel laid flat steers nothing
  // Leaned back 45 degrees is a wheel's grip (os/steer.h), and tipping its right edge down still turns right.
  CHECK(steer::grip(grip::LEANED) == steer::WHEEL && controls::steerOf(tipped(15, 0, grip::LEANED), grip::LEANED, 0) > 0.2f);
  // Hands: the trail goes the way the board is tipped, on the screen. Heading up the screen (north):
  const float N = -3.14159265f / 2, S = -N;
  for (tilt::Grav n : {grip::FLAT, tilt::Grav{0, 500, -866}, tilt::Grav{150, 400, -900}}) {
    CHECK(steer::grip(n) == steer::HAND);
    CHECK(controls::steerOf(n, n, N) == 0);
    CHECK(controls::steerOf(tipped(1.5f, 0, n), n, N) == 0);           // the dead zone
    CHECK(controls::steerOf(tipped(10, 0, n), n, N) > 0.1f);          // right edge down: round to the right
    CHECK(controls::steerOf(tipped(-10, 0, n), n, N) < -0.1f);
    CHECK(controls::steerOf(tipped(30, 0, n), n, N) == 1);
    CHECK(fabsf(controls::steerOf(tipped(0, -30, n), n, N)) < 0.05f);          // tipped the way it goes: straight
    CHECK(fabsf(controls::steerOf(tipped(0, 30, n), n, N)) == 1);     // tipped behind: it turns round
    CHECK(controls::steerOf(tipped(30, 0, n), n, S) == -1);           // coming down the screen, right is its left
    CHECK(controls::steerOf(tipped(-30, 0, n), n, S) == 1);
    const float near = controls::steerOf(tipped(5, -30, n), n, N);   // nearly the way it goes: a gentle turn
    CHECK(near > 0 && near < 0.5f);
  }
}

// ---- the whole game, through Input ----
struct Session {
  Game game;
  InputTracker finger;
  uint32_t ms = 1000;
  tilt::Grav g = grip::FLAT;
  chaos::ImuStats st{};
  chaos::Sensor* sensor = nullptr;
  explicit Session(bool demo = true) {
    AppEnter e = {nullptr, nullptr, nullptr, 0, 1790000000u, ms, false};
    e.demo = demo;
    game.enter(e);
  }
  void frame(bool down = false, int x = 80, int y = 80, uint32_t dt = 16) {
    ms += dt;
    Input in = finger.step(down, x, y, ms);
    const tilt::Grav s = sensor ? sensor->read(g, ms) : g;
    in.gx = (int16_t)s.x; in.gy = (int16_t)s.y; in.gz = (int16_t)s.z;
    game.update(1790000000u + ms / 1000, ms, in);
  }
  void wait(uint32_t t) { for (uint32_t e = 0; e < t; e += 16) frame(); }
  void tap(int x, int y) { frame(true, x, y); frame(true, x, y); frame(false, x, y); }
  bool on(const char* s) const { return !strcmp(game.screenName(), s); }
  void toPlay() { for (int i = 0; i < 400 && !on("tangle_play"); i++) frame(); }
  const Player& you() const { return game.round().p[0]; }
};
static const chaos::Imu& room(const char* name) { return chaos::IMUS[chaos::room(chaos::IMUS, name)]; }

// A still hand on a noisy sensor, held like a wheel and in the hands: the trail runs straight.
static void stillHand() {
  for (const char* rn : {"clean", "table", "hand", "drift"})
    for (tilt::Grav hold : {grip::UPRIGHT, tilt::Grav{120, 950, -280}, grip::FLAT, grip::LEANED}) {
      Session s;
      chaos::Sensor sensor(room(rn), 11, s.st);
      s.sensor = &sensor; s.g = hold;
      s.toPlay();
      CHECK(s.on("tangle_play"));
      const float a0 = s.you().a;
      int moved = 0;
      for (int i = 0; i < 60 && s.you().alive; i++) { s.frame(); moved += s.game.steering() != 0; }
      if (moved || fabsf(angleTo(s.you().a - a0)) > 0.02f)
        printf("  still %s %d,%d,%d: steered %d frames, heading moved %.3f\n", rn, hold.x, hold.y, hold.z, moved, angleTo(s.you().a - a0));
      CHECK(moved == 0);
    }
}
// Spikes: one bad reading every few frames turns nothing (the median); a bump is held off by the filter.
static void spikes() {
  Session s;
  s.g = grip::UPRIGHT;
  s.toPlay();
  float most = 0;
  for (int i = 0; i < 90 && s.you().alive; i++) {
    tilt::Grav seen = s.g;
    if (i % 7 == 3) seen.x += (i % 2 ? 3000 : -2500);   // one axis thrown, one frame
    s.ms += 16;
    Input in = s.finger.step(false, 80, 80, s.ms);
    in.gx = (int16_t)seen.x; in.gy = (int16_t)seen.y; in.gz = (int16_t)seen.z;
    s.game.update(0, s.ms, in);
    most = fmaxf(most, fabsf(s.game.steering()));
  }
  CHECK(most == 0);
}
// Slow drift of the hand over a round (2 degrees a second, a tired arm): it steers smoothly, no jumps.
static void slowTilt() {
  Session s;
  s.g = grip::UPRIGHT;
  s.toPlay();
  float last = 0, jump = 0;
  for (int i = 1; i < 120 && s.you().alive; i++) {
    s.g = rolled(i * 16 * 0.002f * 10, grip::UPRIGHT);   // up to 3.8 degrees in 2 s, then on to the curve
    s.frame();
    jump = fmaxf(jump, fabsf(s.game.steering() - last));
    last = s.game.steering();
  }
  CHECK(jump < 0.05f);
}
// A fast flick to 30 degrees and back within 150 ms: the turn follows within a frame or two and stops when the board
// is back, with no swing the other way.
static void flick() {
  for (bool wheel : {true, false}) {
    Session s;
    const tilt::Grav n = wheel ? grip::UPRIGHT : grip::FLAT;
    s.g = n;
    s.toPlay();
    s.wait(200);
    int lag = -1, after = 0;
    float other = 0;
    for (int i = 0; i < 40; i++) {
      const bool out = i >= 2 && i < 11;   // 9 frames, 144 ms
      const float right = s.game.round().p[0].a + 1.5708f;   // the hand: tipped off to the right of the nose
      s.g = out ? (wheel ? rolled(30, n) : tipped(30 * cosf(right), 30 * sinf(right), n)) : n;
      s.frame();
      if (out && lag < 0 && s.game.steering() > 0.5f) lag = i - 2;
      if (i >= 11 && s.game.steering() != 0) after++;
      other = fminf(other, s.game.steering());
    }
    printf("  flick (%s): turn within %d frames, %d frames of turn after the board came back\n", wheel ? "wheel" : "hand", lag, after);
    CHECK(lag >= 0 && lag <= 4);
    fflush(stdout);
    CHECK(after <= 6);   // under 100 ms
    CHECK(other == 0);   // never the other way
  }
}

// ---- a player who steers by tilting ----
// Plays one match as a person would: the rules' bot decides where to go, a hand with a reaction time and a smooth
// wrist moves the board there, and the game reads the board through the sensor. Returns rounds won of rounds played.
struct TiltBot {
  float reactMs = 140, wristMs = 120;   // a person's lag and how fast a wrist settles
  float maxDeg = STEER_FULL_DEG + 6;    // they overshoot full a little
  bool wheel = true;
  int won = 0, played = 0, flips = 0;
  uint32_t playMs = 0;
};
// The rules' bot's choice for player 0, without its noise, made for where the head will be once the hand has moved
// (a person plans ahead of their own lag).
static float wanted(const Round& r, float leadMs, float* heading = nullptr) {
  Player p = r.p[0];
  for (float t = 0; t < leadMs; t += STEP_MS) { p.a += p.steer * TURN * DT; p.x += cosf(p.a) * SPEED * DT; p.y += sinf(p.a) * SPEED * DT; }
  static const float WAYS[7] = {-1, -0.6f, -0.25f, 0, 0.25f, 0.6f, 1};
  float best = -1, pick = 0;
  for (float s : WAYS) {
    float x = p.x, y = p.y, a = p.a, d = 0;
    for (; d < BOT_LOOK; d += BOT_STEP) {
      a += s * TURN * BOT_STEP / SPEED; x += cosf(a) * BOT_STEP; y += sinf(a) * BOT_STEP;
      if (blocked(r, x, y, 0)) break;
    }
    const float score = d + (fabsf(s - p.steer) < 0.2f ? 6 : 0);
    if (score > best) { best = score; pick = s; }
  }
  if (heading) {   // the hand points where that way leads, a little ahead
    float x = p.x, y = p.y, a = p.a;
    for (float d = 0; d < 40; d += BOT_STEP) { a += pick * TURN * BOT_STEP / SPEED; x += cosf(a) * BOT_STEP; y += sinf(a) * BOT_STEP; }
    *heading = atan2f(y - p.y, x - p.x);
  }
  return pick;
}
static float degreesFor(float s) {   // the inverse of the curve: how far to tilt for a steer
  if (s == 0) return 0;
  float lo = STEER_DEAD_DEG, hi = STEER_FULL_DEG;
  for (int i = 0; i < 30; i++) { const float m = (lo + hi) / 2; (steer::curve(m, STEER_DEAD_DEG, STEER_FULL_DEG, STEER_EXPO) < fabsf(s) ? lo : hi) = m; }
  return copysignf((lo + hi) / 2 + 0.3f, s);
}
// The person's hands: what they decided, delayed by the reaction time, reached by a wrist that settles smoothly.
struct Wrist {
  std::vector<float> plan = std::vector<float>(64, 0), way = std::vector<float>(64, 0);
  float deg = 0, tx = 0, ty = 0;   // the wheel's turn; the hand's tip (degrees)
  tilt::Grav move(const TiltBot& b, uint32_t k, bool playing, const Round& r, tilt::Grav n) {
    float heading = 0;
    plan[k % plan.size()] = playing ? wanted(r, b.reactMs + b.wristMs, &heading) : 0;
    way[k % way.size()] = heading;   // the hand: tip the way to go, fully
    const uint32_t delay = (uint32_t)(b.reactMs / 16);
    const float aim = playing ? std::clamp(degreesFor(plan[(k - delay) % plan.size()]), -b.maxDeg, b.maxDeg) : 0;
    const float w = 16 / (b.wristMs + 16), to = way[(k - delay) % way.size()], tip = playing ? b.maxDeg : 0;
    deg += (aim - deg) * w;
    tx += (tip * cosf(to) - tx) * w; ty += (tip * sinf(to) - ty) * w;
    return b.wheel ? rolled(deg, n) : tipped(tx, ty, n);
  }
};
static void playMatch(TiltBot& b, uint64_t seed) {
  Session s;
  chaos::Rng rng(seed);
  chaos::Sensor sensor(room("hand"), seed, s.st);
  s.sensor = &sensor;
  const tilt::Grav n = b.wheel ? rolled((float)rng.range(0, 20) - 10, {0, 940, -340}) : tipped(0, (float)rng.range(10, 40), grip::FLAT);
  s.g = n;
  Wrist hand;
  float lastSteer = 0;
  for (uint32_t k = 1; !s.on("tangle_win") && k <= 60 * 60 * 8; k++) {
    const Round& r = s.game.round();
    const bool playing = s.on("tangle_play") && r.p[0].alive;
    s.g = hand.move(b, k, playing, r, n);
    const bool hop = playing && !r.p[0].hopped && blocked(r, r.p[0].x + cosf(r.p[0].a) * 12, r.p[0].y + sinf(r.p[0].a) * 12, 0);
    s.frame(hop, 80, 120);
    if (TRACE && playing) printf("k=%u deg=%.1f steer=%.2f a=%.2f x=%.0f y=%.0f\n", k, hand.deg, s.game.steering(), r.p[0].a, r.p[0].x, r.p[0].y);
    if (!playing) continue;
    b.playMs += 16;
    const float st = s.game.steering();
    b.flips += (st > 0.3f && lastSteer < -0.3f) || (st < -0.3f && lastSteer > 0.3f);
    lastSteer = st;
  }
  CHECK(s.on("tangle_win"));
  int total = 0;
  for (int i = 0; i < MAX_PLAYERS; i++) total += s.game.score()[i];
  b.won += s.game.score()[0];
  b.played += total;
}
static void tiltBot() {
  for (bool wheel : {true, false}) {
    TiltBot b; b.wheel = wheel;
    if (getenv("REACT")) b.reactMs = (float)atof(getenv("REACT"));
    if (getenv("WRIST")) b.wristMs = (float)atof(getenv("WRIST"));
    for (uint64_t seed = 1; seed <= 12; seed++) playMatch(b, seed);
    const float share = (float)b.won / b.played, flipsPerMin = b.flips * 60000.0f / b.playMs;
    printf("  tilt bot (%s): won %d of %d rounds (%.0f%%), %.1f hard reversals a minute\n", wheel ? "wheel" : "hand", b.won,
           b.played, share * 100, flipsPerMin);
    fflush(stdout);
    CHECK(share > 0.15f);        // winnable through the board: a fair share is 25%
    CHECK(flipsPerMin < 40);     // not twitchy
  }
}

// ---- the app ----
static void flow() {
  Session s(false);
  CHECK(s.on("tangle_title"));
  s.wait(600);
  s.tap(paint::MAIN.x + 30, paint::MAIN.y + 12);
  CHECK(s.on("tangle_count"));
  s.wait(400);
  s.tap(80, 120);                     // a tap in the count does nothing
  CHECK(s.on("tangle_count"));
  s.wait(1400);
  CHECK(s.on("tangle_play"));
  CHECK(!s.you().hopped);
  s.wait(200);
  s.tap(80, 120);                     // a hop on the press
  CHECK(s.you().hopped || !s.you().alive);
  s.tap(paint::EXIT.x + 12, paint::EXIT.y + 12);   // a tap on home does not leave mid-race
  CHECK(!s.game.wantsHome());
  for (int i = 0; i < 50; i++) s.frame(true, paint::EXIT.x + 12, paint::EXIT.y + 12);
  CHECK(s.game.wantsHome());
  // A board that never holds still still starts the round.
  Session shaky;
  for (int i = 0; i < 400 && !shaky.on("tangle_play"); i++) { shaky.g = rolled(i % 2 ? 20 : -20, grip::UPRIGHT); shaky.frame(); }
  CHECK(shaky.on("tangle_play") && shaky.ms < 1000 + COUNT_MAX_MS + 200);
  // A whole match ends on the win page; Again starts another; home leaves with a tap there.
  Session m;
  m.game.debugCmd("win");
  for (int i = 0; i < 60 * 60 * 3 && !m.on("tangle_win"); i++) m.frame();
  CHECK(m.on("tangle_win"));
  m.wait(600);
  m.tap(paint::MAIN.x + 30, paint::MAIN.y + 12);
  CHECK(m.on("tangle_count") && m.game.score()[0] == 0);
  Session t(false);
  t.wait(600);
  t.tap(paint::EXIT.x + 12, paint::EXIT.y + 12);
  CHECK(t.game.wantsHome());
  CHECK(t.game.minAge() == 13 && !t.game.takeSave(nullptr, nullptr, true) && t.game.surface() == SURFACE_RGB565);
}

// Playtest findings: a wobble during the count is not straight ahead, a grip changed mid-round steers in the new
// grip, and a round pays a point for each player outlasted.
static void countAndGrip() {
  Session s(false);
  s.g = grip::UPRIGHT;
  s.wait(600);
  s.tap(paint::MAIN.x + 30, paint::MAIN.y + 12);
  for (uint32_t t = 0; t < 900; t += 16) { s.g = rolled((t / 300) % 2 ? 30 : -30, grip::UPRIGHT); s.frame(); }   // wobbles,
  s.g = rolled(30, grip::UPRIGHT); s.wait(500);                                                                  // pre-steers,
  s.g = grip::UPRIGHT;                                                                                           // then holds
  s.toPlay();
  s.wait(300);
  CHECK(s.on("tangle_play") && s.game.steering() == 0);
  s.g = grip::FLAT;   // laid flat mid-round and held: straight, then tipping steers
  s.wait(800);
  CHECK(s.game.stick().grip() == steer::HAND && s.game.steering() == 0);
  const float right = s.game.round().p[0].a + 1.5708f;   // the screen's way to the right of the nose
  s.g = tipped(20 * cosf(right), 20 * sinf(right), grip::FLAT);
  s.wait(100);
  CHECK(s.game.steering() > 0.5f);
  s.g = tipped(45 * cosf(right), 45 * sinf(right), grip::FLAT);   // a deep tip held is a steer, not a new grip
  s.wait(150);
  CHECK(s.game.stick().grip() == steer::HAND && s.game.steering() == 1);
  s.wait(800);   // held there, it turns round to that way and runs on along it
  CHECK(s.game.stick().grip() == steer::HAND && fabsf(angleTo(s.game.round().p[0].a - right)) < 0.3f);
}
// Out, a tap plays the rest of the round fast: it is over within 3.2 s.
static void skipWhenOut() {
  {
    Session o(false);
    o.g = grip::UPRIGHT;
    o.wait(600);
    o.tap(paint::MAIN.x + 30, paint::MAIN.y + 12);
    o.toPlay();
    o.wait(500);   // past the new page's touch gate
    o.game.debugCmd("out");
    o.frame();
    CHECK(o.on("tangle_play"));
    o.tap(80, 120);
    for (int t = 0; t < 3200 && !o.on("tangle_over"); t += 40) o.wait(40);   // the rest of any round at SKIP_FORWARD
    CHECK(o.on("tangle_over"));
  }
}
// Straight ahead keeps near level: a crooked hold of 15 degrees is taken as it is; a wheel wrenched to 30 or 45 at GO
// is steering, so level is straight and that tilt still held turns.
static void nearLevel() {
  for (float hold : {15.0f, 30.0f, 45.0f}) {
    controls::Stick k;
    k.arm();
    for (uint32_t t = 0; t < 600; t += 16) k.feed(rolled(hold, grip::UPRIGHT), t, 16);
    k.settle();
    for (uint32_t t = 600; t < 1200; t += 16) k.feed(hold < 20 ? rolled(hold, grip::UPRIGHT) : grip::UPRIGHT, t, 16);
    CHECK(k.steer(0) == 0);
    if (hold < 20) continue;
    for (uint32_t t = 1200; t < 1800; t += 16) k.feed(rolled(hold, grip::UPRIGHT), t, 16);
    CHECK(k.steer(0) == 1);
  }
}
// A hop that lands on a line dies there even when the landing step stays in the cell the hop ended over; and points.
static void landingAndPoints() {
  {
    Round h;
    two(h, {101, 101, 0}, {300, 300, 0});
    const float nx = 101 + SPEED * DT;
    const int c = (int)(101 / CELL) * GRID + (int)(nx / CELL);
    h.own[c] = 1; h.at[c] = 0;
    h.p[0].cell = c; h.p[0].airMs = STEP_MS; h.p[0].hopped = true;
    const float st[MAX_PLAYERS] = {};
    step(h, st, NONE);
    CHECK(!h.p[0].alive && h.own[c] == 1);
  }
  // Points: the last one left 3, the next 2, the first out 0; out together, nothing between them.
  Round r;
  start(r, 3, SOLO);
  r.p[1].alive = false; r.p[1].outMs = 100;
  r.p[2].alive = false; r.p[2].outMs = 500;
  r.p[3].alive = false; r.p[3].outMs = 500;
  CHECK(points(r, 0) == 3 && points(r, 2) == 1 && points(r, 3) == 1 && points(r, 1) == 0);
}

// ---- drawing ----
// Each frame drawn into the panel's two buffers by turns, repainting only what moved, equals a full repaint.
static void incremental() {
  std::vector<uint16_t> a(480 * 480), b(480 * 480), full(480 * 480);
  Session s;
  s.g = grip::UPRIGHT;
  int frames = 0, compared = 0;
  for (int i = 0; i < 2400 && !s.on("tangle_win"); i++) {
    s.g = rolled(18 * sinf(i * 0.03f), grip::UPRIGHT);
    s.frame(i % 300 == 150, 80, 120);
    if (i == 900) s.game.debugCmd("wall");
    gfx565::target(frames % 2 ? b.data() : a.data());
    s.game.render();
    frames++;
    if (i % 37 == 0) {
      paint::forget();
      gfx565::target(full.data());
      s.game.render();
      paint::forget();   // the buffers start over: render both again in step
      const std::vector<uint16_t>& last = frames % 2 ? a : b;
      size_t diff = 0;
      for (int p = 0; p < 480 * 480; p++) diff += gfx565::inCircle(p % 480, p / 480, 2) && last[p] != full[p];
      if (diff) printf("  frame %d (%s): %zu pixels differ from a full repaint\n", i, s.game.screenName(), diff);
      fflush(stdout);
      CHECK(diff == 0);
      compared++;
      gfx565::target(a.data()); s.game.render();
      gfx565::target(b.data()); s.game.render();
      frames = 0;
    }
  }
  CHECK(compared > 30);
  paint::release();
}

int main() {
  rules();
  deterministic();
  roundLength();
  steering();
  stillHand();
  spikes();
  slowTilt();
  flick();
  tiltBot();
  flow();
  countAndGrip();
  skipWhenOut();
  nearLevel();
  landingAndPoints();
  incremental();
  printf("test_tangle: all %d checks passed\n", checks);
  return 0;
}
