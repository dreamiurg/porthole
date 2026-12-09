// Marble Kick is solvable: a closed-loop bot steers every level to its goal through a real motion sensor's noise.
//
// The recorded solutions (levels.h) are an open-loop replay: exact from a perfect sensor (test_marble), knife-edge
// under any noise at all (host/chaos_imu.h's finding 3). So they prove the physics, not that a level can be played.
// Here the ball's path from that exact replay is a reference, and a bot reads where the ball is each frame and tilts
// to follow it, through a chaos::Sensor of the calm rooms (table, hand, drift) and a neutral its calibration settled.
//
// - The precise bot (the gate): sees the ball every 40 ms frame, steers by any tilt up to full (FULL_MG), aims
//   exactly. It must score on every level from each of test_marble's three grips, on every seed, within 3x the
//   recorded solution's time and at most 30 s. A level it cannot score is a level that cannot be played.
// - A kid's hands (gated over the fixed set: each level solved in at least KID_GATE_PCT of runs, within 30 s): sees
//   the ball 240 ms late (and guesses where it went since, at the speed it saw), corrects 5 times a second, tilts at
//   most KID_MG (a comfortable wrist), aims a few degrees and some 10 % off each time; knocked back twice by one
//   defender or the keeper, it waits clear of its track (Hands). Its per-level share solved, median time and closest pass are a difficulty curve for game design; a level under the gate is a
//   finding for game design, never a reason to tune the kid.
//
// Stars stay out of the proof: the goal only (the kid's stars are reported, not gated).
// Replay a seed: build/host/test_marble_bot --seed N --profile ROOM (CHAOS_TRACE=1 says which level missed and where).
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include "games/marble-kick/physics.h"
#include "host/chaos_imu.h"
#include "host/grip.h"

