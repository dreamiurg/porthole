// Rimshot: its rules, and its tilt steering played by a modelled hand through the real input path (the chaos IMU's
// sensor, os/api/steer.h's filter, the game's mapping). The hand sees the game 150 ms late, moves like a wrist (a damped
// spring with a top speed) and trembles; it tilts toward where the ball will reach the rim. The same hand plays each
// steering scheme, so the numbers compare them; the chosen ones must catch well, sit still when the hand does and
// never overshoot a flick.
// Run: make test (`build/host/test_rimshot --feel` prints the comparison table)
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "games/rimshot/control.h"
#include "games/rimshot/game.h"
#include "games/rimshot/rules.h"
#include "host/chaos_imu.h"
#include "host/grip.h"

using namespace rimshot;
static int checks = 0;
static constexpr float RAD = PI_F / 180;

// ---------- rules ----------
static int ballsIn(const World& w) { int n = 0; for (const Ball& b : w.balls) n += b.active; return n; }
static const Ball* flying(const World& w) {
  for (const Ball& b : w.balls) if (b.active && !b.held) return &b;
  return nullptr;
}
// Where a ball will meet the paddle's ring, ignoring bricks: what a player watching it would guess.
static float exitAngle(const Ball& b) {
  const float R = RIM - PADDLE_T - BALL_R, s = hypotf(b.vx, b.vy);
  if (s < 1) return atan2f(b.y, b.x);
  const float dx = b.vx / s, dy = b.vy / s, p = b.x * dx + b.y * dy, q = b.x * b.x + b.y * b.y - R * R;
  const float t = -p + sqrtf(fmaxf(0, p * p - q));
  return atan2f(b.y + dy * t, b.x + dx * t);
}
static void track(World& w, float error = 0) {
  const Ball* b = flying(w);
  if (!b) return;
  const float limit = travel(w.wave);
  w.pa = HOME_ANGLE + std::clamp(wrap(exitAngle(*b) + error - HOME_ANGLE), -limit, limit);
}

