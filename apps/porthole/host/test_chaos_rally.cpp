// Rally's race together in bad air (host/chaos.h), one seeded room a seed: two to four kids with unrelated clocks tap
// Race! at slightly different moments with imprecise fingers, set their grips late or never, race to the line at
// their own pace, and sometimes the host's board loses power mid-race. The air loses, fades, delays, reorders and
// doubles frames, links are lopsided, boards drop out for a while, loops stall, strangers talk. Checked: nobody waits
// forever, a rival on a guest's screen never jumps, nor a friend's car on any screen, every finisher's place agrees on
// every board and nobody shares one, stars once per finish. Some rooms add, from a second stream of draws so the others
// replay as before: a fifth board (the party takes four), a board on an older firmware (Rally's Wire version 2, a
// stranger to today's), a kid who holds the lap chip to pause everyone (two at once, or as the host loses power), and
// boards that go dark for a while and light again, in the lobby or mid-race. Every face on a race or Results screen must
// be that kid's avatar. Outside clean air the kids' fingers are not clean either: a third stream picks
// host/touch_noise.h's `shaky` or `slips` for the room (jitter, failed reads, presses cut in two, a second finger).
// `make test` runs a fast set; `--seeds A-B` sweeps, `--seed N` replays.
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <memory>
#include <vector>
#include "gfx565.h"
#include "games/racing/game.h"
#include "host/board_svc.h"
#include "host/chaos.h"
#include "host/touch_noise.h"

