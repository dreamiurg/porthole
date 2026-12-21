// The tilt games on a bad motion sensor (host/chaos_imu.h), one seeded sensor a seed: noise, drift, spikes, bumps
// that saturate, a frozen reading and implausible magnitudes on Input's gravity. Checked: a calibration settles only
// on a plausible hold and close to it (tilt::Steady, Rally's how-to card and Starfighter's Calibration), a still hand moves no game
// (Rally's wheel, Starfighter's bank, Tilt FC's heading, Marble Kick's roll, Pumpkin's and Invisible Life's dead zones),
// a race held like a wheel pauses only for a fault that excuses it (no pause storm, controls::held), Marble Kick's
// recorded solutions still solve, a board lying still goes dark and sleeps (ActivityTracker) and a carried one stays
// lit, and every tilt game plays a seeded stay on the sensor without a crash (the nightly sweep runs it under ASan).
// Outcomes a fault can excuse are counted; a calm room (an ordinary board's noise and drift) or --strict fails them.
// `make test` runs a fast set; `--seeds A-B` sweeps, `--seed N --profile ROOM` replays.
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <memory>
#include <vector>
#include "gfx565.h"
#include "games/invisible-life/game.h"
#include "games/rimshot/game.h"
#include "games/marble-kick/game.h"
#include "games/marble-kick/levels.h"
#include "games/marble-kick/physics.h"
#include "games/pumpkin-hide-seek/game.h"
#include "games/racing/controls.h"
#include "games/racing/game.h"
#include "games/sand-jar/game.h"
#include "games/starfighter/controls.h"
#include "games/starfighter/game.h"
#include "games/tangle/controls.h"
#include "games/tangle/game.h"
#include "games/tilt-fc/game.h"
#include "games/tilt-fc/match.h"
#include "host/chaos_imu.h"
#include "host/grip.h"
#include "profiles.h"
#include "shell.h"