static void waves() {
  World w;
  newGame(w, 7);
  CHECK(w.state == State::Play && w.lives == LIVES && w.wave == 1 && held(w));
  int rings = 0;
  for (int i = 0; i < w.nBricks; i++) rings = w.bricks[i].ring + 1 > rings ? w.bricks[i].ring + 1 : rings;
  CHECK(speed(w) == 150 && halfWidth(w) > 28 * RAD);
  CHECK(rings == 1 && w.nBricks == 8);
  for (int i = 0; i < w.nBricks; i++) CHECK(w.bricks[i].hp == 1);   // wave 1: nothing tough
  // A held ball goes by itself: no touch is needed to play.
  for (int i = 0; i < (int)(AUTO_LAUNCH_S / STEP_S) + 2; i++) step(w);
  CHECK(!held(w) && flying(w));
}
// A shot at the same spot can bounce safely in one wave and cost a life in the next.
// Aim well clear of the centred paddle. Verify both sides, including the top after the guard is gone.
static void rimShots() {
  for (int wave = 1; wave <= 5; wave++) {
    for (int side : {-1, 1}) {
      for (int deg : {50, 75, 105, 135, 165, 180}) {
        World w;
        newGame(w, 3);
        w.wave = wave;
        const float a = HOME_ANGLE + side * deg * RAD;
        Ball& b = w.balls[0];
        b = Ball{201 * cosf(a), 201 * sinf(a), 150 * cosf(a), 150 * sinf(a), false, true};
        for (int tick = 0; tick < 23; tick++) step(w);
        CHECK(w.catches == 0);
        if (deg > 30 + wave * 30) {
          CHECK(w.lives == LIVES && !b.held && b.x * b.vx + b.y * b.vy < 0);
          CHECK(fabsf(hypotf(b.vx, b.vy) - 150) < 0.01f);
        } else {
          CHECK(w.lives == LIVES - 1 && b.held);
        }
      }
    }
  }
}
static void wavesFaster() {
  World w;
  newGame(w, 7);
  launch(w);
  // A perfect paddle reaches the tougher outer ring without losing a life.
  float last = speed(w);
  for (int i = 0; i < 60 * 60 * 15 && w.wave < 4; i++) { track(w); step(w); }
  CHECK(w.wave >= 4 && w.lives == LIVES && w.waves >= 3 && w.score > 0 && speed(w) > last);
  int tough = 0;
  for (int i = 0; i < w.nBricks; i++) tough += w.bricks[i].hp == 2;
  CHECK(tough > 0);
}
// The last bricks never drag: a good paddle (a little off centre) clears the last three in seconds, every seed.
static void lastBricks() {
  float worst = 0;
  for (uint32_t seed = 1; seed <= 40; seed++) {
    World w; newGame(w, seed); launch(w);
    float t3 = -1;
    for (int i = 0; i < 60 * 600 && w.state == State::Play; i++) {
      track(w, 0.15f * sinf(i * 0.05f));
      step(w);
      if (t3 < 0 && alive(w) <= 3) t3 = w.t;
    }
    CHECK(w.state == State::Clear && t3 >= 0);
    worst = fmaxf(worst, w.t - t3);
  }
  CHECK(worst < 20);
}
// The grip: a board in the hands tipped 45 deg toward the player still plays hand-held; a wheel, even leaned back
// 25 deg, is a wheel.
static void grips() {
  Steering s;
  s.calibrate({0, 707, -707}); CHECK(s.grip() == steer::HAND && s.scheme() == POSITION);
  s.calibrate({0, 342, -940}); CHECK(s.grip() == steer::HAND);
  s.calibrate({0, 906, -423}); CHECK(s.grip() == steer::WHEEL && s.scheme() == POSITION);
  s.calibrate({0, 1000, 0}); CHECK(s.grip() == steer::WHEEL);
}
static void losing() {
  World w;
  newGame(w, 3);
  launch(w);
  int lost = 0;
  for (int i = 0; i < 60 * 120 && w.state != State::Over; i++) {   // the paddle always where the ball is not
    const Ball* b = flying(w);
    if (b) w.pa = wrap(exitAngle(*b) + PI_F);
    const uint8_t lives = w.lives;
    step(w);
    lost += w.lives < lives;
  }
  CHECK(w.state == State::Over && w.lives == 0 && lost == LIVES && w.lost == LIVES);
  const uint32_t score = w.score;
  for (int i = 0; i < 100; i++) step(w);   // over stays over, score kept
  CHECK(w.state == State::Over && w.score == score);
}
static void powers() {
  World w;
  newGame(w, 5);
  launch(w);
  for (int i = 0; i < 30; i++) step(w);
  w.drops[0] = Drop{w.pa, RIM - PADDLE_T + 1, WIDE, true};
  step(w);
  CHECK(w.wide > 0 && halfWidth(w) > HALF_DEG * RAD);
  w.drops[0] = Drop{w.pa, RIM - PADDLE_T + 1, MULTI, true};
  step(w);
  CHECK(ballsIn(w) == 2);
  const Ball* b = flying(w);
  const float s = hypotf(b->vx, b->vy);
  w.drops[0] = Drop{w.pa, RIM - PADDLE_T + 1, SLOWER, true};
  step(w);
  CHECK(fabsf(hypotf(flying(w)->vx, flying(w)->vy) - s * SLOW) < 1);
  w.drops[0] = Drop{wrap(w.pa + PI_F), RIM - PADDLE_T + 1, WIDE, true};   // a capsule the paddle misses is gone
  for (int i = 0; i < 60; i++) step(w);
  CHECK(!w.drops[0].active);
}
static void goldBehindGuard() {
  World w;
  newGame(w, 9);
  // Break a gold brick above the score. Park at the left end of the opening.
  w.bricks[5].gold = true;
  const float a = (w.bricks[5].a0 + w.bricks[5].a1) / 2;
  Ball& b = w.balls[0];
  b = Ball{33 * cosf(a), 33 * sinf(a), 150 * cosf(a), 150 * sinf(a), false, true};
  step(w);
  CHECK(w.drops[0].active && w.drops[0].r < 60);
  w.drops[0].kind = WIDE;
  w.pa = HOME_ANGLE + travel(1);
  b.held = true;
  for (int i = 0; i < 180 && !w.wide; i++) step(w);
  CHECK(w.wide > 0 && !w.drops[0].active);
}
static void scoring() {
  World w;
  newGame(w, 9);
  // Chains: each brick in a row without the paddle pays more, up to CHAIN_MAX times.
  for (int i = 0; i < w.nBricks; i++) w.bricks[i].alive = false;
  w.bricks[0].alive = true; w.bricks[0].gold = false; w.bricks[0].hp = 1;
  w.chain = 3;
  Ball& b = w.balls[0];
  const float ac = (w.bricks[0].a0 + w.bricks[0].a1) / 2, rm = (w.bricks[0].r0 + w.bricks[0].r1) / 2;
  b = Ball{cosf(ac) * (rm - 20), sinf(ac) * (rm - 20), cosf(ac) * 200, sinf(ac) * 200, false, true};
  for (int i = 0; i < 30 && w.state == State::Play; i++) step(w);
  CHECK(w.score == BRICK_POINTS * 4 + WAVE_BONUS + LIFE_BONUS * LIVES && w.state == State::Clear);
  for (int i = 0; i < (int)(CLEAR_S / STEP_S) + 2; i++) step(w);
  CHECK(w.state == State::Play && w.wave == 2 && held(w));
}
static void seeded() {   // the same seed and the same paddle play the same game
  World a, b;
  newGame(a, 11); newGame(b, 11);
  for (int i = 0; i < 60 * 40; i++) { track(a); track(b); step(a); step(b); }
  CHECK(a.score == b.score && a.wave == b.wave && alive(a) == alive(b));
  World attract;
  newGame(attract, 2, true);
  for (int i = 0; i < 60 * 30; i++) step(attract);   // the title's demo never ends and scores nothing
  CHECK(attract.state == State::Play && attract.score == 0 && attract.lives == LIVES);
}

