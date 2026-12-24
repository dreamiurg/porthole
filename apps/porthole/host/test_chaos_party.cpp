// os/api/party.h in bad air (host/chaos.h), one seeded room a seed: two to five boards with unrelated clocks (some near
// the 49.7-day wrap) open the lobby, tap in at random moments, some change their mind; the air loses, fades, delays,
// reorders, doubles frames, links are lopsided, boards drop out for a while, loops stall, strangers talk. Every step:
// nothing nonsensical. Then the room calms down, and the boards must agree: everyone who is in is in one party, the
// same members and host on every board. `make test` runs a fast set; `--seeds A-B` sweeps, `--seed N` replays.
#include "host/check.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <memory>
#include <vector>
#include "host/chaos.h"
#include "party.h"

namespace {
constexpr uint8_t GAME = 7;
constexpr uint32_t STEP = 5;             // the room's clock step, ms
constexpr uint32_t TAP_HEARD_MS = 100;   // a tap reaches the host in clean air by then: a frame here (40 ms), the air, one there

struct Room;
struct Board {
  chaos::Port port;
  chaos::Link link;
  party::Party p;
  uint32_t clock0 = 0, period = 0, next = 0;   // its own uptime at the room's 0; its loop's frame time
  uint32_t tapAt = 0, againAt = 0;             // 0: never
  uint32_t offAt = 0, onAt = 0;                // loses power at offAt (0: never), boots again at onAt (0: stays off)
  bool off = false, retapped = false;          // retapped: tapped out and back in
  uint32_t inFrom = 0;                         // when its kid last tapped in
  int inAtLock = -1;                           // in, its tap heard, when the room's first party locked (-1: none locked yet)
  Board(Room& r, uint32_t addr, int i);
};

struct Room {
  const chaos::Faults& f;
  chaos::Stats& st;
  chaos::Rng rng;
  uint32_t seed;
  chaos::Bus bus;
  chaos::Weather weather;
  std::vector<std::unique_ptr<Board>> b;
  int thirds = 0;       // kids who will tap a third time, back in
  bool cycled = false;  // a board's power goes off in this room
  Room(uint32_t s, const chaos::Faults& faults, chaos::Stats& stats) : f(faults), st(stats), rng(s), seed(s) {
    bus.stats = &st;
  }
  bool taken(uint32_t addr) const {
    for (auto& o : b) if (o->port.addr == addr) return true;
    return false;
  }
  bool on(uint32_t addr) const {
    for (auto& k : b) if (k->port.addr == addr) return !k->off;
    return false;
  }
  const party::Party* boardOf(uint32_t addr) const {
    for (auto& k : b) if (k->port.addr == addr) return &k->p;
    return nullptr;
  }
};

Board::Board(Room& r, uint32_t addr, int i)
    : port(&r.bus, addr), link(&port, r.f, (uint64_t)r.seed * 31 + (uint64_t)i, &r.st, &r.weather) {
  r.bus.ports.push_back(&port);
  clock0 = r.rng.pct(25) ? 0xFFFFFFFFu - r.rng.below(20000) : r.rng.next();   // some about to wrap
  period = r.rng.range(16, 40);
  link.start();
  p.begin(&link, GAME);
  char name[12];
  snprintf(name, sizeof name, "Kid%c", (char)('0' + i));
  p.setMe(name, (uint8_t)i);
  p.open(true);
}

// Nothing nonsensical, whatever the air did: a party of at most four, this board in it once, at its own index, and
// the lowest address still there its host.
void sane(const party::Party& p) {
  if (!p.locked()) { assert(p.count() == 0 || p.selfIndex() >= 0); return; }
  assert(p.count() >= 1 && p.count() <= party::MAX);
  assert(p.selfIndex() >= 0 && p.selfIndex() < p.count() && p.member(p.selfIndex()).addr == p.self());
  uint32_t low = 0;
  for (int i = 0; i < p.count(); i++) {
    assert(p.member(i).addr);
    for (int k = i + 1; k < p.count(); k++) assert(p.member(i).addr != p.member(k).addr);
    if (!p.member(i).gone && (!low || p.member(i).addr < low)) low = p.member(i).addr;
  }
  assert(p.host() == low && low && (low == p.self() || p.left() > 1));
}

// CHAOS_TRACE=1 with --seed N: every board as the room left it.
void dump(const Room& r) {
  for (auto& k : r.b) {
    const party::Party& p = k->p;
    fprintf(stderr, "board %08x off %d: in %d locked %08x host %08x left %d:", k->port.addr, k->off, p.amIn(), p.session(), p.host(),
            p.left());
    for (int m = 0; m < p.count(); m++)
      fprintf(stderr, " %08x%s", p.member(m).addr, p.member(m).gone ? (p.member(m).quit ? "(quit)" : "(gone)") : "");
    fputc('\n', stderr);
  }
}

// A board loses power once the party may have locked, and maybe boots again, after its drop or before.
void powerCut(Room& r, Board& k) {
  r.cycled = true;
  k.offAt = r.rng.range(4000, 10000);
  if (r.rng.pct(60)) k.onAt = k.offAt + r.rng.range(500, 8000);
  if (getenv("CHAOS_TRACE")) fprintf(stderr, "board %08x: off at %u, on at %u\n", k.port.addr, k.offAt, k.onAt);
}

// Two to five boards, distinct addresses (never 0, never a stranger's). Who taps in and when; at least two do. Some
// tap again (out), and some of those a third time (back in).
void populate(Room& r) {
  const int n = (int)r.rng.range(2, 5);
  for (int i = 0; i < n; i++) {
    uint32_t addr;
    do addr = r.rng.range(1, 0xEFFFFFFF); while (r.taken(addr));
    r.b.push_back(std::make_unique<Board>(r, addr, i));
  }
  int tappers = 0;
  for (auto& k : r.b) if (r.rng.pct(85)) { k->tapAt = r.rng.range(300, 3000); tappers++; }
  for (size_t i = 0; tappers < 2; i++) if (!r.b[i]->tapAt) { r.b[i]->tapAt = r.rng.range(300, 3000); tappers++; }
  for (auto& k : r.b) if (k->tapAt && r.rng.pct(15)) k->againAt = k->tapAt + r.rng.range(200, 4000);
  for (auto& k : r.b) if (k->againAt && r.rng.pct(50)) r.thirds++;
  if (r.rng.pct(20)) powerCut(r, *r.b[r.rng.below((uint32_t)n)]);
}

// The power switch: off, the board is silent and stops; on, it boots fresh, its lobby open, its kid not in.
void power(Board& k, uint32_t t) {
  if (k.offAt && t >= k.offAt && !k.off) { k.off = true; k.offAt = 0; k.link.stop(); }
  if (k.off && k.onAt && t >= k.onAt) {
    k.off = false; k.onAt = 0;
    k.link.start();
    k.p.begin(&k.link, GAME);
    k.p.setMe("Again", 9);
    k.p.open(true);
  }
}

// One frame of one board's loop: its taps fall on its first frame after their moment (a stall delays them).
void frame(Room& r, Board& k, uint32_t t) {
  const bool was = k.p.amIn();
  if (k.tapAt && t >= k.tapAt) { k.p.tap(); k.tapAt = 0; }
  if (k.againAt && t >= k.againAt) {
    k.againAt = 0;
    k.p.tap();
    if (r.thirds > 0 && !k.p.amIn()) { r.thirds--; k.tapAt = t + r.rng.range(100, 1500); k.retapped = true; }
  }
  if (k.p.amIn() && !was) k.inFrom = t;
  k.p.tick(k.clock0 + t);
  sane(k.p);
}

void run(Room& r, uint32_t from, uint32_t to) {
  for (uint32_t t = from; t < to; t += STEP) {
    chaos::strangers(r.bus, r.rng, r.f, STEP, {party::MAGIC, party::VERSION, GAME});
    bool locked = false;
    for (auto& k : r.b) {
      power(*k, t);
      if (k->off) continue;
      k->link.pump(t);
      if (!k->link.stalled() && t >= k->next) { k->next = t + k->period; frame(r, *k, t); }
      locked = locked || k->p.locked();
    }
    if (locked) for (auto& k : r.b) if (k->inAtLock < 0) k->inAtLock = k->p.amIn() && t - k->inFrom >= TAP_HEARD_MS;
  }
}

// Every board locked to this party lists the same members in the same order, the same ones gone, the same host; every
// member it holds as there is locked to it (a board that is out, off or rebooted is gone from it).
void agrees(const Room& r, const party::Party& p) {
  for (int m = 0; m < p.count(); m++) {
    const party::Party* o = r.boardOf(p.member(m).addr);
    assert(o);
    if (p.member(m).gone) continue;
    assert(r.on(p.member(m).addr));
    assert(o->locked() && o->session() == p.session() && o->count() == p.count() && o->host() == p.host());
    for (int q = 0; q < p.count(); q++) assert(o->member(q).addr == p.member(q).addr && o->member(q).gone == p.member(q).gone);
  }
}

// After the calm. A board that is out is in no party. The hope: the kids who are in end as one party (a fifth on its
// own). Air bad enough can strand a kid (in, but in no party, or alone in one) or split them into two parties; these
// are counted, and fail with --strict or in clean air, where there is no excuse.
void settled(Room& r) {
  int in = 0, strays = 0, waiting = 0;
  bool rejoined = false;   // a kid who tapped out and back in may well start a party of their own: not a split
  std::vector<uint32_t> sessions;
  for (auto& k : r.b) {
    const party::Party& p = k->p;
    if (k->off) continue;
    if (!p.amIn()) { assert(!p.locked()); continue; }
    in++;
    waiting += !p.locked();
    if (!p.locked() || p.left() == 1) { strays += k->inAtLock == 1; continue; }   // in late, or as it locked: that's the next game
    bool seen = false;
    for (uint32_t s : sessions) seen = seen || s == p.session();
    if (!seen) sessions.push_back(p.session());
    rejoined = rejoined || k->retapped;
    agrees(r, p);
  }
  assert(waiting < 2);   // two in and not locked, in calm air long after: a lobby stuck for good
  if (r.cycled) return;   // a board lost power: whoever it leaves alone is right to be alone
  const bool hard = chaos::hard(r.f);
  if (strays > (in == 5 ? 1 : 0)) { r.st.strays++; assert(!hard); }
  if (sessions.size() > 1 && !rejoined) { r.st.splits++; assert(!hard); }
}

void room(uint32_t seed, const chaos::Faults& f, chaos::Stats& st) {
  Room r(seed, f, st);
  populate(r);
  run(r, 0, 12000);
  if (!f.agree) return;   // hostile air: surviving it sanely is the test
  for (auto& k : r.b) k->link.calm();
  run(r, 12000, 12000 + 2 * party::DROP_MS + party::GATHER_MS);
  if (getenv("CHAOS_TRACE")) dump(r);
  settled(r);
}
}  // namespace

// Rooms that failed before their fix (chaos findings 2026-12-09), replayed with the fast set: 4 (4330: a rebooted board
// slips back into its old party), and the lock rule's own (471: a lock heard late, 1281: tapped in again after it, 956:
// a board flipping between two locks, 5715: tapped out at the lock and in again at once), and two of the first nightly
// sweep's power-cycled rooms (15926004, 15930285), and 16174422 (a kid back in on the very step the others lock).
const chaos::Fixed FIXED[] = {{4330, "home"},       {471, "bursty"},       {1281, "bursty"}, {956, "lossy"},
                              {5715, "clean"},       {15926004, "clean"}, {15930285, "outages"}, {16174422, "clean"}};

int main(int argc, char** argv) {
  return chaos::sweep(argc, argv, 90, room, FIXED, (int)(sizeof FIXED / sizeof *FIXED));
}
