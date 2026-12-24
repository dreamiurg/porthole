// Rally's race together: two to four Games on an in-memory radio (os/api/party.h underneath), from Race! on the track
// cards to the results, and the ways a race together goes wrong: lost frames, a kid not ready, a kid gone, the host
// pulled out at every lap.
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <deque>
#include <memory>
#include <vector>
#include "gfx565.h"
#include "games/racing/game.h"
#include "games/racing/fonts.h"
#include "host/board_svc.h"
#include "utf8.h"

using namespace racing;
using together::Stage;
namespace {
// The room: every radio that is on hears a broadcast, unless the frame is lost (loss %) or its sender is cut off.
// Frames can arrive late: up to `delay` frames, at random (so out of order too).
struct MemRadio;
struct Air { std::vector<MemRadio*> radios; int loss = 0, delay = 0; uint32_t seed = 7, now = 0; };
struct MemRadio final : lan::Radio {
  struct Pkt { uint32_t from, due; std::vector<uint8_t> data; };
  Air* air; uint32_t addr; bool on = false, cut = false, busy = false;   // busy: started, but another radio job holds the radio
  std::deque<Pkt> inbox;
  MemRadio(Air* a, uint32_t ad) : air(a), addr(ad) { a->radios.push_back(this); }
  void start() override { on = true; }
  void stop() override { on = false; inbox.clear(); }
  lan::State state() override { return !on ? lan::S_OFF : busy ? lan::S_JOINING : lan::S_READY; }
  uint32_t self() override { return addr; }
  void send(const void* d, size_t len, uint32_t to) override {
    if (cut || !on) return;
    const uint8_t* b = (const uint8_t*)d;
    for (MemRadio* r : air->radios) {
      if (r == this || !r->on || r->cut || (to && to != r->addr)) continue;
      air->seed = air->seed * 1664525u + 1013904223u;
      if ((int)(air->seed >> 8) % 100 < air->loss) continue;
      const uint32_t late = air->delay ? (air->seed >> 16) % (uint32_t)(air->delay + 1) : 0;
      r->inbox.push_back({addr, air->now + late, std::vector<uint8_t>(b, b + len)});
    }
  }
  size_t recv(void* buf, size_t cap, uint32_t* from) override {
    auto it = inbox.begin();
    while (it != inbox.end() && it->due > air->now) ++it;   // a late frame waits its turn
    if (it == inbox.end()) return 0;
    Pkt p = *it; inbox.erase(it);
    const size_t n = p.data.size() < cap ? p.data.size() : cap;
    memcpy(buf, p.data.data(), n);
    *from = p.from;
    return n;
  }
};

uint8_t AVATAR_PX[4][20 * 20];
const gfx::Sprite AVATARS[4] = {{20, 20, AVATAR_PX[0]}, {20, 20, AVATAR_PX[1]}, {20, 20, AVATAR_PX[2]}, {20, 20, AVATAR_PX[3]}};

const SaveSlot* racedBefore() {   // a kid who has finished a race before: Rally opens on the track cards
  static const Save s = [] { Save v{}; v.finishes = 1; seal(v); return v; }();
  static const SaveSlot slot{&s, sizeof s};
  return &slot;
}

struct Kid {
  BoardSvc own{nullptr};
  Game g;
  InputTracker tracker;
  uint32_t ms = 1000, wallet = 0;
  Profile who;
  bool holding = false;   // on the ring page: the puck lifted like a wheel (until then it lies flat there)
  std::vector<uint16_t> fb = std::vector<uint16_t>(480 * 480);
  Kid(const char* name, uint8_t avatar, lan::Radio* r, bool raced = true) : who{avatar, {}, avatar, 8, 0} {
    snprintf(who.name, sizeof who.name, "%s", name);
    gfx565::target(fb.data());
    enter(r, raced ? racedBefore() : nullptr);
  }
  void enter(lan::Radio* r, const SaveSlot* saves) {
    own.use(r);
    AppEnter e{&who, &who, saves, 1, 1000000, ms, false, &wallet, AVATARS, 4};
    e.svc = own.svc();
    g.enter(e);
  }
  void frame(bool down = false, int x = 0, int y = 0) {
    ms += 40;
    Input in = tracker.step(down, x, y, ms);
    const bool ring = g.screen() == Game::Screen::Calibrate;
    holding = holding && ring;   // each ring page waits for its own lift
    const bool turn = ring && holding && g.card().phase() == howto::SHOW;   // a taught first race: a turn starts it
    in.gx = turn ? 342 : 0; in.gy = ring && !holding ? 0 : turn ? 940 : 1000; in.gz = ring && !holding ? -1000 : 0;   // held upright, like a wheel
    gfx565::target(fb.data());
    g.update(1000000 + ms / 1000, ms, in);
    if (ms / 40 % 25 == 0) g.render();   // once a second is enough here, and it is nearly all of the time
  }
  Game::Screen screen() const { return g.screen(); }
};

const char* const NAMES[5] = {"Sam", "Oki", "Kai", "Mia", "Pia"};
struct Room {
  Air air;
  std::vector<std::unique_ptr<MemRadio>> radio;
  std::vector<std::unique_ptr<Kid>> kid;
  std::vector<bool> asleep;   // a kid whose board stopped running (the host pulled out)
  explicit Room(int n) {
    for (int i = 0; i < n; i++) {
      radio.push_back(std::make_unique<MemRadio>(&air, 11u * (i + 1)));   // Sam has the lowest address: he hosts
      kid.push_back(std::make_unique<Kid>(NAMES[i], (uint8_t)i, radio.back().get()));
      asleep.push_back(false);
    }
  }
  Kid& operator[](int i) { return *kid[i]; }
  int n() const { return (int)kid.size(); }
  void wait(uint32_t t) {
    for (uint32_t e = 0; e < t; e += 40) { air.now++; for (int i = 0; i < n(); i++) if (!asleep[i]) kid[i]->frame(); }
  }
  void tap(int who, const ui::Box& b) {
    wait(500);
    for (int f = 0; f < 3; f++) {
      air.now++;
      for (int i = 0; i < n(); i++) if (!asleep[i]) kid[i]->frame(i == who && f < 2, b.x + b.w / 2, b.y + b.h / 2);
    }
  }
  void pull(int who) { asleep[who] = true; radio[who]->cut = true; }   // the power cut: silent at once
  // Everyone on the cards taps Race!, one after the other: the party locks and all are on the grip page.
  void join(int kids = -1) {
    if (kids < 0) kids = n();
    wait(800);
    for (int i = 0; i < n(); i++) assert(kid[i]->g.duo().mates == n() - 1);   // everyone sees everyone's face
    for (int i = 0; i < kids; i++) tap(i, paint::TOGETHER);
    wait(party::GATHER_MS + 1000);
    for (int i = 0; i < kids; i++) assert(kid[i]->screen() == Game::Screen::Calibrate && kid[i]->g.duo().on);
    assert(kid[0]->g.duo().host);
    for (int i = 1; i < kids; i++) assert(!kid[i]->g.duo().host);
  }
  // A kid lifts the puck like a wheel on the ring page and holds it still: the ring fills, and that is ready.
  void hold(int who) { kid[who]->holding = true; wait(1800); }
  void again(std::initializer_list<int> kids) { for (int i : kids) { tap(i, paint::REPLAY); hold(i); } }   // from Results, ready
  void grips(int kids) {
    wait(200);
    for (int i = 0; i < kids; i++) kid[i]->holding = true;
    wait(2000);
  }
  void toRace(int kids = -1) {
    if (kids < 0) kids = n();
    join(kids);
    grips(kids);
    for (int i = 0; i < kids; i++) assert(kid[i]->screen() == Game::Screen::Race);
  }
};

// Two about to go: a card, Times or Car changes nothing.
void onlySignLeaves(Game& g, Room& r) {
  for (const ui::Box& b : {paint::CARD[2], paint::TIMES, paint::CAR_BTN}) {
    r.tap(1, b);
    assert(g.screen() == Game::Screen::Tracks && g.duo().ready && g.duo().goIn);
  }
}

// The cards: faces near, nearest first; a tap is In!, and more taps change nothing (a menu or a card takes the kid out);
// the window counts down once two are in.
void cards() {
  Room r(3);
  r.wait(800);
  for (int i = 0; i < 3; i++) {
    const paint::Duo d = r[i].g.duo();
    assert(d.radio && !d.on && d.mates == 2 && !d.ready);
  }
  r.tap(0, paint::TOGETHER);
  r.wait(400);
  assert(r[0].g.duo().ready && !r[0].g.duo().goIn);   // one alone: no countdown
  bool lit = false;
  for (const paint::Mate& m : r[1].g.duo().mate) lit = lit || (m.in && !strcmp(m.name, "Sam"));
  assert(lit);
  r.wait(1500);
  r.tap(0, paint::TOGETHER);   // a kid waiting taps on: still in
  assert(r[0].g.duo().ready);
  r.tap(0, paint::TIMES);   // changed his mind
  r.wait(400);
  assert(r[0].screen() == Game::Screen::Board);
  r.tap(0, paint::SIGN);
  r.wait(400);
  assert(!r[0].g.duo().ready && r[0].screen() == Game::Screen::Tracks);
  r.tap(1, paint::TOGETHER);
  r.tap(2, paint::TOGETHER);
  r.wait(400);
  assert(r[1].g.duo().goIn >= 1 && r[1].g.duo().goIn <= 5);
  onlySignLeaves(r[1].g, r);
  // Sam joins late, inside the window: three in.
  r.tap(0, paint::TOGETHER);
  r.wait(party::GATHER_MS + 1000);
  for (int i = 0; i < 3; i++) assert(r[i].screen() == Game::Screen::Calibrate && r[i].g.duo().mates == 2);
}

// A kid waiting alone whose friend goes elsewhere is told, not left with a button that vanished.
void friendWalksOff() {
  Room r(2);
  r.wait(800);
  r.tap(0, paint::TOGETHER);
  r.wait(400);
  r.tap(1, paint::TIMES);
  r.wait(party::DROP_MS + 400);
  assert(!r[0].g.duo().ready && !r[0].g.duo().mates && !strcmp(r[0].g.notice(), "Race is off: Oki is out"));
}

// A kid who tapped Race! has a mark on their face on the boards that have not.
void readyMark() {
  std::vector<uint16_t> fb(480 * 480), was;
  gfx565::target(fb.data());
  const std::vector<uint8_t> px(400, 1);
  const uint16_t pal[2] = {0, 0x1234};
  const pic::Pic face{20, 20, px.data(), pal};
  paint::View v{};
  Race race{};
  start(race, TRACK[0], 1, 0);
  v.race = &race; v.page = paint::Page::Tracks; v.ms = 0;   // no flash now
  v.duo.face = &face; v.duo.mates = 2;
  for (int i = 0; i < 2; i++) { v.duo.mate[i].face = &face; v.duo.mate[i].name = NAMES[i]; }
  paint::draw(v);
  was = fb;
  v.duo.mate[1].in = true;
  paint::draw(v);
  int first = 480, changed = 0;
  for (int y = 0; y < 480; y++) for (int x = 0; x < 480; x++) if (fb[y * 480 + x] != was[y * 480 + x]) { changed++; first = x < first ? x : first; }
  assert(changed > 100 && first > 240);   // on the second face only
}

// The first kid in's track, picked by hand: a card opened and left by the arrow. Not the host's, not the last kid's.
void firstInPicksTrack() {
  for (int first = 0; first < 3; first++) {
    Room r(3);
    for (int i = 0; i < 3; i++) {
      r.tap(i, paint::CARD[i == first ? 2 : 1]);
      assert(r[i].screen() == Game::Screen::Calibrate);
      r.tap(i, paint::SIGN);
      assert(r[i].screen() == Game::Screen::Tracks);
    }
    r.wait(1000);
    for (int i = 0; i < 3; i++) r.tap((first + i) % 3, paint::TOGETHER);
    r.wait(party::GATHER_MS + 1000);
    r.grips(3);
    for (int i = 0; i < 3; i++) assert(r[i].screen() == Game::Screen::Race && r[i].g.race().track == &TRACK[2]);
  }
}

void raceStarts(Room& r, int kids) {
  r[1].g.debugCmd("track 2");   // Oki taps in first, so her last track is raced
  r.wait(800);
  for (int i = 1; i < kids; i++) r.tap(i, paint::TOGETHER);
  r.tap(0, paint::TOGETHER);
  r.wait(party::GATHER_MS + 1000);
  r.grips(kids);
  const int rivals = together::rivalsFor(kids);
  for (int i = 0; i < kids; i++) {
    const Race& a = r[i].g.race();
    assert(r[i].screen() == Game::Screen::Race && a.track == &TRACK[2] && a.level == r[0].g.race().level);
    int out = 0;
    for (int c = 1; c < CARS; c++) out += a.car[c].out;
    assert(out == CARS - 1 - rivals);
  }
}

void sameRaceEverywhere(Room& r, int kids) {
  r.wait(5000);
  for (int c = 1; c < CARS; c++)   // the host's rivals on every board
    for (int i = 1; i < kids; i++) assert(fabsf(r[0].g.race().car[c].dist - r[i].g.race().car[c].dist) < 10);
  for (int i = 0; i < kids; i++) {
    const paint::Duo d = r[i].g.duo();
    assert(d.mates == kids - 1 && d.place >= 1 && d.place <= together::FIELD);
    for (int m = 0; m < d.mates; m++) assert(d.mate[m].onRoad && d.mate[m].place >= 1);
  }
}

// Every board agrees on every kid's place, and nobody shares one.
void placesAgree(Room& r, int kids) {
  int seen = 0;
  for (int i = 0; i < kids; i++) {
    const paint::Duo d = r[i].g.duo();
    assert(r[i].screen() == Game::Screen::Results && !d.soloEnd && r[i].wallet == together::STARS);
    seen |= 1 << d.place;
    for (int m = 0; m < d.mates; m++) {
      assert(d.mate[m].finished && d.mate[m].place);
      for (int k = 0; k < kids; k++) if (!strcmp(NAMES[k], d.mate[m].name)) assert(r[k].g.duo().place == d.mate[m].place);
    }
  }
  assert(__builtin_popcount(seen) == kids);
  assert(r[kids - 1].g.duo().place < r[0].g.duo().place);
}

void rowsOnGlass(Room& r) {
  gfx::textLogEnabled = true; gfx::textLogReset();
  r[0].frame();
  gfx::textLogEnabled = false;
  for (int i = 0; i < gfx::textLogCount; i++) {
    const gfx::TextBox& t = gfx::textLog[i];
    for (int k = 0; k < 4; k++) assert(gfx::inCircle(t.x + (k & 1) * t.w, t.y + (k >> 1) * t.h, 1));
  }
}

// Again keeps the party: everyone back on the grip page, and the next race starts with all. Tracks leaves it.
void againThenLeave(Room& r, int kids) {
  for (int i = 0; i < kids; i++) r.tap(i, paint::REPLAY);
  for (int i = 0; i < kids; i++) assert(r[i].screen() == Game::Screen::Calibrate && r[i].g.duo().on);
  r.grips(kids);
  for (int i = 0; i < kids; i++) assert(r[i].screen() == Game::Screen::Race);
  r.wait(1000);
  for (int f = 0; f < 18; f++) { r[kids - 1].frame(true, 80, 12); for (int i = 0; i < kids - 1; i++) r[i].frame(); }
  r.wait(100);
  r.tap(kids - 1, paint::TRACKS_BTN);
  r.tap(kids - 1, paint::YES);
  r.wait(1500);
  assert(r[kids - 1].screen() == Game::Screen::Tracks);
  for (int i = 0; i < kids - 1; i++) assert(r[i].screen() == Game::Screen::Race);
}

// A whole race of `kids`: the first kid in's track, a field of five, the weakest first on the grid, places that agree
// on every board, everyone's row on Results, stars for all.
void wholeRace(int kids) {
  Room r(kids);
  raceStarts(r, kids);
  sameRaceEverywhere(r, kids);
  for (int i = kids - 1; i >= 0; i--) { r[i].g.debugCmd("lastlap"); r.wait(1500); }   // Mia home first
  r.wait(6000);
  placesAgree(r, kids);
  rowsOnGlass(r);
  againThenLeave(r, kids);
}

// The kid behind gets the tailwind; the leading kid never does.
void tailwind() {
  Room r(3);
  r.toRace();
  r.wait(4000);
  r[0].g.debugCmd("lastlap");   // Sam far ahead
  r.wait(200);
  assert(r[1].g.duo().wind > 0.9f && r[2].g.duo().wind > 0.9f && r[0].g.duo().wind == 0);
}

// One kid holds the pause: everyone's race waits ("Sam paused"), then a Ready beat.
void pauseAll() {
  Room r(3);
  r.toRace();
  r.wait(4000);
  for (int f = 0; f < 18; f++) { r[0].frame(true, 80, 12); r[1].frame(); r[2].frame(); }
  r.wait(300);
  assert(r[0].screen() == Game::Screen::Pause);
  const float held = r[2].g.race().car[PLAYER].dist;
  r.wait(600);
  assert(r[2].g.race().car[PLAYER].dist == held && r[2].g.duo().paused && !strcmp(r[2].g.duo().paused, "Sam"));
  r.tap(0, paint::RESUME);
  r.wait(1600);
  assert(r[2].g.race().car[PLAYER].dist > held);
}

// Lost frames and late ones: the race still runs, the cars stay close to where they are, places agree.
void lossy(int loss, int delay) {
  Room r(4);
  r.join();
  r.air.loss = loss; r.air.delay = delay;
  r.grips(4);
  r.wait(1000);
  for (int i = 0; i < 4; i++) assert(r[i].screen() == Game::Screen::Race);
  r.wait(8000);
  for (int i = 1; i < 4; i++) {
    const paint::Duo d = r[i].g.duo();
    assert(!d.gone && fabsf(d.mate[0].dist - r[0].g.race().car[PLAYER].dist) < 12);
  }
  for (int i = 0; i < 4; i++) r[i].g.debugCmd("lastlap");
  r.wait(8000);
  for (int i = 0; i < 4; i++) assert(r[i].screen() == Game::Screen::Results && !r[i].g.duo().soloEnd);
  int seen = 0;
  for (int i = 0; i < 4; i++) seen |= 1 << r[i].g.duo().place;
  assert(__builtin_popcount(seen) == 4);
}

// A kid who never sets the grip: 30 s after the others are ready they race without them; that kid is back on the
// The host itself not ready at the first start: it steps out, the next one starts the race, and it is in the one after.
void hostNotReady() {
  Room h(3);
  h.join();
  h.wait(600);
  h.hold(1);
  h.hold(2);
  h.wait(together::READY_WAIT_MS + 2 * party::DROP_MS + 2000);
  assert(h[0].g.duo().missed && h[1].screen() == Game::Screen::Race && h[2].screen() == Game::Screen::Race);
  for (int i : {1, 2}) h[i].g.debugCmd("lastlap");
  h.wait(8000);
  assert(!h[0].g.duo().missed && h[0].g.duo().satOut);
  h.again({0, 1, 2});
  h.wait(1000);
  for (int i = 0; i < 3; i++) assert(h[i].screen() == Game::Screen::Race && h[i].g.raceId() == h[0].g.raceId() && h[i].g.duo().mates == 2);
}

// cards, and the others are told.
void notReady() {
  Room r(3);
  r.join();
  r.wait(600);
  r.hold(0);
  r.hold(1);
  r.wait(together::READY_WAIT_MS - 3000);
  assert(r[0].screen() == Game::Screen::Calibrate && r[0].g.duo().waiting);   // still waiting for Kai
  r.wait(4000);
  assert(r[0].screen() == Game::Screen::Race && r[1].screen() == Game::Screen::Race);
  // Kai was left out of the first race, not of the party: told so, and in the next one.
  assert(r[2].screen() == Game::Screen::Results && r[2].g.duo().satOut && r[2].g.duo().missed && !strcmp(r[0].g.notice(), "Kai is not ready"));
  int out = 0;
  for (int c = 1; c < CARS; c++) out += r[0].g.race().car[c].out;
  assert(out == 0);   // two kids: three rivals
  // Two kids only, one not ready: they wait (nobody to race with otherwise).
  Room two(2);
  two.join();
  two.wait(600);
  two.hold(0);
  two.wait(together::READY_WAIT_MS + 2000);
  assert(two[0].screen() == Game::Screen::Calibrate && two[1].screen() == Game::Screen::Calibrate);
  two.wait(10000);   // the friend comes back long after the first grip: the race starts, it is not given up
  two.hold(1);
  two.wait(1500);
  assert(two[0].screen() == Game::Screen::Race && two[1].screen() == Game::Screen::Race);
  // The left-out kid's board goes quiet mid-race after the other racer did: Sam, alone, races on.
  r.pull(1);
  r.pull(2);
  r.wait(party::DROP_MS + 600);
  assert(r[0].screen() == Game::Screen::Race);
}

// A board that went dark on the grip page, its grip set, and woke after the others started a race without it never
// waits there for good: whether the race is still on or over, a guest or the lowest address (host again on waking),
// it goes back to the cards (a nightly chaos finding).
void wokeToRaceWithoutMe() {
  for (int sleeper : {2, 0})
    for (bool over : {false, true}) {
      Room r(3);
      r.join();
      r.wait(600);
      r.hold(sleeper);
      assert(r[sleeper].g.duo().waiting);   // its grip set, the others' not yet
      r.pull(sleeper);
      for (int i = 0; i < 3; i++) if (i != sleeper) r.hold(i);
      r.wait(party::DROP_MS + 3000);
      const int a = sleeper ? 0 : 1, b = sleeper == 2 ? 1 : 2;
      assert(r[a].screen() == Game::Screen::Race && r[b].screen() == Game::Screen::Race);
      if (over) {
        r[a].g.debugCmd("lastlap");
        r[b].g.debugCmd("lastlap");
        r.wait(8000);
        assert(r[a].screen() == Game::Screen::Results && r[b].screen() == Game::Screen::Results);
      }
      r.asleep[sleeper] = false;
      r.radio[sleeper]->cut = false;
      r.wait(party::DROP_MS + 1000);
      assert(r[sleeper].screen() == Game::Screen::Results && r[sleeper].g.duo().satOut && r[sleeper].g.duo().missed == !over);
    }
}

// One kid left on a menu holds the others for HOLD_ALL_MS at most; a double tap on Race! stays in.
void pauseCapped() {
  Room r(3);
  r.toRace();
  r.wait(4000);
  for (int f = 0; f < 18; f++) { r[2].frame(true, 80, 12); r[0].frame(); r[1].frame(); }
  r.wait(300);
  assert(r[2].screen() == Game::Screen::Pause && r[0].g.duo().paused);
  assert(r[0].g.duo().pauseIn >= 9 && r[0].g.duo().pauseIn <= 10);
  r.wait(together::HOLD_ALL_MS + 2000);
  const float was = r[0].g.race().car[PLAYER].dist;
  r.wait(1000);
  assert(!r[0].g.duo().paused && r[0].g.race().car[PLAYER].dist > was);
  Room two(2);
  two.wait(800);
  two.tap(0, paint::TOGETHER);
  two.tap(0, paint::TOGETHER);
  assert(two[0].g.duo().ready);
}

// The host's kid is home first: its rivals wait while another kid pauses, and keep driving after the host's Again.
void hostHomeFirst() {
  Room r(3);
  r.toRace();
  r.wait(4000);
  r[0].g.debugCmd("lastlap");
  r.wait(6000);
  assert(r[0].screen() == Game::Screen::Results);
  for (int f = 0; f < 18; f++) { r[1].frame(true, 80, 12); r[0].frame(); r[2].frame(); }
  r.wait(300);
  assert(r[1].screen() == Game::Screen::Pause);
  const float held = r[0].g.race().car[CARS - 1].dist;
  r.wait(1500);
  assert(r[0].g.race().car[CARS - 1].dist == held);
  r.tap(1, paint::RESUME);
  r.wait(2000);
  r.tap(0, paint::REPLAY);
  assert(r[0].screen() == Game::Screen::Calibrate);
  const float was = r[2].g.race().car[CARS - 1].dist;
  r.wait(2000);
  assert(r[2].g.race().car[CARS - 1].finished || r[2].g.race().car[CARS - 1].dist > was + 10);
}

// Everyone on lap `lap` (a fixture: a lap's worth of race is long).
void toLap(Room& r, int lap) {
  const float len = r[0].g.race().track->length;
  for (int i = 0; i < 3; i++) {
    Race& a = const_cast<Race&>(r[i].g.race());
    a.car[PLAYER].dist += (lap - 1) * len;
    if (i == 0) for (int c = 1; c < CARS; c++) a.car[c].dist += (lap - 1) * len;
  }
}

// The new host's rivals still drive, and the other board shows them.
void rivalsDriveOn(Room& r) {
  float before[CARS];
  for (int c = 1; c < CARS; c++) before[c] = r[2].g.race().car[c].dist;
  r.wait(2000);
  for (int c = 1; c < CARS; c++) {
    const Car& a = r[1].g.race().car[c];
    const Car& b = r[2].g.race().car[c];
    if (a.out) continue;
    assert(a.finished || a.dist > before[c] + 10);
    assert(fabsf(a.dist - b.dist) < 10);
  }
}

bool samLeft(const paint::Duo& d) {
  for (int m = 0; m < d.mates; m++)
    if (!strcmp(d.mate[m].name, "Sam") && d.mate[m].gone && !d.mate[m].place) return true;
  return false;
}

// The host's board loses power on lap `lap`: the next lowest takes the rivals on from its copy, the others race on.
void hostPulled(int lap) {
  Room r(3);
  r.toRace();
  r.wait(4000);
  toLap(r, lap);
  r.wait(600);
  r.pull(0);
  r.wait(party::DROP_MS + 600);
  assert(r[1].g.duo().host && !r[2].g.duo().host && r[1].g.duo().gone);
  rivalsDriveOn(r);
  r[1].g.debugCmd("lastlap");
  r[2].g.debugCmd("lastlap");
  r.wait(8000);
  for (int i = 1; i < 3; i++) {
    assert(r[i].screen() == Game::Screen::Results && !r[i].g.duo().soloEnd);
    assert(samLeft(r[i].g.duo()));
  }
}

// Board i's rivals over 60 frames of 40 ms: none jumps 40 m or more in one.
void glides(Room& r, int i) {
  float was[CARS];
  for (int c = 1; c < CARS; c++) was[c] = r[i].g.race().car[c].dist;
  for (int f = 0; f < 60; f++) {
    r.wait(40);
    for (int c = 1; c < CARS; c++) {
      const float d = r[i].g.race().car[c].dist;
      assert(r[i].g.race().car[c].out || fabsf(d - was[c]) < 40);
      was[c] = d;
    }
  }
}
// Three kids on Results: stars each, three places, and every board lists each kid at the place that kid's board shows.
void oneResult(Room& r) {
  int seen = 0;
  for (int i = 0; i < 3; i++) {
    const paint::Duo d = r[i].g.duo();
    assert(r[i].screen() == Game::Screen::Results && !d.soloEnd && r[i].wallet == together::STARS);
    seen |= 1 << d.place;
    for (int m = 0; m < d.mates; m++)
      for (int k = 0; k < 3; k++) if (!strcmp(NAMES[k], d.mate[m].name)) assert(r[k].g.duo().place == d.mate[m].place);
  }
  assert(__builtin_popcount(seen) == 3);
}

// Kai's board is out of range mid-race past DROP_MS (its own host, its own rivals), then back: it gives way to Sam,
// its rivals glide to Sam's (never a jump), and everyone ends with one set of places, stars once each.
void splitHeals() {
  Room r(3);
  r.toRace();
  r.wait(4000);
  r.radio[2]->cut = true;
  r.wait(party::DROP_MS + 2000);
  assert(r[2].g.duo().host && r[0].g.duo().host);   // two hosts: a split
  r.radio[2]->cut = false;
  glides(r, 2);
  assert(!r[2].g.duo().host && r[0].g.duo().host && !r[1].g.duo().host);   // one again
  for (int c = 1; c < CARS; c++) assert(fabsf(r[0].g.race().car[c].dist - r[2].g.race().car[c].dist) < 10);
  for (int i = 0; i < 3; i++) r[i].g.debugCmd("lastlap");
  r.wait(8000);
  oneResult(r);
}

// Everyone else goes: the last kid races on alone and nobody wins; Replay is a race alone.
void aloneAtTheEnd() {
  Room r(2);
  r.toRace();
  r.wait(4000);
  r.pull(0);
  r.wait(party::DROP_MS + 600);
  assert(r[1].screen() == Game::Screen::Race && r[1].g.duo().gone && !r[1].g.duo().mate[0].onRoad);
  r[1].g.debugCmd("lastlap");
  r.wait(6000);
  assert(r[1].screen() == Game::Screen::Results && r[1].g.duo().soloEnd && r[1].wallet == 0);
  r.tap(1, paint::REPLAY);
  assert(r[1].screen() == Game::Screen::Race && !r[1].g.duo().on);
}

// Backing out on the grip page: the others carry on if two are left; a kid left alone is back on the cards.
void backOut() {
  Room r(3);
  r.join();
  r.tap(2, paint::SIGN);
  r.wait(400);
  assert(r[2].screen() == Game::Screen::Tracks && r[0].screen() == Game::Screen::Calibrate && r[1].g.duo().mate[1].gone);
  r.grips(2);
  assert(r[0].screen() == Game::Screen::Race && r[1].screen() == Game::Screen::Race);
  Room two(2);
  two.join();
  two.tap(1, paint::SIGN);
  two.wait(400);
  assert(two[0].screen() == Game::Screen::Tracks && two[1].screen() == Game::Screen::Tracks);
}

void toResults(Room& r) {
  r.toRace();
  r.wait(4000);
  for (int i = 0; i < r.n(); i++) r[i].g.debugCmd("lastlap");
  r.wait(8000);
  for (int i = 0; i < r.n(); i++) assert(r[i].screen() == Game::Screen::Results);
}

// Sam wants to race again and Oki goes to the cards instead: Sam is back on the cards too, told who left the race, with
// Oki's live face there.
void tracksAfterResults() {
  Room r(2);
  toResults(r);
  r.tap(0, paint::REPLAY);
  r.wait(400);
  r.tap(1, paint::RESULT_TRACKS);
  r.wait(400);
  for (int i = 0; i < 2; i++) assert(r[i].screen() == Game::Screen::Tracks && r[i].g.duo().mates == 1);
  assert(!strcmp(r[0].g.notice(), "Oki left the race") && !*r[1].g.notice());
  // Three: the two left are told on the ring page; one who then goes back to the cards leaves that line behind.
  Room t(3);
  toResults(t);
  for (int i = 0; i < 2; i++) t.tap(i, paint::REPLAY);
  t.tap(2, paint::RESULT_TRACKS);
  t.wait(400);
  assert(!strcmp(t[0].g.notice(), "Kai left"));
  t.tap(0, paint::SIGN);
  assert(t[0].screen() == Game::Screen::Tracks && !*t[0].g.notice());
}

// Kid 2, left out on Results, is still in the party: told the others race, Again waits, and the next race has all three.
void leftOutRacesNext(Room& r) {
  assert(r[2].g.duo().missed);
  r.tap(2, paint::REPLAY);
  r.wait(400);
  assert(r[2].screen() == Game::Screen::Results && r[2].g.duo().missed);
  r.wait(4000);
  for (int i : {0, 1}) r[i].g.debugCmd("lastlap");
  r.wait(8000);
  r.again({0, 1, 2});
  r.wait(1000);
  for (int i = 0; i < 3; i++) assert(r[i].screen() == Game::Screen::Race && r[i].g.duo().mates == 2);
}

// Two of three tapped Again and are ready: the third, still on Results, sees the seconds; a tap in time races, and past
// them the two go without it (a host still on Results says it is late, and the next board starts them).
void startingIn() {
  for (int late : {2, 0})
    for (bool taps : {true, false}) {
      Room r(3);
      toResults(r);
      const int a = late ? 0 : 1, b = late == 2 ? 1 : 2;
      assert(!r[late].g.duo().readyIn);
      r.tap(a, paint::REPLAY);
      r.hold(a);
      assert(!r[late].g.duo().readyIn && r[late].g.duo().again);   // one alone starts nothing
      r.tap(b, paint::REPLAY);
      r.hold(b);
      const int in = r[late].g.duo().readyIn;
      assert(in > 20 && in <= 30 && abs(in - r[a].g.duo().readyIn) <= 1);   // the same seconds on every board
      if (taps) {
        r.tap(late, paint::REPLAY);
        r.hold(late);
        r.wait(600);
        for (int i = 0; i < 3; i++) assert(r[i].screen() == Game::Screen::Race);
        continue;
      }
      r.wait((uint32_t)in * 1000 + 1500);
      for (int i : {a, b}) assert(r[i].screen() == Game::Screen::Race);
      assert(!r[late].g.duo().readyIn && r[late].screen() == Game::Screen::Results);
      if (late) leftOutRacesNext(r);
    }
}

// The others are ready long before the host is home: nobody's seconds run while it drives, then every board counts the
// same ones. It taps Again and all race, or doesn't and they start without it.
void lateHost(bool taps) {
  Room r(3);
  r.toRace();
  r.wait(4000);
  for (int i : {1, 2}) r[i].g.debugCmd("lastlap");
  r.wait(8000);
  r.again({1, 2});
  r.wait(45000);
  for (int i : {1, 2}) assert(r[i].screen() == Game::Screen::Calibrate && !r[i].g.duo().readyIn);
  r[0].g.debugCmd("lastlap");
  r.wait(6000);
  const int in = r[0].g.duo().readyIn;
  assert(r[0].screen() == Game::Screen::Results && in > 20 && abs(in - r[1].g.duo().readyIn) <= 1);
  if (taps) { r.tap(0, paint::REPLAY); r.hold(0); r.wait(600); }
  else r.wait((uint32_t)in * 1000 + 1500);
  assert(r[0].screen() == (taps ? Game::Screen::Race : Game::Screen::Results));
  for (int i : {1, 2}) assert(r[i].screen() == Game::Screen::Race);
}

// The host's kid never taps Again: the next board starts the race and runs its rivals to the end, and the late kid,
// still in the party, is in the one after. On a lossy air too.
void lateHostRacesNext(int loss) {
  Room r(3);
  toResults(r);
  r.air.loss = loss; r.air.delay = loss ? 3 : 0;
  r.again({1, 2});
  r.wait(together::READY_WAIT_MS + 1000);
  for (int i : {1, 2}) assert(r[i].screen() == Game::Screen::Race && r[i].g.duo().host == (i == 1));
  assert(r[0].screen() == Game::Screen::Results && r[0].g.duo().missed);
  r.wait(4000);
  assert(r[1].g.duo().host && !r[0].g.duo().readyIn);   // the race keeps the board that started it
  for (int i : {1, 2}) r[i].g.debugCmd("lastlap");
  r.wait(8000);
  for (int i = 0; i < 3; i++) assert(r[i].screen() == Game::Screen::Results && !r[i].g.duo().missed);
  r.again({0, 1, 2});
  r.wait(1000);
  for (int i = 0; i < 3; i++) assert(r[i].screen() == Game::Screen::Race && r[i].g.raceId() == r[0].g.raceId() && r[i].g.duo().host == (i == 0));
}

// Tapped Again but the ring not filled in time: back on Results, still in the party, and in the race after.
void lateOnTheRing() {
  for (int late : {0, 2}) {
    Room r(3);
    toResults(r);
    for (int i = 0; i < 3; i++) { r.tap(i, paint::REPLAY); if (i != late) r.hold(i); }
    assert(r[late].screen() == Game::Screen::Calibrate);
    r.wait(together::READY_WAIT_MS + 1000);
    for (int i = 0; i < 3; i++) assert(r[i].screen() == (i == late ? Game::Screen::Results : Game::Screen::Race));
    assert(r[late].g.duo().missed && r[late].wallet == (uint32_t)together::STARS);   // that race's stars, once
    for (int i = 0; i < 3; i++) if (i != late) r[i].g.debugCmd("lastlap");
    r.wait(8000);
    r.again({0, 1, 2});
    r.wait(1000);
    for (int i = 0; i < 3; i++) assert(r[i].screen() == Game::Screen::Race);
  }
}

// Rematch after rematch on lossy air, each kid tapping Again when they please, one now and then not at all: everyone
// races or waits for the next one, those who race are in the same race under one host, and nobody falls out.
void rematches(uint32_t seed) {
  const int kids = 3 + (int)(seed % 2);
  Room r(kids);
  toResults(r);
  r.air.seed = seed; r.air.loss = 15; r.air.delay = 3;
  uint32_t rng = seed * 7919 + 1;
  auto below = [&](uint32_t n) { rng = rng * 1664525u + 1013904223u; return (rng >> 8) % n; };
  for (int round = 0; round < 4; round++) {
    const int dawdler = (int)below((uint32_t)kids + 1);   // kids: nobody
    for (int k = 0, i = (int)below((uint32_t)kids); k < kids; k++, i = (i + 1) % kids) {
      if (i == dawdler) continue;
      r.tap(i, paint::REPLAY);
      r.kid[(size_t)i]->holding = true;
      r.wait(below(3000));
    }
    r.wait(together::READY_WAIT_MS + 3000);
    int race = -1, hosts = 0;
    for (int i = 0; i < kids; i++) {
      if (i == dawdler) { assert(r[i].screen() == Game::Screen::Results && r[i].g.duo().missed); continue; }
      assert(r[i].screen() == Game::Screen::Race && (race < 0 || race == r[i].g.raceId()));
      race = r[i].g.raceId(); hosts += r[i].g.duo().host;
      r[i].g.debugCmd("lastlap");
    }
    assert(hosts == 1);
    r.wait(12000);
    for (int i = 0; i < kids; i++) assert(r[i].screen() == Game::Screen::Results && !r[i].g.duo().missed);
  }
}

// A late host's board drops off the air and comes back while the others race: they never stopped hearing each other, so
// nobody reads that a racing friend is lost, and one board runs the rivals throughout.
void lateHostOutOfReach() {
  Room r(3);
  toResults(r);
  r.again({1, 2});
  r.wait(together::READY_WAIT_MS + 6000);
  r.radio[0]->cut = true;
  r.wait(5000);
  r.radio[0]->cut = false;
  for (int f = 0; f < 100; f++) {
    r.wait(40);
    for (int i : {1, 2}) {
      assert(r[i].screen() == Game::Screen::Race && !strstr(r[i].g.notice(), "Lost"));
      assert(r[i].g.duo().host == (i == 1));
    }
  }
}

// The board that starts the races is late on the ring page, then taps Again just as the next wait runs out, before it
// hears the others start: the kid still waits on Results, in the party, for the race after.
void lateTwice() {
  Room r(3);
  toResults(r);
  for (int round = 0; round < 2; round++) {
    if (!round) r.tap(0, paint::REPLAY);
    r.again({1, 2});
    while (r[0].g.duo().readyIn > 1) r.wait(40);
    r.radio[0]->cut = true;
    r.wait(1200);
    if (round) { r.tap(0, paint::REPLAY); r.wait(200); }   // on the ring page before it hears the race
    r.radio[0]->cut = false;
    r.wait(1000);
    assert(r[0].screen() == Game::Screen::Results && r[0].g.duo().on && r[0].g.duo().missed);
    for (int i : {1, 2}) { assert(r[i].screen() == Game::Screen::Race); r[i].g.debugCmd("lastlap"); }
    r.wait(8000);
  }
}

// A late host leaves by the 12 o'clock sign: nobody waits for it, and the two left race again at once.
void lateHostLeaves() {
  Room r(3);
  toResults(r);
  r.again({1, 2});
  r.wait(together::READY_WAIT_MS + 1000);
  for (int i : {1, 2}) { assert(r[i].screen() == Game::Screen::Race); r[i].g.debugCmd("lastlap"); }
  r.tap(0, paint::SIGN);
  assert(r[0].g.wantsHome() && !r[0].g.duo().on);
  r.wait(8000);
  for (int i : {1, 2}) assert(r[i].screen() == Game::Screen::Results);
  r.again({1, 2});
  r.wait(600);
  for (int i : {1, 2}) assert(r[i].screen() == Game::Screen::Race);
}

// The host's kid pauses mid-race and puts the board down: the others, home and ready, count their seconds and race. Its
// own race is still its to finish, and then it is in the next one.
void hostPutDown() {
  Room r(3);
  r.toRace();
  r.wait(4000);
  for (int i : {1, 2}) r[i].g.debugCmd("lastlap");
  r.wait(8000);
  for (int f = 0; f < 18; f++) { r.air.now++; for (int i = 0; i < 3; i++) r[i].frame(i == 0, ui::SIGN_CX, ui::SIGN_CY); }
  assert(r[0].screen() == Game::Screen::Pause);
  r.again({1, 2});
  r.wait(together::HOLD_ALL_MS + 2000);
  for (int i : {1, 2}) assert(r[i].g.duo().readyIn > 15);
  r.wait(together::READY_WAIT_MS);
  for (int i : {1, 2}) assert(r[i].screen() == Game::Screen::Race && r[i].g.duo().host == (i == 1));
  assert(r[0].screen() == Game::Screen::Pause && r[0].g.duo().host);
  for (int i : {1, 2}) r[i].g.debugCmd("lastlap");
  r.tap(0, paint::RESUME);
  r.wait(8000);
  for (int i : {1, 2}) assert(r[i].screen() == Game::Screen::Results);
  r.again({1, 2});
  r[0].g.debugCmd("lastlap");
  r.wait(8000);
  assert(r[0].screen() == Game::Screen::Results && r[0].g.duo().readyIn);
  r.tap(0, paint::REPLAY); r.hold(0);
  r.wait(600);
  for (int i = 0; i < 3; i++) assert(r[i].screen() == Game::Screen::Race);
}

// Kid 1 sits two races out, and kid 2 then lingers on Results: kid 1 still gets to the ring page. The host gone, kid 1
// hosts a race numbered after the ones it missed.
void satOutThenHosts() {
  Room r(3);
  toResults(r);
  for (int race = 0; race < 2; race++) {
    r.again({0, 2});
    r.wait(35000);
    for (int i : {0, 2}) { assert(r[i].screen() == Game::Screen::Race); r[i].g.debugCmd("lastlap"); }
    r.wait(8000);
  }
  const uint8_t was = r[2].g.raceId();
  r.tap(0, paint::RESULT_TRACKS);
  r.wait(400);
  r.tap(1, paint::REPLAY); r.hold(1);
  assert(r[1].screen() == Game::Screen::Calibrate);
  r.tap(2, paint::REPLAY); r.hold(2);
  r.wait(600);
  for (int i : {1, 2}) assert(r[i].screen() == Game::Screen::Race && r[i].g.raceId() >> 2 == (was >> 2) + 1);
}

// A rival home while the host waits on the ring page for a kid still driving has a time, and ranks after the kids.
void hostAgainTimesRivals() {
  Room r(3);
  r.toRace();
  r.wait(4000);
  for (int i : {0, 1}) r[i].g.debugCmd("lastlap");
  r.wait(8000);
  r.tap(0, paint::REPLAY);
  r.wait(400);
  for (int s = 0; s < 200 && r[2].screen() != Game::Screen::Results; s++) {   // the idle kid drives home last
    r.wait(1000);
    assert(r[1].g.duo().place <= 2);
  }
  assert(r[2].screen() == Game::Screen::Results && r[2].g.duo().place == 5);
}

// Others race again while the fourth still drives. The host among them: the fourth times its rivals itself, so the one
// home before it ranks before it. The host late on Results: it still runs the fourth's rivals, and both say the same.
void slowKidKeepsRivals() {
  for (bool hostToo : {true, false}) {
    Room r(4);
    r.toRace();
    r.wait(4000);
    for (int i = 0; i < 3; i++) r[i].g.debugCmd("lastlap");
    r.wait(8000);
    for (int i = hostToo ? 0 : 1; i < 3; i++) { r.tap(i, paint::REPLAY); r.hold(i); }
    r.wait(33000);
    assert(r[1].screen() == Game::Screen::Race);
    assert(r[3].screen() == Game::Screen::Race && !r[3].g.race().car[1].finished);   // the rival still out there too
    r[3].g.debugCmd(hostToo ? "lastplace" : "lastlap");
    r.wait(6000);
    assert(r[3].screen() == Game::Screen::Results);
    if (hostToo) assert(r[3].g.duo().place == 5);
    else assert(r[0].g.duo().host && r[0].g.duo().mate[2].finished && r[0].g.duo().mate[2].place == r[3].g.duo().place);
  }
}

// A fifth board: the party fills to four, and the fifth still sees the cards as before.
void fifth() {
  Room r(4);
  Air& air = r.air;
  MemRadio extra(&air, 99);
  Kid ann("Ann", 0, &extra);
  r.wait(800);
  for (int i = 0; i < 4; i++) r.tap(i, paint::TOGETHER);
  for (int f = 0; f < 3; f++) ann.frame(f < 2, paint::TOGETHER.x + 30, paint::TOGETHER.y + 10);
  for (uint32_t e = 0; e < party::GATHER_MS + 1000; e += 40) { r.wait(40); ann.frame(); }   // r.wait moves the air
  for (int i = 0; i < 4; i++) assert(r[i].screen() == Game::Screen::Calibrate);
  assert(ann.screen() == Game::Screen::Tracks && !ann.g.duo().on);
}

// Five tap Race! at once: the one left out reads that they started, not that a friend left.
void fifthLeftOut() {
  Room r(5);
  r.wait(800);
  const ui::Box& b = paint::TOGETHER;
  bool told = false;
  for (int f = 0; f < 3; f++) { r.air.now++; for (int i = 0; i < 5; i++) r[i].frame(f < 2, b.x + b.w / 2, b.y + b.h / 2); }
  for (int f = 0; f < 200; f++) {
    r.wait(40);
    for (int i = 0; i < 5; i++) {
      assert(!strstr(r[i].g.notice(), "left"));
      told = told || (!r[i].g.duo().on && !strcmp(r[i].g.notice(), "They started without you"));
    }
  }
  assert(told);
}

// A kid's first race (or demo mode) opens on the ring page, but listens for a friend on it: two such boards entering
// together, or one beside a board on the cards, open the cards with Race! instead. Alone, it stays on the ring page, and
// its radio goes off with the solo race.
void firstRaceNearAFriend() {
  Air air;
  MemRadio a(&air, 11), b(&air, 22);
  Kid sam("Sam", 0, &a, false), oki("Oki", 1, &b, false);
  assert(sam.screen() == Game::Screen::Calibrate && oki.screen() == Game::Screen::Calibrate);
  for (int i = 0; i < 25; i++) { air.now++; sam.frame(); oki.frame(); }
  assert(sam.screen() == Game::Screen::Tracks && oki.screen() == Game::Screen::Tracks);
  assert(sam.g.duo().mates == 1 && oki.g.duo().mates == 1);
  Air quiet;
  MemRadio d(&quiet, 44);
  Kid kai("Kai", 2, &d, false);
  for (int i = 0; i < 40; i++) { quiet.now++; kai.frame(); }
  kai.holding = true;
  for (int i = 0; i < 60; i++) kai.frame();
  assert(kai.screen() == Game::Screen::Race && !kai.g.duo().on && !d.on);
}

// A kid already on that ring page, its ring not filled yet, when a friend opens Rally: the cards, with Race!. A track
// picked there is a solo race's: its ring page no longer listens.
void friendComesLater() {
  Air air;
  MemRadio a(&air, 11), b(&air, 22);
  Kid sam("Sam", 0, &a, false);
  for (int i = 0; i < 150; i++) { air.now++; sam.frame(); }
  assert(sam.screen() == Game::Screen::Calibrate && a.on);
  b.on = true; b.inbox.clear();
  for (int i = 0; i < 150; i++) { air.now++; sam.frame(); }
  assert(b.inbox.empty());   // it only listens by now: the kid's name is not on the air
  b.on = false;
  Kid oki("Oki", 1, &b);
  for (int i = 0; i < 25; i++) { air.now++; sam.frame(); oki.frame(); }
  assert(sam.screen() == Game::Screen::Tracks && sam.g.duo().mates == 1);
  const ui::Box& c = paint::CARD[1];
  for (int f = 0; f < 3; f++) sam.frame(f < 2, c.x + c.w / 2, c.y + c.h / 2);
  for (int i = 0; i < 25; i++) { air.now++; sam.frame(); oki.frame(); }
  assert(sam.screen() == Game::Screen::Calibrate && !a.on);
  // Two first pages, one radio up only once the other board just listens: its call waits for its radio.
  Air late;
  MemRadio c1(&late, 11), c2(&late, 22);
  c2.busy = c2.cut = true;
  Kid kai("Kai", 0, &c1, false), mia("Mia", 1, &c2, false);
  for (int i = 0; i < 60; i++) { late.now++; kai.frame(); mia.frame(); }
  assert(kai.screen() == Game::Screen::Calibrate && mia.screen() == Game::Screen::Calibrate);
  c2.busy = c2.cut = false;
  for (int i = 0; i < 25; i++) { late.now++; kai.frame(); mia.frame(); }
  assert(kai.screen() == Game::Screen::Tracks && mia.screen() == Game::Screen::Tracks);
}

// The track last picked is kept: the next visit's race together, tapped in first, is on it. A track only looked at in
// Times is not a pick.
void lastPickKept() {
  Air air;
  MemRadio a(&air, 11), b(&air, 22);
  Kid sam("Sam", 0, &a), oki("Oki", 1, &b);
  auto tap = [&](Kid& k, const ui::Box& box) {
    for (int i = 0; i < 15; i++) { air.now++; sam.frame(); oki.frame(); }
    for (int f = 0; f < 3; f++) { air.now++; for (Kid* one : {&sam, &oki}) one->frame(one == &k && f < 2, box.x + box.w / 2, box.y + box.h / 2); }
  };
  tap(sam, paint::CARD[3]);
  const void* data = nullptr;
  size_t len = 0;
  assert(sam.g.takeSave(&data, &len, true));
  Save kept{};
  assert(loadBlob(data, len, kept) && kept.last == 3);
  const SaveSlot slot{&kept, sizeof kept};
  sam.g.leave();
  sam.enter(&a, &slot);
  tap(sam, paint::TIMES);
  tap(sam, paint::NEXT_TRACK);
  tap(sam, paint::SIGN);
  tap(sam, paint::TOGETHER);
  tap(oki, paint::TOGETHER);
  for (uint32_t e = 0; e < party::GATHER_MS + 1000; e += 40) { air.now++; sam.frame(); oki.frame(); }
  assert(sam.g.duo().on && sam.g.duo().picker == sam.g.duo().face && oki.g.duo().picker == oki.g.duo().mate[0].face);
  sam.holding = oki.holding = true;
  for (int i = 0; i < 60; i++) { air.now++; sam.frame(); oki.frame(); }
  assert(sam.screen() == Game::Screen::Race && oki.g.race().track == &TRACK[3]);
}

// A kid who leaves a race together sees on the cards that the others race, with nothing to tap; a race over, Race! again.
void leaverSeesFriends() {
  Room r(3);
  r.toRace();
  r.wait(4000);
  r[0].g.debugCmd("tracks");
  r[0].g.leave();
  r[0].enter(r.radio[0].get(), racedBefore());
  r.wait(1000);
  assert(r[0].screen() == Game::Screen::Tracks && r[0].g.duo().away && r[0].g.duo().racing && r[0].g.duo().mates == 2);
  r.tap(0, paint::TOGETHER);
  assert(!r[0].g.duo().ready && r[0].screen() == Game::Screen::Tracks);
  for (int i : {1, 2}) r[i].g.debugCmd("lastlap");
  r.wait(8000);
  assert(r[1].screen() == Game::Screen::Results && r[0].g.duo().away && !r[0].g.duo().racing);   // still no Race!: "At the finish"
  r.tap(1, paint::RESULT_TRACKS);
  r.wait(600);
  assert(!r[0].g.duo().away && r[0].g.duo().mates == 1);
}

// A kid waiting on Results for the next race: a friend who leaves dims, and once both have left it is back on the cards,
// where they are (a playtest finding: it raced alone from there).
void waiterNotAlone() {
  Room r(3);
  r.join();
  r.wait(600);
  for (int i : {0, 1}) r.hold(i);
  r.wait(together::READY_WAIT_MS + 1000);
  assert(r[2].g.duo().satOut);
  for (int i : {0, 1}) r[i].g.debugCmd("lastlap");
  r.wait(8000);
  assert(r[2].screen() == Game::Screen::Results && !r[2].g.duo().missed);   // Again is open
  r.tap(0, paint::RESULT_TRACKS);
  r.wait(600);
  assert(r[2].g.duo().satOut && r[2].g.duo().mate[0].gone && !r[2].g.duo().mate[1].gone);
  r.tap(1, paint::RESULT_TRACKS);
  while (r[2].screen() == Game::Screen::Results) r.wait(40);
  // Snow Track is where Again was: a tap meant for that, and more in a row, start nothing; one after a rest does.
  for (int i = 0; i < 4; i++) { r.tap(2, paint::REPLAY); assert(r[2].screen() == Game::Screen::Tracks); }
  assert(!r[2].g.duo().on && r[2].g.duo().mates == 2);
  r.wait(600);
  r.tap(2, paint::REPLAY);
  assert(r[2].screen() == Game::Screen::Calibrate && !r[2].g.duo().on);
}

// Every letter the name keyboard types is in Rally's fonts.
void namesDrawn() {
  for (const font::Font* f : {&fonts::SMALL, &fonts::LABEL, &fonts::BIG, &fonts::GIANT})
    for (uint32_t cp = 32; cp < 0x500; cp++) assert(font::glyphIndex(*f, cp) || !(cp < 127 || utf8::ukrainian((uint16_t)cp)));
}

// Left out right after a first race alone: that race's Results (one big Again, its stars) are not this page's.
void waiterAfterFirstRace() {
  Room r(3);
  r.asleep[0] = r.asleep[1] = true;
  r[2].g.leave();
  r[2].enter(r.radio[2].get(), nullptr);
  r.wait(5000);
  r.hold(2);
  r.wait(1500);
  assert(r[2].screen() == Game::Screen::Race);
  r[2].g.debugCmd("lastlap");
  r.wait(8000);
  assert(r[2].screen() == Game::Screen::Results);
  r.tap(2, paint::FIRST_TRACKS);
  r.asleep[0] = r.asleep[1] = false;
  r.wait(600);
  r.join();
  r.wait(600);
  for (int i : {0, 1}) r.hold(i);
  r.wait(together::READY_WAIT_MS + 1000);
  assert(r[2].g.duo().satOut && !r[2].g.duo().stars);
  r.tap(2, paint::RESULT_TRACKS);
  r.wait(600);
  assert(r[2].screen() == Game::Screen::Tracks);
}

// Results say "paused", not "racing...", of a friend who paused.
void friendPaused() {
  Room r(2);
  r.toRace();
  r.wait(4000);
  r[1].g.debugCmd("lastlap");
  r.wait(6000);
  assert(r[1].screen() == Game::Screen::Results && !r[1].g.duo().mate[0].paused);
  for (int f = 0; f < 18; f++) { r.air.now++; r[0].frame(true, ui::SIGN_CX, ui::SIGN_CY); r[1].frame(); }
  r.wait(400);
  assert(r[0].screen() == Game::Screen::Pause && r[1].g.duo().mate[0].paused);
}

// No radio: no Race!, and the top of the cards does nothing.
void noRadio() {
  struct NoWifi final : lan::Radio {
    void start() override {} void stop() override {}
    lan::State state() override { return lan::S_NO_WIFI; } uint32_t self() override { return 0; }
    void send(const void*, size_t, uint32_t) override {} size_t recv(void*, size_t, uint32_t*) override { return 0; }
  } none;
  Kid k("Kai", 0, &none);
  for (int i = 0; i < 15; i++) k.frame();
  k.frame(true, paint::TOGETHER.x + 20, paint::TOGETHER.y + 10); k.frame(true, paint::TOGETHER.x + 20, paint::TOGETHER.y + 10); k.frame();
  assert(k.screen() == Game::Screen::Tracks && !k.g.duo().mates && !k.g.duo().on);
}

// The radio is off through a solo race (battery): a card picked for one stops it, and the kid "In!" on the cards says
// goodbye first, so the board nearby drops them at once; back on the cards it starts, and the garage keeps it.
void soloRadioOff() {
  Air air;
  MemRadio a(&air, 11), b(&air, 22);
  Kid near("Sam", 0, &a), solo("Oki", 1, &b);
  assert(a.on && b.on);
  for (int i = 0; i < 25; i++) { air.now++; near.frame(); solo.frame(); }
  solo.frame(true, paint::TOGETHER.x + 20, paint::TOGETHER.y + 10); solo.frame(true, paint::TOGETHER.x + 20, paint::TOGETHER.y + 10); solo.frame();
  for (int i = 0; i < 5; i++) { air.now++; near.frame(); solo.frame(); }
  assert(solo.g.duo().ready && near.g.duo().mates == 1);
  const ui::Box& c = paint::CARD[0];
  solo.frame(true, c.x + c.w / 2, c.y + c.h / 2); solo.frame(); solo.frame();
  assert(solo.screen() != Game::Screen::Tracks && !b.on);
  bool in = false;
  for (int i = 0; i < 3; i++) { air.now++; near.frame(); }
  for (const paint::Mate& m : near.g.duo().mate) in = in || (m.in && !strcmp(m.name, "Oki"));
  assert(!in);   // heard out at once, not after a drop
  solo.g.debugCmd("go");
  for (int i = 0; i < 50; i++) solo.frame();
  assert(solo.screen() == Game::Screen::Race && !b.on);   // a solo race never listens
  solo.g.debugCmd("tracks"); solo.frame();
  assert(b.on);
  const ui::Box& car = paint::CAR_BTN;
  for (int i = 0; i < 15; i++) solo.frame();   // past the new page's touch gate
  solo.frame(true, car.x + car.w / 2, car.y + car.h / 2); solo.frame(); solo.frame();
  assert(solo.screen() == Game::Screen::Garage && b.on);   // the cards' menus keep it: no restart for a look at the car
  solo.g.leave();
  assert(!b.on);
}

// Race! with four faces, the grip row of four and the results of four stay on the glass and inside their boxes.
void drawn() {
  std::vector<uint16_t> fb(480 * 480);
  gfx565::target(fb.data());
  const std::vector<uint8_t> px(400, 1);
  const uint16_t pal[2] = {0, 0x1234};
  pic::Pic face{20, 20, px.data(), pal};
  paint::View v{};
  Race race{};
  start(race, TRACK[0], 1, 0);
  v.race = &race;
  v.duo.face = &face;
  v.duo.mates = 3;
  for (int i = 0; i < 3; i++) v.duo.mate[i] = {&face, "WWWWWWWW", true, i != 1, false, true, false, false, 0, 0, (uint8_t)(i + 2), 81000};
  gfx::textLogEnabled = true;
  for (paint::Page page : {paint::Page::Tracks, paint::Page::Calibrate, paint::Page::Results}) {
    v.page = page;
    v.duo.on = page != paint::Page::Tracks;
    v.duo.ready = true; v.duo.goIn = 4; v.duo.isNew = true;
    v.duo.picker = &face;
    v.duo.place = 1; v.duo.stars = 2; v.duo.races = 3; v.duo.again = "WWWWWWWW";
    v.notice = page == paint::Page::Tracks ? "They started without you" : nullptr;   // the left-out kid's line
    for (int w = 0; w < 2; w++) {   // the grip page both ways: waiting for a friend, and nudged by them
      v.duo.waiting = w; v.duo.readyIn = 25;
      gfx::textLogReset();
      paint::draw(v);
      for (int i = 0; i < gfx::textLogCount; i++) {
        const gfx::TextBox& t = gfx::textLog[i];
        for (int k = 0; k < 4; k++) assert(gfx::inCircle(t.x + (k & 1) * t.w, t.y + (k >> 1) * t.h, 1));
        if (page == paint::Page::Tracks && t.y < paint::TOGETHER.y + paint::TOGETHER.h)
          assert(t.x >= paint::TOGETHER.x && t.x + t.w <= paint::TOGETHER.x + paint::TOGETHER.w);
      }
    }
  }
  gfx::textLogEnabled = false;
}

// The field of five in the race itself: out rivals are never driven, hit or placed.
void fieldOfFive() {
  Race r{};
  start(r, TRACK[0], 3, 0);
  field(r, 1);
  assert(r.car[1].out && r.car[2].out && !r.car[3].out);
  for (int i = 0; i < 400; i++) step(r, Controls{});
  assert(r.car[1].dist == -GRID_SPACING && r.car[2].dist == -2 * GRID_SPACING && r.car[3].dist > 0);
  strike(r, 1);
  assert(r.car[1].speed == 0);
  uint8_t o[CARS];
  order(r, o);
  assert((o[2] == 1 || o[2] == 2) && (o[3] == 1 || o[3] == 2));   // the out ones last
}

// The geometry rules for the Together target: whole on the glass.
void geometry() {
  const ui::Box& b = paint::TOGETHER;
  assert(b.w >= 24 && b.h >= 22);
  for (int k = 0; k < 4; k++) assert(gfx::inCircle(b.x + (k & 1) * b.w, b.y + (k >> 1) * b.h, 2));
}
}  // namespace

