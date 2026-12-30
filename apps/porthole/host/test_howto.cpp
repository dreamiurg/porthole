// Self-check for the how-to card (os/api/howto.h) and when a game teaches itself (shell/teach.h): the ring fills only while
// the board is still and a wobble pauses it, the elbows line after four seconds of wobble, the move starts the game and
// a spike does not, a learned game starts on a full ring; a button's callout shows once and stays on the glass; and the
// shell's rule (first round, two weeks away, demo).
// Run: make test
#include "host/check.h"
#include <map>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <string>
#include <vector>
#include "gfx565.h"
#include "host/grip.h"
#include "howto.h"
#include "ui.h"
#include "teach.h"

using namespace grip;
static int checks = 0;
static uint32_t now = 1000;

static void run(howto::Card& c, Grav g, uint32_t ms, bool tap = false) {
  for (uint32_t t = 0; t < ms; t += 33) { c.step(g, now, tap); now += 33; }
}

static void ringFillsWhileStill() {
  howto::Card c;
  c.begin(howto::WHEEL, true);
  CHECK(c.phase() == howto::HOLD && c.ring() == 0 && !strcmp(c.holdLine(), "Hold it like this"));
  run(c, UPRIGHT, 600);
  const float half = c.ring();
  CHECK(half > 0.2f && half < 0.8f);
  // A wobble pauses the ring: it never goes back to zero.
  for (int i = 0; i < 20; i++) { c.step(i % 2 ? rolled(20) : rolled(-20), now, false); now += 33; }
  CHECK(c.phase() == howto::HOLD && c.ring() >= half && !c.elbows());
  run(c, UPRIGHT, 1400);
  CHECK(c.phase() == howto::SHOW && c.ring() == 1);
  CHECK(abs(c.neutral().y - 1000) < 20 && !strcmp(c.startLine(), "Turn to start"));
}

// An upright card held flat asks to hold it up and fills nothing; held up, it fills as usual. A plain WHEEL card does not.
static void uprightAsksUp() {
  howto::Card c;
  c.begin(howto::WHEEL, true, true);
  run(c, FLAT, 2000);
  CHECK(c.flat() && c.ring() == 0 && !strcmp(c.stillLine(), "Hold it up") && !c.elbows());
  run(c, UPRIGHT, 1800);
  CHECK(!c.flat() && c.phase() == howto::SHOW && abs(c.neutral().y - 1000) < 20);
  run(c, FLAT, 1000, true);   // laid down: neither a tap nor the noise of a flat board starts it
  CHECK(c.phase() == howto::SHOW && c.flat() && !strcmp(c.startLine(), "Hold it up"));   // the pill asks too
  run(c, UPRIGHT, 100, true);
  CHECK(c.go());
  howto::Card any;
  any.begin(howto::WHEEL, false);
  run(any, FLAT, 1800);
  CHECK(!any.flat() && any.go());
}

static void elbowsAfterWobble() {
  howto::Card c;
  c.begin(howto::TRAY, true);
  CHECK(!strcmp(c.holdLine(), "Hold it flat") && !strcmp(c.stillLine(), "Keep still"));
  for (int i = 0; i < 150; i++) { c.step(i % 2 ? gravityFor(300, 0, FLAT) : gravityFor(-300, 0, FLAT), now, false); now += 33; }
  CHECK(c.phase() == howto::HOLD && c.elbows() && !strcmp(c.stillLine(), "Rest your elbows"));
}

// Hands too shaky to hold still are asked to rest their elbows, and then fill the ring on their average grip.
static void shakyHandsFill() {
  howto::Card c;
  c.begin(howto::TRAY, true);
  uint32_t r = 7;
  int t = 0;
  for (; t < 20000 && c.phase() == howto::HOLD; t += 33) {
    r = r * 1664525u + 1013904223u;
    const int dx = (int)(r >> 8) % 301 - 150, dy = (int)(r >> 20) % 301 - 150;
    c.step(gravityFor(dx, dy, FLAT), now, false); now += 33;
  }
  CHECK(c.phase() == howto::SHOW && t < 9000);
  const tilt::Grav n = c.neutral();
  CHECK(n.x * n.x + n.y * n.y < 120 * 120);   // about level
}