// ---------- the hand ----------
// One player: a grip, how they hold it, and a wrist. The pose is degrees: for a hand (tip x, tip y), for a wheel
// (roll, unused). desired() decides from what the player saw REACT_MS ago.
struct Hand {
  steer::Grip grip;
  Scheme scheme;
  uint32_t reactMs = 150;
  float wn = 14, zeta = 0.8f, maxDegS = 400, tremor = 0.3f;   // a wrist: spring, damping, top speed, tremor (deg)
  float pose[2] = {0, 0}, vel[2] = {0, 0}, shake[2] = {0, 0};
};
static tilt::Grav neutralOf(steer::Grip g) { return g == steer::WHEEL ? grip::UPRIGHT : tilt::Grav{0, 342, -940}; }
static tilt::Grav gravityOf(const Hand& h) {
  if (h.grip == steer::WHEEL) {
    const float r = (h.pose[0] + h.shake[0]) * RAD;
    return {(int)lroundf(1000 * sinf(r)), (int)lroundf(1000 * cosf(r)), (int)lroundf(-20 * h.shake[1])};
  }
  const float x = (h.pose[0] + h.shake[0]) * RAD, y = (h.pose[1] + h.shake[1]) * RAD;
  return grip::gravityFor((int)lroundf(1000 * sinf(x)), (int)lroundf(1000 * sinf(y)), neutralOf(h.grip));
}
// What the player wants the board to do, from a ball and paddle seen late.
static void desired(const Hand& h, const Ball* b, float paSeen, float out[2]) {
  out[0] = out[1] = 0;
  if (!b) { if (h.grip == steer::HAND && h.scheme == POINT) return; out[0] = h.pose[0]; out[1] = h.pose[1]; return; }
  const float want = exitAngle(*b), err = wrap(want - paSeen);
  switch (h.scheme) {
    case POSITION: {
      const float gain = h.grip == steer::WHEEL ? FEEL.gain : FEEL.handGain;
      const float turn = -wrap(want - HOME_ANGLE) / RAD / gain;
      out[0] = turn + copysignf(FEEL.centre, turn);
      break;
    }
    case RATE: out[0] = fmaxf(-30, fminf(30, err / RAD * 0.5f)); break;
    default: {   // tip toward the ball's exit, more while the paddle is far
      const float m = fminf(25, 4 + fabsf(err) / RAD * 0.4f);
      out[0] = cosf(want) * m; out[1] = sinf(want) * m;
    }
  }
}
static void move(Hand& h, const float want[2], float dt, chaos::Rng& rng) {
  for (int i = 0; i < 2; i++) {
    const float acc = h.wn * h.wn * (want[i] - h.pose[i]) - 2 * h.zeta * h.wn * h.vel[i];
    h.vel[i] = fmaxf(-h.maxDegS, fminf(h.maxDegS, h.vel[i] + acc * dt));
    h.pose[i] += h.vel[i] * dt;
    h.shake[i] += ((float)chaos::gauss(rng, 1155) / 1155 * h.tremor - h.shake[i]) * 0.3f;   // ~5 Hz tremor
  }
}