static int checks = 0;
namespace {
using tilt::Grav;
constexpr uint32_t FRAME = 40;   // ms a frame, as the tests' rigs run
// Pumpkin's and Invisible Life's dead zone (60 mg each), private to games/pumpkin-hide-seek/rules.cpp and
// games/invisible-life/game.cpp: a tilt under it moves nothing. shortcut: a copy, retuned there it goes stale here;
// expose it in their headers when either changes.
constexpr float SIDEWAYS_DEAD_MG = 60;
const Profile KID = {0, "Sam", 0, 8, 0};
void feed(Input& in, Grav g) { in.gx = (int16_t)g.x; in.gy = (int16_t)g.y; in.gz = (int16_t)g.z; }

struct Run {
  const chaos::Imu& f;
  chaos::ImuStats& st;
  chaos::Rng rng;
  uint64_t seed;
  bool hard;
  Run(uint32_t s, const chaos::Imu& imu, chaos::ImuStats& stats)
      : f(imu), st(stats), rng(s), seed((uint64_t)s * 0x9E3779B97F4A7C15ull), hard(chaos::hard(imu)) {}
  chaos::Sensor sensor(uint64_t k) { return chaos::Sensor(f, seed + k, st); }
};

float degrees(Grav a, Grav b) {
  const float d = (float)a.x * b.x + (float)a.y * b.y + (float)a.z * b.z;
  const float c = d / (grip::mag(a) * grip::mag(b));
  return acosf(c > 1 ? 1 : c < -1 ? -1 : c) * (180 / 3.14159265f);
}
Grav pose(float rollDeg, float leanDeg) {   // upright (0, 1000, 0) turned like a wheel, then leaned back
  const float r = rollDeg * 3.14159265f / 180, l = leanDeg * 3.14159265f / 180;
  return {(int)lroundf(1000 * sinf(r) * cosf(l)), (int)lroundf(1000 * cosf(r) * cosf(l)), (int)lroundf(-1000 * sinf(l))};
}
Grav uprightGrip(chaos::Rng& r) { return pose((float)r.range(0, 30) - 15, (float)r.range(0, 40)); }
Grav flatGrip(chaos::Rng& r) { return grip::gravityFor((int)r.range(0, 120) - 60, (int)r.range(0, 120) - 60, grip::FLAT); }
Grav wobble(Grav g, uint32_t ms) {   // a hand holding still: a few mg, slowly
  return {g.x + (int)lroundf(10 * sinf((float)ms / 270)), g.y, g.z + (int)lroundf(8 * sinf((float)ms / 410))};
}

// tilt::Steady once took a spike or the end of a bump of a plausible size into its average (findings, 2026-12-09), so
// a neutral 5 degrees or more off what the chip reads for the hold is counted.
bool skewed(Grav n, Grav clean, uint32_t ms) {
  const float off = degrees(n, clean);
  if (off >= 5 && chaos::trace())
    fprintf(stderr, "tilt::Steady settled %.1f degrees off at %u ms: %d,%d,%d for %d,%d,%d\n", off, ms, n.x, n.y, n.z,
            clean.x, clean.y, clean.z);
  return off >= 5;
}
// Rally's ring page: the how-to card, fed as Rally feeds it (only an upright hold counts).
struct RallyRing {
  howto::Card card;
  RallyRing() { card.begin(howto::WHEEL, false); }
  void add(Grav g, uint32_t ms) { card.step(racing::controls::upright(g) ? g : Grav{0, 0, 0}, ms, false); }
  bool get(Grav* n) const { if (!card.go()) return false; *n = card.neutral(); return true; }
};
// Shaken hard or lying flat is no grip: a wheel's calibration never settles on it (a frozen reading can lie).
void noGrip(Run& r, Grav g, chaos::Sensor& s) {
  RallyRing shaken, flat;
  chaos::Sensor s2 = r.sensor(9);
  for (uint32_t ms = 3000; ms < 5000; ms += FRAME) {
    const int k = (int)r.rng.range(500, 2500);
    const Grav jolt = {g.x + (r.rng.pct(50) ? k : -k), g.y + (int)r.rng.range(0, 600), g.z};
    shaken.add(s.read(jolt, ms), ms);
    flat.add(s2.read(grip::FLAT, ms), ms);
    Grav n{};
    const bool settled = shaken.get(&n) || flat.get(&n);
    CHECK(!settled || r.f.freeze);
  }
}
// A calibration settles only on a plausible hold, close to what the chip reads for it; in a calm room it settles.
void calibrate(Run& r) {
  const Grav g = uprightGrip(r.rng);
  chaos::Sensor s = r.sensor(1);
  RallyRing wheel;
  starfighter::controls::Calibration fighter;
  tilt::Steady steady;
  bool wheelOk = false, fighterOk = false, steadyOk = false;
  uint32_t skews = 0;
  for (uint32_t ms = 0; ms < 3000; ms += FRAME) {
    const Grav truth = wobble(g, ms), seen = s.read(truth, ms), clean = s.biased(truth);
    wheel.add(seen, ms); fighter.add(seen, ms); steady.add(seen.x, seen.y, seen.z, ms);
    Grav n{};
    if (wheel.get(&n)) { CHECK(s.faulty() || degrees(n, clean) < 3); wheelOk = true; }
    if (fighter.get(&n)) { CHECK(s.faulty() || degrees(n, clean) < 3); fighterOk = true; }
    if (steady.get(ms, &n)) { steadyOk = true; skews += skewed(n, clean, ms); }
  }
  r.st.skews += skews > 0;
  const bool missed = !wheelOk || !fighterOk || !steadyOk;
  r.st.calMisses += missed;
  if (r.hard) CHECK(!skews && !missed);
  noGrip(r, g, s);
}

// A still hand: no game moves. Each mapping read every frame for a minute from a neutral calibrated on the sensor.
struct Twitch {
  const char* name;
  int frames = 0, run = 0, longest = 0;
  void add(bool moved) { run = moved ? run + 1 : 0; frames += moved; longest = longest > run ? longest : run; }
};
// One frame of a still upright board (a, its neutral nu) and a still flat one (b, nf) through every game's mapping.
struct Hands {
  Twitch wheel{"rally"}, bank{"starfighter"}, fc{"tilt fc"}, marble{"marble kick"}, side{"pumpkin, invisible life"},
      trail{"tangle"};
  tangle::controls::Stick tu, tf;   // Tangle through its own path: the filter, and the neutral its countdown takes
  uint32_t roundEnd = 0;           // set at GO: a still hand is checked over one round
  void tangle(Grav a, Grav b, uint32_t ms) {
    tu.feed(a, ms, FRAME); tf.feed(b, ms, FRAME);
    if (ms < roundEnd) trail.add(tu.steer(0) != 0 || tf.steer(0) != 0);
  }
  void frame(Grav a, Grav b, Grav nu, Grav nf) {
    wheel.add(racing::controls::steer(a, nu) != 0);
    bank.add(starfighter::controls::bank(a, nu) != 0);
    bool fcMoved = false, marbleMoved = false, sideMoved = false;   // either board, one add a frame
    for (const auto& [g, n] : {std::pair<Grav, Grav>{a, nu}, {b, nf}}) {
      const tilt::Vec t = tilt::from(g, n);
      const fc::Vec h = fc::heading(t);
      const marble::Vec m = marble::tiltAccel(g, n);
      fcMoved |= h.x != 0 || h.y != 0;
      marbleMoved |= m.x != 0 || m.y != 0;
      sideMoved |= fabsf(t.x) > SIDEWAYS_DEAD_MG;
    }
    fc.add(fcMoved); marble.add(marbleMoved); side.add(sideMoved);
  }
};
void stillHand(Run& r) {
  chaos::Sensor s = r.sensor(2), s2 = r.sensor(8);   // one sensor a board: a frozen one holds its own last reading
  const Grav up = uprightGrip(r.rng), flat = flatGrip(r.rng);
  tilt::Steady su, sf;
  uint32_t ms = 0;
  Grav nu{}, nf{};
  bool okU = false, okF = false;
  for (; !(okU && okF) && ms < 20000; ms += FRAME) {   // the games' Calibrate pages
    const Grav a = s.read(wobble(up, ms), ms), b = s2.read(wobble(flat, ms), ms);
    su.add(a.x, a.y, a.z, ms); sf.add(b.x, b.y, b.z, ms);
    okU = okU || su.get(ms, &nu); okF = okF || sf.get(ms, &nf);
  }
  if (!okU || !racing::controls::upright(nu)) nu = s.biased(up);   // never settled: carry on from the true hold
  if (!okF) nf = s2.biased(flat);
  Hands h;
  for (const uint32_t go = ms + 1500; ms < go; ms += FRAME)   // Tangle's countdown on the same hold
    h.tangle(s.read(wobble(up, ms), ms), s2.read(wobble(flat, ms), ms), ms);
  h.tu.settle(); h.tf.settle();
  h.roundEnd = ms + tangle::WALL_END_MS;   // Tangle takes its neutral again every round, 35 s at most
  for (const uint32_t end = ms + 60000; ms < end; ms += FRAME) {
    const Grav a = s.read(wobble(up, ms), ms), b = s2.read(wobble(flat, ms), ms);
    h.tangle(a, b, ms);
    h.frame(a, b, nu, nf);
  }
  for (const Twitch* t : {&h.wheel, &h.bank, &h.fc, &h.marble, &h.side, &h.trail}) {
    if (chaos::trace() && t->frames)
      fprintf(stderr, "%s moved for %d frames (longest %d) from a still hand, neutrals %d,%d,%d and %d,%d,%d\n", t->name,
              t->frames, t->longest, nu.x, nu.y, nu.z, nf.x, nf.y, nf.z);
    // A frame or two past a dead zone is under every game's smoothing and moves nothing a kid sees; a fifth of a
    // second steers.
    const bool moved = t->longest * FRAME >= 200;
    r.st.twitches += moved;
    if (r.hard) CHECK(!moved);
  }
}

// Rally held like a wheel for half a minute of racing: it pauses only for a fault that excuses it.
struct Wheel {
  racing::Game g;
  InputTracker tracker;
  chaos::Sensor s;
  Grav hold;
  uint32_t ms = 1000;
  Wheel(chaos::Sensor sensor, Grav h) : s(sensor), hold(h) {
    g.enter(AppEnter{&KID, &KID, nullptr, 1, 1000000, ms, false});
  }
  void frame(bool down = false, int x = 0, int y = 0) {
    ms += FRAME;
    Input in = tracker.step(down, x, y, ms);
    const bool show = g.screen() == racing::Game::Screen::Calibrate && g.card().phase() == howto::SHOW;
    const Grav seen = s.read(wobble(show ? grip::rolled(25, hold) : hold, ms), ms);   // a taught race: a turn starts it
    if (chaos::trace()) fprintf(stderr, "  %u ms: %d,%d,%d%s held=%d %s\n", ms, seen.x, seen.y, seen.z, s.faulty() ? " fault" : "",
                                      racing::controls::held(seen), g.screenName());
    feed(in, seen);
    g.update(1000000 + ms / 1000, ms, in);
  }
  void wait(uint32_t t) { for (uint32_t e = 0; e < t; e += FRAME) frame(); }
  void tap(const ui::Box& b) {
    wait(500);
    const int x = b.x + b.w / 2, y = b.y + b.h / 2;
    frame(true, x, y); frame(true, x, y); frame();
  }
};
void wheel(Run& r) {
  std::unique_ptr<Wheel> w(new Wheel(r.sensor(3), uprightGrip(r.rng)));
  using Screen = racing::Game::Screen;
  CHECK(w->g.screen() == Screen::Calibrate);   // a first race: the ring page, then a turn of the wheel starts the race
  for (int i = 0; i < 20 && w->g.screen() == Screen::Calibrate; i++) w->wait(600);
  if (w->g.screen() != Screen::Race) {   // the ring page never saw a steady hold
    r.st.calMisses++;
    CHECK(!r.hard);
    return;
  }
  uint32_t pauses = 0;
  bool paused = false;
  for (const uint32_t end = w->ms + 30000; w->ms < end && w->g.race().phase != racing::Phase::Finished;) {
    w->frame();
    const bool now = w->g.screen() == Screen::Pause;
    pauses += now && !paused;
    paused = now;
    if (now) w->tap(racing::paint::RESUME);   // the kid taps Resume (it waits for the wheel held again)
  }
  r.st.pauses += pauses;
  CHECK(pauses <= w->s.excuses());   // no pause storm: each pause has a fault of its own behind it
}

// Marble Kick's recorded solutions, played from a grip calibrated on the sensor (as its Calibrate page does), still
// reach the goal: by the end of the solution and a second more holding its last tilt.
bool solves(const marble::Level& l, chaos::Sensor& s, Grav grip, uint32_t& ms) {
  tilt::Steady steady;
  Grav n{};
  for (uint32_t t = 0; t < 5000 && !steady.get(ms, &n); t += FRAME, ms += FRAME) {
    const Grav g = s.read(grip, ms);   // set down still: a solution is replayed open loop and wobble would push it off
    steady.add(g.x, g.y, g.z, ms);
  }
  if (!steady.get(ms, &n)) n = s.biased(grip);   // never settled (a long fault): play from the true hold
  marble::Ball b = marble::start(l);
  for (int k = 0; k <= l.steps && !b.goal; k++) {
    const marble::Step& st = l.solution[k < l.steps ? k : l.steps - 1];
    const uint32_t len = k < l.steps ? st.ms : 1000;
    for (uint32_t t = 0; t < len && !b.goal; t += FRAME, ms += FRAME) {
      const Grav g = s.read(grip::gravityFor(st.tx, st.ty, grip), ms);
      const marble::Vec a = marble::tiltAccel(g, n);
      for (uint32_t u = 0; u < FRAME; u += marble::STEP_MS) marble::step(b, a);
    }
  }
  if (chaos::trace() && !b.goal)
    fprintf(stderr, "level %d from %d,%d,%d (neutral %d,%d,%d): no goal, the ball stopped at %.0f,%.0f\n", (int)(&l - marble::LEVELS) + 1,
           grip.x, grip.y, grip.z, n.x, n.y, n.z, b.p.x, b.p.y);
  return b.goal;
}
void marbleLevels(Run& r) {
  chaos::Sensor s = r.sensor(4);
  // A perfect sensor plays from the grips test_marble proves; whole-mg rounding from any other can miss too.
  const Grav grip = !r.f.sigma ? (const Grav[]){grip::FLAT, grip::LEANED, grip::UPRIGHT}[r.rng.below(3)]
                    : r.rng.pct(50) ? uprightGrip(r.rng) : flatGrip(r.rng);
  uint32_t ms = 0;
  int missed = 0;
  for (const marble::Level& l : marble::LEVELS) missed += !solves(l, s, grip, ms);
  r.st.misses += (uint64_t)missed;
  // Open loop, a solution is knife-edge: any noise at all can miss a level (a kid steers back; a replay can't). So
  // only a perfect sensor must solve every level; elsewhere misses are counted (findings, 2026-12-09).
  if (chaos::strict() || !r.f.sigma) CHECK(missed == 0);
}

// ActivityTracker: a board lying still goes dark and sleeps; one carried about stays lit.
void activity(Run& r) {
  chaos::Sensor s = r.sensor(5), s2 = r.sensor(7);
  ActivityTracker still, carried;
  still.step(Input{}, true, 0); carried.step(Input{}, true, 0);   // boot counts as activity
  const Grav desk = flatGrip(r.rng);
  Grav walk = uprightGrip(r.rng);
  uint32_t nextTurn = 2000, longestIdle = 0;
  const uint32_t end = shell::DARK_MS + shell::SLEEP_AFTER_DARK_MS + 30000;
  for (uint32_t ms = FRAME; ms < end; ms += FRAME) {
    Input in{};
    const Grav a = s.read(desk, ms);
    feed(in, a);
    const uint32_t before = still.idleMs(ms);
    still.step(in, false, ms);
    if (chaos::trace() && still.idleMs(ms) < before)
      fprintf(stderr, "a still board woke at %u ms: %d,%d,%d%s\n", ms, a.x, a.y, a.z, s.faulty() ? " (a fault)" : "");
    if (ms >= nextTurn) {   // carried: every 1-4 s the board turns 15-40 degrees
      walk = pose((float)r.rng.range(0, 80) - 40, (float)r.rng.range(0, 60));
      nextTurn = ms + r.rng.range(1000, 4000);
    }
    const Grav b = s2.read(walk, ms + FRAME / 2);
    feed(in, b);
    carried.step(in, false, ms + FRAME / 2);
    const uint32_t idle = carried.idleMs(ms + FRAME / 2);
    longestIdle = longestIdle > idle ? longestIdle : idle;
  }
  const bool awake = !shell::sleepFor(false, still.idleMs(end - FRAME)), dark = longestIdle > shell::IDLE_MS;
  r.st.awake += awake; r.st.dark += dark;
  if (r.hard) CHECK(!awake && !dark);
}

// Every tilt game for a seeded stay on the sensor: a hand that tilts about, taps and holds; no crash, no UB.
std::vector<uint16_t> FB(gfx565::W * gfx565::H);
template <class G>
void stay(Run& r, uint64_t k) {
  std::unique_ptr<G> app(new G());   // a fresh game each seed, so a seed replays alone
  chaos::Sensor s = r.sensor(k);
  uint32_t stars = 50;
  const SaveSlot none = {nullptr, 0};
  const AppEnter e = {&KID, &KID, &none, 1, 1790000000u, 1000, false, &stars};
  InputTracker tracker;
  gfx565::target(FB.data());
  app->enter(e);
  Grav g = uprightGrip(r.rng);
  int hold = 0, tx = 80, ty = 80;
  for (uint32_t f = 0, ms = e.ms; f < 600; f++) {
    ms += 17;
    if (r.rng.below(40) == 0) g = r.rng.pct(50) ? uprightGrip(r.rng) : flatGrip(r.rng);
    if (hold > 0) hold--;
    else if (r.rng.below(25) == 0) { hold = (int)r.rng.range(1, 8); tx = (int)r.rng.range(20, 140); ty = (int)r.rng.range(8, 152); }
    Input in = tracker.step(hold > 0, tx, ty, ms);
    const Grav seen = s.read(wobble(g, ms), ms);
    feed(in, seen);
    app->update(e.nowSec + (ms - e.ms) / 1000, ms, in);
    if (app->wantsHome()) { app->leave(); app->enter(e); tracker = InputTracker(); continue; }
    if (f % 3 == 0) app->render();
  }
  app->leave();
  checks++;
}
void games(Run& r) {   // one game a seed, so the fast set stays fast and the sweep plays them all
  switch (r.rng.below(9)) {
    case 0: stay<marble::Game>(r, 6); break;
    case 1: stay<fc::Game>(r, 6); break;
    case 2: stay<pumpkin::Game>(r, 6); break;
    case 3: stay<starfighter::Game>(r, 6); break;
    case 4: stay<racing::Game>(r, 6); break;
    case 5: stay<sandjar::Game>(r, 6); break;
    case 6: stay<invisible::Game>(r, 6); break;
    case 7: stay<tangle::Game>(r, 6); break;
    default: stay<rimshot::Game>(r, 6); break;
  }
}

void room(uint32_t seed, const chaos::Imu& f, chaos::ImuStats& st) {
  Run r(seed, f, st);
  calibrate(r);
  stillHand(r);
  wheel(r);
  marbleLevels(r);
  activity(r);
  games(r);
}
// The replays of the findings of 2026-12-09, run with the fast set: spikes alone no longer keep a still board awake
// (ActivityTracker), and tilt::Steady no longer settles on a spike.
const chaos::Imu& named(const char* name) {
  const int k = chaos::room(chaos::IMUS, name);
  CHECK(k >= 0);
  return chaos::IMUS[k];
}
void replays() {
  chaos::ImuStats spiky, hostile;
  room(4, named("spiky"), spiky);
  CHECK(spiky.awake == 0);
  room(638, named("hostile"), hostile);
  CHECK(hostile.skews == 0);
}
}  // namespace

int main(int argc, char** argv) {
  if (argc == 1) replays();
  return chaos::sweep(argc, argv, 18, chaos::IMUS, chaos::Job<chaos::Imu, chaos::ImuStats>{room, chaos::report});
}
