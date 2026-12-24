#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <initializer_list>
#include <vector>
#include "games/pumpkin-hide-seek/game.h"
#include "games/pumpkin-hide-seek/ghost.h"
#include "gfx565.h"
#include "host/grip.h"

using namespace pumpkin;
static int checks = 0;
// The finger keeps doing what it does: down on the sign while hidden, off the glass otherwise.
static void tick(Round& r, int ms, float roll = 0) {
  const bool hold = r.hidden >= 0;
  for (int t = 0; t < ms; t += STEP_MS) step(r, roll, hold);
}
// Hold the round in a phase until it ends, so a test can stage one exact Grandma move.
static void stage(Round& r, Move move, int spot = -1, bool fromRight = true) {
  r.phase = Phase::Warn; r.move = move; r.spot = spot; r.fromRight = fromRight;
  r.phaseMs = 0; r.phaseLen = 1000; r.moves = 1;
}
static void controls() {
  Round r;
  tick(r, 1000, 35);
  CHECK(r.x == 80 && r.velocity == 0);  // inside the dead zone
  step(r, 0, true);
  CHECK(r.hidden == 1);
  tick(r, 1000, 1000);
  CHECK(r.x == 80 && r.hidden == 1);  // tilt never ejects
  step(r, 0, false);
  CHECK(r.hidden == -1);  // the lift comes out
  r = Round{}; r.x = 100; step(r, 0, true); CHECK(r.hidden == -1);  // held away from cover: still out
  for (int t = 0; t < 2000 && r.hidden < 0; t += STEP_MS) step(r, 1000, true);
  CHECK(r.hidden == 2 && r.x == SPOTS[2] && r.velocity == 0);  // held and rolled into the plant
  step(r, 0, true); CHECK(r.hidden == 2);
  r = Round{}; r.x = 58; step(r, 0, true);
  CHECK(r.hidden == -1);
  r = Round{}; tick(r, 3000, -1000);
  CHECK(r.x == 24 && r.velocity == 0);
  r = Round{}; tick(r, 300, 500);
  const float speed = r.velocity;
  tick(r, 500);
  CHECK(r.velocity < speed / 10);
  for (float spot : SPOTS) {
    r = Round{}; r.x = spot + 13;
    step(r, 0, true); CHECK(r.hidden >= 0 && r.x == spot);
  }
}
static void openingSweep() {
  Round r = newRound(12345);
  tick(r, 2990); CHECK(!warning(r) && !searching(r));
  tick(r, 20); CHECK(warning(r) && r.move == Move::Sweep && checking(r) < 0);
  tick(r, 2000); CHECK(searching(r) && beamX(r) > 130);  // from Grandma's side
  tick(r, 5000); CHECK(r.caught && !r.won);  // standing in the open at the table
  const uint32_t stopped = r.elapsed;
  tick(r, 5000); CHECK(r.elapsed == stopped);
  r = newRound(12345); step(r, 0, true); tick(r, 10000);
  CHECK(!r.caught && !searching(r));  // hidden through a whole sweep
}
static void candyAndDoor() {
  Round r = newRound(7);
  for (int i = 0; i < 2; i++) CHECK(r.candy[i] > SPOTS[i] + 13 && r.candy[i] < SPOTS[i + 1] - 13);  // open floor
  CHECK(r.candy[2] >= 130 && r.candy[2] <= 136);  // out by the plant, reachable at the right wall
  r.phaseLen = 600000;  // a quiet house
  tick(r, 4000, 1000);
  CHECK(r.x == 136 && r.got == 6 && r.sinceCandy < 4000 && !doorOpen(r));
  tick(r, 6000, -1000);  // back over the last candy and out the door
  CHECK(r.got == ALL_CANDY && r.won && !r.caught);
  r = newRound(7); r.phaseLen = 600000; r.x = 30;
  tick(r, 1000, -1000);
  CHECK(r.x == 24 && !r.won);  // the door stays shut until every candy is in
  r = newRound(7); r.x = r.candy[0]; r.hidden = 0; tick(r, 100);
  CHECK(r.got == 0);  // a hidden pumpkin picks nothing up
  r = newRound(7); r.got = ALL_CANDY; r.x = 30; step(r, 0, true); tick(r, 1000, -1000);
  CHECK(r.hidden == 0 && !r.won);  // hiding in the chair by the door is not leaving
}
static void spotCheck() {
  for (int spot = 0; spot < 3; spot++) {
    Round r; r.x = SPOTS[spot]; r.hidden = spot;
    stage(r, Move::Check, spot);
    CHECK(warning(r) && checking(r) == spot && beamX(r) == SPOTS[spot]);
    step(r, 0, true); CHECK(r.hidden == -1 && r.x == SPOTS[spot]);  // startled out: held there, it stays out
    tick(r, 1000 + CATCH_MS - 3 * STEP_MS); CHECK(searching(r) && !r.caught);
    tick(r, STEP_MS); CHECK(r.caught);  // she looks right behind it
    r = Round{}; r.x = SPOTS[(spot + 1) % 3]; r.hidden = (spot + 1) % 3;
    stage(r, Move::Check, spot);
    tick(r, 3000); CHECK(!r.caught);  // a different hiding place is safe
  }
}
// The spot she names is decided: a new hide there does nothing, so held through it the pumpkin rolls on to the next
// spot, and a re-press there neither snaps it back nor stops it.
static void checkedSpot() {
  Round r; r.x = SPOTS[0] + 14; stage(r, Move::Check, 1); r.phaseLen = 600000;  // a long warning: no catch
  bool table = false;
  for (int t = 0; t < 6000 && r.hidden < 0; t += STEP_MS) { step(r, 1000, true); table = table || r.hidden == 1; }
  CHECK(!table && r.hidden == 2 && r.x == SPOTS[2]);
  r = Round{}; step(r, 0, true); stage(r, Move::Check, 1); r.phaseLen = 600000;
  tick(r, 100); CHECK(r.hidden == -1 && r.x == SPOTS[1]);  // startled out
  step(r, 0, false); tick(r, 200, 1000);
  const float x = r.x;
  CHECK(nearby(r) == 1 && r.velocity > 0);
  step(r, 0, true); CHECK(r.hidden == -1 && r.x > x && r.velocity > 0);
  r = Round{}; r.x = SPOTS[1]; stage(r, Move::Check, 1); r.phaseLen = 600000;  // held at the named table
  step(r, 0, true); CHECK(r.hidden == -1);
  step(r, 0, true, true); step(r, 0, true); CHECK(r.phase == Phase::Rest && r.hidden == 1);  // named no more: it hides
}
// A Check naming the pumpkin's own spot startles it out on the warning's first step, since the spot is no cover now.
// A finger still held stays armed, so it hides at the next spot it rolls into. A ghost hands the move back, so the
// spot is cover again and a hold hides it there (a rules guard: with one finger, the ghost tap meant a new press).
static void startled() {
  Round r; step(r, 0, true); r.moves = 1; r.heard = 1; r.phaseMs = r.phaseLen - STEP_MS;  // she heard the table
  step(r, 0, true);
  CHECK(warning(r) && checking(r) == 1 && r.hidden == -1 && r.x == SPOTS[1] && r.startle == STARTLE_MS);
  bool table = false;
  for (int t = 0; t < 3000 && r.hidden < 0; t += STEP_MS) { step(r, 1000, true); table = table || r.hidden == 1; }
  CHECK(!table && r.hidden == 2 && warning(r) && r.startle == 0);  // held on: hidden in the plant, still warned
  r = Round{}; step(r, 0, true); r.moves = 1; r.heard = 1; r.phaseMs = r.phaseLen - STEP_MS;
  step(r, 0, true); CHECK(r.hidden == -1);
  step(r, 0, true, true); step(r, 0, true);
  CHECK(r.phase == Phase::Rest && r.hidden == 1 && r.heard == 1 && r.startle == 0);  // hidden again: the alarm ends
}
// Mashing the sign during a Check of the pumpkin's own spot is caught as surely as holding there: the named spot takes
// no hide, so a 120 ms tap every 800 ms can't outlast her.
static void mashing() {
  for (uint32_t period : {800u, 400u, 200u}) {
    Round r; r.x = SPOTS[1]; step(r, 0, true);
    stage(r, Move::Check, 1);
    tick(r, 1000); CHECK(searching(r) && r.hidden == -1);  // startled out, and the named spot takes no hide
    uint32_t t = 0;
    for (; !r.caught && t < 2000; t += STEP_MS) step(r, 0, t % period < 120);
    CHECK(r.caught && t <= CATCH_MS + STEP_MS);
  }
}
static void sweepsAndPhew() {
  Round r; r.x = SPOTS[1]; r.hidden = 1;
  stage(r, Move::Sweep);
  tick(r, 1000 + 2500); CHECK(covered(r) && !r.caught && r.phew == 0);
  tick(r, 1500); CHECK(!covered(r) && searching(r) && r.phew == 0);  // passed, but she is still looking
  tick(r, 1000); CHECK(!searching(r) && r.phew > 0 && !r.caught);   // PHEW! once she gives up
  tick(r, PHEW_MS); CHECK(r.phew == 0);
  r = Round{}; r.x = 30; r.hidden = 0; stage(r, Move::Check, 2); tick(r, 4000);
  CHECK(!searching(r) && r.phew == 0);  // no close call, no PHEW!
  r = Round{}; r.x = SPOTS[2]; r.hidden = 2; stage(r, Move::TurnBack);
  tick(r, 1000 + 2000); CHECK(beamX(r) < 80 && beamX(r) > 60);  // turns back short of the chair
  tick(r, 1990); CHECK(beamX(r) > 130);
  r = Round{}; r.x = 30; stage(r, Move::TurnBack);
  tick(r, 5000); CHECK(!r.caught);  // the far end is safe from a turn-back
  r = Round{}; stage(r, Move::Fast, -1, false);
  tick(r, 1000); CHECK(searching(r) && r.phaseLen < 5000 && beamX(r) == 24);
  r = Round{}; r.x = 24; stage(r, Move::Fast, -1, false);
  tick(r, 1000 + 400); CHECK(r.exposure > 0);
  r.hidden = 0; r.x = SPOTS[0]; tick(r, 3000);
  CHECK(!r.caught && r.exposure == 0);  // ducking mid-exposure saves it
}
// Wiggling hard while hidden rustles the spot: Grandma's next move checks it. It never ejects.
// Out in the open within the beam's reach (20 px) of the spot a Check names, warned or searched, it is in danger
// (kid playtest 6, M1): the pumpkin keeps that fact, and the render shows the scared face for it.
static void namedReach() {
  Round r; r.x = SPOTS[1] + 20; stage(r, Move::Check, 1);
  CHECK(named(r));
  r.x = SPOTS[1] - 20; CHECK(named(r));
  r.phase = Phase::Search; CHECK(named(r));
  r.x = SPOTS[1] + 21; CHECK(!named(r));  // out of her reach
  r.x = SPOTS[1]; r.phase = Phase::Rest; CHECK(!named(r));
  stage(r, Move::Sweep); CHECK(!named(r));  // a sweep names nothing
  Round h; h.x = SPOTS[1]; step(h, 0, true); stage(h, Move::Check, 1); step(h, 0, true);
  CHECK(h.hidden == -1 && h.startle == STARTLE_MS && named(h));  // startled out, it stays in her reach
  Round o; o.x = SPOTS[1]; step(o, 0, true); stage(o, Move::Check, 2); step(o, 0, true);
  CHECK(o.hidden == 1 && !named(o));  // hidden elsewhere: safe
}
static void rustle() {
  Round r = newRound(5); r.x = SPOTS[1]; r.phaseLen = 600000;  // a long quiet rest
  step(r, 0, true);
  tick(r, RUSTLE_MS - 100, 1000); CHECK(r.heard < 0 && r.rustle > 0);  // a short wiggle is fine
  tick(r, 300); CHECK(r.rustle == 0);                                    // holding still calms it
  tick(r, 1000, RUSTLE_MG - 50); CHECK(r.rustle == 0 && r.heard < 0);    // a gentle tilt is not a rustle
  tick(r, RUSTLE_MS, -1000); CHECK(r.heard == 1 && r.hidden == 1 && r.x == SPOTS[1]);
  r.moves = 3; r.phaseMs = r.phaseLen - STEP_MS; step(r, 0, true);
  CHECK(warning(r) && r.move == Move::Check && checking(r) == 1 && r.phaseLen == 3500 && r.heard < 0);
  CHECK(r.hidden == -1 && r.startle == STARTLE_MS);  // the heard check startles it out
  r = newRound(5); r.phaseLen = 600000; tick(r, 2000, 1000);
  CHECK(r.heard < 0 && r.rustle == 0);  // rolling in the open is not rustling
  r = newRound(5); r.x = SPOTS[0]; step(r, 0, true); tick(r, RUSTLE_MS + 100, 1000);
  CHECK(r.heard == 0);
  tick(r, 3000 - RUSTLE_MS - 100); CHECK(warning(r) && r.move == Move::Sweep && r.heard == 0 && r.hidden == 0);  // the opener still teaches
}
// Rolled into cover at full tilt while held: no rustle until the tilt has eased once.
static void rustleOnArrival() {
  Round r = newRound(5); r.phaseLen = 600000; r.x = SPOTS[1] + 30;
  for (int t = 0; t < 3000; t += STEP_MS) step(r, -1000, true);
  CHECK(r.hidden == 1 && r.rustle == 0 && r.heard < 0);
  step(r, RUSTLE_MG, true); tick(r, RUSTLE_MS, -1000); CHECK(r.heard == 1);  // eased, then a shove rustles
  step(r, 0, false); step(r, 0, true); tick(r, RUSTLE_MS / 2, 1000);
  CHECK(r.hidden == 1 && r.rustle > 0);  // each hide settles again, but a level press settles at once
}
// The ghost at the window knocks something over once a round: Grandma goes to look.
static void ghostTap() {
  Round r; r.x = 30; stage(r, Move::Sweep);
  step(r, 0, false, true);
  CHECK(r.ghostUsed && r.phase == Phase::Rest && r.phaseLen == GHOST_REST_MS && r.distract > 0);
  tick(r, GHOST_REST_MS - 100); CHECK(!warning(r) && !searching(r));
  const uint32_t len = r.phaseLen;
  step(r, 0, false, true); CHECK(r.phaseLen == len);  // only once a round
  r = Round{}; r.x = 130; stage(r, Move::Sweep); tick(r, 1000 + 100); CHECK(r.exposure > 0);
  step(r, 0, false, true); CHECK(r.exposure == 0 && !searching(r) && !r.caught);  // a mid-search rescue
  r = Round{}; tick(r, 1000); step(r, 0, false, true);
  CHECK(r.phase == Phase::Rest && r.phaseLen == FIRST_REST_MS + GHOST_EXTRA_MS);  // a quiet house stays quiet longer
  tick(r, DISTRACT_MS); CHECK(r.distract == 0);
  tick(r, FIRST_REST_MS + GHOST_EXTRA_MS - 1000 - DISTRACT_MS);
  CHECK(warning(r) && r.move == Move::Sweep && r.fromRight);  // still the teaching opener
  r = Round{}; r.distract = 5; step(r, 0, false); CHECK(r.distract == 0);  // saturates, never wraps
}
// A ghost during a warning takes back the announced move: the opener and a heard check survive the rest.
static void ghostUndo() {
  Round r = newRound(4); tick(r, FIRST_REST_MS + 500); CHECK(warning(r) && r.moves == 1);
  step(r, 0, false, true); tick(r, GHOST_REST_MS);
  CHECK(warning(r) && r.move == Move::Sweep && r.fromRight && r.moves == 1);
  r = newRound(4); r.x = SPOTS[1]; r.hidden = 1; r.heard = 1; r.moves = 3; r.phaseMs = r.phaseLen - STEP_MS;
  step(r, 0, true); CHECK(warning(r) && checking(r) == 1 && r.heard < 0);
  step(r, 0, true, true); CHECK(r.phase == Phase::Rest && r.heard == 1);
  tick(r, GHOST_REST_MS); CHECK(warning(r) && r.move == Move::Check && checking(r) == 1 && r.heard < 0);
}
// A simple player: fetch the far candy, then head for the door, holding the sign whenever Grandma comes.
struct Choice { float roll; bool hold; };
// A fidgety bot keeps tilting while hidden, so its spot rustles. A clingy one never lets go while hidden, rests
// included, so only being startled out of a named spot moves it on.
enum class Style { Calm, Fidget, Clingy };
static Choice bot(const Round& r, Style style = Style::Calm) {
  const float toward = r.got & 4 ? -500 : 500;
  const bool danger = warning(r) || searching(r);
  if (r.hidden >= 0 && style == Style::Clingy) return {0, true};
  if (r.hidden >= 0) return {danger && style == Style::Calm ? 0 : toward, danger};  // calm holds still: no rustle
  // Startled out of the spot she names, it runs on: that spot is no cover.
  if (danger && cover(r) >= 0) return {0, true};
  return {toward, false};
}
// Plays 100 seeded rounds deciding on what it saw `lateMs` ago, like a kid reacting.
struct Tally { int won = 0, caught = 0, startles = 0, startledRounds = 0; uint32_t slowest = 0; };
static Tally wins(uint32_t lateMs, Style style = Style::Calm) {
  const uint32_t lag = lateMs / STEP_MS + 1;
  std::vector<Round> seen(lag);
  Tally t;
  for (uint32_t seed = 1; seed <= 100; seed++) {
    Round r = newRound(seed);
    for (uint32_t i = 0; i < lag; i++) seen[i] = r;
    int startles = 0;
    for (uint32_t n = 0; !r.won && !r.caught && r.elapsed < 180000; n++) {
      seen[n % lag] = r;
      const Choice c = bot(seen[(n + 1) % lag], style);
      step(r, c.roll, c.hold);
      startles += r.startle == STARTLE_MS;
    }
    t.startles += startles; t.startledRounds += startles > 0; t.caught += r.caught;
    if (r.won) { t.won++; t.slowest = r.elapsed > t.slowest ? r.elapsed : t.slowest; }
  }
  return t;
}
static void winnable() {
  const Tally sharp = wins(0), kid = wins(700), shaky = wins(0, Style::Fidget), clingy = wins(0, Style::Clingy);
  printf("pumpkin bot: %d/100 wins (slowest %us), 0.7s late: %d/100 (slowest %us), fidgety: %d/100 (slowest %us), "
         "clingy: %d/100 (%d caught, %d startles in %d rounds)\n", sharp.won, (unsigned)(sharp.slowest / 1000), kid.won,
         (unsigned)(kid.slowest / 1000), shaky.won, (unsigned)(shaky.slowest / 1000), clingy.won, clingy.caught,
         clingy.startles, clingy.startledRounds);
  CHECK(sharp.won >= 95 && kid.won >= 90 && shaky.won >= 90);
  // Clinging is never caught, and the startle path is really played. It doesn't always win inside the 180 s cap: where
  // Grandma never names its spot it just stays hidden, which stalls and never loses.
  CHECK(clingy.caught == 0 && clingy.startledRounds >= 90);
}
static void variety() {
  int moves[4] = {}, spots[3] = {}, followed = 0, picks = 0;
  for (uint32_t seed = 1; seed <= 40; seed++) {
    Round r = newRound(seed); r.x = SPOTS[1]; r.hidden = 1;
    uint32_t calm = 0;
    for (int t = 0; t < 120000 && !r.caught; t += STEP_MS) {
      const Phase was = r.phase;
      step(r, 0, true);
      if (was == Phase::Rest && r.phase == Phase::Warn) {
        moves[(int)r.move]++;
        if (r.move == Move::Check) { spots[r.spot]++; picks++; followed += r.spot == 1; }
        CHECK(calm >= 2500 && r.phaseLen >= (r.move == Move::Check ? 3500u : 2000u));
      }
      calm = r.phase == Phase::Rest ? (was == Phase::Rest ? calm + STEP_MS : STEP_MS) : calm;
    }
  }
  for (int m : moves) CHECK(m > 0);
  for (int s : spots) CHECK(s > 0);
  // Rounds end at the first catch, usually that first followed check; uniform picks would still fail this.
  CHECK(followed * 2 > picks);  // checks favor the occupied spot
  CHECK(newRound(9).candy[0] == newRound(9).candy[0] && newRound(0).seed != 0);
}
// Feed the actual tracker, so fresh-page gates and held fingers match hardware.
// The shell's teaching rule, as a game sees it: taught (the title page, a full ring starts) unless due.
struct StubTeach final : Teach {
  bool due_ = false;
  int dones = 0;
  bool due() const override { return due_; }
  void done() override { dones++; due_ = false; }
};
struct Run {
  Game game;
  InputTracker touch;
  StubTeach teach;
  tilt::Grav gravity = grip::FLAT;
  uint32_t ms = 0, wall = 100000;
  void enter() {
    AppEnter e = {nullptr, nullptr, nullptr, 0, wall, ms};
    e.teach = &teach;
    game.enter(e);
  }
  void frame(bool down = false, int x = 80, int y = 131, uint32_t dt = 10) {
    ms += dt;
    Input in = touch.step(down, x, y, ms);
    in.gx = gravity.x; in.gy = gravity.y; in.gz = gravity.z;
    game.update(wall, ms, in);
  }
  void wait(int n) { for (int i = 0; i < n; i += 10) frame(); }
  void tap(int x = 80, int y = 131) { frame(true, x, y); frame(false, x, y); }
  bool at(const char* screen) { return !strcmp(game.screenName(), screen); }
  // The how-to card's ring fills while held still; taught, a full ring starts the round.
  void settle() { for (int i = 0; i < 300 && at("pumpkin_calibrate"); i++) frame(); }
  void start() {
    enter(); wait(500); tap();
    CHECK(at("pumpkin_calibrate"));
    settle();
    CHECK(at("pumpkin_play"));
  }
  void playing() { start(); wait(500); }  // in Play, past the fresh-page gate
  // Tilted at mg until out of every spot's reach, then levelled until it stops.
  void toOpen(int mg = 400) {
    gravity = grip::gravityFor(mg, 0, grip::FLAT);
    while (nearby(game.round()) >= 0) frame();
    gravity = grip::FLAT; wait(1500);
  }
  void draw() { gfx::textLogReset(); game.render(); }
};
static void grips() {
  const tilt::Grav neutral[] = {grip::FLAT, grip::LEANED, grip::UPRIGHT, grip::FACE_DOWN};
  for (tilt::Grav n : neutral) {
    Run r; r.gravity = n; r.start(); r.wait(600);
    CHECK(r.game.round().x == 80);
    r.gravity = grip::gravityFor(400, 0, n); r.wait(500);
    CHECK(r.game.round().x > 85);
    r.enter(); r.wait(500); r.tap(); r.settle();
    CHECK(r.at("pumpkin_play"));
    r.wait(600);
    CHECK(r.game.round().x == 80);  // the new grip replaced the old neutral
  }
}
// A jolt never fills the ring; held upright after it, the round starts with that grip as level.
static void calibration() {
  Run r; r.enter(); r.wait(500); r.tap();
  r.gravity = {2000, 2000, 2000}; r.wait(3000);
  CHECK(r.at("pumpkin_calibrate"));
  r.gravity = grip::UPRIGHT; r.settle();
  CHECK(r.at("pumpkin_play"));
  r.wait(600); CHECK(r.game.round().x == 80);
}
// Teaching (a first visit, or demo mode): no title page, the card's two lines once the ring is full, a tip starts the
// round (a tap would too), and the round's end is the lesson learned.
static void teaching() {
  Run r; r.teach.due_ = true; r.enter();
  CHECK(r.at("pumpkin_calibrate"));
  r.wait(3000);
  CHECK(r.at("pumpkin_calibrate"));   // the lines wait for the move (or a tap on them: see os/api/howto.h)
  r.gravity = grip::gravityFor(400, 0, grip::FLAT); r.wait(300);
  CHECK(r.at("pumpkin_play") && r.teach.dones == 0);
  r.gravity = grip::FLAT;
  while (r.at("pumpkin_play")) r.frame();
  CHECK(r.teach.dones == 1);
  r.enter(); CHECK(r.at("pumpkin_intro"));
}
static void gatesAndHome() {
  Run r; r.enter(); r.tap();
  CHECK(r.at("pumpkin_intro"));
  r.wait(500); r.tap(); r.wait(200); r.tap();
  CHECK(r.at("pumpkin_calibrate"));
  r.settle();
  CHECK(r.at("pumpkin_play"));
  r.tap(); CHECK(r.game.round().hidden == -1);
  r.wait(500); r.frame(true); CHECK(r.game.round().hidden == 1);
  r.frame(false); CHECK(r.game.round().hidden == -1);
  r.tap(80, 19); CHECK(!r.game.wantsHome() && r.game.round().hidden == -1);  // Home never hides
  for (int i = 0; i < 50; i++) r.frame(true, 80, 19);
  CHECK(!r.game.wantsHome());
  r.frame(true, 40, 60); r.frame(true, 80, 19);
  CHECK(!r.game.wantsHome());
  for (int i = 0; i < 61; i++) r.frame(true, 80, 19);
  CHECK(r.game.wantsHome()); CHECK(!r.game.wantsHome());
  r.frame(); r.enter(); r.wait(500); r.tap(80, 19);
  CHECK(r.game.wantsHome());
}
// The pumpkin hides from the press-down frame while that finger stays on the glass, and comes out on the lift.
static void holdToHide() {
  Run r; r.playing();
  bool hidden = true;
  for (int i = 0; i < 300; i++) { r.frame(true); hidden = hidden && r.game.round().hidden == 1; }
  CHECK(hidden && r.at("pumpkin_play"));  // at once, and through 3 s
  r.frame(false); CHECK(r.game.round().hidden == -1);
  // A worried double tap: hidden all through each press, out after the second lift.
  Run d; d.playing();
  hidden = true;
  for (int press = 0; press < 2; press++) {
    for (int i = 0; i < 12; i++) { d.frame(true); hidden = hidden && d.game.round().hidden == 1; }
    for (int i = 0; i < 10; i++) d.frame(false);
  }
  CHECK(hidden && d.game.round().hidden == -1);
  // A thumb that drifts off the sign while still down keeps it hidden.
  Run t; t.playing(); t.frame(true);
  for (int i = 0; i < 100; i++) t.frame(true, 80, 60);
  CHECK(t.game.round().hidden == 1);
  t.frame(false, 80, 60); CHECK(t.game.round().hidden == -1);
  // Held away from cover: FIND COVER until it rolls in, then hidden on arrival.
  Run c; c.playing(); c.toOpen();
  c.frame(true); CHECK(c.game.round().hidden == -1);
  c.gravity = grip::gravityFor(400, 0, grip::FLAT);
  for (int i = 0; i < 300 && c.game.round().hidden < 0; i++) c.frame(true);
  CHECK(c.game.round().hidden == 2 && c.game.round().x == SPOTS[2]);
}
static void slideOnto() {
  // A finger that lands elsewhere and slides onto the sign hides, and keeps it hidden wherever it goes next.
  Run s; s.playing(); s.frame(true, 80, 60);
  CHECK(s.game.round().hidden == -1);
  for (int i = 0; i < 50; i++) s.frame(true);
  CHECK(s.game.round().hidden == 1);
  for (int i = 0; i < 50; i++) s.frame(true, 80, 60);
  CHECK(s.game.round().hidden == 1);
  s.frame(false, 80, 60); CHECK(s.game.round().hidden == -1);
  // From the ghost onto the sign: it hides, and the lift on the sign is no ghost tap.
  Run g; g.playing();
  for (int i = 0; i < 20; i++) g.frame(true, 34, 42);
  for (int i = 0; i < 50; i++) g.frame(true);
  CHECK(g.game.round().hidden == 1);
  g.frame(false); g.wait(100);
  CHECK(g.game.round().hidden == -1 && !g.game.round().ghostUsed);
  // From Home onto the sign: it hides, and Home's hold stops counting.
  Run h; h.playing();
  for (int i = 0; i < 30; i++) h.frame(true, 80, 19);
  for (int i = 0; i < 100; i++) h.frame(true);
  CHECK(h.game.round().hidden == 1 && !h.game.wantsHome() && h.at("pumpkin_play"));
}
static uint16_t pixels[gfx565::W * gfx565::H];
static uint16_t px(int x, int y) { return pixels[(3 * y + 1) * gfx565::W + 3 * x + 1]; }
static int inBox(uint16_t c, int x0, int y0, int x1, int y1) {
  int n = 0;
  for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) n += px(x, y) == c;
  return n;
}
static int inSign(uint16_t c) { return inBox(c, 36, 119, 124, 143); }
static bool saysNo() { return inSign(CREAM) > 20; }  // the chevrons
static bool shaken() { return px(38, 135) == INK || px(121, 135) == INK; }  // the sign's edge moved 3 px out
// The width (or -1) and x of the text drawn on row y.
static int textW(int y, int* x = nullptr) {
  for (int i = 0; i < gfx::textLogCount; i++)
    if (gfx::textLog[i].y == y) { if (x) *x = gfx::textLog[i].x; return gfx::textLog[i].w; }
  return -1;
}
// Away from cover the sign never looks pressed. A finger there says "no", visible in any frame, for as long as it stays
// and at least a second: the sign shakes and cream chevrons march toward cover in place of the words. Gold: hidden.
static bool findCover(Run& r) {  // renders r: the calm FIND COVER sign, unshaken, no gold, no chevrons
  r.draw();
  return inSign(GOLD) == 0 && inSign(CREAM) == 0 && !shaken() && textW(127) == 59;
}
static void signLooks() {
  Run r; r.playing(); r.tap(34, 42);  // the ghost: a quiet house for the whole test
  r.toOpen();
  CHECK(nearby(r.game.round()) < 0 && r.game.round().velocity == 0);
  CHECK(findCover(r));
  r.frame(true); r.draw();
  CHECK(r.game.round().hidden == -1 && inSign(GOLD) == 0 && shaken());
  bool marching = true;
  for (int i = 0; i < 90; i++) {
    r.frame(true);
    if (i % 20 == 0) { r.draw(); marching = marching && saysNo() && textW(127) < 0; }
  }
  CHECK(marching && inSign(GOLD) == 0);
  for (int i = 0; i < 200; i++) r.frame(true);
  r.draw();
  CHECK(r.game.round().hidden == -1 && saysNo() && inSign(GOLD) == 0);  // still held, 3 s on: still "no"
  r.frame(false); r.wait(1000);
  CHECK(findCover(r));  // let go: done within a second
  r.tap(); r.wait(900); r.draw();
  CHECK(saysNo());  // a quick tap still gets the whole second
  r.wait(110); CHECK(findCover(r));
  Run h; h.playing(); h.frame(true); h.draw();
  CHECK(h.game.round().hidden == 1 && inSign(GOLD) > 0);
}
// Already rolling into reach of the plant: no "no", it just hides on arrival. Levelled short of it, it stops in the
// open, so the same press says "no" (kid playtest 3, m1: nothing changed for a 2 s press), and so does a press while
// rolling in that then under-tilts and stops short, from the frame it can't arrive (kid playtest 4, m1), even once
// that armed finger has drifted off the sign.
static void rollingIn() {
  for (int mode : {0, 1, 2, 3}) {  // tilted on, levelled before the press, levelled just after it, and drifted off
    Run c; c.playing();
    c.gravity = grip::gravityFor(400, 0, grip::FLAT);
    for (int i = 0; i < 1000 && c.game.round().x < SPOTS[2] - (mode == 1 ? 22 : 18); i++) c.frame();
    CHECK(nearby(c.game.round()) < 0 && c.game.round().velocity > 15);
    if (mode == 1) c.gravity = grip::FLAT;
    c.frame(true); c.draw();
    CHECK(c.game.round().hidden == -1 && (saysNo()) == (mode == 1));
    if (mode >= 2) c.gravity = grip::FLAT;
    for (int i = 0; i < 150 && c.game.round().hidden < 0; i++) c.frame(true, 80, mode == 3 ? 60 : 131);
    c.draw();  // 1.5 s on, still held
    CHECK((c.game.round().hidden == 2) == (mode == 0) && (saysNo()) == (mode != 0));
  }
}
// Hidden, the sign is the gold HIDING whatever she does (she never names the spot it hides in: it startles out), and
// the pumpkin sweats only while the beam passes over it.
static void hiddenSign() {
  for (int checking : {2, -1}) for (int search : {0, 1, 2}) {
    View v; v.page = Page::Play; v.hidden = 1; v.nearby = v.cover = 1; v.x = SPOTS[1]; v.checking = checking;
    v.warning = search == 0; v.searching = search > 0; v.shiver = search == 2;
    gfx::textLogReset(); paint::draw(v);
    CHECK(textW(129) == 35 && inSign(GOLD) > 0);  // HIDING
    CHECK((inBox(SKY, 60, 84, 101, 99) > 0) == v.shiver);  // sweat drops
  }
}
// Let out by the named table, a finger slid onto the sign gets the "no" and arms nothing.
static void slidOntoChecked(Run& r) {
  r.frame(false); r.frame(true, 80, 60); r.frame(true); r.draw();
  CHECK(r.game.round().hidden == -1 && saysNo());  // slid on there: "no"
  r.gravity = grip::gravityFor(-400, 0, grip::FLAT);  // and it armed nothing: drifted off, rolled into the chair
  bool reached = false, hid = false;
  for (int i = 0; i < 300 && r.at("pumpkin_play"); i++) {
    r.frame(true, 80, 60);
    reached = reached || nearby(r.game.round()) == 0;
    hid = hid || r.game.round().hidden >= 0;
  }
  CHECK(reached && !hid && r.at("pumpkin_play"));
}
// Hidden at the table when she names it, the pumpkin startles out (kid playtest 4, M1): it hops for 0.4 s, and for
// about 1 s it wears a scared face (wide eyes, a round "o") under a "!" (kid playtest 5, m4: the smile and a 0.4 s "!"
// undersold it). The label says RUN AWAY! and the finger still on the sign gets the chevron "no".
// In reach of the table, a re-press or a finger slid on there gets the "no" and never hides it or arms the hold.
static bool bang() { return inBox(CREAM, 60, 70, 72, 92) > 0; }
static bool scared() { return inBox(CREAM, 71, 84, 90, 100) >= 20; }  // two wide eye whites; the smile has 4 px
static void startleLooks(Run& r) {
  CHECK(r.game.round().x == SPOTS[1]);
  for (int i = 0; i < 20; i++) r.frame(true);  // 0.2 s: the top of the hop
  r.draw();
  CHECK(px(78, 83) == SAGE && bang() && scared());  // its stem up by the tabletop, a "!" and a scared face
  CHECK(textW(49) == 53 && saysNo() && inSign(GOLD) == 0);  // RUN AWAY!, "no"
  for (int i = 0; i < 25; i++) r.frame(true);
  r.draw();
  CHECK(px(78, 83) != SAGE && bang() && scared() && saysNo());  // 0.45 s: landed, still alarmed
  for (int i = 0; i < 60; i++) r.frame(true);
  r.draw();
  CHECK(!bang() && scared() && saysNo());  // 1.05 s: no "!", but still in her reach: still scared, still "no"
}
// In the open by the spot she names, the pumpkin wears the scared face with no hop and no "!" (kid playtest 6, M1).
static void scaredLooks() {
  View v; v.page = Page::Play; v.x = SPOTS[1]; v.nearby = 1; v.checking = 1; v.warning = true; v.scared = true;
  paint::draw(v);
  CHECK(scared() && !bang() && px(78, 83) != SAGE);
  v.scared = false; paint::draw(v);
  CHECK(!scared());
}
static void checkedSign() {
  Run r; r.playing();
  for (int i = 0; i < 60000 && !(warning(r.game.round()) && checking(r.game.round()) == 1); i++) r.frame(true);
  CHECK(warning(r.game.round()) && checking(r.game.round()) == 1 && r.game.round().hidden == -1);
  startleLooks(r);
  r.frame(false); r.frame(true); r.draw();
  CHECK(r.game.round().hidden == -1 && saysNo());  // pressed there: "no"
  for (int i = 0; i < 110; i++) r.frame(true);
  CHECK(r.game.round().hidden == -1);
  slidOntoChecked(r);
}
// FIND COVER's arrow never points at the spot she names, and within its reach the sign never says HOLD TO HIDE.
static void namedSpotArrow() {
  int x = 0;
  for (int checking : {-1, 0, 1}) {  // between the chair and the table, the table nearer
    Round r; r.x = 64;
    if (checking >= 0) stage(r, Move::Check, checking);
    CHECK(coverDir(r) == (checking == 1 ? -1 : 1));
    View v; v.page = Page::Play; v.x = 64; v.checking = checking; v.warning = checking >= 0; v.coverDir = coverDir(r);
    gfx::textLogReset(); paint::draw(v);
    CHECK(textW(127, &x) == 59 && x == (checking == 1 ? 56 : 45));  // FIND COVER: arrow left only if she names it
  }
  for (bool search : {false, true}) {  // out in the open, in reach of the named table
    Round r; r.x = SPOTS[1] + 5; stage(r, Move::Check, 1);
    if (search) r.phase = Phase::Search;
    CHECK(cover(r) == -1 && coverDir(r) == 1);
    View v; v.page = Page::Play; v.x = r.x; v.nearby = 1; v.checking = 1; v.coverDir = coverDir(r);
    v.warning = !search; v.searching = search; v.exposure = search ? 0.5f : 0;
    gfx::textLogReset(); paint::draw(v);
    CHECK(textW(127, &x) == 59 && x == 45 && inSign(CREAM) == 0);  // FIND COVER toward the plant, no HOLD TO HIDE
    CHECK(px(75, 83) != GOLD);  // and the table's in-reach strip stays dark
    CHECK(textW(49) == 53);  // RUN AWAY!: in reach of the spot she names, not THE TABLE? or QUICK! HIDE!
  }
  View t; t.page = Page::Play; t.x = SPOTS[1] + 5; t.nearby = t.cover = 1;
  paint::draw(t); CHECK(px(75, 83) == GOLD);  // in reach, nobody named: lit
  View s; s.page = Page::Play; s.x = 64; s.searching = true; s.exposure = 0.5f;
  gfx::textLogReset(); paint::draw(s);
  CHECK(textW(49) == 71);  // QUICK! HIDE! in a sweep
}
// Coasting past the midpoint between two spots, the arrow turns once, ahead of it, never back and forth (kid playtest
// 4, n1), and stopped there it keeps pointing the way it last rolled. Never rolled, it points to the nearest spot.
static bool arrowLeft(float x, int heading, bool door = false, int spot = -1) {
  Round r; r.x = x; r.heading = heading;
  if (door) r.got = ALL_CANDY;
  if (spot >= 0) stage(r, Move::Check, spot);
  return coverDir(r) < 0;
}
// With all three candies and the chair named, the arrow points out the door only where that run is no longer than
// leaving the chair's beam; from farther right it would cross the beam for longer than a catch takes, so the table
// stays the answer (kid playtest 6, M1; review of the first door arrow). Nothing named, the door changes nothing: there
// x < 49 is in the chair's reach, which shows no arrow.
static void doorArrow() {
  CHECK(!arrowLeft(40, 0, false, 0) && arrowLeft(40, 0, true, 0) && arrowLeft(40, 1, true, 0));  // door 16 = beam 16
  CHECK(!arrowLeft(44, 0, true, 0) && !arrowLeft(60, 0, true, 0) && !arrowLeft(60, -1, true, 0));  // the table
  CHECK(!arrowLeft(60, 0, true) && arrowLeft(60, -1, true));  // nothing named: the nearer cover, band as before
  CHECK(!arrowLeft(100, 0, true, 1));  // the table named, the chair still on the way: the plant is nearer
  for (float x : {40.f, 44.f, 60.f}) {  // following the arrow during the chair's search: out, or under the table
    Round r; r.x = x; r.got = ALL_CANDY; stage(r, Move::Check, 0); r.phase = Phase::Search; r.phaseLen = 600000;
    const float roll = coverDir(r) < 0 ? -500.f : 500.f;
    for (int t = 0; t < 10000 && !r.won && !r.caught && r.hidden < 0; t += STEP_MS) step(r, roll, true);
    CHECK(!r.caught && (r.won || r.hidden == 1));
  }
  Round r; r.x = 40; r.got = ALL_CANDY; stage(r, Move::Check, 0);
  View v; v.page = Page::Play; v.x = r.x; v.checking = 0; v.warning = true; v.doorOpen = true; v.coverDir = coverDir(r);
  int x = 0; gfx::textLogReset(); paint::draw(v);
  CHECK(textW(127, &x) == 59 && x == 56);  // FIND COVER right of a left arrow: to the door
}
static bool arrowLeft(Run& r) {  // as drawn: FIND COVER sits right of a left arrow
  int at = 0; r.draw(); textW(127, &at);
  return at == 56;
}
static void arrowBand() {
  CHECK(!arrowLeft(61, 0) && arrowLeft(61, -1) && !arrowLeft(61, 1) && !arrowLeft(66, -1) && arrowLeft(55, 0));
  bool was = arrowLeft(66, -1);
  int turns = 0;
  for (float x = 66; x > 50; x -= 0.25f) { const bool now = arrowLeft(x, -1); turns += now != was; was = now; }
  CHECK(!arrowLeft(66, -1) && arrowLeft(63, -1) && turns == 1 && was);
  Run r; r.playing(); r.tap(34, 42);  // the ghost: a quiet house
  r.gravity = grip::gravityFor(-400, 0, grip::FLAT);
  while (r.game.round().x > 66) r.frame();  // a frame past toOpen's stop, so it coasts to rest inside the band
  r.gravity = grip::FLAT; r.wait(1500);  // coasts to a stop just past the midpoint, the table still nearer
  const float x = r.game.round().x;
  CHECK(r.game.round().velocity == 0 && x > 58 && x < 64 && arrowLeft(r));
  r.gravity = grip::gravityFor(400, 0, grip::FLAT); r.frame(); r.gravity = grip::FLAT; r.wait(500);
  CHECK(r.game.round().x > x && r.game.round().x < 64 && !arrowLeft(r));  // nudged right: toward the table
}
// A finger crossing the sign in the open arms nothing: drifted off and rolled into cover, the pumpkin stays out.
// A press that began on the sign still hides on arrival, wherever the finger went.
static void crossingSign() {
  for (bool pressedThere : {false, true}) {
    Run r; r.playing(); r.toOpen();
    if (!pressedThere) r.frame(true, 80, 60);
    r.frame(true); r.draw(); CHECK(saysNo());  // reached the sign out in the open: "no"
    for (int i = 0; i < 19; i++) r.frame(true);
    CHECK(r.game.round().hidden == -1);
    for (int i = 0; i < 20; i++) r.frame(true, 80, 60);
    r.gravity = grip::gravityFor(400, 0, grip::FLAT);
    bool reached = false, hid = false;
    for (int i = 0; i < 200 && r.at("pumpkin_play"); i++) {
      r.frame(true, 80, 60);
      reached = reached || nearby(r.game.round()) == 2;
      hid = hid || r.game.round().hidden >= 0;
    }
    CHECK(reached && hid == pressedThere);
  }
}
// The ghost acts on the lift of a press of any length; a thumb already down when the round began does nothing.
static void restingThumb() {
  Run g; g.playing();
  for (int i = 0; i < 250; i++) g.frame(true, 34, 42);
  g.frame(false, 34, 42); g.wait(100); CHECK(g.game.round().ghostUsed);
  // A thumb rests on HIDE while the card's ring fills, stays down as the round starts and lifts mid-round.
  Run t; t.enter(); t.wait(500); t.tap();
  for (int i = 0; i < 300 && t.at("pumpkin_calibrate"); i++) t.frame(true);
  bool out = true;
  for (int i = 0; i < 100; i++) { t.frame(true); out = out && t.game.round().hidden == -1; }
  CHECK(t.at("pumpkin_play") && out);
  t.frame(false); t.wait(100);
  CHECK(t.at("pumpkin_play") && t.game.round().hidden == -1);
  // Started with no finger down, a press on the sign at once counts: held, it hides at the first cover.
  Run q; q.enter(); q.wait(500); q.tap(); q.settle();
  CHECK(q.at("pumpkin_play"));
  q.gravity = grip::gravityFor(400, 0, grip::FLAT);
  bool hid = false;
  for (int i = 0; i < 300 && q.at("pumpkin_play") && !hid; i++) { q.frame(true); hid = q.game.round().hidden >= 0; }
  CHECK(hid);
}
static void results() {
  Run lost; lost.start();
  while (lost.at("pumpkin_play")) lost.frame();
  CHECK(lost.at("pumpkin_catch"));
  lost.tap(); CHECK(lost.at("pumpkin_catch"));
  lost.wait(600); CHECK(lost.at("pumpkin_icing"));
  lost.wait(1600); CHECK(lost.at("pumpkin_lost"));
  lost.tap(); CHECK(lost.at("pumpkin_lost"));
  lost.wait(500); lost.tap(); CHECK(lost.at("pumpkin_play"));
  CHECK(lost.game.round().elapsed == 0 && lost.game.round().exposure == 0);
  Run haunted; haunted.playing(); haunted.tap(34, 42); haunted.frame();
  CHECK(haunted.game.round().ghostUsed);
  while (haunted.at("pumpkin_play")) haunted.frame();
  haunted.wait(2200); CHECK(haunted.at("pumpkin_lost"));
  haunted.wait(500); haunted.tap(); CHECK(haunted.at("pumpkin_play") && !haunted.game.round().ghostUsed);
  haunted.wait(500); haunted.tap(34, 42); haunted.frame();
  CHECK(haunted.game.round().ghostUsed);  // a new round has a new ghost
  Run won; won.start();
  for (int i = 0; i < 18000 && won.at("pumpkin_play"); i++) {
    const Choice c = bot(won.game.round());
    won.gravity = grip::gravityFor((int)c.roll, 0, grip::FLAT);
    won.frame(c.hold);
  }
  CHECK(won.at("pumpkin_won"));
  won.wait(500); won.tap(); CHECK(won.at("pumpkin_play"));
  CHECK(won.game.round().hidden == -1);
  const void* data = nullptr; size_t len = 0;
  CHECK(!won.game.takeSave(&data, &len, true));
  CHECK(!won.game.soundOn(won.ms) && !won.game.asleep());
}
static void heldAcrossPages() {
  Run r; r.start();
  while (r.at("pumpkin_play")) r.frame();
  for (int i = 0; i < 300; i++) r.frame(true);
  CHECK(r.at("pumpkin_lost"));
  r.frame(false); CHECK(r.at("pumpkin_lost"));
  r.tap(); CHECK(r.at("pumpkin_play"));
  r.wait(500);
  // A drag onto Home from the action sign is never a Home hold.
  r.frame(true, 80, 131);
  for (int i = 0; i < 70; i++) r.frame(true, 80, 19);
  CHECK(!r.game.wantsHome());
  r.frame(false); CHECK(r.game.round().hidden == -1);
}
static void clocks() {
  Run r; r.ms = UINT32_MAX - 1400; r.start(); r.wait(600);
  CHECK(r.game.round().elapsed == 600);  // crosses millis rollover
  const uint32_t before = r.game.round().elapsed;
  r.wall = 1; r.frame(); r.wall = UINT32_MAX; r.frame();
  CHECK(r.game.round().elapsed == before + 20);
  r.frame(false, 80, 131, 86400000);
  CHECK(r.game.round().elapsed == before + 120);
  r.enter(); CHECK(r.at("pumpkin_intro") && r.game.round().elapsed == 0);
}
static void auditText() {
  for (int i = 0; i < gfx::textLogCount; i++) {
    const auto b = gfx::textLog[i];
    CHECK(gfx::inCircle(b.x, b.y) && gfx::inCircle(b.x + b.w - 1, b.y));
    CHECK(gfx::inCircle(b.x, b.y + b.h - 1) && gfx::inCircle(b.x + b.w - 1, b.y + b.h - 1));
  }
}
// The ghost sprite, bobbed down 1 px, stays inside its tap box {22,30,24,24} and the glass.
static void ghostSprite() {
  const int left = 34 - ghost::W / 2;
  for (int y = 0; y < ghost::H; y++) for (int x = 0; x < ghost::W; x++) {
    if (ghost::PX[y * ghost::W + x] == ghost::CLEAR) continue;
    for (int top : {31, 32}) {
      const int px = left + x, py = top + y;
      CHECK(px >= 22 && px < 46 && py >= 30 && py < 54 && gfx::inCircle(px, py));
    }
  }
}
// Every 3x3 block is one color, but the shell's home sign at 12 o'clock, drawn at 480 px over the room.
static void crispBlocks() {
  bool crisp = true;
  for (int y = 0; y < 480; y += 3) for (int x = 0; x < 480; x += 3)
    for (int dy = 0; dy < 3 && !(y < 75 && x >= 198 && x < 285); dy++) for (int dx = 0; dx < 3; dx++)
      crisp = crisp && pixels[y * 480 + x] == pixels[(y + dy) * 480 + x + dx];
  CHECK(crisp);
}
// Only the play label sits on row 49. It clears the ghost's tap box {22,30,24,24} while the ghost can be
// tapped (centre x 92) and centres once it's used, off Grandma's glasses.
static void labelRow() {
  for (bool ready : {true, false}) {
    for (int cue = 0; cue < 8; cue++) {
      View v; v.page = Page::Play; v.ghostReady = ready; v.hidden = cue < 4 ? 1 : -1; v.x = SPOTS[1];
      v.rustling = cue == 0 || cue == 1; v.heard = cue == 0 || cue == 2; v.exposure = cue == 3 || cue == 4 ? 0.5f : 0;
      v.distract = cue == 5 ? 100 : 0; v.warning = cue == 6; v.checking = cue == 6 ? 2 : -1; v.doorOpen = cue == 7;
      gfx::textLogReset(); paint::draw(v);
      int found = 0;
      for (int i = 0; i < gfx::textLogCount; i++) {
        const auto b = gfx::textLog[i];
        if (b.y != 49) continue;
        found++;
        CHECK(ready ? b.x >= 46 && 2 * b.x + b.w == 183 : 2 * b.x + b.w == 159);
      }
      CHECK(found == 1);
    }
  }
}
static void renderPages() {
  const Page pages[] = {Page::Intro, Page::Calibrate, Page::Play, Page::Catch, Page::Icing, Page::Lost, Page::Won};
  for (Page page : pages) {
    View v; v.page = page;
    gfx::textLogReset(); paint::draw(v); auditText(); crispBlocks();
    CHECK(page == Page::Icing || page == Page::Calibrate || gfx::textLogCount > 0);   // Calibrate: the card's words, below
    CHECK(pixels[240 * 480 + 240] != 0);
  }
  for (int hidden = -1; hidden < 3; hidden++) {
    View v; v.page = Page::Play; v.hidden = hidden; v.nearby = v.cover = hidden;
    v.searching = true; v.warning = true; v.exposure = 0.6f; v.homeHold = 0.5f;
    v.x = hidden < 0 ? 24 : SPOTS[hidden]; v.beamX = v.x; v.velocity = 10;
    v.animationMs = 350;
    gfx::textLogReset(); paint::draw(v); auditText();
  }
  for (int spot = 0; spot < 3; spot++) {  // spot-check bubble, pointing arm and its label
    View v; v.page = Page::Play; v.warning = true; v.checking = spot;
    gfx::textLogReset(); paint::draw(v); auditText(); crispBlocks();
  }
  {
    View v; v.page = Page::Play; v.doorOpen = true; v.phew = true; v.shiver = true; v.hidden = 0;
    v.x = SPOTS[0]; v.sinceCandy = 100; v.got = ALL_CANDY;
    gfx::textLogReset(); paint::draw(v); auditText(); crispBlocks();
    v.page = Page::Won; gfx::textLogReset(); paint::draw(v); auditText(); crispBlocks();
  }
  for (int quip = 0; quip < QUIPS; quip++) {  // every ending line fits the glass
    for (Page page : {Page::Catch, Page::Lost, Page::Won}) {
      View v; v.page = page; v.quip = (uint8_t)quip;
      gfx::textLogReset(); paint::draw(v); auditText(); crispBlocks();
    }
  }
  for (uint32_t distract : {0u, 100u, 700u, 1400u}) {  // the ghost, its crash, rustle and heard
    View v; v.page = Page::Play; v.ghostReady = distract == 0; v.distract = distract; v.animationMs = distract;
    v.searching = distract == 0; v.warning = distract == 100;
    gfx::textLogReset(); paint::draw(v); auditText(); crispBlocks();
    for (int spot = 0; spot < 3; spot++) {
      v.hidden = spot; v.x = SPOTS[spot]; v.rustling = true; v.heard = spot == 1;
      gfx::textLogReset(); paint::draw(v); auditText(); crispBlocks();
    }
  }
  howto::Card card;   // the how-to card at both of its states, its words in the glass
  card.begin(howto::TRAY, true);
  View v; v.page = Page::Calibrate; v.card = &card;
  gfx::textLogReset(); paint::draw(v); auditText();
  for (uint32_t ms = 0; ms <= 3000; ms += 10) card.step(grip::FLAT, ms, false);
  CHECK(card.phase() == howto::SHOW);
  gfx::textLogReset(); paint::draw(v); auditText();
  CHECK(gfx::textLogCount >= 3);
  v.page = Page::Icing;
  for (uint32_t ms : {400u, 800u, 1590u}) {
    v.pageMs = ms; gfx::textLogReset(); paint::draw(v); auditText();
  }
}
int main() {
  gfx565::target(pixels); gfx::textLogEnabled = true;  // every render test reads these pixels and the text log
  controls(); ghostUndo(); openingSweep(); candyAndDoor(); spotCheck(); mashing(); startled(); namedReach(); checkedSpot(); sweepsAndPhew(); variety(); winnable(); rustle(); rustleOnArrival(); ghostTap(); grips(); calibration(); teaching(); gatesAndHome(); holdToHide(); slideOnto(); signLooks(); rollingIn(); hiddenSign(); checkedSign(); scaredLooks(); namedSpotArrow(); arrowBand(); doorArrow(); crossingSign(); restingThumb(); results(); heldAcrossPages(); clocks(); ghostSprite(); renderPages(); labelRow();
  printf("pumpkin: %d checks passed\n", checks);
}