static void moveStarts() {
  howto::Card wheel;
  wheel.begin(howto::WHEEL, true);
  run(wheel, UPRIGHT, 1800);
  CHECK(wheel.phase() == howto::SHOW);
  run(wheel, UPRIGHT, 2000);   // holding on is not the move
  CHECK(wheel.phase() == howto::SHOW && wheel.rock() != 0 && wheel.key() >= 1000);
  wheel.step(rolled(40), now, false); now += 33;   // one spike
  run(wheel, UPRIGHT, 200);
  CHECK(wheel.phase() == howto::SHOW);
  run(wheel, rolled(25), 300);   // a turn, held
  CHECK(wheel.go());
  howto::Card tapped;   // the start pill looks like a button: a tap on the lines starts it too, never while holding
  tapped.begin(howto::WHEEL, true);
  run(tapped, UPRIGHT, 300, true);
  CHECK(tapped.phase() == howto::HOLD);
  run(tapped, UPRIGHT, 1500);
  tapped.step(UPRIGHT, now, true); now += 33;
  CHECK(tapped.go());

  howto::Card tray;
  tray.begin(howto::TRAY, true);
  run(tray, FLAT, 1800);
  run(tray, gravityFor(0, 100, FLAT), 500);   // a little tip stays under TIP_DEG
  CHECK(tray.phase() == howto::SHOW);
  run(tray, gravityFor(0, 300, FLAT), 300);
  CHECK(tray.go() && !strcmp(tray.startLine(), "Tip to start"));

  howto::Card tap;
  tap.begin(howto::TAP, true);
  CHECK(tap.phase() == howto::SHOW && tap.ring() == 1);
  run(tap, rolled(60), 500);
  CHECK(!tap.go());
  tap.step(FLAT, now, true);
  CHECK(tap.go() && !strcmp(tap.startLine(), "Tap to start"));
}

static void learnedStartsOnRing() {
  howto::Card c;
  c.begin(howto::WHEEL, false);
  run(c, UPRIGHT, 1200);
  CHECK(c.phase() == howto::HOLD);
  run(c, UPRIGHT, 400);
  CHECK(c.go());
}

struct MemStore : shell::Store {
  std::map<std::string, std::vector<uint8_t>> m;
  int writes = 0;
  size_t load(const char* ns, const char* key, void* buf, size_t max) override {
    auto it = m.find(std::string(ns) + "/" + key);
    if (it == m.end() || it->second.size() > max) return 0;
    memcpy(buf, it->second.data(), it->second.size());
    return it->second.size();
  }
  bool save(const char* ns, const char* key, const void* d, size_t n) override {
    writes++; m[std::string(ns) + "/" + key].assign((const uint8_t*)d, (const uint8_t*)d + n); return true;
  }
  void erase(const char* ns, const char* key) override { m.erase(std::string(ns) + "/" + key); }
};

static void teachRule() {
  MemStore st;
  shell::KidTeach t;
  const uint32_t DAY = 86400, today = 1798000000;   // 2026-12-24, a set clock
  t.open(st, 0, {"racing", 10}, today, false);
  CHECK(t.due());   // never played
  t.open(st, 0, {"racing", 10}, today, false);
  CHECK(t.due());   // opened, never finished a round
  t.done();
  CHECK(!t.due());
  const int w = st.writes;
  t.done();
  CHECK(st.writes == w);   // later rounds write nothing
  t.open(st, 0, {"racing", 10}, today + DAY, false);
  CHECK(!t.due());
  t.open(st, 1, {"racing", 10}, today + DAY, false);
  CHECK(t.due());   // another kid
  t.open(st, 0, {"tiltfc", 4}, today + DAY, false);
  CHECK(t.due());   // another game
  t.open(st, 0, {"racing", 10}, today + 14 * DAY, false);
  CHECK(!t.due());  // 13 days away
  t.open(st, 0, {"racing", 10}, today + 28 * DAY, false);
  CHECK(t.due());   // two weeks away: taught again
  t.open(st, 0, {"racing", 10}, today + 28 * DAY, false);
  CHECK(t.due());   // until a round is finished
  t.done();
  t.open(st, 0, {"racing", 10}, today + 29 * DAY, false);
  CHECK(!t.due());
  t.open(st, 0, {"racing", 10}, 1000, false);   // a clock never set says nothing about time away
  CHECK(!t.due());
  const int w2 = st.writes;
  t.open(st, 2, {"racing", 10}, today, true);   // demo: every visitor is new, nothing written
  t.done();
  CHECK(t.due() == false && st.writes == w2);
  t.open(st, 2, {"racing", 10}, today, true);
  CHECK(t.due());
  const auto first = st.m.at("howto/s0");
  t.open(st, 0, {"goldwake", 25}, today, false);
  CHECK(t.due());
  t.done();
  t.open(st, 0, {"goldwake", 25}, today + DAY, false);
  CHECK(!t.due() && st.m.at("howto/s0") == first);
  CHECK(shell::teachTag("racing") != 0 && !(shell::teachTag("racing") & shell::TeachSave::DONE));
}

