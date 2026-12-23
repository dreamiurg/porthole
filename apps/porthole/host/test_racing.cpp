// Rally's app layer: the wheel, every page reachable and drawn, touch rules, pause/resume/replay, and the HUD held
// inside the round glass. The pure race rules are test_racing_rules.cpp.
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include "gfx565.h"
#include "games/racing/game.h"

using namespace racing;
namespace {
tilt::Grav rolled(float degrees, tilt::Grav n = {0, 1000, 0}) {   // positive: the puck turned clockwise
  const float a = degrees * 3.14159265f / 180, c = cosf(a), s = sinf(a);
  return {(int)lroundf(n.x * c + n.y * s), (int)lroundf(n.y * c - n.x * s), n.z};
}

const SaveSlot* racedBefore() {   // a kid who has finished a race before: Rally opens on the track cards
  static const Save s = [] { Save v{}; v.finishes = 1; seal(v); return v; }();
  static const SaveSlot slot{&s, sizeof s};
  return &slot;
}

struct Rig {
  Game g;
  InputTracker tracker;
  uint32_t ms = 1000;
  tilt::Grav grav = {0, 1000, 0};
  std::vector<uint16_t> fb = std::vector<uint16_t>(480 * 480);
  explicit Rig(bool raced = true) {
    static const Profile who = {0, "Sam", 0, 8, 0};
    gfx565::target(fb.data());
    g.enter(AppEnter{&who, &who, raced ? racedBefore() : nullptr, 1, 1000000, ms, false});
  }
  void frame(bool down = false, int x = 0, int y = 0, uint32_t dt = 40) {
    ms += dt;
    Input in = tracker.step(down, x, y, ms);
    in.gx = (int16_t)grav.x; in.gy = (int16_t)grav.y; in.gz = (int16_t)grav.z;
    g.update(1000000 + ms / 1000, ms, in);
    g.render();
  }
  void wait(uint32_t t, uint32_t dt = 40) { for (uint32_t e = 0; e < t; e += dt) frame(false, 0, 0, dt); }
  void tap(const ui::Box& b) { wait(500); frame(true, b.x + b.w / 2, b.y + b.h / 2); frame(true, b.x + b.w / 2, b.y + b.h / 2); frame(); }
  void cards() { if (g.screen() == Game::Screen::Calibrate) tap(paint::SIGN); assert(g.screen() == Game::Screen::Tracks); }
  // A card (on a first race the ring page is already open), then the puck held still: the ring fills, the race counts down.
  void toRace(int track) {
    if (g.screen() == Game::Screen::Tracks) tap(paint::CARD[track]);
    assert(g.screen() == Game::Screen::Calibrate);
    for (int t = 0; t < 3000 && g.screen() == Game::Screen::Calibrate; t += 40) {
      const tilt::Grav held = grav;   // a taught race: its lines up, the first turn of the wheel starts it
      if (g.card().phase() == howto::SHOW) grav = rolled(20, held);
      frame();
      grav = held;
    }
    frame();   // the wheel straight again: what the game last read
    assert(g.screen() == Game::Screen::Race && g.race().phase == Phase::Countdown);
  }
};

void onGlass(Rig& r);   // every line of the current page inside the round glass (below)
bool inside(const ui::Box& b, int margin) {
  for (int k = 0; k < 4; k++) {
    const int x = b.x + (k & 1) * b.w, y = b.y + (k >> 1) * b.h;
    if (!gfx::inCircle(x, y, margin)) return false;
  }
  return true;
}
bool apart(const ui::Box& a, const ui::Box& b) {
  return a.x + a.w + 2 <= b.x || b.x + b.w + 2 <= a.x || a.y + a.h + 2 <= b.y || b.y + b.h + 2 <= a.y;
}

void geometry() {
  using namespace paint;
  assert(inside(PLACE, 2) && apart(PLACE, LAP));   // the place is shown, never tapped
  // Every page's buttons; the home sign (SIGN) sits on every page, so each is apart from it too.
  const ui::Box pages[][8] = {{CARD[0], CARD[1], CARD[2], CARD[3], TIMES, CAR_BTN, TOGETHER, SIGN},
                              {ROCKET_BTN, BOOST_BTN, SIGN, SIGN, SIGN, SIGN, SIGN, SIGN},
                              {RESUME, TRACKS_BTN, SIGN, SIGN, SIGN, SIGN, SIGN, SIGN},
                              {YES, NO, SIGN, SIGN, SIGN, SIGN, SIGN, SIGN},
                              {REPLAY, RESULT_TRACKS, SIGN, SIGN, SIGN, SIGN, SIGN, SIGN},
                              {AGAIN_BIG, FIRST_TRACKS, SIGN, SIGN, SIGN, SIGN, SIGN, SIGN},
                              {PREV_TRACK, NEXT_TRACK, TUNED_CHIP, STOCK_CHIP, SIGN, SIGN, SIGN, SIGN},
                              {MODE_CHIP, STOCK_SW, LOOKS_BTN, POWER_BTN, SIGN, SIGN, SIGN, SIGN},
                              {GROUP_CHIP, PREV_ITEM, NEXT_ITEM, MAIN, SIGN, SIGN, SIGN, SIGN},
                              {GROUP_CHIP, PREV_ITEM, NEXT_ITEM, SPLIT_UNDO, SPLIT_MAIN, SIGN, SIGN, SIGN},
                              {BUY_YES, BUY_NO, SIGN, SIGN, SIGN, SIGN, SIGN, SIGN}};
  for (const auto& page : pages)
    for (int i = 0; i < 8; i++) {
      const bool sign = !memcmp(&page[i], &SIGN, sizeof SIGN);   // a circle at the rim (ui::sign565): its box is not
      assert(page[i].w >= 24 && page[i].h >= 22 && (sign || inside(page[i], 2)));   // whole 8 mm targets, off the bezel
      for (int j = 0; j < i; j++) if (memcmp(&page[i], &page[j], sizeof page[i])) assert(apart(page[i], page[j]));
    }
  // A double tap never passes the item page's Buy and the question's: the question's Buy sits clear of every button
  // the item page can show under the finger.
  for (const ui::Box& b : {MAIN, SPLIT_UNDO, SPLIT_MAIN, PREV_ITEM, NEXT_ITEM}) assert(apart(BUY_YES, b));
  assert(apart(LAP, SIGN) && apart(PLACE, SIGN));   // a grip near 12 o'clock on the chip is no hold of the sign
}

void wheel() {
  const tilt::Grav n = rolled(25);   // any comfortable neutral grip
  assert(controls::steer(n, n) == 0);
  assert(controls::steer(rolled(2, n), n) == 0);           // inside the 3-degree dead zone
  assert(controls::steer(rolled(10, n), n) > 0.3f);         // clockwise steers right
  assert(controls::steer(rolled(-10, n), n) < -0.3f);        // counterclockwise steers left
  assert(controls::steer(rolled(65, n), n) == 1);           // clamped at full lock
  assert(controls::steer({0, 0, -1000}, n) == 0);           // flat on a table: no steering
  assert(!controls::upright({0, 0, -1000}));
}

// The ring page: no Go. Flat, it waits; shaken, the ring drains and nothing starts; held like a wheel and still for
// about a second, the race counts down by itself on the card's track. Back is the way out.
void calibrationGate() {
  Rig r;
  assert(r.g.screen() == Game::Screen::Tracks);   // a kid who has raced before: the cards, as always
  r.tap(paint::CARD[1]);
  assert(r.g.screen() == Game::Screen::Calibrate && !strcmp(r.g.screenName(), "race_calibrate"));
  r.grav = {0, 0, -1000};
  r.wait(3000);
  assert(r.g.screen() == Game::Screen::Calibrate);   // flat never starts a race
  r.tap(paint::SIGN);
  assert(r.g.screen() == Game::Screen::Tracks);
  r.tap(paint::CARD[1]);
  r.grav = rolled(-20);
  r.wait(600);   // more than half a ring
  for (int i = 0; i < 40; i++) { r.grav = rolled(i % 2 ? -5 : -35); r.frame(); }   // shaking: it drains, never starts
  assert(r.g.screen() == Game::Screen::Calibrate);
  r.grav = rolled(-20);
  r.wait(700);
  assert(r.g.screen() == Game::Screen::Calibrate);   // the drained ring fills again from empty
  r.wait(600);
  assert(r.g.screen() == Game::Screen::Race && !strcmp(r.g.screenName(), "race_countdown"));
  assert(r.g.race().track == &TRACK[1] && r.g.race().inventory[BOOST] == 1 && r.g.race().inventory[ROCKET] == 1);
  assert(r.g.buttonsShown() == 3);   // a later race: both buttons and their charge from the start
}

void lowTapOnRaceAgain() {
  for (int dx : {-45, 0, 45})   // a finger landing up to 7 px low of Race again never opens the cards
    for (int off = -4; off < 8; off++) {
      Rig l(false);
      l.toRace(1);
      l.g.debugCmd("lastlap");
      l.wait(5500);
      assert(l.g.screen() == Game::Screen::Results);
      l.tap({80 + dx, paint::AGAIN_BIG.y + paint::AGAIN_BIG.h + off, 1, 1});
      assert(l.g.screen() == (off < 0 ? Game::Screen::Race : Game::Screen::Results) && l.g.race().track == &TRACK[0]);
    }
}

// A kid's first race (no finish on any track yet): the ring page on Desert Canyon, no cards, no taps. No charges and
// no buttons until the first pickup, which shows its button with its callout until pressed. Results: Race again or Tracks.
void firstRace() {
  Rig r(false);
  assert(r.g.screen() == Game::Screen::Calibrate);
  onGlass(r);
  r.toRace(0);
  assert(r.g.race().track == &TRACK[0] && !r.g.race().inventory[BOOST] && !r.g.race().inventory[ROCKET]);
  assert(r.g.buttonsShown() == 0);
  r.wait(3100);   // GO: steer onto the first gate (Desert Canyon's Boost, mid-road)
  r.grav = rolled(-12);
  r.wait(700);
  r.grav = rolled(0);
  for (int t = 0; t < 8000 && !r.g.race().pickups; t += 40) r.frame();
  assert(r.g.race().pickups == 1 && r.g.race().inventory[BOOST] == 1);
  r.frame();
  assert(r.g.buttonsShown() == 1u << BOOST && r.g.coaching(BOOST) && !r.g.coaching(ROCKET));
  onGlass(r);
  r.tap({60, 76, 20, 6});   // the bubble ("Tap to boost!") beside Boost, toward the middle: a press of Boost too
  assert(!r.g.coaching(BOOST) && r.g.race().car[PLAYER].boostMs > 0);
  r.g.debugCmd("lastlap");   // a fixture's fresh race: the first race still (no finish yet)
  assert(r.g.buttonsShown() == 0);
  r.wait(5500);
  assert(r.g.screen() == Game::Screen::Results);
  onGlass(r);
  r.tap(paint::AGAIN_BIG);
  assert(r.g.screen() == Game::Screen::Race && r.g.race().inventory[BOOST] == 1 && r.g.buttonsShown() == 3);
  r.wait(3200);   // GO: each callout came once this visit (Rocket's with its first pickup), so none again
  assert(r.g.race().phase == Phase::Racing && !r.g.coaching(BOOST) && !r.g.coaching(ROCKET));
  r.g.debugCmd("lastlap");
  r.wait(5500);
  assert(r.g.screen() == Game::Screen::Results);
  r.tap(paint::RESULT_TRACKS);   // the second race's Results: the usual three
  assert(r.g.screen() == Game::Screen::Tracks);
  Rig t(false);   // Tracks from the first Results: the cards from now on
  t.toRace(0);
  t.g.debugCmd("lastlap");
  t.wait(5500);
  t.tap(paint::FIRST_TRACKS);
  assert(t.g.screen() == Game::Screen::Tracks);
  Rig b(false);   // Back from the first ring page: the cards; that kid's race is still a first race
  b.tap(paint::SIGN);
  assert(b.g.screen() == Game::Screen::Tracks);
  b.toRace(2);
  assert(b.g.race().track == &TRACK[2] && !b.g.race().inventory[BOOST] && b.g.buttonsShown() == 0);
}

// Demo mode: every entry is a first race. Flat on the table it waits on the ring page; lifted like a wheel and still,
// the ring fills and the card shows its two lines; the first turn of the wheel counts down on Desert Canyon, with no
// charges until the first pickup.
void demoStartsARace() {
  Rig r;
  static const Profile who = {0, "Guest", 0, 8, 0};
  r.grav = {0, 0, -1000};
  AppEnter e{&who, &who, racedBefore(), 1, 1000000, r.ms, false};
  e.demo = true;
  r.g.enter(e);
  r.wait(2000);
  assert(r.g.screen() == Game::Screen::Calibrate && r.g.card().flat() && r.g.card().ring() == 0);   // "Hold it up"
  r.grav = {0, 1000, 0};
  r.wait(2000);   // the ring full: the card's two lines, "Turn to start"
  assert(r.g.screen() == Game::Screen::Calibrate && r.g.card().phase() == howto::SHOW);
  r.grav = rolled(20);   // the first turn of the wheel
  r.wait(300);
  assert(r.g.screen() == Game::Screen::Race && r.g.race().phase == Phase::Countdown && r.g.race().track == &TRACK[0]);
  assert(!r.g.race().inventory[BOOST] && r.g.buttonsShown() == 0);
  // The next stranger taps the "Turn to start" pill (it looks like a button): that starts the race too.
  Rig t;
  t.grav = {0, 1000, 0};
  AppEnter e2{&who, &who, racedBefore(), 1, 1000000, t.ms, false};
  e2.demo = true;
  t.g.enter(e2);
  t.wait(2500);
  assert(t.g.card().phase() == howto::SHOW);
  t.grav = {0, 0, -1000};   // laid flat: a tap would start a race that pauses at once, so it waits
  t.tap({70, 110, 20, 10});
  assert(t.g.screen() == Game::Screen::Calibrate && t.g.card().phase() == howto::SHOW);
  t.grav = {0, 1000, 0};
  t.tap({70, 110, 20, 10});
  assert(t.g.screen() == Game::Screen::Race && t.g.race().phase == Phase::Countdown);
}

void countdownAndButtons() {
  Rig r;
  r.toRace(0);
  r.frame(true, 142, 80); r.frame(); r.frame(true, 18, 80); r.frame();   // during the countdown: spent nothing
  r.wait(3200);
  assert(r.g.race().phase == Phase::Racing && r.g.race().inventory[BOOST] == 1 && r.g.race().inventory[ROCKET] == 1);
  for (int i = 0; i < 20; i++) r.frame(true, 142, 80);   // one press, held: one boost
  r.frame();
  assert(r.g.race().inventory[BOOST] == 0 && r.g.race().car[PLAYER].boostMs > 0);
  r.frame(true, 80, 80); for (int i = 0; i < 5; i++) r.frame(true, 18, 80);   // dragged in from the road: nothing
  r.frame();
  assert(r.g.race().inventory[ROCKET] == 1);
  r.frame(true, 18, 80); r.frame();
  assert(r.g.race().inventory[ROCKET] == 0 && r.g.race().rocketsFired == 1);
}

void pauseHoldAndResume() {
  Rig r;
  r.toRace(2);
  r.wait(5000);
  const ui::Box lap = paint::LAP;
  for (int i = 0; i < 30; i++) r.frame(true, lap.x + 4, lap.y + 4);   // the "1/3" chip held a second: only a number
  r.frame();
  assert(r.g.screen() == Game::Screen::Race);
  for (int i = 0; i < 10; i++) r.frame(true, 80, 12);   // the sign 400 ms, then the finger slides off
  for (int i = 0; i < 20; i++) r.frame(true, 80, 60);
  r.frame();
  assert(r.g.screen() == Game::Screen::Race);
  for (int i = 0; i < 20; i++) r.frame(true, 60, 18);   // a grip brushing the rim beside the sign: no hold
  r.frame();
  assert(r.g.screen() == Game::Screen::Race);
  for (int i = 0; i < 18; i++) r.frame(true, 80, 12);   // a full 600 ms hold of the sign
  assert(r.g.screen() == Game::Screen::Pause);
  const Race frozen = r.g.race();
  for (int i = 0; i < 10; i++) r.frame(true, paint::RESUME.x + 4, paint::RESUME.y + 4);   // the same touch, carried over
  r.frame();
  assert(r.g.screen() == Game::Screen::Pause);
  r.wait(2000);
  assert(!memcmp(&frozen.car, &r.g.race().car, sizeof frozen.car) && frozen.raceMs == r.g.race().raceMs);
  r.tap(paint::RESUME);
  assert(r.g.screen() == Game::Screen::Race);
  r.wait(900);
  assert(r.g.race().raceMs == frozen.raceMs);   // a one-second cue first, then the exact same race goes on
  r.wait(400);
  assert(r.g.race().raceMs > frozen.raceMs);
}

// Pause: Resume, Tracks and the home sign; the last two ask first. Leaving for another card starts that track.
void pauseAndLeave() {
  Rig r;
  r.toRace(3);
  r.wait(4000);
  for (int i = 0; i < 18; i++) r.frame(true, 80, 12);
  r.frame();
  assert(r.g.screen() == Game::Screen::Pause);
  for (const ui::Box& b : {paint::TRACKS_BTN, paint::SIGN}) {
    r.tap(b); assert(r.g.screen() == Game::Screen::Confirm); r.tap(paint::NO); assert(r.g.screen() == Game::Screen::Pause);
  }
  r.tap(paint::TRACKS_BTN); r.tap(paint::YES);
  assert(r.g.screen() == Game::Screen::Tracks);
  r.toRace(2);
  assert(r.g.race().track == &TRACK[2] && r.g.race().raceMs == 0);
  for (int t = 0; t < 4000; t += 40) r.frame();
  for (int i = 0; i < 18; i++) r.frame(true, 80, 12);
  r.frame();
  r.tap(paint::SIGN); r.tap(paint::YES);
  assert(r.g.wantsHome() && !r.g.wantsHome());
}

// The race centers on the grip the ring settled on: no pull left over from the last grip (playtest M1), and turning
// from it steers at once and stays (playtest f1). Laid flat, nothing starts.
void gripPreview() {
  Rig r;
  r.grav = rolled(10);
  r.toRace(0);
  r.wait(4000);
  for (int i = 0; i < 18; i++) r.frame(true, 80, 12);
  r.frame();
  r.tap(paint::TRACKS_BTN); r.tap(paint::YES);
  r.tap(paint::CARD[0]);
  r.grav = rolled(0, {0, 707, -707});   // leaned back, upright in the screen plane
  r.wait(2000);
  assert(r.g.screen() == Game::Screen::Race);
  r.wait(3200);
  assert(fabsf(r.g.steering()) < 0.01f);
  r.grav = rolled(12, {0, 707, -707});
  r.wait(400);
  assert(r.g.steering() > 0.3f);   // turning from the new grip shows at once
  r.wait(1500);
  assert(r.g.steering() > 0.3f);   // ... and stays: holding a turn does not become the new straight
  Rig f;
  f.tap(paint::CARD[0]);
  f.wait(500);
  f.grav = {0, 0, -1000};
  f.wait(3000);
  assert(f.g.screen() == Game::Screen::Calibrate);
}

void gripLost() {
  Rig r;
  r.toRace(0);
  r.wait(4000);
  const tilt::Grav back = {0, 342, -940};   // leaned back 70 degrees from upright: still racing, still steering
  r.grav = back;
  r.wait(1500);
  assert(r.g.screen() == Game::Screen::Race);
  r.grav = rolled(15, back);
  r.wait(400);
  assert(r.g.steering() > 0.5f);
  r.grav = rolled(80);   // a hard turn far past full lock: racing
  r.wait(1000);
  assert(r.g.screen() == Game::Screen::Race && r.g.steering() > 0.9f);
  r.grav = {0, 0, -1000};
  r.wait(200);
  assert(r.g.screen() == Game::Screen::Race);   // a brief wobble is not a lost grip
  r.wait(200);
  assert(r.g.screen() == Game::Screen::Pause && !strcmp(r.g.screenName(), "race_pause"));
  r.tap(paint::RESUME);
  assert(r.g.screen() == Game::Screen::Pause);   // Resume waits for a held wheel
  r.grav = {0, 1000, 0};
  r.tap(paint::RESUME);
  assert(r.g.screen() == Game::Screen::Race);
}

// Fast and slow frames reach the same race: the simulation steps on its own 20 ms clock.
void frameRateInvariant() {
  Rig a, b;
  a.toRace(1); b.toRace(1);
  a.grav = b.grav = rolled(8);
  a.wait(12000, 20);
  b.wait(12000, 60);
  assert(a.g.race().raceMs == b.g.race().raceMs);
  assert(fabsf(a.g.race().car[PLAYER].dist - b.g.race().car[PLAYER].dist) < 2.5f);
}

void finishAndReplay() {
  Rig r;
  r.toRace(0);
  r.wait(500);
  r.g.debugCmd("lastplace");
  r.wait(3600);
  assert(r.g.screen() == Game::Screen::Race && r.g.race().phase == Phase::Finished);   // "Finish!" on the line first
  r.wait(1500);
  assert(r.g.screen() == Game::Screen::Results && r.g.race().place == CARS && !strcmp(r.g.screenName(), "race_results"));
  r.g.debugPrint();
  r.tap(paint::REPLAY);
  const Race& fresh = r.g.race();
  assert(r.g.screen() == Game::Screen::Race && fresh.phase == Phase::Countdown && fresh.inventory[BOOST] == 1 &&
         fresh.inventory[ROCKET] == 1 && !fresh.car[PLAYER].finished && fresh.finishedCount == 0);
  r.g.debugCmd("lastlap");
  r.wait(5500);
  assert(r.g.screen() == Game::Screen::Results);
  r.tap(paint::RESULT_TRACKS);
  assert(r.g.screen() == Game::Screen::Tracks);
  r.g.debugCmd("go");
  r.g.debugCmd("lastlap");
  r.wait(5500);
  r.tap(paint::SIGN);
  assert(r.g.wantsHome());
}

// The save: a sealed blob loads back (older ones: saveMigration); a wrong crc, size or magic
// is ignored (no times, never half a record); only a better time replaces one.
void saveBlob() {
  Save s{};
  s.best[2] = {95000, 30100};
  s.level[2] = -5; s.level[3] = 3; s.mode = HARD;
  seal(s);
  Save back{};
  assert(loadBlob(&s, sizeof s, back) && back.best[2].raceMs == 95000 && back.best[2].lapMs == 30100);
  assert(back.version == SAVE_VERSION && back.level[2] == -5 && back.level[3] == 3 && back.mode == HARD);
  Save bad = s; bad.best[2].raceMs = 1;
  assert(!loadBlob(&bad, sizeof bad, back));
  assert(!loadBlob(&s, sizeof s - 4, back));   // a v2 blob cut to v1's size is not a v1 blob
  Best b{};
  assert(record(b, 100000, 32000) == (BEST_RACE | BEST_LAP) && b.raceMs == 100000);
  assert(!record(b, 101000, 33000) && b.raceMs == 100000 && b.lapMs == 32000);   // slower: kept
  assert(record(b, 102000, 31000) == BEST_LAP && b.raceMs == 100000 && b.lapMs == 31000);   // a lap, not a race
}

// The garage's save (v3): a v2 blob from before the garage loads as a stock car, its times on the Stock board too.
void garageSaveV2() {
  struct V2 { uint32_t magic; uint16_t version, size; Best best[TRACKS]; int8_t level[TRACKS]; uint8_t mode, pad[3]; uint32_t crc; };
  static_assert(sizeof(V2) == SAVE_V2_SIZE, "the shipped v2 layout");
  V2 old{};
  old.best[1] = {88000, 28000}; old.level[1] = 4; old.mode = NORMAL; old.pad[0] = 9;   // v3 reads pad as finishes
  os::save::seal(&old, sizeof old, SAVE_MAGIC, 2);
  Save s{};
  assert(loadBlob(&old, sizeof old, s) && s.version == SAVE_VERSION && s.size == sizeof(Save));
  assert(s.best[1].raceMs == 88000 && s.level[1] == 4 && s.mode == NORMAL);
  assert(s.stock[1] == 880 && !s.stock[0]);   // tenths
  assert(!s.tiers && !s.looks && !s.paint && !s.finishes);
}
// Out-of-range looks and stray bits load as stock; a v3 blob round-trips.
void garageSave() {
  garageSaveV2();
  Save v{}, s{};
  v.tiers = 0x3FF; v.looks = paintBit(3); v.paint = 12; v.stripe = 3; v.stockOn = 1; v.finishes = 7;   // no paint 12; no Lightning
  seal(v);
  assert(loadBlob(&v, sizeof v, s) && s.paint == 0 && s.stripe == 0);
  assert(s.stockOn && s.finishes == 7 && garage::power(s) == PARTS * TIERS);
  v.paint = 4;   // Pink, not owned
  seal(v);
  assert(loadBlob(&v, sizeof v, s) && s.paint == 0);
  v.paint = 3; v.stripe = 2; v.looks = paintBit(3) | stripeBit(2); v.stockOn = 0; v.power = 0x0705;
  v.stock[0] = 900;
  seal(v);
  assert(loadBlob(&v, sizeof v, s) && s.paint == 3 && s.stripe == 2);
  assert(s.power == 0x0705 && s.stock[0] == 900 && !s.stockOn);
}

// Buying a part: tiers in order, the rank opens the second and third, too few stars take nothing, and Undo gives
// every star back while the kid is in the garage.
void partUndo(Save& s, garage::Visit& v);
void partRules() {
  using namespace garage;
  Save s{};
  uint32_t wallet = 34;
  Visit v = begin(s);
  const garage::Item tires{PART, TIRES};
  assert(state(s, wallet, tires) == State::Buy && price(s, tires) == PART_PRICE[0]);
  assert(buy(s, &wallet, tires, v) && tier(s, TIRES) == 1 && wallet == 24 && power(s) == 1);
  assert(state(s, wallet, tires) == State::Locked && unlockAt(s, tires) == RANK_AT[RACER]);   // Rookie: tier 1 only
  assert(!buy(s, &wallet, tires, v) && tier(s, TIRES) == 1 && wallet == 24);
  s.finishes = RANK_AT[RACER];
  assert(rank(s.finishes) == RACER && state(s, wallet, tires) == State::Short);
  assert(!buy(s, &wallet, tires, v) && wallet == 24);
  partUndo(s, v);
}
void partUndo(Save& s, garage::Visit& v) {   // a Racer, tier 1 bought this visit
  using namespace garage;
  const garage::Item tires{PART, TIRES};
  uint32_t wallet = 30;
  assert(buy(s, &wallet, tires, v) && tier(s, TIRES) == 2 && wallet == 5);
  assert(state(s, 999, tires) == State::Locked && unlockAt(s, tires) == RANK_AT[CHAMPION]);
  assert(canUndo(s, tires, v) && undo(s, &wallet, tires, v) && tier(s, TIRES) == 1 && wallet == 30);
  assert(undo(s, &wallet, tires, v) && tier(s, TIRES) == 0 && wallet == 40);
  assert(!canUndo(s, tires, v) && !undo(s, &wallet, tires, v) && wallet == 40);   // nothing left this visit bought
}
// Looks: bought, worn at once; Equip puts an owned one back on; Undo, while worn, puts back what the car wore coming
// in; leaving the garage keeps a look for good.
void lookRules() {
  using namespace garage;
  Save s{};
  uint32_t wallet = 40;
  Visit v = begin(s);
  const garage::Item pink{PAINT, 4}, flames{STRIPE, 2}, red{PAINT, 0};
  assert(state(s, wallet, pink) == State::Buy && buy(s, &wallet, pink, v) && s.paint == 4 && wallet == 30);
  assert(state(s, wallet, pink) == State::Wearing && state(s, wallet, red) == State::Equip);
  wear(s, red);
  assert(s.paint == 0 && !canUndo(s, pink, v) && state(s, wallet, pink) == State::Equip);   // not on the car: no Undo
  wear(s, pink);
  assert(canUndo(s, pink, v) && undo(s, &wallet, pink, v) && s.paint == 0 && wallet == 40);
  assert(!(s.looks & paintBit(4)));
  assert(buy(s, &wallet, flames, v) && s.stripe == 2 && wallet == 25);
  v = begin(s);   // left the garage: the stripe stays for good
  assert(!canUndo(s, flames, v) && !undo(s, &wallet, flames, v) && s.stripe == 2 && wallet == 25);
}
// Champion: every tier of every part, Power 15; the Stock switch races with none of it and keeps it all.
void garageRules() {
  using namespace garage;
  partRules();
  lookRules();
  Save s{};
  Visit v = begin(s);
  s.finishes = RANK_AT[CHAMPION];
  uint32_t wallet = 99999;
  for (int p = 0; p < PARTS; p++) for (int t = 0; t < TIERS; t++) assert(buy(s, &wallet, garage::Item{PART, (uint8_t)p}, v));
  const garage::Item tires{PART, TIRES};
  assert(power(s) == PARTS * TIERS && state(s, wallet, tires) == State::Full && !buy(s, &wallet, tires, v));
  assert(wallet == 99999 - PARTS * (10 + 25 + 50));
  uint8_t k[PARTS];
  kit(s, k);
  assert(k[ENGINE] == 3 && k[NITRO] == 3 && racePower(s) == 15);
  s.stockOn = 1;
  kit(s, k);
  assert(!k[ENGINE] && !k[NITRO] && racePower(s) == 0 && power(s) == 15);
  assert(!anyToBuy(s, 0) && anyToBuy(s, 5));   // Blue, 5 stars
  Save z{};   // a null wallet (no shell) buys nothing
  Visit zv = begin(z);
  assert(!buy(z, nullptr, garage::Item{PAINT, 1}, zv) && !z.looks);
}

Save taken(Rig& r) {   // the save the game hands the shell now
  const void* data = nullptr; size_t len = 0;
  Save s{};
  assert(r.g.takeSave(&data, &len, true) && loadBlob(data, len, s));
  return s;
}
void onGlass(Rig& r) {   // every line of the current page inside the round glass
  gfx::textLogEnabled = true;
  gfx::textLogReset();
  r.frame();
  gfx::textLogEnabled = false;
  for (int i = 0; i < gfx::textLogCount; i++) {
    const gfx::TextBox& t = gfx::textLog[i];
    if (!inside({t.x, t.y, t.w, t.h}, 1)) printf("off glass: %s %d %d %d %d\n", r.g.screenName(), t.x, t.y, t.w, t.h);
    assert(inside({t.x, t.y, t.w, t.h}, 1));
  }
}
// Looks through their pages: Car from the cards, a paint bought on its own question page (No first), Undo, a hint
// for a price out of reach, a stripe bought.
void shopLooks(Rig& r, const uint32_t& wallet) {
  using S = Game::Screen;
  r.tap(paint::CAR_BTN);
  assert(r.g.screen() == S::Garage && !strcmp(r.g.screenName(), "race_garage"));
  onGlass(r);
  r.tap(paint::LOOKS_BTN);
  assert(r.g.screen() == S::Shop);
  onGlass(r);
  r.tap(paint::MAIN);   // Red, on the car: nothing to do
  assert(r.g.screen() == S::Shop && wallet == 12);
  r.tap(paint::NEXT_ITEM);   // Blue, 5
  r.tap(paint::MAIN);
  assert(r.g.screen() == S::Buy && !strcmp(r.g.screenName(), "race_buy"));
  onGlass(r);
  r.tap(paint::BUY_NO);
  assert(r.g.screen() == S::Shop && wallet == 12);
  r.tap(paint::MAIN);
  r.tap(paint::BUY_YES);
  assert(r.g.screen() == S::Shop && wallet == 7);
  onGlass(r);
  Save mine = taken(r);
  assert(mine.paint == 1 && (mine.looks & paintBit(1)) && !r.g.saveUrgent());   // checkpointed with the stars it cost
  r.tap(paint::SPLIT_UNDO);
  mine = taken(r);
  assert(wallet == 12 && mine.paint == 0 && !mine.looks);
  for (int i = 0; i < 6; i++) r.tap(paint::NEXT_ITEM);   // Gold, 20: too few
  r.tap(paint::MAIN);
  assert(r.g.screen() == S::Shop && wallet == 12);   // a hint, no question page
  onGlass(r);
  r.tap(paint::GROUP_CHIP);   // Stripes: Racing stripe 10
  r.tap(paint::NEXT_ITEM);
  r.tap(paint::MAIN);
  r.tap(paint::BUY_YES);
  assert(wallet == 2);
  r.tap(paint::SIGN);
}
// A part and its locked next tier (Undo beside it), the Stock switch, and Back ending the visit.
void shopPower(Rig& r, const uint32_t& wallet) {
  using S = Game::Screen;
  r.tap(paint::POWER_BTN);
  onGlass(r);
  r.g.debugCmd("stars 40");
  r.tap(paint::MAIN);   // Engine tier 1
  r.tap(paint::BUY_YES);
  assert(wallet == 30);
  onGlass(r);   // tier 2 waits for Racer: Locked, with Undo beside it
  r.tap(paint::SPLIT_MAIN);
  assert(r.g.screen() == S::Shop && wallet == 30);
  r.tap(paint::SIGN);
  r.tap(paint::STOCK_SW);
  onGlass(r);
  r.tap(paint::SIGN);   // the visit ends: no more Undo
  assert(r.g.screen() == S::Tracks);
  onGlass(r);
  const Save mine = taken(r);
  assert(mine.stripe == 1 && garage::tier(mine, ENGINE) == 1 && mine.stockOn);
}
// A Stock race (Power 0) goes on both boards with a star; a tuned one, the Engine on, only on Tuned; the fifth finish
// makes the kid a Racer, said on Results.
void tunedRaces(Rig& r, const uint32_t& wallet) {
  r.toRace(0);
  assert(r.g.race().tier[ENGINE] == 0);
  r.wait(500);
  r.g.debugCmd("lastplace");
  r.wait(5200);
  assert(r.g.screen() == Game::Screen::Results && wallet == 31);
  onGlass(r);
  Save mine = taken(r);
  assert(mine.finishes == 1 && mine.stock[0] == tenths(r.g.race().car[PLAYER].finishMs));
  assert(mine.best[0].raceMs == r.g.race().car[PLAYER].finishMs);
  r.tap(paint::FIRST_TRACKS);   // this kid's first race: Race again or Tracks
  r.tap(paint::CAR_BTN);
  r.tap(paint::STOCK_SW);
  r.tap(paint::SIGN);
  r.toRace(0);
  assert(r.g.race().tier[ENGINE] == 1 && r.g.race().kit.top > 1);
  r.wait(500);
  r.g.debugCmd("lastplace");
  r.wait(5200);
  assert(wallet == 32 && taken(r).finishes == 2);
  onGlass(r);
  r.g.debugCmd("finishes 4");
  r.tap(paint::REPLAY);
  r.g.debugCmd("lastplace");
  r.wait(5200);
  assert(r.g.screen() == Game::Screen::Results && taken(r).finishes == 5);
  onGlass(r);
  r.g.debugPrint();
}
// The garage through its pages, for a kid whose sibling already has Stock and Tuned times.
void garageFlow() {
  static const Profile all[2] = {{0, "Oki", 0, 9, 0}, {1, "WWWWWWWW", 1, 7, 0}};
  Save oki{};
  oki.best[0] = {91000, 30000}; oki.stock[0] = 930; oki.power = 7; seal(oki);
  const SaveSlot slots[2] = {{&oki, sizeof oki}, {nullptr, 0}};
  uint32_t wallet = 12;
  Rig r;
  r.g.enter(AppEnter{&all[1], all, slots, 2, 1000000, r.ms, false, &wallet});
  r.cards();   // never raced: the ring page first
  shopLooks(r, wallet);
  shopPower(r, wallet);
  tunedRaces(r, wallet);
}

// Rally's pay goes through the skills engine: a solo finish 1 star for the first five a day, together 2 for the first
// five, and the engine stops it at its play cap for the day (skills::PLAY_DAY, every game that teaches nothing).
void pay() {
  uint32_t wallet = 0;
  purse::Day d;
  skills::Book book{};
  const uint32_t day = 86400 * 20000;
  uint32_t got = 0;
  for (int i = 0; i < 7; i++) got += purse::payFinish(&book, &wallet, d, day + 100, false);
  assert(got == 5 && wallet == 5 && book.playStars == 5);
  for (int i = 0; i < 5; i++) got += purse::payFinish(&book, &wallet, d, day + 200, true);
  assert(got == skills::PLAY_DAY && wallet == 10 && d.joint == 5);   // two, two, then one: the cap
  assert(purse::payFinish(&book, &wallet, d, day + 86400, false) == 1 && wallet == 11);   // a new day
  book.playStars = skills::PLAY_DAY;   // another game used today's play stars up
  assert(purse::payFinish(&book, &wallet, d, day + 86400, false) == 0 && wallet == 11);
  assert(purse::payFinish(nullptr, &wallet, d, day + 86400, false) == 1);   // no book (a test): uncapped
}
// A finish in the game pays through the kid's book: one star short of the cap pays one, the next finish none, and
// Results says only what was paid.
void payCap() {
  static const Profile all[1] = {{0, "Oki", 0, 9, 0}};
  const SaveSlot slots[1] = {{nullptr, 0}};
  uint32_t wallet = 0;
  skills::Book book{};
  book.day = 1000000 / 86400; book.playStars = skills::PLAY_DAY - 1;
  Rig r;
  r.g.enter(AppEnter{&all[0], all, slots, 1, 1000000, r.ms, false, &wallet, nullptr, 0, &book});
  r.toRace(0);
  r.wait(500);
  r.g.debugCmd("lastplace");
  r.wait(5200);
  assert(r.g.screen() == Game::Screen::Results && wallet == 1 && book.playStars == skills::PLAY_DAY);
  r.tap(paint::REPLAY);
  r.g.debugCmd("lastplace");
  r.wait(5200);
  assert(r.g.screen() == Game::Screen::Results && wallet == 1);
  onGlass(r);   // no "+0" line
}

// Three kids share the board: everyone's best on the track, fastest first, this kid's row marked; a slower race
// keeps the record, a faster one becomes the new best and is handed to the shell once.
void leaderboard() {
  static const Profile all[3] = {{0, "Oki", 0, 9, 0}, {1, "Sam", 1, 7, 0}, {2, "Kai", 2, 6, 0}};
  Save oki{}, kai{};
  oki.best[0] = {91200, 29800}; seal(oki);
  kai.best[0] = {99000, 32000}; seal(kai);
  const uint8_t junk[8] = {1, 2, 3};
  const SaveSlot slots[3] = {{&oki, sizeof oki}, {junk, sizeof junk}, {&kai, sizeof kai}};
  Rig r;
  r.g.enter(AppEnter{&all[1], all, slots, 3, 1000000, r.ms, false});
  const void* data = nullptr; size_t len = 0;
  assert(!r.g.takeSave(&data, &len, true));   // nothing new yet
  r.toRace(0);
  r.wait(500);
  r.g.debugCmd("lastplace");
  r.wait(5200);
  assert(r.g.screen() == Game::Screen::Results);
  assert(r.g.takeSave(&data, &len, true) && len == sizeof(Save) && !r.g.takeSave(&data, &len, true));
  Save mine{};
  assert(loadBlob(data, len, mine) && mine.best[0].raceMs == r.g.race().car[PLAYER].finishMs);
  assert(mine.level[0] == -2 && mine.level[1] == 0 && mine.level[3] == 0);   // fourth: down two; unraced: never below 0
  gfx::textLogEnabled = true; gfx::textLogReset();
  r.frame();
  gfx::textLogEnabled = false;
  for (int i = 0; i < gfx::textLogCount; i++) assert(inside({gfx::textLog[i].x, gfx::textLog[i].y, gfx::textLog[i].w, gfx::textLog[i].h}, 1));
  r.tap(paint::REPLAY);
  r.g.debugCmd("lastplace");   // the same short fixture: no better time, but the level moved, so a save
  r.wait(5200);
  assert(r.g.takeSave(&data, &len, true) && loadBlob(data, len, mine) && mine.best[0].raceMs == r.g.race().car[PLAYER].finishMs);
  assert(mine.level[0] == -4 && mine.level[1] == 0);
  r.g.debugCmd("level -16");
  assert(r.g.takeSave(&data, &len, true));   // the fixture's level is saved
  r.g.debugCmd("lastplace");   // at the floor a loss leaves the level: only the finish is counted (the rank)
  r.wait(5200);
  const uint8_t finished = mine.finishes;
  mine = taken(r);
  assert(r.g.race().level == LEVEL_MIN && mine.level[0] == LEVEL_MIN && mine.finishes == finished + 1);
  r.g.debugCmd("level 99");   // clamped to the top; a runaway win there stays there
  r.g.debugCmd("lastlap");
  r.wait(5200);
  assert(r.g.takeSave(&data, &len, true) && loadBlob(data, len, mine) && mine.level[0] == clampLevel(LEVEL_MAX, 0));
  assert(mine.level[1] == LEVEL_SEED_MAX && mine.level[3] == LEVEL_SEED_MAX);   // a new track still starts gently
  r.g.debugPrint();
}

// Times, straight from the track cards: every kid's board without a race, the arrows going round the four tracks
// (an empty one too), Back to the cards; looking saves nothing, and the widest 8-letter names stay on the glass.
void timesPage() {
  static const Profile all[3] = {{0, "WWWWWWWW", 0, 9, 0}, {1, "Sam", 1, 7, 0}, {2, "MMMMMMMM", 2, 6, 0}};
  Save a{}, b{};
  a.best[0] = {91200, 31800}; a.best[1] = {599900, 599900}; a.power = 0xFFFF; seal(a);   // P15 rows: the widest
  b.best[0] = {99000, 29800}; b.best[1] = {598000, 0}; seal(b);
  const SaveSlot slots[3] = {{&a, sizeof a}, {nullptr, 0}, {&b, sizeof b}};
  Rig r;
  r.g.enter(AppEnter{&all[1], all, slots, 3, 1000000, r.ms, false});
  r.cards();
  r.tap(paint::TIMES);
  assert(r.g.screen() == Game::Screen::Board && !strcmp(r.g.screenName(), "race_board"));
  gfx::textLogEnabled = true;
  for (int k = 0; k < TRACKS + 1; k++) {
    gfx::textLogReset();
    r.frame();
    for (int i = 0; i < gfx::textLogCount; i++) {
      const gfx::TextBox& t = gfx::textLog[i];
      if (!inside({t.x, t.y, t.w, t.h}, 1)) printf("off glass: track %d %d %d %d %d\n", k, t.x, t.y, t.w, t.h);
      assert(inside({t.x, t.y, t.w, t.h}, 1));
    }
    r.tap(paint::NEXT_TRACK);
  }
  gfx::textLogEnabled = false;
  r.tap(paint::STOCK_CHIP);   // the Stock board: a v2 kid's times were all stock
  onGlass(r);
  r.tap(paint::TUNED_CHIP);
  r.tap(paint::PREV_TRACK);
  r.tap(paint::PREV_TRACK);
  r.g.debugPrint();   // track 3, then: the arrows wrap both ways
  r.tap(paint::SIGN);
  assert(r.g.screen() == Game::Screen::Tracks);
  const void* data = nullptr; size_t len = 0;
  assert(!r.g.takeSave(&data, &len, true));
  r.tap(paint::CARD[2]);   // the cards still work after
  assert(r.g.screen() == Game::Screen::Calibrate);
}

// The rivals' chip, in the garage, cycles Auto, Easy, Normal, Hard and back, saving at once. A fixed setting races at its own
// level and leaves the adaptive levels alone; the setting is the kid's own, back on the next entry.
void modes() {
  static const Profile all[2] = {{0, "Oki", 0, 9, 0}, {1, "Sam", 1, 6, 0}};
  Save oki{};
  oki.mode = EASY; oki.level[0] = 5; oki.best[0] = {91000, 30000};
  seal(oki);
  const SaveSlot slots[2] = {{&oki, sizeof oki}, {nullptr, 0}};
  Rig r;
  r.g.enter(AppEnter{&all[0], all, slots, 2, 1000000, r.ms, false});
  r.toRace(0);
  assert(r.g.race().level == EASY_LEVEL);   // Oki's own setting
  r.wait(500);
  r.g.debugCmd("lastlap");   // a win on Easy: a record, but her adaptive level stays 5
  r.wait(5200);
  const void* data = nullptr; size_t len = 0;
  Save mine{};
  assert(r.g.screen() == Game::Screen::Results && r.g.race().place == 1);
  assert(r.g.takeSave(&data, &len, true) && loadBlob(data, len, mine) && mine.level[0] == 5 && mine.mode == EASY);
  r.tap(paint::RESULT_TRACKS);
  r.tap(paint::CAR_BTN);
  const uint8_t order[] = {NORMAL, HARD, AUTO, EASY};
  for (uint8_t want : order) {
    r.tap(paint::MODE_CHIP);
    assert(r.g.saveUrgent());   // checkpointed at once, not on the 5 s cadence
    assert(r.g.screen() == Game::Screen::Garage && r.g.takeSave(&data, &len, true) && loadBlob(data, len, mine) && mine.mode == want);
  }
  r.tap(paint::MODE_CHIP); r.tap(paint::MODE_CHIP);   // Hard
  r.tap(paint::SIGN);
  r.g.debugCmd("lastplace");
  assert(r.g.race().level == HARD_LEVEL[0]);
  r.wait(5200);
  assert(r.g.takeSave(&data, &len, true) && loadBlob(data, len, mine) && mine.level[0] == 5 && mine.mode == HARD);
  Rig sam;   // Sam has no save: Auto, at his own level
  sam.g.enter(AppEnter{&all[1], all, slots, 2, 1000000, sam.ms, false});
  sam.toRace(0);
  assert(sam.g.race().level == 0);
  sam.g.debugPrint();
}

// Older and newer blobs: a v1 blob (before levels) loads with every level 0 and Auto; a setting this firmware does
// not know loads as Auto.
void saveMigration() {
  Save s{}, back{};
  s.level[2] = -5; s.mode = MODES;
  seal(s);
  assert(loadBlob(&s, sizeof s, back) && back.mode == AUTO && back.level[2] == -5);
  struct V1 { uint32_t magic; uint16_t version, size; Best best[TRACKS]; uint32_t crc; } v1 = {SAVE_MAGIC, 1, 44, {}, 0};
  static_assert(sizeof(V1) == SAVE_V1_SIZE, "the shipped v1 layout");
  v1.best[1] = {88000, 28000};
  v1.crc = os::crc32(&v1, sizeof v1 - 4);
  Save old{};
  old.level[1] = 9; old.mode = EASY;   // must be overwritten, not merged
  assert(loadBlob(&v1, sizeof v1, old) && old.best[1].raceMs == 88000 && old.version == SAVE_VERSION && old.mode == AUTO);
  for (int8_t l : old.level) assert(l == 0);
  // A v2 save as released, from before the tracks' tops moved (Desert Canyon's was 18): it loads at today's top.
  Save v2{};
  v2.best[0] = {91000, 30000}; v2.level[0] = 18;
  seal(v2);
  static const Profile oki = {0, "Oki", 0, 9, 0};
  const SaveSlot slot = {&v2, sizeof v2};
  Rig r;
  r.g.enter(AppEnter{&oki, &oki, &slot, 1, 1000000, r.ms, false});
  const void* data = nullptr; size_t len = 0;   // the clamp alone is written back
  assert(r.g.takeSave(&data, &len, true) && loadBlob(data, len, back) && back.level[0] == clampLevel(LEVEL_MAX, 0));
  r.toRace(0);
  assert(r.g.race().level == clampLevel(LEVEL_MAX, 0) && clampLevel(LEVEL_MAX, 0) < 18);
}

// The first tap on the track page acts, whatever it hits, as soon as the 450 ms fresh-touch gate opens, at the
// emulator's 33 ms frames and a 66 ms touch (the pass-3 report was a tap inside the gate: ignored by design).
void firstTapAfterEntry() {
  const ui::Box targets[] = {paint::CARD[0], paint::CARD[1], paint::CARD[2], paint::CARD[3], paint::SIGN, paint::TIMES, paint::CAR_BTN};
  for (const ui::Box& b : targets) {
    Rig r;
    r.wait(ui::FreshGate::FRESH_MS + 33, 33);
    const int x = b.x + b.w / 2, y = b.y + b.h / 2;
    r.frame(true, x, y, 33); r.frame(true, x, y, 33); r.frame(false, x, y, 33);
    assert(r.g.screen() != Game::Screen::Tracks || r.g.wantsHome());
  }
}
// Every glyph drawn on every page stays on the glass.
void textOnGlass() {
  Rig r;
  gfx::textLogEnabled = true;
  auto check = [&] {
    gfx::textLogReset();
    r.frame();
    for (int i = 0; i < gfx::textLogCount; i++) {
      const gfx::TextBox& t = gfx::textLog[i];
      if (!inside({t.x, t.y, t.w, t.h}, 1)) printf("off glass: %s %d %d %d %d\n", r.g.screenName(), t.x, t.y, t.w, t.h);
      assert(inside({t.x, t.y, t.w, t.h}, 1));
    }
  };
  check();
  r.tap(paint::CARD[3]); check();
  r.wait(600); check();
  r.toRace(3); check();
  r.wait(9000); check();
  for (int i = 0; i < 18; i++) r.frame(true, 80, 12);
  r.frame(); check();
  r.tap(paint::SIGN); check();
  gfx::textLogEnabled = false;
  r.g.debugCmd("tracks"); r.g.debugCmd("track 2"); r.g.debugCmd("calibrate");
  assert(r.g.screen() == Game::Screen::Calibrate);
  (void)paint::icon();
  assert(paint::icon().w == 38 && paint::icon().h == 28);
}

// A race with the player alone `ahead` m before the middle of feature f, at x; rivals parked far behind.
Race alone(int track, const Feature& o, float ahead, float x, int level) {
  Race r;
  start(r, TRACK[track], 5, level);
  r.phase = Phase::Racing;
  for (Car& c : r.car) { c.dist = -500; c.speed = 0; }
  Car& p = r.car[PLAYER];
  p.dist = featureAt(TRACK[track], o) + featureLen(TRACK[track], o) / 2 - ahead;
  p.x = x; p.speed = 1;
  return r;
}
// Every obstacle hits where it is drawn: it is drawn as wide as it hits, a car passing it with a few pixels of clear
// road between the two pictures never hits, and one overlapping it by a few pixels hits once, while the obstacle is
// drawn level with the car (its middle between the car's dist and the top of the car's picture).
void obstaclesHitWhereDrawn() {
  const float PX = 1 / paint::pxPerHalfWidth();   // a pixel at the car's depth, in road half-widths
  assert(fabsf(paint::carHalf() - CAR_HALF_W) < 2 * PX && fabsf(paint::carReach() - CAR_REACH) < 0.05f);
  for (int t = 0; t < TRACKS; t++)
    for (int f = 0; f < TRACK[t].nFeatures; f++) {
      const Feature& o = TRACK[t].features[f];
      if (o.kind != Kind::Obstacle) continue;
      const float half = paint::obstacleHalf(t, o), ox = o.x / 100.0f;
      assert(fabsf(half - o.w / 100.0f) < 2 * PX);
      for (int side = -1; side <= 1; side += 2)
        for (float gap : {4 * PX, -4 * PX}) {
          const float x = ox + side * (half + paint::carHalf() + gap);
          Race r = alone(t, o, 15, x, LEVEL_MAX);
          for (int n = 0; n < 45; n++) {
            r.car[PLAYER].x = x; r.car[PLAYER].vx = 0;   // held on its line
            const uint32_t before = r.impacts;
            step(r, Controls{});
            const float ahead = featureAt(TRACK[t], o) + featureLen(TRACK[t], o) / 2 - r.car[PLAYER].dist;
            if (r.impacts != before) assert(ahead >= -0.01f && ahead <= paint::carReach());
          }
          assert(r.impacts == (gap > 0 ? 0u : 1u));
        }
    }
}
// Cars touch where they are drawn: a car following a rival with a little road visible between the two pictures, or
// alongside with a few pixels between them, never touches it; a few pixels of overlap is one bump. The rival is the
// pace-setter, whose lane (+0.45) is on the far side: any drift in a step only widens the gap.
void carsTouchWhereDrawn() {
  const float PX = 1 / paint::pxPerHalfWidth();
  const float reach = paint::carReach(), side = 2 * paint::carHalf();
  struct Case { float gap, dx; bool touch; };
  const Case cases[] = {{reach + 0.15f, 0, false}, {reach - 0.15f, 0, true},   // tailgating, a clear row vs overlap
                        {0, side + 4 * PX, false}, {0, side - 4 * PX, true}};  // alongside
  for (const Case& k : cases) {
    Race r;
    start(r, TRACK[0], 5, 0);
    r.phase = Phase::Racing;
    for (int i = 0; i < CARS; i++) { r.car[i].dist = -500.0f - 50 * i; r.car[i].speed = 0; }
    Car &p = r.car[PLAYER], &o = r.car[3];
    int bumps = 0;
    for (int n = 0; n < 40; n++) {   // a straight, both held on their lines at the same speed
      p.dist = 20 + n * 0.6f; p.x = 0; p.vx = 0; p.speed = 1;
      o.dist = p.dist + k.gap; o.x = k.dx; o.vx = 0; o.speed = 1; o.top = 1;
      const bool before = r.contact & 4;   // the pair (player, rival 3)
      step(r, Controls{});
      if (!k.touch) assert(fabsf(o.x - p.x) >= k.dx - PX / 4);   // the step kept (or widened) the gap it set
      bumps += (r.contact & 4) && !before;
    }
    assert(bumps == (k.touch ? 1 : 0));
  }
}
// A Pro hazard is drawn from its rung up and not below it.
void proHazardsDrawn() {
  std::vector<uint16_t> fb(480 * 480), below(480 * 480);
  gfx565::target(fb.data());
  auto frame = [&](int t, const Feature& o, int rung) {
    const Race r = alone(t, o, 12, o.x > 0 ? -0.6f : 0.6f, rung - LEVEL_SHIFT[t]);
    assert(r.rung == rung);
    paint::View v;
    v.page = paint::Page::Race; v.race = &r; v.track = t;
    paint::draw(v);
  };
  for (int t = 0; t < TRACKS; t++)
    for (int f = 0; f < TRACK[t].nFeatures; f++) {
      const Feature& o = TRACK[t].features[f];
      if (!o.rung) continue;
      frame(t, o, o.rung - 1);
      below = fb;
      frame(t, o, o.rung);
      int changed = 0;
      for (int i = 0; i < 480 * 480; i++) changed += fb[i] != below[i];
      assert(changed > 100);   // the rungs differ only in this hazard: rivals are parked and alike from 18 up
      bool other = false;      // with no lower Pro hazard in view, the rung below looks like the top of the ladder
      for (int g = 0; g < TRACK[t].nFeatures; g++) {
        const float d = featureAt(TRACK[t], TRACK[t].features[g]) - featureAt(TRACK[t], o);
        other = other || (TRACK[t].features[g].rung && TRACK[t].features[g].rung < o.rung && d > -30 && d < 250);
      }
      if (other) continue;
      frame(t, o, LADDER_RUNGS);
      assert(fb == below);
    }
}
}  // namespace

int main() {
  obstaclesHitWhereDrawn();
  proHazardsDrawn();
  firstTapAfterEntry();
  carsTouchWhereDrawn();
  geometry();
  wheel();
  calibrationGate();
  firstRace();
  lowTapOnRaceAgain();
  demoStartsARace();
  countdownAndButtons();
  pauseHoldAndResume();
  pauseAndLeave();
  gripPreview();
  gripLost();
  frameRateInvariant();
  finishAndReplay();
  textOnGlass();
  saveBlob();
  saveMigration();
  garageSave();
  garageRules();
  pay();
  payCap();
  garageFlow();
  leaderboard();
  timesPage();
  modes();
  puts("test_racing: ok");
  return 0;
}