struct Score { uint32_t catches = 0, lost = 0, waves = 0, points = 0; float catchRate() const { return catches + lost ? (float)catches / (catches + lost) : 0; } };
static const chaos::Imu& room(const char* name);
// Ten games, or 20 minutes of play, by a hand on the "hand" room's sensor.
static Score play(steer::Grip grip, Scheme scheme, uint32_t seed, const Feel& feel = FEEL) {
  constexpr int games = 10;
  constexpr float minutes = 20;
  Hand h{grip, scheme};
  chaos::ImuStats st;
  chaos::Sensor sensor(room("hand"), seed, st);
  chaos::Rng rng = chaos::stream(seed);
  Steering s;
  s.calibrate(neutralOf(grip));
  s.setScheme(scheme);
  World w;
  Score out;
  constexpr int LAG = 32;
  Ball seenBall[LAG]; bool seenAny[LAG] = {}; float seenPa[LAG] = {};
  uint32_t ms = 0, frame = 0;
  for (int g = 0; g < games && ms < minutes * 60000; g++) {
    w.pa = s.home();
    newGame(w, seed * 31 + g);
    while (w.state != State::Over && ms < minutes * 60000) {
      const int lag = (int)(h.reactMs / 16), at = frame % LAG, then = (frame + LAG - lag) % LAG;
      const Ball* b = flying(w);
      seenAny[at] = b; if (b) seenBall[at] = *b; seenPa[at] = w.pa;
      float want[2];
      desired(h, frame >= (uint32_t)lag && seenAny[then] ? &seenBall[then] : nullptr, seenPa[then], want);
      move(h, want, 0.016f, rng);
      s.setWave(w.wave);
      w.pa = s.update(sensor.read(gravityOf(h), ms), 16, w.pa, feel);
      const uint32_t lostBefore = w.lost;
      const Ball before = b ? *b : Ball{};
      step(w);
      if (getenv("TRACE") && w.lost > lostBefore)
        fprintf(stderr, "lost: ball at %.0f deg, paddle %.0f deg, pose %.1f %.1f want %.1f %.1f\n", atan2f(before.y, before.x) / RAD, w.pa / RAD, h.pose[0], h.pose[1], want[0], want[1]);
      ms += 16; frame++;
    }
    out.catches += w.catches; out.lost += w.lost; out.waves += w.waves; out.points += w.score;
  }
  return out;
}
static const chaos::Imu& room(const char* name) {
  for (const chaos::Imu& r : chaos::IMUS) if (!strcmp(r.name, name)) return r;
  return chaos::IMUS[0];
}