// A callout shows once, when its button can first be used, only while teaching, and goes on use or after SHOW_MS; it
// draws only inside calloutBox and inside the round glass, wherever the button sits.
static void noText(const char*, int, int, uint16_t, bool) {}
static void calloutStaysIn(canvas::Box b);
static void calloutOnce() {
  howto::Callout c;
  c.arm(false);
  c.usable(100);
  CHECK(!c.showing(100));   // learned: never
  c.arm(true);
  CHECK(!c.showing(100));   // not until the button can be used
  c.usable(200);
  CHECK(c.showing(300) && c.showing(200 + howto::Callout::SHOW_MS - 1) && !c.showing(200 + howto::Callout::SHOW_MS));
  c.usable(9000);
  CHECK(!c.showing(9000));  // once a visit
  c.arm(true);
  c.usable(0);
  c.used();
  CHECK(!c.showing(10));
  const canvas::Box buttons[] = {{360, 300, 420, 360}, {60, 200, 110, 250}, {210, 60, 270, 100}, {200, 400, 280, 440}, {410, 215, 460, 265}};   // the last: Rally's Boost, 3 o'clock
  for (const canvas::Box& b : buttons) calloutStaysIn(b);
}
static void calloutStaysIn(canvas::Box b) {
  static uint16_t px[gfx565::W * gfx565::H];
  const howto::Look look = {1, 2, 3, 4, 5, 6, 7, noText};
  {
    for (uint16_t& p : px) p = 0;
    gfx565::target(px);
    canvas::clip(canvas::FULL);
    howto::Callout k;
    k.arm(true);
    k.usable(0);
    for (uint32_t ms : {0u, 200u, 400u}) howto::callout(k, b, "Tap to boost!", look, ms);
    const canvas::Box box = howto::calloutBox(b);
    for (int y = 0; y < gfx565::H; y++)
      for (int x = 0; x < gfx565::W; x++)
        if (px[y * gfx565::W + x])
          CHECK(x >= box.x0 && x < box.x1 && y >= box.y0 && y < box.y1 && gfx565::inCircle(x, y));
    if (b.x0 == 410)   // a side button's bubble sits beside it, inward, never above it over the game's HUD
      for (int y = 0; y < b.y0 - 30; y++)
        for (int x = 0; x < gfx565::W; x++) CHECK(!px[y * gfx565::W + x]);
  }
}

// A quick tap on a held way out shows its ring starting, then fading; a full hold is 1 and leaves nothing behind.
static void holdRingFades() {
  ui::Hold h;
  h.step(true, 1000); h.step(true, 1060); h.step(false, 1070);
  CHECK(!h.on() && h.progress() == 0 && h.ring() >= ui::FADE_MIN * 0.95f);   // the hold itself is over
  h.step(false, 1070 + ui::FADE_MS / 2);
  CHECK(h.ring() > 0 && h.ring() < ui::FADE_MIN);
  h.step(false, 1070 + ui::FADE_MS);
  CHECK(h.ring() == 0);
  h.step(true, 3000); h.step(true, 3000 + ui::HOLD_MS);
  CHECK(h.progress() == 1 && h.ring() == 1);
  h.step(false, 3000 + ui::HOLD_MS + 10);
  CHECK(h.progress() == 0 && h.ring() == 0);
}
int main() {
  holdRingFades();
  uprightAsksUp();
  calloutOnce();
  ringFillsWhileStill();
  elbowsAfterWobble();
  moveStarts();
  shakyHandsFill();
  learnedStartsOnRing();
  teachRule();
  printf("test_howto: %d checks passed\n", checks);
  return 0;
}