int main(int argc, char** argv) {   // an argument: how many seeds of rematches
  const int seeds = argc > 1 ? atoi(argv[1]) : 20;
  for (int a = 0; a < 4; a++) { memset(AVATAR_PX[a], 3 + a, sizeof AVATAR_PX[a]); AVATAR_PX[a][0] = C_T; }
  geometry();
  soloRadioOff();
  fieldOfFive();
  drawn();
  noRadio();
  firstRaceNearAFriend();
  friendComesLater();
  lastPickKept();
  leaverSeesFriends();
  waiterNotAlone();
  namesDrawn();
  waiterAfterFirstRace();
  friendPaused();
  cards();
  friendWalksOff();
  readyMark();
  firstInPicksTrack();
  tracksAfterResults();
  startingIn();
  slowKidKeepsRivals();
  lateHost(true);
  lateHost(false);
  for (int loss : {0, 10, 30}) lateHostRacesNext(loss);
  lateOnTheRing();
  for (uint32_t seed = 1; seed <= (uint32_t)seeds; seed++) rematches(seed);
  lateHostOutOfReach();
  lateTwice();
  lateHostLeaves();
  hostPutDown();
  satOutThenHosts();
  hostAgainTimesRivals();
  for (int kids = 2; kids <= 4; kids++) wholeRace(kids);
  tailwind();
  pauseAll();
  lossy(10, 0);
  lossy(30, 2);
  notReady();
  hostNotReady();
  wokeToRaceWithoutMe();
  hostHomeFirst();
  pauseCapped();
  for (int lap = 1; lap <= LAPS; lap++) hostPulled(lap);
  splitHeals();
  aloneAtTheEnd();
  backOut();
  fifth();
  fifthLeftOut();
  puts("test_racing_together: ok");
  return 0;
}