// Held still (tremor and the room's noise only) the paddle stays put: a still hand moves it under a degree.
static float stillDrift(steer::Grip grip, Scheme scheme, const chaos::Imu& r, uint32_t seed, float tipDeg) {
  Hand h{grip, scheme};
  h.pose[0] = tipDeg;
  chaos::ImuStats st;
  chaos::Sensor sensor(r, seed, st);
  chaos::Rng rng = chaos::stream(seed);
  Steering s;
  s.calibrate(neutralOf(grip));
  s.setScheme(scheme);
  const float none[2] = {h.pose[0], h.pose[1]};
  float pa = s.home(), lo = 9, hi = -9;
  for (int i = 0; i < 400; i++) {   // settle, then watch 10 s
    move(h, none, 0.016f, rng);
    pa = s.update(sensor.read(gravityOf(h), i * 16), 16, pa);
    if (i >= 100 && i < 100 + 625) { const float d = wrap(pa - s.home()); lo = fminf(lo, d); hi = fmaxf(hi, d); }
  }
  for (int i = 400; i < 100 + 625; i++) {
    move(h, none, 0.016f, rng);
    pa = s.update(sensor.read(gravityOf(h), i * 16), 16, pa);
    const float d = wrap(pa - s.home()); lo = fminf(lo, d); hi = fmaxf(hi, d);
  }
  return (hi - lo) / RAD;
}
static void stillHands(bool table) {
  for (const char* name : {"clean", "table", "hand", "drift", "spiky"})
    for (uint32_t seed = 1; seed <= 4; seed++) {
      if (table) fprintf(stderr, "still %-6s seed %u: hand %.2f deg, wheel %.2f deg\n", name, (unsigned)seed,
                        stillDrift(steer::HAND, POSITION, room(name), seed, 5), stillDrift(steer::WHEEL, POSITION, room(name), seed, 10));
      CHECK(stillDrift(steer::HAND, POSITION, room(name), seed, 0) < 1);
      CHECK(stillDrift(steer::HAND, POSITION, room(name), seed, 5) < 3);
      CHECK(stillDrift(steer::HAND, POINT, room(name), seed, 0) < 1);          // held level: nothing moves
      CHECK(stillDrift(steer::HAND, POINT, room(name), seed, 12) < 3);         // held tipped: steady where it went
      CHECK(stillDrift(steer::WHEEL, POSITION, room(name), seed, 10) < 3);   // a turned wheel: steady where it is
    }
}
// A flick: tipped hard toward the paddle's far side and held. The paddle gets there inside half a second and never
// passes it.
static void flick() {
  Steering s;
  s.calibrate(neutralOf(steer::HAND));
  s.setScheme(POINT);
  const tilt::Grav tipped = grip::gravityFor(-500, 0, neutralOf(steer::HAND));   // 30 degrees, left edge down
  float pa = 0.2f, beyond = 0;   // just below the right-hand side
  int ms = 0;
  for (; ms < 2000; ms += 16) {
    pa = s.update(tipped, 16, pa);
    beyond = fmaxf(beyond, fabsf(wrap(pa - PI_F)) < 0.5f && wrap(pa - PI_F) * wrap(0.2f - PI_F) < 0 ? fabsf(wrap(pa - PI_F)) : 0);
    if (fabsf(wrap(pa - PI_F)) < 3 * RAD) break;
  }
  fprintf(stderr, "flick: half a turn in %d ms\n", ms);
  CHECK(ms < 650 && beyond == 0);
  // In a wheel: a quick quarter turn lands the paddle and it stays.
  Steering wheel;
  wheel.calibrate(grip::UPRIGHT);
  wheel.setWave(2);
  float p = wheel.home();
  const tilt::Grav turned = {(int)lroundf(1000 * sinf(35 * RAD)), (int)lroundf(1000 * cosf(35 * RAD)), 0};
  for (int i = 0; i < 40; i++) p = wheel.update(turned, 16, p);
  CHECK(p > 0 && p < 26 * RAD);
}

// Move across the opening, including a reversal that would take a shorter path through
// the closed top. At either end the paddle covers the last exposed pixel.
static void sideToSide(tilt::Grav neutral, tilt::Grav right, tilt::Grav left) {
  for (int wave = 1; wave <= 5; wave++) {
    Steering s;
    s.calibrate(neutral);
    s.setWave(wave);
    World w;
    w.wave = wave;
    float pa = s.home();
    for (int dir : {1, -1}) {
      for (int i = 0; i < 65; i++) {
        const float next = s.update(dir == 1 ? right : left, 33, pa);
        CHECK(fabsf(wrap(next - s.home())) <= opening(wave));
        CHECK(fabsf(wrap(next - pa)) <= (wave <= 2 ? 7 : 13) * 0.0331f);
        pa = next;
      }
      CHECK(dir * wrap(s.home() - pa) + halfWidth(w) >= opening(wave));
    }
    for (int i = 0; i < 60; i++) pa = s.update(neutral, 33, pa);
    CHECK(fabsf(wrap(pa - s.home())) <= (s.grip() == steer::HAND ? FEEL.handHold : FEEL.hold) * RAD);
  }
}
static void positionControl() {
  sideToSide(grip::UPRIGHT, {906, 423, 0}, {-906, 423, 0});
  sideToSide({0, 0, -1000}, {600, 0, -800}, {-600, 0, -800});
  for (auto n : {grip::UPRIGHT, tilt::Grav{0, 0, -1000}}) {
    Steering s;
    s.calibrate(n);
    float pa = s.home();
    for (int i = 0; i < 100; i++) pa = s.update({0, 707, -707}, 33, pa);
    CHECK(pa == s.home());   // pitching the device alone does not steer
  }
}

