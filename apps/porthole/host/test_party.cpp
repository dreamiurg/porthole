// os/api/party.h on an in-memory hub of N radios that can lose, delay and reorder frames: the lobby, the gather window,
// the lock, the host and its hand-over, drops, a fifth board, and frames from another version or game.
#include "host/check.h"
#include <new>
#include <stdio.h>
#include <string.h>
#include <vector>
#include "party.h"

using party::Party;
namespace {

// The room: every radio that is on hears every broadcast, each frame lost with `loss` % and late by delay..+jitter ms.
struct Hub;
struct Radio final : lan::Radio {
  struct Pkt { uint32_t at, from; int8_t rssi; std::vector<uint8_t> data; };
  Hub* hub; uint32_t addr; int8_t signal; bool on = true;
  std::vector<Pkt> inbox;
  int8_t last = 0;
  Radio(Hub* h, uint32_t a, int8_t s) : hub(h), addr(a), signal(s) {}
  void start() override { on = true; }
  void stop() override { on = false; inbox.clear(); }
  lan::State state() override { return on ? lan::S_READY : lan::S_OFF; }
  uint32_t self() override { return addr; }
  void send(const void* d, size_t len, uint32_t to) override;
  size_t recv(void* buf, size_t cap, uint32_t* from) override;
  int8_t rssi() override { return last; }
};
struct Hub {
  uint32_t now = 1000, seed = 1;
  int loss = 0, delay = 0, jitter = 0;
  uint32_t apart = 0;   // a board out of range of every other (both ways), 0 none
  std::vector<Radio*> radios;
  uint32_t rnd(uint32_t n) { seed = seed * 1103515245u + 12345u; return n ? (seed >> 8) % n : 0; }
};
void Radio::send(const void* d, size_t len, uint32_t to) {
  if (!on) return;
  assert(len <= lan::MAX_PACKET && !to);   // broadcast only, as ESP-NOW does it
  const uint8_t* b = (const uint8_t*)d;
  for (Radio* r : hub->radios) {
    if (r == this || !r->on || (int)hub->rnd(100) < hub->loss) continue;
    if (hub->apart && (addr == hub->apart || r->addr == hub->apart)) continue;
    r->inbox.push_back({hub->now + hub->delay + hub->rnd(hub->jitter + 1), addr, signal, std::vector<uint8_t>(b, b + len)});
  }
}
size_t Radio::recv(void* buf, size_t cap, uint32_t* from) {
  for (size_t i = 0; i < inbox.size(); i++) {   // the first due: a later frame can overtake an earlier one
    if ((int32_t)(hub->now - inbox[i].at) < 0) continue;
    Pkt p = inbox[i];
    inbox.erase(inbox.begin() + (long)i);
    if (p.data.size() > cap) return 0;
    memcpy(buf, p.data.data(), p.data.size());
    *from = p.from; last = p.rssi;
    return p.data.size();
  }
  return 0;
}

struct Board {
  Radio radio;
  Party p;
  Board(Hub* h, uint32_t addr, const char* name, int8_t rssi) : radio(h, addr, rssi) {
    p.begin(&radio, 7);
    p.setMe(name, (uint8_t)addr);
    p.open(true);
  }
};
struct Room {
  Hub hub;
  std::vector<Board*> boards;
  explicit Room(int n, int loss = 0, int delay = 0, int jitter = 0, uint32_t seed = 1) {
    hub.loss = loss; hub.delay = delay; hub.jitter = jitter; hub.seed = seed;
    static const char* NAMES[] = {"Ann", "Bo", "Cy", "Dee", "Eve", "Fay"};
    // Addresses out of order with the boards' places, so "lowest" is never just "first".
    static const uint32_t ADDR[] = {0x50, 0x20, 0x40, 0x10, 0x30, 0x60};
    for (int i = 0; i < n; i++) boards.push_back(new Board(&hub, ADDR[i], NAMES[i], (int8_t)(-40 - 10 * i)));
    for (Board* b : boards) hub.radios.push_back(&b->radio);
  }
  ~Room() { for (Board* b : boards) delete b; }
  Party& operator[](int i) { return boards[(size_t)i]->p; }
  void run(uint32_t ms) {
    for (uint32_t e = 0; e < ms; e += 20) {
      hub.now += 20;
      for (Board* b : boards) b->p.tick(hub.now);
    }
  }
};

// Everyone locked in one party: the same session, members and host on every board, each at its own index.
void sameParty(Room& r, const std::vector<int>& who) {
  const Party& a = r[who[0]];
  assert(a.locked() && a.count() == (int)who.size());
  for (int i : who) {
    const Party& p = r[i];
    assert(p.locked() && p.session() == a.session() && p.count() == a.count() && p.host() == a.host());
    for (int k = 0; k < p.count(); k++) assert(p.member(k).addr == a.member(k).addr && !p.member(k).gone);
    assert(p.member(p.selfIndex()).addr == p.self());
  }
  uint32_t low = a.member(0).addr;
  for (int k = 1; k < a.count(); k++) if (a.member(k).addr < low) low = a.member(k).addr;
  assert(a.host() == low);
}

// Open lobbies list each other within half a second, nearest first, names and taps included.
void lobby() {
  Room r(3);
  r.run(600);
  const party::Peer* near[4];
  assert(r[2].nearby(r.hub.now, near, 4) == 2);
  assert(!strcmp(near[0]->name, "Ann") && !strcmp(near[1]->name, "Bo") && near[0]->rssi > near[1]->rssi);
  assert(!near[0]->in);
  assert(r[2].nearby(r.hub.now, near, 1) == 1 && !strcmp(near[0]->name, "Ann"));
  r[0].tap();
  r.run(100);
  r[2].nearby(r.hub.now, near, 4);
  assert(near[0]->in && !r[0].gathering());   // one in: no window yet
  r.boards[0]->p.open(false);                 // left the lobby page: out at once, then quiet
  r.run(100);
  r[2].nearby(r.hub.now, near, 4);
  assert(!near[0]->in);
  r.run(party::DROP_MS + 100);
  assert(!r[0].amIn() && r[2].nearby(r.hub.now, near, 4) == 1);
  r[1].tap(); r.run(100);                     // a game left from its lobby: out, and the radio stops in the same frame
  r.boards[1]->p.open(false);
  r.boards[1]->radio.stop();
  r.run(100);
  r[2].nearby(r.hub.now, near, 4);
  assert(!near[0]->in);                       // the goodbye went before the radio stopped
}

// Two in: the window, then the lock; a tap again takes a kid out.
void gatherAndLock() {
  Room r(3);
  r.run(300);
  r[0].tap(); r.run(200);
  r[1].tap(); r.run(200);
  assert(r[0].gathering() && r[1].gathering() && !r[2].gathering());
  const uint32_t left = r[0].msLeft(r.hub.now);
  assert(left > party::GATHER_MS - 400 && left <= party::GATHER_MS);
  r[1].tap(); r.run(200);   // changed their mind
  assert(!r[0].gathering() && !r[1].amIn());
  r[1].tap(); r.run(party::GATHER_MS + 400);
  sameParty(r, {0, 1});
  assert(r[0].member(0).addr == 0x50 && r[0].member(1).addr == 0x20);   // tap order, Ann first
  assert(r[1].amHost() && !r[0].amHost() && !r[2].locked());
  assert(!strcmp(r[1].member(0).name, "Ann") && r[1].member(0).avatar == 0x50 && r[0].member(1).joined);
  r[0].tap();   // no tapping out of a locked party: leave() does that
  assert(r[0].amIn());
}

// A joiner late in the window gets at least JOIN_MS; four lock at once.
void joinerAndFour() {
  Room r(4);
  r.run(300);
  r[0].tap(); r[1].tap(); r.run(4000);
  r[2].tap(); r.run(200);
  assert(r[0].msLeft(r.hub.now) > party::JOIN_MS - 400);
  r.run(party::JOIN_MS);
  sameParty(r, {0, 1, 2});
  Room q(4);
  q.run(300);
  for (int i = 0; i < 4; i++) { q[i].tap(); q.run(100); }
  q.run(300);
  sameParty(q, {0, 1, 2, 3});
}

// A fifth board in a room of five is left out of the full party, and no longer sees it.
void fifth() {
  Room r(5);
  r.run(300);
  for (int i = 0; i < 5; i++) { r[i].tap(); r.run(100); }
  r.run(400);
  sameParty(r, {0, 1, 2, 3});
  assert(!r[4].locked() && !r[4].gathering() && r[4].amIn());
  const party::Peer* near[4];
  assert(r[4].nearby(r.hub.now, near, 4) == 0);
}

// A tap in the very frame the others lock can't reach the host in time: that kid is in and waits, no window running,
// and is in the next party with whoever taps next (chaos seed 16174422).
void tapAsItLocks() {
  Room r(4);
  r.run(300);
  r[0].tap(); r[1].tap();
  do r.run(20); while (r[1].msLeft(r.hub.now) > 20);
  r[2].tap();   // Bo locks in the next frame, before Cy's first word that it is in
  r.run(400);
  sameParty(r, {0, 1});
  assert(r[2].amIn() && !r[2].locked() && !r[2].gathering());
  r[3].tap();
  r.run(party::GATHER_MS + 1000);
  sameParty(r, {2, 3});
  sameParty(r, {0, 1});
}

// A board that reboots out of a locked party (its old mates still list it) forms a new party with a fifth board and
// stays in it: it never slips back into the old one.
void rebootedJoinsNew() {
  Room r(5);
  r.run(300);
  for (int i = 0; i < 4; i++) { r[i].tap(); r.run(100); }
  r.run(400);
  sameParty(r, {0, 1, 2, 3});
  const uint32_t old = r[0].session();
  Board* b = r.boards[2];
  b->p.~Party();
  new (&b->p) Party();
  b->p.begin(&b->radio, 7);
  b->p.setMe("Cy", 0x40);
  b->p.open(true);
  r.run(600);
  r[2].tap();
  r[4].tap();
  r.run(party::GATHER_MS + 2 * party::DROP_MS);
  sameParty(r, {2, 4});
  assert(r[2].session() != old);
}

// Board i holds every other member's latest payload ("lap<board>"), heard many times over.
void heardAll(Room& r, int i) {
  for (int k = 0; k < 3; k++) {
    if (k == r[i].selfIndex()) continue;
    const party::Member& m = r[i].member(k);
    int from = 0;
    while (r[from].self() != m.addr) from++;
    char want[16];
    snprintf(want, sizeof want, "lap%d", from);
    assert(m.gen > 3 && m.len == strlen(want) + 1 && !strcmp((const char*)m.payload, want));
  }
}

// Payloads go round; a member that goes quiet is gone after DROP_MS and the host moves to the next lowest.
void payloadAndHandOver(int loss, int delay, int jitter, uint32_t seed) {
  Room r(3, loss, delay, jitter, seed);
  r.run(300);
  for (int i = 0; i < 3; i++) { r[i].tap(); r.run(60); }
  r.run(party::GATHER_MS + 1500);
  sameParty(r, {0, 1, 2});
  for (int i = 0; i < 3; i++) { char s[16]; snprintf(s, sizeof s, "lap%d", i); r[i].setPayload(s, strlen(s) + 1); }
  r.run(1000);
  for (int i = 0; i < 3; i++) heardAll(r, i);
  // The host (Bo, 0x20) loses power: the others carry on with Cy (0x40).
  assert(r[0].host() == 0x20);
  r.boards[1]->radio.stop();
  r.run(party::DROP_MS - 600);
  assert(r[0].host() == 0x20);   // not yet
  r.run(1000);
  assert(r[0].host() == 0x40 && r[2].amHost() && r[0].left() == 2 && r[0].member(1).gone && !r[0].member(1).quit);
  // Ann leaves: Cy hears it at once, and is the one left.
  r[0].leave();
  r.run(100);
  assert(!r[0].locked() && r[2].left() == 1 && r[2].member(0).quit && r[2].amHost());
}

// A member whose first readable frame fails the game's check is not dropped for it: its next good frame counts. One
// that never sends a good one goes after DROP_MS, like a silent one.
bool notBad(const void* p, uint16_t len) { return len < 3 || memcmp(p, "bad", 3) != 0; }
void badFirstFrame() {
  Room r(2);
  r.run(300);
  r[0].tap(); r[1].tap();
  r.run(party::GATHER_MS + 1500);
  sameParty(r, {0, 1});
  r[0].setCheck(notBad);
  const int bo = 1 - r[0].selfIndex();
  r[1].setPayload("bad", 4);
  r.run(400);
  assert(!r[0].member(bo).gone && r[0].member(bo).gen == 0);
  r[1].setPayload("good", 5);
  r.run(400);
  assert(!r[0].member(bo).gone && r[0].member(bo).gen > 0);
  r[1].setPayload("bad", 4);
  r.run(party::DROP_MS + 200);
  assert(r[0].member(bo).gone && !r[0].member(bo).quit);
}

// A kid who left stays left on a board that heard it go, though another board (which missed the goodbyes) passes on
// that it lost them: "left" never turns into "lost".
void leftStaysLeft() {
  Room r(3);
  r.run(300);
  for (int i = 0; i < 3; i++) r[i].tap();
  r.run(party::GATHER_MS + 1500);
  sameParty(r, {0, 1, 2});
  int annOnCy = 0;
  while (r[2].member(annOnCy).addr != r[0].self()) annOnCy++;
  r.boards[0]->p.open(false);
  r[0].leave();
  r.boards[1]->radio.inbox.clear();   // Bo misses the goodbyes; Ann is quiet after them
  r.run(100);
  assert(r[2].member(annOnCy).gone && r[2].member(annOnCy).quit);
  r.run(party::DROP_MS + 500);        // Bo loses Ann by silence and says so in every frame
  assert(r[2].member(annOnCy).gone && r[2].member(annOnCy).quit);
}

// Lossy air: the party still locks the same on every board, over many seeds.
void lossyLocks() {
  for (int loss : {0, 10, 30})
    for (uint32_t seed = 1; seed <= 20; seed++) {
      Room r(4, loss, 15, 40, seed);
      r.run(300);
      for (int i = 0; i < 3; i++) { r[i].tap(); r.run(400); }
      r.run(party::GATHER_MS + 1000);
      sameParty(r, {0, 1, 2});
      assert(!r[3].locked());
    }
  for (int loss : {0, 10, 30}) payloadAndHandOver(loss, 10, 30, (uint32_t)loss + 3);
}

// Five tap in at once on jittery air: the boards can see the taps in different orders and two may lock, but they end
// as one party of four, and anyone left over is on their own. On the way no board of that party ever sees one of its
// members gone (a game reads a drop before the race as the kid leaving: chaos seed 15993774, clean air).
void fiveAtOnce() {
  for (uint32_t seed = 1; seed <= 40; seed++) {
    Room r(5, 10, 10, 60, seed);
    r.run(300);
    for (int i = 0; i < 5; i++) r[i].tap();
    std::vector<uint32_t> lost[5];   // the sessions in which board i saw a member gone
    for (uint32_t t = 0; t < party::DROP_MS + 1500; t += 20) {
      r.run(20);
      for (int i = 0; i < 5; i++)
        if (r[i].locked() && r[i].left() < r[i].count()) lost[i].push_back(r[i].session());
    }
    int four = -1;
    for (int i = 0; i < 5; i++) if (r[i].locked() && r[i].left() == 4) four = i;
    assert(four >= 0);
    std::vector<int> in;
    for (int i = 0; i < 5; i++) {
      if (r[i].session() == r[four].session()) { in.push_back(i); continue; }
      assert(!r[i].locked() || r[i].left() == 1);
    }
    assert(in.size() == 4);
    sameParty(r, in);
    for (int i : in) for (uint32_t s : lost[i]) assert(s != r[four].session());
  }
}

// Old firmware, another game, junk: none of it is a board in the lobby.
void strangers() {
  Room r(2);
  struct Junk { uint32_t magic; uint8_t version, game; uint8_t pad[50]; } j{party::MAGIC, party::VERSION + 1, 7, {}};
  Radio odd(&r.hub, 0x99, -30);
  r.hub.radios.push_back(&odd);
  for (int i = 0; i < 5; i++) {
    odd.send(&j, sizeof j, 0);           // another version
    j.version = party::VERSION; j.game = 8;
    odd.send(&j, sizeof j, 0);           // another game
    odd.send(&j, 3, 0);                  // too short
    j.version = party::VERSION + 1; j.game = 7;
    r.run(100);
  }
  const party::Peer* near[4];
  assert(r[0].nearby(r.hub.now, near, 4) == 1 && near[0]->addr == 0x20);
}
// Board `who`'s view of the party: the host and how many it holds there.
void holds(Room& r, int who, uint32_t host, int left) { assert(r[who].host() == host && r[who].left() == left); }

// A split longer than DROP_MS (each side loses the other and has a host of its own) heals when the sides hear each
// other again: the side whose host has the lower address is the party, the other gives way, and one host remains.
void splitHeals() {
  // A guest out of range: alone, it hosts itself; back, it gives way to the party's host.
  {
    Room r(3);
    r.run(300);
    for (int i = 0; i < 3; i++) r[i].tap();
    r.run(party::GATHER_MS + 1500);
    sameParty(r, {0, 1, 2});
    r.hub.apart = r[0].self();   // Ann (0x50)
    r.run(party::DROP_MS + 1500);
    holds(r, 0, 0x50, 1); holds(r, 1, 0x20, 2); holds(r, 2, 0x20, 2);
    r.hub.apart = 0;
    r.run(1000);
    sameParty(r, {0, 1, 2});
    assert(r[0].gaveWay() == 1 && r[1].gaveWay() == 0 && r[2].gaveWay() == 0);
    r.run(party::DROP_MS + 1000);   // and it holds once the others' old word that Ann was lost is long gone
    sameParty(r, {0, 1, 2});
  }
  // The host out of range: the others elect the next; back, the lower host wins and they give way to it.
  {
    Room r(3);
    r.run(300);
    for (int i = 0; i < 3; i++) r[i].tap();
    r.run(party::GATHER_MS + 1500);
    r.hub.apart = r[1].self();   // Bo (0x20)
    r.run(party::DROP_MS + 1500);
    holds(r, 1, 0x20, 1); holds(r, 0, 0x40, 2);
    r.hub.apart = 0;
    r.run(1000);
    sameParty(r, {0, 1, 2});
    assert(r[1].gaveWay() == 0 && r[0].gaveWay() == 1 && r[2].gaveWay() == 1);
  }
  // The host loses power for good and the rest split: the lowest address still heard leads when they meet.
  {
    Room r(4);
    r.run(300);
    for (int i = 0; i < 4; i++) r[i].tap();
    r.run(party::GATHER_MS + 1500);
    sameParty(r, {0, 1, 2, 3});
    r.boards[3]->radio.stop();   // Dee (0x10), the host
    r.hub.apart = r[1].self();   // and Bo (0x20) out of range
    r.run(party::DROP_MS + 1500);
    holds(r, 1, 0x20, 1); holds(r, 0, 0x40, 2); holds(r, 2, 0x40, 2);
    r.hub.apart = 0;
    r.run(1000);
    for (int i : {0, 1, 2}) holds(r, i, 0x20, 3);
    assert(r[1].gaveWay() == 0 && r[0].gaveWay() == 1 && r[2].gaveWay() == 1);
  }
}
}  // namespace

int main() {
  lobby();
  gatherAndLock();
  joinerAndFour();
  fifth();
  tapAsItLocks();
  payloadAndHandOver(0, 0, 0, 1);
  lossyLocks();
  fiveAtOnce();
  strangers();
  rebootedJoinsNew();
  badFirstFrame();
  leftStaysLeft();
  splitHeals();
  puts("test_party: ok");
  return 0;
}
