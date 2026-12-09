// Rally's race together in bad air (host/chaos.h), one seeded room a seed: two to four kids with unrelated clocks tap
// Race! at slightly different moments with imprecise fingers, set their grips late or never, race to the line at
// their own pace, and sometimes the host's board loses power mid-race. The air loses, fades, delays, reorders and
// doubles frames, links are lopsided, boards drop out for a while, loops stall, strangers talk. Checked: nobody waits
// forever, a rival on a guest's screen never jumps, every finisher's place agrees on every board and nobody shares
// one, stars once per finish. `make test` runs a fast set; `--seeds A-B` sweeps, `--seed N` replays.
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <memory>
#include <vector>
#include "gfx565.h"
#include "games/racing/game.h"
#include "host/chaos.h"

using namespace racing;
namespace {
constexpr uint32_t STEP = 10;            // the room's clock step, ms

uint8_t AVATAR_PX[4][20 * 20];
const gfx::Sprite AVATARS[4] = {{20, 20, AVATAR_PX[0]}, {20, 20, AVATAR_PX[1]}, {20, 20, AVATAR_PX[2]}, {20, 20, AVATAR_PX[3]}};
std::vector<uint16_t> FB(480 * 480);
const char* const NAMES[4] = {"Sam", "Zoe", "Kai", "Mia"};

struct Room;
struct Kid {
  chaos::Port port;
  chaos::Link link;
  std::unique_ptr<Game> g;
  InputTracker tracker;
  Profile who;
  uint32_t clock0, period, next = 0, wallet = 0;
  bool off = false;                       // the board lost power
  bool raced = false, home = false;       // home: sent to the last lap
  // A press for two frames, somewhere inside the box (fingers are not precise).
  struct Press { uint32_t at; ui::Box box; int dx, dy; };
  std::vector<Press> presses;
  int pressFrames = 0, px = 0, py = 0;
  // What this kid does, reacting to the screen: Race! at raceAt (again now and then while not in, a few times), the
  // grip gripWait after the page shows (again every 2 s until it takes), the last lap at homeAt.
  uint32_t raceAt = 0, gripWait = 0, homeAt = 0, pageAt = 0, triedAt = 0;
  int tries = 0;
  Game::Screen page = Game::Screen::Tracks;
  float rival[CARS] = {};                 // last frame's rivals, to catch a jump
  Kid(Room& r, int i, uint32_t addr, uint32_t c0, uint32_t per);
  void press(uint32_t at, const ui::Box& b, chaos::Rng& rng) {
    const int dx = (int)rng.below((uint32_t)b.w * 6 / 10) - b.w * 3 / 10;
    const int dy = (int)rng.below((uint32_t)b.h * 6 / 10) - b.h * 3 / 10;
    presses.push_back({at, b, dx, dy});
  }
  bool finger(uint32_t t) {
    if (pressFrames > 0) return pressFrames-- > 1;
    if (presses.empty() || t < presses.front().at) return false;
    const Press& p = presses.front();
    px = p.box.x + p.box.w / 2 + p.dx; py = p.box.y + p.box.h / 2 + p.dy;
    presses.erase(presses.begin());
    pressFrames = 2;   // down this frame and the next
    return true;
  }
  void frame(uint32_t t) {
    const bool down = finger(t);
    const uint32_t ms = clock0 + t;
    Input in = tracker.step(down, px, py, ms);
    in.gx = 0; in.gy = 1000; in.gz = 0;   // held upright, like a wheel
    g->update(1000000 + t / 1000, ms, in);   // millis() wraps; the wall clock does not
  }
  Game::Screen screen() const { return g->screen(); }
  bool due(uint32_t t, uint32_t every) const { return !triedAt || t - triedAt > every; }
  void act(uint32_t t, chaos::Rng& rng) {
    const Game::Screen s = screen();
    if (s != page) { page = s; pageAt = t; triedAt = 0; }
    if (!presses.empty() || pressFrames) return;
    if (s == Game::Screen::Tracks && !raced && t >= raceAt && tries < 4 && !g->duo().ready && due(t, 3000)) {
      press(t, paint::TOGETHER, rng);
      if (rng.pct(10)) press(t + 150, paint::TOGETHER, rng);   // a double tap stays in
      triedAt = t; tries++;
    }
    if (s == Game::Screen::Calibrate && t - pageAt >= gripWait && due(t, 2000)) { press(t, paint::NEXT, rng); triedAt = t; }
  }
};

struct Room {
  const chaos::Faults& f;
  chaos::Stats& st;
  chaos::Rng rng;
  uint32_t seed;
  bool hard;   // the outcomes counted elsewhere (a kid stranded, a rival jump, "no winner" after a win) fail
  chaos::Bus bus;
  chaos::Weather weather;
  std::vector<std::unique_ptr<Kid>> k;
  int pull = -1;        // the host (Sam, the lowest address) loses power mid-race, in some rooms
  uint32_t pullAt = 0;
  Room(uint32_t s, const chaos::Faults& faults, chaos::Stats& stats)
      : f(faults), st(stats), rng(s), seed(s), hard(chaos::hard(faults)) {
    bus.stats = &st;
  }
};

Kid::Kid(Room& r, int i, uint32_t addr, uint32_t c0, uint32_t per)
    : port(&r.bus, addr), link(&port, r.f, (uint64_t)r.seed * 31 + (uint64_t)i, &r.st, &r.weather),
      who{(uint8_t)i, {}, (uint8_t)i, 8, 0}, clock0(c0), period(per) {
  r.bus.ports.push_back(&port);
  snprintf(who.name, sizeof who.name, "%s", NAMES[i]);
  g = std::make_unique<Game>();
  lan::setRadio(&link);
  gfx565::target(FB.data());
  g->enter(AppEnter{&who, &who, nullptr, 1, 1000000, clock0, false, &wallet, AVATARS, 4});
  lan::setRadio(nullptr);
}

// Two to four kids: unrelated clocks (some near the uptime wrap), Race! up to 2 s apart, most set the grip within a
// few seconds and some take a while (under the 30 s wait), each reaches the last lap when they do.
void populate(Room& r) {
  const int n = (int)r.rng.range(2, 4);
  for (int i = 0; i < n; i++) {
    const uint32_t c0 = r.rng.pct(25) ? 0xFFFFFFFFu - r.rng.below(60000) : r.rng.next();
    const uint32_t addr = 0x100u * (uint32_t)(i + 1) + r.rng.below(0x100);   // Sam lowest: he hosts
    const uint32_t per = r.rng.range(30, 50);
    r.k.push_back(std::make_unique<Kid>(r, i, addr, c0, per));
  }
  for (auto& a : r.k) {
    a->raceAt = 1500 + r.rng.below(2000);
    a->gripWait = r.rng.pct(10) ? r.rng.range(5000, 15000) : r.rng.range(300, 3000);
  }
  if (r.rng.pct(25)) r.pull = 0;
  r.pullAt = 15000 + r.rng.below(20000);
  for (auto& a : r.k) a->homeAt = 14000 + r.rng.below(30000);
}

// A rival on a guest's screen moves smoothly: no jump of more than a few metres between frames.
void smooth(Room& r, Kid& a, uint32_t t) {
  if (a.screen() != Game::Screen::Race || a.g->duo().host) { for (float& v : a.rival) v = 0; return; }
  for (int c = 1; c < CARS; c++) {
    const float d = a.g->race().car[c].dist;
    if (a.rival[c] != 0 && !a.g->race().car[c].out && fabsf(d - a.rival[c]) >= 40) {
      if (getenv("CHAOS_TRACE")) fprintf(stderr, "t %u %s rival %d: %.1f -> %.1f\n", t, a.who.name, c, (double)a.rival[c], (double)d);
      r.st.jumps++;
      assert(!r.hard);
    }
    a.rival[c] = d;
  }
}

void step(Room& r, uint32_t t) {
  chaos::strangers(r.bus, r.rng, r.f, STEP, {party::MAGIC, party::VERSION, together::GAME});
  if (r.pull >= 0 && t >= r.pullAt && !r.k[(size_t)r.pull]->off) {
    r.k[(size_t)r.pull]->off = true;
    r.k[(size_t)r.pull]->link.stop();
    if (getenv("CHAOS_TRACE")) fprintf(stderr, "t %u: %s's board loses power\n", t, r.k[(size_t)r.pull]->who.name);
  }
  for (auto& p : r.k) {
    Kid& a = *p;
    if (a.off) continue;
    a.link.pump(t);
    if (a.link.stalled() || t < a.next) continue;
    a.next = t + a.period;
    a.act(t, r.rng);
    a.frame(t);
    if (a.screen() == Game::Screen::Race) a.raced = true;
    if (a.screen() == Game::Screen::Race && t >= a.homeAt && !a.home) { a.g->debugCmd("lastlap"); a.home = true; }
    smooth(r, a, t);
  }
}

void dump(const Room& r) {
  for (auto& a : r.k) {
    const paint::Duo d = a->g->duo();
    fprintf(stderr, "%s: off %d raced %d screen %d wallet %u place %d host %d on %d waiting %d mates %d\n", a->who.name,
            a->off, a->raced, (int)a->screen(), a->wallet, d.place, d.host, d.on, d.waiting, d.mates);
  }
}

// One board's Results line for a mate: a board that lost power is gone (unless it was home first), and a finisher's
// place is the place that mate's own Results shows.
template <class Mate> void mateAgrees(Room& r, const Mate& m) {
  if (r.pull >= 0 && !strcmp(m.name, NAMES[r.pull]) && r.k[(size_t)r.pull]->off) assert(m.gone || m.finished);
  if (!m.finished || !m.place) return;
  for (auto& b : r.k)
    if (!strcmp(b->who.name, m.name) && !b->off && b->screen() == Game::Screen::Results) assert(b->g->duo().place == m.place);
}

// The finish: everyone on Results agrees on every finisher's place, nobody shares one, stars once each.
uint8_t results(Room& r) {
  uint8_t seen = 0;
  for (auto& a : r.k) {
    if (a->off || a->screen() != Game::Screen::Results) continue;
    const paint::Duo d = a->g->duo();
    if (d.noWinner) {   // everyone else went: a race alone, no stars. One who had finished first still won, though
      if (a->wallet) { r.st.nowins++; assert(!r.hard); }
      continue;
    }
    assert(d.place >= 1 && d.place <= together::FIELD && !(seen & (1 << d.place)));
    seen |= (uint8_t)(1 << d.place);
    assert(a->wallet == (uint32_t)together::STARS);
    for (int m = 0; m < d.mates; m++) mateAgrees(r, d.mate[m]);
  }
  return seen;
}

void room(uint32_t seed, const chaos::Faults& f, chaos::Stats& st) {
  Room r(seed, f, st);
  populate(r);
  for (uint32_t t = 0; t < 90000; t += STEP) {
    if (t == 60000) for (auto& a : r.k) a->link.calm();
    step(r, t);
  }
  if (getenv("CHAOS_TRACE")) dump(r);
  if (!f.agree) return;   // hostile air: surviving it sanely is the test
  // Nobody waits forever: every board that raced is on Results by now; the others are back on the cards.
  int finished = 0, on = 0;
  for (auto& a : r.k) on += !a->off;
  for (auto& a : r.k) {
    if (a->off) continue;
    if (a->raced) { assert(a->screen() == Game::Screen::Results); finished++; continue; }
    assert(a->screen() == Game::Screen::Tracks);
    if (on == 1) continue;   // the only board still on: left alone, back on the cards, as it should be
    r.st.strays++;
    assert(!r.hard);
  }
  assert(__builtin_popcount(results(r)) <= finished);
}
}  // namespace

int main(int argc, char** argv) {
  for (int a = 0; a < 4; a++) { memset(AVATAR_PX[a], 3 + a, sizeof AVATAR_PX[a]); AVATAR_PX[a][0] = C_T; }
  return chaos::sweep(argc, argv, 18, room);
}