// The modelled hand, every scheme, in an ordinary room: the chosen schemes catch most balls.
static void feel(bool table) {
  struct Row { const char* name; steer::Grip grip; Scheme scheme; };
  const Row rows[] = {{"hand POSITION", steer::HAND, POSITION}, {"hand RATE", steer::HAND, RATE},
                      {"wheel POSITION", steer::WHEEL, POSITION}, {"wheel RATE", steer::WHEEL, RATE}};
  float rate[4] = {};
  for (int i = 0; i < 4; i++) {
    Score total;
    for (uint32_t seed = 1; seed <= (table ? 64u : 16u); seed++) {
      const Score s = play(rows[i].grip, rows[i].scheme, seed);
      total.catches += s.catches; total.lost += s.lost; total.waves += s.waves; total.points += s.points;
    }
    rate[i] = total.catchRate();
    if (table) fprintf(stderr, "%-15s catches %5u  lost %3u  catch rate %.3f  waves %3u  points %7u\n", rows[i].name,
                      (unsigned)total.catches, (unsigned)total.lost, rate[i], (unsigned)total.waves, (unsigned)total.points);
  }
  CHECK(rate[0] >= 0.72f && rate[2] >= 0.72f);    // the chosen schemes
  CHECK(rate[0] >= rate[1] && rate[2] >= rate[3]);  // and better than rate control with the same hand
}

// --sweep: the hand POINT scheme's catch rate over a grid of its numbers, to pick them.
static void sweep() {
  for (float speed : {7.0f, 9.0f, 11.0f, 13.0f, 16.0f})
    for (float ease : {14.0f, 20.0f, 28.0f})
      for (float full : {14.0f, 18.0f, 22.0f}) {
        Feel f = FEEL; f.maxSpeed = speed; f.ease = ease; f.full = full;
        Score t;
        for (uint32_t seed = 1; seed <= 64; seed++) {
          const Score s = play(steer::HAND, POINT, seed, f);
          t.catches += s.catches; t.lost += s.lost;
        }
        printf("speed %4.1f ease %4.1f full %4.1f: catch rate %.3f\n", speed, ease, full, t.catchRate());
      }
}

// ---------- the app: the how-to card, the one way home ----------
struct Taught final : Teach {   // the shell's Teach, once the game was learned (or not)
  bool learned = true;
  int rounds = 0;
  bool due() const override { return !learned; }
  void done() override { ++rounds; learned = true; }
};
struct Visit {
  Game game;
  InputTracker finger;
  Taught teach;
  uint32_t ms = 1000;
  tilt::Grav g = {0, 342, -940};
  explicit Visit(bool learned) {
    teach.learned = learned;
    AppEnter e{}; e.ms = ms; e.teach = &teach;
    game.enter(e);
  }
  void frame(bool down = false, int x = 80, int y = 80) {
    ms += 20;
    Input in = finger.step(down, x, y, ms);
    in.gx = g.x; in.gy = g.y; in.gz = g.z;
    game.update(0, ms, in);
  }
  void wait(uint32_t d) { for (uint32_t t = 0; t < d; t += 20) frame(); }
  void tap(int x, int y) { frame(true, x, y); frame(false, x, y); }
  bool on(const char* s) const { return !strcmp(game.screenName(), s); }
};
static void howtoCard() {
  Visit first(false);   // first play: no title, the card; a still hold shows the lines, a turn starts the game
  CHECK(first.on("rimshot_hold"));
  first.wait(2000);
  CHECK(first.on("rimshot_hold"));
  first.g = grip::rolled(25, {0, 342, -940}); first.wait(300);
  CHECK(first.on("rimshot_play"));
  first.game.debugCmd("clear"); first.wait(200);
  CHECK(first.teach.rounds == 1);   // a first wave cleared is a finished round
  Visit later(true);    // learned: the title, then the card's ring alone starts it
  CHECK(later.on("rimshot_title"));
  later.wait(500); later.tap(80, 116); later.wait(100);
  CHECK(later.on("rimshot_hold"));
  later.wait(1600);
  CHECK(later.on("rimshot_play"));
  later.wait(600); later.tap(80, 12);   // in play a tap on the sign does not leave; a hold does
  CHECK(!later.game.wantsHome());
  for (int i = 0; i < 40; i++) later.frame(true, 80, 12);
  CHECK(later.game.wantsHome());
  Visit menu(true);     // on a page a tap leaves
  menu.wait(500); menu.tap(80, 12);
  CHECK(menu.game.wantsHome());
}

int main(int argc, char** argv) {
  if (argc > 1 && !strcmp(argv[1], "--sweep")) { sweep(); return 0; }
  const bool table = argc > 1 && !strcmp(argv[1], "--feel");
  waves(); wavesFaster(); lastBricks(); grips(); losing(); powers(); goldBehindGuard(); scoring(); seeded();
  rimShots(); positionControl(); stillHands(table); flick(); feel(table); howtoCard();
  printf("test_rimshot: %d checks passed\n", checks);
  return 0;
}