using namespace racing;
namespace {
constexpr uint32_t STEP = 10;            // the room's clock step, ms

uint8_t AVATAR_PX[4][20 * 20];
const gfx::Sprite AVATARS[4] = {{20, 20, AVATAR_PX[0]}, {20, 20, AVATAR_PX[1]}, {20, 20, AVATAR_PX[2]}, {20, 20, AVATAR_PX[3]}};
std::vector<uint16_t> FB(480 * 480);
const char* const NAMES[5] = {"Sam", "Oki", "Kai", "Mia", "Ava"};

// A board on the last firmware: Rally's payload is version 2 both ways, so to it the others are strangers and it is one
// to them. (Its game is today's code with every Rally frame marked old.) Half the time it is the real thing: the
// party's game byte is the old Rally id, 1, so a build that keeps its own id apart never meets it in the lobby; the
// other half it got past the lobby anyway, and Rally's own check has to keep it out.
struct Old : lan::Radio {
  lan::Radio* in;
  bool lobby = false;   // the party frame's game byte is the old id too
  explicit Old(lan::Radio* r) : in(r) {}
  void mark(uint8_t* f, size_t len, bool out) const {
    const size_t at = 44;   // the party header; Rally's Wire starts with its magic, then its version
    if (len > at + 4 && !memcmp(f + at, &together::MAGIC, 4)) f[at + 4] = 2;
    if (!lobby || len < 6) return;   // byte 5: the party's game. Old 1 and today's id swap (the same while equal)
    if (out && f[5] == together::GAME) f[5] = 1;
    else if (!out) f[5] = f[5] == 1 ? together::GAME : f[5] == together::GAME ? 1 : f[5];
  }
  void start() override { in->start(); }
  void stop() override { in->stop(); }
  lan::State state() override { return in->state(); }
  uint32_t self() override { return in->self(); }
  void send(const void* d, size_t len, uint32_t to) override {
    uint8_t f[lan::MAX_PACKET];
    if (len > sizeof f) return;
    memcpy(f, d, len);
    mark(f, len, true);
    in->send(f, len, to);
  }
  size_t recv(void* d, size_t cap, uint32_t* from) override {
    const size_t n = in->recv(d, cap, from);
    mark((uint8_t*)d, n, false);
    return n;
  }
  int8_t rssi() override { return in->rssi(); }
};

// Every kid here has finished a race before: Rally opens on the track cards (a first race's ring page is
// test_racing_together's).
const SaveSlot* racedSave() {
  static const Save s = [] { Save v{}; v.finishes = 1; seal(v); return v; }();
  static const SaveSlot slot{&s, sizeof s};
  return &slot;
}

struct Room;
struct Kid {
  chaos::Port port;
  chaos::Link link;
  Old old{&link};
  BoardSvc own{&link};
  std::unique_ptr<Game> g;
  InputTracker tracker;
  Profile who;
  uint32_t clock0, period, next = 0, wallet = 0;
  bool off = false;                       // the board lost power
  bool quit = false;                      // a finger took Home: the shell closed Rally (seed 15941626 venue)
  bool raced = false, home = false;       // home: sent to the last lap
  // A press for two frames (or held longer), somewhere inside the box (fingers are not precise).
  struct Press { uint32_t at; ui::Box box; int dx, dy, frames; };
  std::vector<Press> presses;
  int pressFrames = 0, px = 0, py = 0;
  // What this kid does, reacting to the screen: Race! at raceAt (again now and then while not in, a few times), the
  // puck lifted like a wheel gripWait after the ring page shows (the ring fills: ready), the last lap at homeAt.
  uint32_t raceAt = 0, gripWait = 0, homeAt = 0, pageAt = 0, triedAt = 0;
  // Some kids hold the lap chip pauseAt into the race (once), then tap Resume resumeWait after the Pause page shows.
  // pauseT instead: at that moment of the room's clock (a pause timed to the host's hand-over).
  uint32_t pauseAt = 0, pauseT = 0, resumeWait = 0, raceFrom = 0;
  bool paused = false;
  // Some boards go dark at sleepAt for sleepFor: the radio let go, the game not run, then lit again.
  uint32_t sleepAt = 0, sleepFor = 0, lookAt = 0;
  bool asleep = false;
  chaos::Rng* hands = nullptr;   // the draws for this kid's extra presses (the room's second stream)
  std::unique_ptr<chaos::Touch> glass;   // what the board's touch controller makes of this kid's finger
  int tries = 0;
  Game::Screen page = Game::Screen::Tracks, before = Game::Screen::Tracks;   // this page and the one before
  float rival[CARS] = {};                 // last frame's rivals, to catch a jump
  float mate[4] = {};                     // last frame's friends' cars as drawn here (0: not on the road)
  Kid(Room& r, int i, uint32_t addr, uint32_t c0, uint32_t per);
  void press(uint32_t at, const ui::Box& b, chaos::Rng& rng, int frames = 2) {
    const int dx = (int)rng.below((uint32_t)b.w * 6 / 10) - b.w * 3 / 10;
    const int dy = (int)rng.below((uint32_t)b.h * 6 / 10) - b.h * 3 / 10;
    presses.push_back({at, b, dx, dy, frames});
  }
  bool finger(uint32_t t) {
    if (pressFrames > 0) return pressFrames-- > 1;
    if (presses.empty() || t < presses.front().at) return false;
    const Press p = presses.front();   // a copy: erased just below
    px = p.box.x + p.box.w / 2 + p.dx; py = p.box.y + p.box.h / 2 + p.dy;
    presses.erase(presses.begin());
    pressFrames = p.frames;   // down this frame and the next (or held)
    if (getenv("CHAOS_TRACE")) fprintf(stderr, "t %u %s: press %d,%d on %d\n", t, who.name, px, py, (int)screen());
    return true;
  }
  void frame(uint32_t t) {
    const bool down = finger(t);
    const uint32_t ms = clock0 + t;
    const board::Touch seen = glass->step(down, px, py);
    Input in = tracker.step(seen.down, seen.x, seen.y, ms);
    // Held upright, like a wheel; on the ring page the kid lifts it gripWait after the page shows (flat until then), and
    // only for a race together: a ring page a slipped press opened alone stays flat (the kid taps Back, act()).
    const bool flat = screen() == Game::Screen::Calibrate &&
                      (!g->duo().on || page != Game::Screen::Calibrate || t - pageAt < gripWait);
    in.gx = 0; in.gy = flat ? 0 : 1000; in.gz = flat ? -1000 : 0;
    g->update(1000000 + t / 1000, ms, in);   // millis() wraps; the wall clock does not
    if (!g->wantsHome()) return;
    g->leave();   // what the shell does with Home
    quit = true;
    if (getenv("CHAOS_TRACE")) fprintf(stderr, "t %u %s: home\n", t, who.name);
  }
  Game::Screen screen() const { return g->screen(); }
  bool out() const { return off || quit; }   // no board in the room any more: nothing to check on it
  bool due(uint32_t t, uint32_t every) const { return !triedAt || t - triedAt > every; }
  // A new page: the kid taps what's there now, not what was queued for the last one.
  void look(uint32_t t, Game::Screen s) {
    if (s == page) return;
    if (getenv("CHAOS_TRACE")) fprintf(stderr, "t %u %s: page %d -> %d\n", t, who.name, (int)page, (int)s);
    before = page; page = s; pageAt = t; triedAt = 0; presses.clear();
  }
  void act(uint32_t t, chaos::Rng& rng) {
    const Game::Screen s = screen();
    look(t, s);
    if (t < lookAt || !presses.empty() || pressFrames) return;
    if (s == Game::Screen::Tracks && !raced && t >= raceAt && tries < 4 && !g->duo().ready && due(t, 3000)) {
      press(t, paint::TOGETHER, rng);
      if (rng.pct(10)) press(t + 150, paint::TOGETHER, rng);   // a double tap stays in
      triedAt = t; tries++;
    }
    if (s == Game::Screen::Calibrate && !g->duo().on && t - pageAt >= 1500 && due(t, 2000)) { press(t, paint::SIGN, rng); triedAt = t; }
    pause(t, s);
  }
  // The home sign held once, pauseAt into the race; Resume resumeWait after the Pause page shows.
  void pause(uint32_t t, Game::Screen s) {
    if (s == Game::Screen::Race && !raceFrom) raceFrom = t;
    const bool time = (pauseAt && t - raceFrom >= pauseAt) || (pauseT && t >= pauseT);
    if (s == Game::Screen::Race && time && !paused) {
      press(t, paint::SIGN, *hands, 1000 / (int)period + 2);   // a second's hold: past the sign's 600 ms
      paused = true;
    }
    // A pause the kid never planned (a slipped finger held the sign): they see it and tap Resume after a few seconds.
    const uint32_t wait = paused ? resumeWait : 3000;
    if (s == Game::Screen::Pause && t - pageAt >= wait && due(t, 2000)) { press(t, paint::RESUME, *hands); triedAt = t; }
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
  chaos::Rng more;      // the extra scenarios' draws, apart, so a room without them replays as it always did
  int old = -1;         // the kid on the last firmware, if any
  bool oldLobby = false;   // ... and its party frames carry the old game id too
  bool fifth = false;   // a fifth board taps in too
  const chaos::Fingers* fingers;   // the kids' touch: clean in clean air, else shaky or slips (a third stream)
  Room(uint32_t s, const chaos::Faults& faults, chaos::Stats& stats)
      : f(faults), st(stats), rng(s), seed(s), hard(chaos::hard(faults)), more((uint64_t)s * 0x9E3779B97F4A7C15ull + 5),
        fingers(chaos::fingers(strcmp(faults.name, "clean") ? (chaos::Rng((uint64_t)s * 0xD1B54A32D192ED03ull + 7).below(2) ? "slips" : "shaky") : "clean")) {
    bus.stats = &st;
  }
};

Kid::Kid(Room& r, int i, uint32_t addr, uint32_t c0, uint32_t per)
    : port(&r.bus, addr), link(&port, r.f, (uint64_t)r.seed * 31 + (uint64_t)i, &r.st, &r.weather),
      who{(uint8_t)i, {}, (uint8_t)(i % 4), 8, 0}, clock0(c0), period(per), hands(&r.more),
      glass(std::make_unique<chaos::Touch>(*r.fingers, (uint64_t)r.seed * 131 + (uint64_t)i, nullptr)) {
  r.bus.ports.push_back(&port);
  snprintf(who.name, sizeof who.name, "%s", NAMES[i]);
  g = std::make_unique<Game>();
  old.lobby = r.oldLobby;
  if (i == r.old) own.use(&old);
  gfx565::target(FB.data());
  AppEnter e{&who, &who, racedSave(), 1, 1000000, clock0, false, &wallet, AVATARS, 4};
  e.svc = own.svc();
  g->enter(e);
}

constexpr uint32_t OLD_PCT = 15, FIFTH_PCT = 15, PAUSE_PCT = 15;

// The extra scenarios, all from r.more: pause holds, and in some rooms with four a fifth board (Ava) tapping in too.
void extras(Room& r, int n) {
  for (auto& a : r.k)
    if (r.more.pct(PAUSE_PCT)) { a->pauseAt = r.more.range(3000, 20000); a->resumeWait = r.more.range(500, 15000); }
  if (n < 4 || !r.more.pct(FIFTH_PCT)) return;
  r.fifth = true;
  const uint32_t c0 = r.more.next(), addr = 0x500u + r.more.below(0x100), per = r.more.range(30, 50);
  r.k.push_back(std::make_unique<Kid>(r, 4, addr, c0, per));
  Kid& e = *r.k.back();
  e.raceAt = 1500 + r.more.below(2000);
  e.gripWait = r.more.range(300, 3000);
  e.homeAt = 14000 + r.more.below(30000);
}

constexpr uint32_t SLEEP_PCT = 10, TWIN_PCT = 30, HANDOVER_PCT = 50;

// More from r.more, drawn after the extras so their rooms stay as they were: boards that go dark for a while and wake
// (in the lobby or mid-race), a second kid pausing with the first, a pause timed to the host's power cut.
void naps(Room& r) {
  for (auto& a : r.k)
    if (r.more.pct(SLEEP_PCT)) { a->sleepAt = r.more.range(1000, 40000); a->sleepFor = r.more.range(2000, 25000); }
  const size_t n = r.k.size();
  for (size_t i = 0; i < n; i++)
    if (r.k[i]->pauseAt) {
      if (!r.more.pct(TWIN_PCT)) break;
      Kid& b = *r.k[(i + 1) % n];
      b.pauseAt = r.k[i]->pauseAt + r.more.below(300);
      b.resumeWait = r.more.range(500, 15000);
      break;
    }
  if (r.pull < 0 || !r.more.pct(HANDOVER_PCT)) return;
  Kid& c = *r.k[1 + r.more.below((uint32_t)n - 1)];
  c.pauseAt = 0;
  c.pauseT = r.pullAt - 500 + r.more.below(1500);
  c.resumeWait = r.more.range(500, 15000);
}

// Two to four kids: unrelated clocks (some near the uptime wrap), Race! up to 2 s apart, most set the grip within a
// few seconds and some take a while (under the 30 s wait), each reaches the last lap when they do.
void populate(Room& r) {
  const int n = (int)r.rng.range(2, 4);
  if (r.more.pct(OLD_PCT)) { r.old = (int)r.more.range(1, (uint32_t)n - 1); r.oldLobby = r.more.pct(50); }   // never Sam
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
  extras(r, n);
  naps(r);
}

// A board going dark: its radio let go and its game not run until it lights again (the firmware's light sleep).
bool dark(Kid& a, uint32_t t) {
  if (!a.sleepFor || t < a.sleepAt) return false;
  const bool trace = getenv("CHAOS_TRACE") != nullptr;
  if (t < a.sleepAt + a.sleepFor) {
    if (!a.asleep) { a.asleep = true; a.link.stop(); a.presses.clear(); a.pressFrames = 0; if (trace) fprintf(stderr, "t %u: %s's board goes dark\n", t, a.who.name); }
    return true;
  }
  a.sleepFor = 0; a.asleep = false;
  a.link.start();
  a.lookAt = t + 1000;   // the waking touch lands on nothing; the kid looks a second before tapping again
  if (trace) fprintf(stderr, "t %u: %s's board lights again\n", t, a.who.name);
  return false;
}

// Every face on a race or Results screen is that kid's own avatar (the test's avatars are one color each). Not in
// hostile air: its corrupt frames, which a real radio's FCS drops, can carry another avatar.
uint16_t faceColor(int kid) { return rgb888_to_565(PALETTE_RGB[3 + kid % 4]); }
void faces(const Kid& a) {
  if (a.screen() != Game::Screen::Race && a.screen() != Game::Screen::Results) return;
  const paint::Duo d = a.g->duo();
  assert(d.face && d.face->pal[d.face->px[1]] == faceColor(a.who.id));
  for (int i = 0; i < d.mates; i++)
    for (int n = 0; n < 5; n++)
      if (!strcmp(d.mate[i].name, NAMES[n]) && !(d.mate[i].face && d.mate[i].face->pal[d.mate[i].face->px[1]] == faceColor(n))) {
        fprintf(stderr, "%s screen %d: mate %d %s face %p px %04x want %04x\n", a.who.name, (int)a.screen(), i, NAMES[n],
                (const void*)d.mate[i].face, d.mate[i].face ? d.mate[i].face->pal[d.mate[i].face->px[1]] : 0, faceColor(n));
        assert(false);
      }
}

// A friend's car on any screen moves smoothly in every room: at most a frame's driving (MAX_FRAME_MS at a boost) and
// FIX_M between frames, never a jump, and it never vanishes while still racing, however late, lost or out of order its
// frames come.
void lurch(Room& r, const Kid& a, const char* name, uint32_t t, const char* what) {
  if (getenv("CHAOS_TRACE")) fprintf(stderr, "t %u %s sees %s %s\n", t, a.who.name, name, what);
  r.st.jumps++;
  assert(!r.f.agree);   // hostile air only has to stay sane
}
void friends(Room& r, Kid& a, uint32_t t) {
  const paint::Duo d = a.g->duo();
  const bool race = a.screen() == Game::Screen::Race;
  for (int i = 0; i < 4; i++) {
    const paint::Mate* m = race && i < d.mates ? &d.mate[i] : nullptr;
    const bool on = m && m->onRoad;
    const float now = on ? m->dist : 0;
    if (on && a.mate[i] != 0 && fabsf(now - a.mate[i]) > 8) lurch(r, a, m->name, t, "jump");
    if (m && !on && a.mate[i] != 0 && !m->finished && !m->gone) lurch(r, a, m->name, t, "vanish");   // mid-race
    a.mate[i] = now;
  }
}

// A rival on a guest's screen moves smoothly: no jump of more than a few metres between frames.
void smooth(Room& r, Kid& a, uint32_t t) {
  friends(r, a, t);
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

// One kid's board this step: its radio, then (on its own frame period) the kid, the game and the checks.
void play(Room& r, Kid& a, uint32_t t) {
  if (a.out() || dark(a, t)) return;
  a.link.pump(t);
  if (a.link.stalled() || t < a.next) return;
  a.next = t + a.period;
  a.act(t, a.who.id == 4 ? r.more : r.rng);   // the fifth board draws from the second stream
  a.frame(t);
  if (a.screen() == Game::Screen::Race) a.raced = true;
  if (a.screen() == Game::Screen::Race && t >= a.homeAt && !a.home) { a.g->debugCmd("lastlap"); a.home = true; }
  smooth(r, a, t);
  if (r.f.agree) faces(a);
}

void step(Room& r, uint32_t t) {
  chaos::strangers(r.bus, r.rng, r.f, STEP, {party::MAGIC, party::VERSION, together::GAME});
  if (r.pull >= 0 && t >= r.pullAt && !r.k[(size_t)r.pull]->off) {
    r.k[(size_t)r.pull]->off = true;
    r.k[(size_t)r.pull]->link.stop();
    if (getenv("CHAOS_TRACE")) fprintf(stderr, "t %u: %s's board loses power\n", t, r.k[(size_t)r.pull]->who.name);
  }
  for (auto& p : r.k) play(r, *p, t);
}


void dump(const Room& r) {
  fprintf(stderr, "extras: old %d%s fifth %d fingers %s pauses", r.old, r.oldLobby ? " (lobby)" : "", r.fifth, r.fingers->name);
  for (auto& a : r.k) if (a->pauseAt || a->pauseT) fprintf(stderr, " %s@%u%s+%u", a->who.name, a->pauseAt ? a->pauseAt : a->pauseT, a->pauseT ? "(t)" : "", a->resumeWait);
  fprintf(stderr, " sleeps");
  for (auto& a : r.k) if (a->sleepAt) fprintf(stderr, " %s@%u", a->who.name, a->sleepAt);
  fputc('\n', stderr);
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
    if (!strcmp(b->who.name, m.name) && !b->out() && b->screen() == Game::Screen::Results && b->g->duo().place != m.place) {
      r.st.clashes++;   // places agree in every room where boards must agree (Wire v4)
      assert(false);
    }
}

// Who raced together, as this board's Results lists them: its kid and its mates in the race (one that left the party
// before GO has no row), a bit a kid.
uint32_t raceOf(const Kid& a, const paint::Duo& d) {
  uint32_t m = 1u << a.who.id;
  for (int i = 0; i < d.mates; i++)
    for (int n = 0; n < 5; n++) if (d.mate[i].in && !strcmp(d.mate[i].name, NAMES[n])) m |= 1u << n;
  return m;
}

// The finish: everyone on Results agrees on every finisher's place, nobody in a race shares one, stars once each. Five
// boards can lock as two parties, two races each with a 1st: a split, counted. One race split in two fails in every
// room unless a board went dark (os/api/party.h heals a party split by a lost host); sides split before GO race apart by
// design. A shared or disputed place fails in every room where boards must agree.
// A board went dark: woken after the others had gone, it may race in a second party, which is fair.
// Or the host lost power while a kid was paused (the paired pause): the others may each carry on as their own race.
bool splitFair(const Room& r) {
  for (auto& a : r.k) if (a->sleepAt) return true;
  if (r.pull < 0 || !r.k[(size_t)r.pull]->off) return false;
  for (auto& a : r.k) if (a->pauseT) return true;
  return false;
}
// A board on Results after a race; one not in it (Duo::satOut) waits there for the next: no place, no stars.
bool raceDone(const Room& r, Kid& a) {
  if (a.out() || a.who.id == r.old || a.screen() != Game::Screen::Results) return false;
  if (!a.g->duo().satOut) return true;
  assert(!a.wallet);
  return false;
}
// Two race ids on Results: the sides were split before GO, two races by design (the brief's Heals). Or two parties
// that locked apart and started seconds apart (the race id is a byte, so theirs can match).
bool startedApart(Room& r) {
  int id = -1;
  uint32_t first = 0, last = 0;
  for (auto& a : r.k) {
    if (!raceDone(r, *a) || a->g->duo().soloEnd) continue;
    if (id >= 0 && id != a->g->raceId()) return true;
    id = a->g->raceId();
    first = first ? std::min(first, a->raceFrom) : a->raceFrom;
    last = std::max(last, a->raceFrom);
  }
  return last - first >= 1500;   // one party's GO reaches every board within a second, even in laggy air
}
int results(Room& r) {
  uint32_t race[5] = {};
  uint8_t seen[5] = {};
  int races = 0, places = 0;
  for (auto& a : r.k) {
    if (!raceDone(r, *a)) continue;
    const paint::Duo d = a->g->duo();
    if (d.soloEnd) {   // everyone else went before the line: a place among the rivals, no stars (one who had finished first still won)
      if (a->wallet) { r.st.nowins++; assert(!r.hard); }
      continue;
    }
    const uint32_t mine = raceOf(*a, d);
    int g = 0;
    while (g < races && race[g] != mine) g++;
    if (g == races) race[races++] = mine;
    assert(d.place >= 1 && d.place <= together::FIELD);
    if (seen[g] & (1 << d.place)) { r.st.clashes++; assert(false); }   // two kids told the same place, in any room
    seen[g] |= (uint8_t)(1 << d.place);
    places++;
    assert(a->wallet == (uint32_t)together::STARS);
    for (int m = 0; m < d.mates; m++) mateAgrees(r, d.mate[m]);
  }
  if (races > 1) { r.st.splits++; assert(startedApart(r) || splitFair(r)); }
  return places;
}

// Some board went dark before any race started: the others may have given up on Race! while it was.
bool lobbyNap(const Room& r) {
  uint32_t start = UINT32_MAX;
  for (auto& a : r.k) if (a->raceFrom) start = std::min(start, a->raceFrom);
  for (auto& a : r.k) if (a->sleepAt && a->sleepAt < start) return true;
  return false;
}

// Nobody waits forever: every board that raced is on Results by now; the others are back on the cards, or wait on Results
// for the next race.
// Not checked: the board on the last firmware (today's code with old frames stands in for the old code; it waits on
// the ring page for a host it can't read). A fifth board may end on the cards: the party takes four.
// A slipped press opened a page the kid then waits on, not a board left behind: a racer's tap on Pause's Leave
// (Confirm asks), on Results' race again (the ring page, waiting for mates who stayed on Results), the second half of
// a press cut in two on the home sign as the race ended (the sign is in the same place on Results: the cards), or a
// press cut in two while a second finger rested on the cards' Times or Car button.
bool slipped(const Room& r, const Kid& a) {
  using S = Game::Screen;
  const S at = a.screen();
  return r.fingers != chaos::fingers("clean") &&
         (a.raced ? at == S::Confirm || ((at == S::Calibrate || at == S::Tracks) && a.before == S::Results)
                  : !a.g->duo().on && (at == S::Board || at == S::Garage));
}
// Not ready in time for the first race: on Results with the others, for their next one. Alone, only on the cards.
bool notLeft(const Kid& a, bool others) {
  return a.screen() == Game::Screen::Tracks || (others && a.screen() == Game::Screen::Results && a.g->duo().satOut);
}
void nobodyWaits(Room& r) {
  int finished = 0, on = 0, spare = r.fifth ? 1 : 0;
  for (auto& a : r.k) on += !a->out() && a->who.id != r.old;
  const bool napped = lobbyNap(r);
  for (auto& a : r.k) {
    if (a->out() || a->who.id == r.old) continue;
    finished += a->raced;
    if (slipped(r, *a)) { r.st.strays++; assert(!r.hard); continue; }
    if (a->raced) { assert(a->screen() == Game::Screen::Results); continue; }
    assert(notLeft(*a, on > 1));
    if (on == 1) continue;   // the only board still on: left alone, back on the cards, as it should be
    if (a->sleepAt || napped) continue;   // it went dark, or a board went dark in the lobby: missing the race is fair
    if (spare) { spare--; continue; }
    r.st.strays++;
    assert(!r.hard);
  }
  assert(results(r) <= finished);
}
void room(uint32_t seed, const chaos::Faults& f, chaos::Stats& st) {
  Room r(seed, f, st);
  populate(r);
  for (uint32_t t = 0; t < 90000; t += STEP) {
    if (t == 60000) for (auto& a : r.k) a->link.calm();
    step(r, t);
  }
  if (getenv("CHAOS_TRACE")) dump(r);
  if (f.agree) nobodyWaits(r);   // hostile air: surviving it sanely is the test
}
}  // namespace

// Rooms that failed before their fix (chaos findings 2026-12-09), replayed with the fast set: 8 (27, 1458: a grip left
// out at once), 1 (72: rivals jump at a hand-over), 2 (2412, 2894: a grip page waiting for good), 6 (1215: "no
// winner" after a win), 3 (3108: places disagree), 9 (21: a board on the last Rally); 7090 (a finish heard by some
// boards only, before its board lost power: places disagreed until every board passed finishes on); 15941626 (a
// second finger tapped Results' Home: the harness kept checking a board whose kid had gone); 15993774 (five in, two
// locks at once: frames of the losing lock, heard while the others moved over, ended the winning one).
const chaos::Fixed FIXED[] = {{27, "clean"}, {72, "clean"}, {1458, "clean"}, {2412, "clean"}, {1215, "clean"},
                               {3108, "bursty"}, {21, "bursty"}, {2894, "laggy"}, {7090, "venue"},
                               {15941626, "venue"}, {15993774, "clean"}};

int main(int argc, char** argv) {
  for (int a = 0; a < 4; a++) { memset(AVATAR_PX[a], 3 + a, sizeof AVATAR_PX[a]); AVATAR_PX[a][0] = C_T; }
  return chaos::sweep(argc, argv, 18, room, FIXED, (int)(sizeof FIXED / sizeof *FIXED));
}