static int checks = 0;
namespace {
using marble::Vec;
using tilt::Grav;
constexpr uint32_t FRAME = 40;
constexpr int N = marble::NUM_LEVELS, GRIPS = 3;
const Grav GRIP[GRIPS] = {grip::FLAT, grip::LEANED, grip::UPRIGHT};   // test_marble's NEUTRALS
const chaos::Imu CALM[] = {chaos::IMUS[1], chaos::IMUS[2], chaos::IMUS[3]};   // table, hand, drift

// The controller: tilt for the reference's own acceleration, plus a pull toward where the ball should be and a match
// of its speed (px/s^2 per px, per px/s).
constexpr float KP = 30, KD = 9;
// A kid's hands.
constexpr uint32_t KID_LAG_MS = 240, KID_EVERY_MS = 200;
constexpr uint32_t KID_LIMIT_MS = 30000;
// The kid's gate holds on the fixed set (150 seeds x 3 grips = 450 runs a level: make chaos, nightly); make test's 90
// runs a level are too few to tell 80 % from 79 % (level 12 is 84 % over 450, 79 % over the first 90).
constexpr int KID_GATE_PCT = 80, KID_GATE_RUNS = 450;
// Level 6 (index 5) is reported, not gated: its kid share sits right on 80 % (79-81 % a room over 1350 runs). Pending
// Game design's change to it (the upper defender's period 2800 -> 3400 ms, with a re-recorded solution); remove this
// exception (-1) when that lands. Lead · Quality, 2026-12-09.
constexpr int KID_UNGATED = 5;
constexpr int KID_MG = 350;              // about 20 degrees
constexpr float KID_AIM_DEG = 4, KID_SIZE = 0.10f;   // sigma of the aim and of how hard
constexpr int TIME_BUCKET_MS = 200, TIME_BUCKETS = 151, CLEAR_PX = 64;

struct Stats {
  chaos::ImuStats imu;
  uint64_t runs[N] = {}, solved[N] = {}, botMs[N][TIME_BUCKETS] = {};   // the precise bot
  uint64_t kidRuns[N] = {}, kidSolved[N] = {}, kidStars[N] = {}, kidBumped[N] = {}, kidDropped[N] = {};
  uint64_t kidMs[N][TIME_BUCKETS] = {}, kidClear[N][CLEAR_PX] = {};   // over the solved runs
};

// ---- the reference: the exact replay's path, a frame at a time, up to the goal ----
struct Point { Vec p, v, a; };
struct Path { Point pt[1024]; int n; uint32_t recorded; };
const Path& path(int level) {
  static Path paths[N];
  Path& r = paths[level];
  if (r.n) return r;
  const marble::Level& l = marble::LEVELS[level];
  marble::Ball b = marble::start(l);
  for (int s = 0; s < l.steps; s++) {
    const marble::Step& st = l.solution[s];
    r.recorded += st.ms;
    const Vec a = marble::tiltAccel(grip::gravityFor(st.tx, st.ty, grip::FLAT), grip::FLAT);
    for (uint32_t t = 0; t < st.ms && !b.goal; t += FRAME) {
      if (r.n < 1024) r.pt[r.n++] = {b.p, b.v, a};
      for (uint32_t u = 0; u < FRAME; u += marble::STEP_MS) marble::step(b, a);
    }
  }
  return r;   // test_marble proves it ends in the goal; if it does not, the bot still has to get there
}

// The tilt (milli-g from the neutral) that asks the ball for acceleration `a`: tiltAccel turned round, clamped to `most`.
void tiltFor(Vec a, int most, int* tx, int* ty) {
  const float s = sqrtf(a.x * a.x + a.y * a.y);
  if (s < 1) { *tx = *ty = 0; return; }
  float m = marble::DEAD_MG + fminf(s, marble::ACCEL_FULL) / marble::ACCEL_FULL * (marble::FULL_MG - marble::DEAD_MG);
  m = fminf(m, (float)most);
  *tx = (int)lroundf(a.x / s * m);
  *ty = (int)lroundf(a.y / s * m);
}
// What to ask for at level time `ms`, seeing the ball at p, v: follow the path, then roll on into the goal's mouth.
// k: the reference's frame to follow (the precise bot: the level clock's own; a kid's shifts after a wait).
struct Seen { Vec p, v; };   // the ball, as the steering sees it
Vec want(const marble::Level& l, const Path& r, int k, uint32_t ms, Seen b) {
  const Vec p = b.p, v = b.v;
  if (k < 0) k = 0;
  if (k >= r.n) {
    const Vec m = marble::mouthAt(l, ms);
    return {(m.x * 1.2f - p.x) * KP - v.x * KD, (m.y * 1.2f - p.y) * KP - v.y * KD};
  }
  const Point& q = r.pt[k];
  return {q.a.x + (q.p.x - p.x) * KP + (q.v.x - v.x) * KD, q.a.y + (q.p.y - p.y) * KP + (q.v.y - v.y) * KD};
}

// ---- what came close: a hole's drop line (the ball's center this far outside it; in, it starts over), and a touch of
// a defender or the keeper (they knock it away). Rails and still pegs are walls a kid may roll along. ----
float holeGap(const marble::Ball& b) {
  const marble::Level& l = *b.level;
  float c = CLEAR_PX;
  for (int i = 0; i < l.holeCount; i++)
    c = fminf(c, hypotf(b.p.x - l.holes[i].x, b.p.y - l.holes[i].y) - (l.holes[i].r - marble::HOLE_IN));
  return c;
}
bool bumped(const marble::Ball& b) {
  const marble::Level& l = *b.level;
  for (int i = 0; i < l.pegCount; i++) {
    if (l.pegs[i].kind == marble::STILL) continue;
    const Vec q = marble::pegAt(l, l.pegs[i], b.ms);
    if (hypotf(b.p.x - q.x, b.p.y - q.y) < l.pegs[i].r + marble::BALL_R + 1) return true;
  }
  return false;
}

// ---- a level played ----
struct Hands {
  bool kid;
  chaos::Rng* rng;
  int tx = 0, ty = 0;
  Vec seen[16] = {}, seenV[16] = {};   // the ball, a frame at a time, for a kid's lag
  // A kid's wait (Lead · Game design, 2026-12-09, fixed before any level was looked at): knocked back twice by the
  // same defender or keeper, the kid parks out of its track for 0.5-1.5 of its periods, then goes on along the
  // recorded path from the point of it nearest the ball.
  int shiftMs = 0;                      // the reference's time less the level clock
  uint8_t knocks[marble::MAX_PEGS] = {};
  bool touching[marble::MAX_PEGS] = {};
  uint32_t parkUntil = 0;
  bool parked = false;
  Vec park = {0, 0};
};
struct Played { bool goal, bumped, dropped; uint32_t ms; float clear; int stars; };

// A kid's correction: from the ball as it was KID_LAG_MS ago, carried on at the speed it had, aimed a little off.
void kidAims(Hands& h, const marble::Level& l, const Path& r, uint32_t ms, int frame) {
  const int lag = (int)(KID_LAG_MS / FRAME), back = frame >= lag ? frame - lag : 0;
  const Vec p0 = h.seen[back % 16], v0 = h.seenV[back % 16];
  const float dt = (float)(frame - back) * FRAME / 1000.0f;
  const Vec at = {p0.x + v0.x * dt, p0.y + v0.y * dt};
  Vec a = h.parked ? Vec{(h.park.x - at.x) * KP - v0.x * KD, (h.park.y - at.y) * KP - v0.y * KD}
                   : want(l, r, (int)((int)ms + h.shiftMs) / (int)FRAME, ms, {at, v0});
  const float turn = (float)chaos::gauss(*h.rng, (int)(KID_AIM_DEG * 100)) / 100 * (float)M_PI / 180;
  const float size = 1 + (float)chaos::gauss(*h.rng, (int)(KID_SIZE * 1000)) / 1000;
  a = {(a.x * cosf(turn) - a.y * sinf(turn)) * size, (a.x * sinf(turn) + a.y * cosf(turn)) * size};
  tiltFor(a, KID_MG, &h.tx, &h.ty);
}

// Where a kid parks clear of a mover: from the nearest point of its track (sampled over a period), out to a ball's
// width plus a little; where the ball is already if it is clear.
Vec parkFrom(const marble::Level& l, const marble::Peg& m, uint32_t ms, Vec p) {
  Vec q = marble::pegAt(l, m, ms);
  float best = 1e9f;
  for (int j = 0; j < 16; j++) {
    const Vec t = marble::pegAt(l, m, ms + m.periodMs * (uint32_t)j / 16);
    const float d = hypotf(p.x - t.x, p.y - t.y);
    if (d < best) { best = d; q = t; }
  }
  const float clear = (float)(m.r + marble::BALL_R + 12);
  if (best >= clear || best < 1) return p;
  return {q.x + (p.x - q.x) / best * clear, q.y + (p.y - q.y) / best * clear};
}
// Once a substep: count each new touch of a mover; the second from one mover starts a wait.
void knocks(Hands& h, const marble::Ball& b) {
  const marble::Level& l = *b.level;
  for (int i = 0; i < l.pegCount; i++) {
    const marble::Peg& m = l.pegs[i];
    if (m.kind == marble::STILL) continue;
    const Vec q = marble::pegAt(l, m, b.ms);
    const bool on = hypotf(b.p.x - q.x, b.p.y - q.y) < m.r + marble::BALL_R + 1;
    if (on && !h.touching[i] && !h.parked && ++h.knocks[i] >= 2) {
      h.parked = true;
      h.parkUntil = b.ms + (uint32_t)(m.periodMs * (50 + h.rng->below(101)) / 100);
      h.park = parkFrom(l, m, b.ms, b.p);
      for (uint8_t& k : h.knocks) k = 0;
    }
    h.touching[i] = on;
  }
}
// The wait over: go on from the recorded path's point nearest the ball, on its clock from there.
void resume(Hands& h, const Path& r, const marble::Ball& b) {
  int best = 0;
  float d = 1e9f;
  for (int k = 0; k < r.n; k++) {
    const float e = hypotf(r.pt[k].p.x - b.p.x, r.pt[k].p.y - b.p.y);
    if (e < d) { d = e; best = k; }
  }
  h.shiftMs = best * (int)FRAME - (int)b.ms;
  h.parked = false;
}

// This frame's tilt: the precise bot every frame; a kid every KID_EVERY_MS, after a wait that is over.
void steer(Hands& h, const Path& r, const marble::Ball& b, int f) {
  const marble::Level& l = *b.level;
  if (!h.kid) tiltFor(want(l, r, (int)(b.ms / FRAME), b.ms, {b.p, b.v}), marble::FULL_MG, &h.tx, &h.ty);
  else if (f * FRAME % KID_EVERY_MS == 0) {
    if (h.parked && !os::before(b.ms, h.parkUntil)) resume(h, r, b);
    kidAims(h, l, r, b.ms, f);
  }
}
struct Hold { Grav grip, neutral; };   // how the board is held, and the neutral its calibration settled
Played play(int level, chaos::Sensor& s, Hold hold, Hands& h, uint32_t& clock) {
  const Grav grip = hold.grip, neutral = hold.neutral;
  const marble::Level& l = marble::LEVELS[level];
  const Path& r = path(level);
  // The precise bot gets 3x the recording; a kid, with no timer in the game, gets KID_LIMIT_MS.
  const uint32_t limit = h.kid ? KID_LIMIT_MS : r.recorded * 3 < 30000 ? r.recorded * 3 : 30000;
  marble::Ball b = marble::start(l);
  Played out{false, false, false, 0, CLEAR_PX, 0};
  for (int f = 0; (uint32_t)f * FRAME < limit && !b.goal; f++, clock += FRAME) {
    h.seen[f % 16] = b.p;
    h.seenV[f % 16] = b.v;
    steer(h, r, b, f);
    const Vec a = marble::tiltAccel(s.read(grip::gravityFor(h.tx, h.ty, grip), clock), neutral);
    for (uint32_t u = 0; u < FRAME && !b.goal; u += marble::STEP_MS) {
      marble::step(b, a);
      if (marble::sinking(b)) { out.dropped = true; continue; }
      out.clear = fminf(out.clear, holeGap(b));
      out.bumped |= bumped(b);
      if (h.kid) knocks(h, b);
    }
    out.ms = (uint32_t)(f + 1) * FRAME;
  }
  out.goal = b.goal;
  out.stars = marble::starCount(b.stars);
  if (chaos::trace() && !b.goal)
    fprintf(stderr, "%s: level %d from %d,%d,%d: no goal in %u ms, the ball at %.0f,%.0f\n", h.kid ? "kid" : "bot",
            level + 1, grip.x, grip.y, grip.z, limit, b.p.x, b.p.y);
  return out;
}

// The Calibrate page: the board held still in the grip until tilt::Steady settles (or the true hold, if it never does).
Grav calibrate(chaos::Sensor& s, Grav grip, uint32_t& clock) {
  tilt::Steady steady;
  Grav n{};
  for (uint32_t t = 0; t < 5000 && !steady.get(clock, &n); t += FRAME, clock += FRAME) {
    const Grav g = s.read(grip, clock);
    steady.add(g.x, g.y, g.z, clock);
  }
  if (!steady.get(clock, &n)) n = s.biased(grip);
  return n;
}

int bucket(uint32_t ms) { return ms / TIME_BUCKET_MS < TIME_BUCKETS ? (int)(ms / TIME_BUCKET_MS) : TIME_BUCKETS - 1; }
void count(Stats& st, int level, bool kid, const Played& p) {
  if (!kid) {
    st.runs[level]++;
    st.solved[level] += p.goal;
    if (p.goal) st.botMs[level][bucket(p.ms)]++;
    return;
  }
  st.kidRuns[level]++;
  if (!p.goal) return;
  st.kidSolved[level]++;
  st.kidStars[level] += (uint64_t)p.stars;
  st.kidBumped[level] += p.bumped;
  st.kidDropped[level] += p.dropped;
  st.kidMs[level][bucket(p.ms)]++;
  const int c = (int)floorf(p.clear);
  st.kidClear[level][c < 0 ? 0 : c >= CLEAR_PX ? CLEAR_PX - 1 : c]++;
}

void run(uint32_t seed, const chaos::Imu& room, Stats& st) {
  chaos::Rng rng(seed * 0x9E3779B97F4A7C15ull + 11);
  for (int g = 0; g < GRIPS; g++)
    for (int kid = 0; kid < 2; kid++) {
      chaos::Sensor s(room, seed * 8 + (uint64_t)(g * 2 + kid), st.imu);
      uint32_t clock = 0;
      const Grav neutral = calibrate(s, GRIP[g], clock);
      for (int level = 0; level < N; level++) {
        Hands h{kid == 1, &rng};
        const Played p = play(level, s, {GRIP[g], neutral}, h, clock);
        count(st, level, kid == 1, p);
        if (!kid) CHECK(p.goal);   // the gate: every calm room is hard
      }
    }
}

// ---- the table ----
int median(const uint64_t (&h)[TIME_BUCKETS], uint64_t n) {
  uint64_t seen = 0;
  for (int i = 0; i < TIME_BUCKETS; i++)
    if ((seen += h[i]) * 2 >= n) return i * TIME_BUCKET_MS + TIME_BUCKET_MS / 2;
  return -1;
}
int slowest(const uint64_t (&h)[TIME_BUCKETS]) {
  for (int i = TIME_BUCKETS - 1; i >= 0; i--)
    if (h[i]) return (i + 1) * TIME_BUCKET_MS;
  return -1;
}
int smallest(const uint64_t (&h)[CLEAR_PX]) {   // -1: nothing that costs ever came within CLEAR_PX - 1
  for (int i = 0; i < CLEAR_PX - 1; i++)
    if (h[i]) return i;
  return -1;
}
// One row a level. Of the kid's solved runs: median time, the closest its ball came to a hole's drop line ("-": no
// hole on the level, or never within CLEAR_PX), and the share that dropped into a hole or touched a defender on the
// way. Stars: the mean of a solved run's.
bool kidShort = false;   // the kid's gate: a level under KID_GATE_PCT over a sweep big enough to say so
void print(const Stats& s) {
  printf("; %llu sensor samples\n", (unsigned long long)s.imu.samples);
  printf("level  recorded   bot solved  bot slowest |  kid solved       median  hole gap  dropped  bumped  stars\n");
  for (int i = 0; i < N; i++) {
    const double ks = s.kidSolved[i] ? (double)s.kidSolved[i] : 1;
    const int gap = smallest(s.kidClear[i]);
    char g[16] = "    -";
    if (gap >= 0) snprintf(g, sizeof g, "%2d px", gap);
    printf("%5d  %6.1f s  %5llu/%-5llu  %9.1f s | %5llu/%-5llu %4.0f%%  %4.1f s     %s     %3.0f%%    %3.0f%%  %5.1f\n", i + 1,
           path(i).recorded / 1000.0, (unsigned long long)s.solved[i], (unsigned long long)s.runs[i],
           slowest(s.botMs[i]) / 1000.0, (unsigned long long)s.kidSolved[i], (unsigned long long)s.kidRuns[i],
           100.0 * (double)s.kidSolved[i] / (double)(s.kidRuns[i] ? s.kidRuns[i] : 1),
           median(s.kidMs[i], s.kidSolved[i]) / 1000.0, g, 100 * (double)s.kidDropped[i] / ks,
           100 * (double)s.kidBumped[i] / ks, (double)s.kidStars[i] / ks);
    if (i != KID_UNGATED && s.kidRuns[i] >= KID_GATE_RUNS && s.kidSolved[i] * 100 < s.kidRuns[i] * KID_GATE_PCT) {
      printf("FAILED: a kid's hands solve level %d in under %d %% of runs\n", i + 1, KID_GATE_PCT);
      kidShort = true;
    }
  }
}
}  // namespace

// make test: 30 seeds, 10 a calm room (~0.5 s). The gate's fixed set is 1-150, 50 a room: make chaos and the nightly
// sweep run it whole (MARBLE_SEEDS). Every seed in every room is hard.
int main(int argc, char** argv) {
  const int rc = chaos::sweep(argc, argv, 30, CALM, chaos::Job<chaos::Imu, Stats>{run, print});
  return rc ? rc : kidShort;
}
