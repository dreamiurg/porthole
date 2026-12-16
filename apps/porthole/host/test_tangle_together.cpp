// Tangle together: two to four real Games on an in-memory radio (host/tangle_room.h), from TOGETHER on the title
// through the lobby, the lock and whole matches; every board ends with the same scores and winner, no round stalls,
// another board's trail stops a head, a board gone silent mid-round or the host gone mid-match never hangs the rest,
// and the payload check keeps out what is not ours. With Race together off the title is the solo game's.
#include "host/check.h"
#include "host/tangle_room.h"

using namespace tangle_room;
namespace {
int checks = 0;
const chaos::Faults& CLEAN = *chaos::profile("clean");
// A round's longest, Count to the next Count: the wall's end, its slack in solo, the count and the result, and the
// time a silent board's trail is waited for.
constexpr uint32_t ROUND_LIMIT = COUNT_MS + WALL_END_MS + 10000 + OVER_MS + together::QUIET_MS + 1000;

// Until every board still on has reached the Win page (or `limit` ms). Returns the room's clock then.
uint32_t toWin(Room& r, uint32_t from, uint32_t limit, bool draw = false) {
  uint32_t t = from;
  for (; t < limit && !r.allOn(Screen::Win); t += 1000) r.run(t, 1000, draw);
  return t;
}
void sameEnd(Room& r) {
  const Board* first = nullptr;
  for (auto& p : r.b) {
    if (p->off || p->silent) continue;
    CHECK(p->won && p->screen() == Screen::Win);
    CHECK(p->longest <= ROUND_LIMIT);
    if (!first) { first = p.get(); continue; }
    CHECK(!memcmp(p->winScore, first->winScore, sizeof first->winScore) && p->winner == first->winner);
  }
  CHECK(first && first->winner >= 0 && first->winScore[first->winner] >= WIN_POINTS);
}

// n boards: all tap TOGETHER, lock, and play a match to its end; seats are party slots, board 0 hosts.
void match(int n, uint32_t seed) {
  chaos::Stats st;
  Room r(n, seed, CLEAN, st);
  r.run(0, 400);
  for (auto& p : r.b) CHECK(p->screen() == Screen::Title);
  r.run(400, 2500 + together::LOOK_MS);
  for (auto& p : r.b) CHECK((p->screen() == Screen::Lobby && p->g->party().amIn()) || p->g->together());   // four lock at once
  r.run(2900 + together::LOOK_MS, party::GATHER_MS + 1500);
  for (int i = 0; i < n; i++) {
    CHECK(r[i].g->together() && r[i].g->you() == r[i].g->party().selfIndex());
    CHECK(r[i].g->party().amHost() == (i == 0));
    CHECK(r[i].screen() == Screen::Count || r[i].screen() == Screen::Play);
  }
  int seats = 0;
  for (auto& p : r.b) seats |= 1 << p->g->you();
  CHECK(seats == (1 << n) - 1);   // a seat each
  const uint32_t t = toWin(r, 9400 + together::LOOK_MS, 1200000, n == 4);
  sameEnd(r);
  uint32_t into = 0;
  for (auto& p : r.b) into += p->intoPuppet;
  CHECK(into > 0);   // heads went out on trails another board moves
  printf("  %d boards: a match in %u rounds, %.0f s; scores %u,%u,%u,%u; longest round %.1f s; %u crashes into another board's trail\n", n, r[0].rounds,
         (t - 9400 - together::LOOK_MS) / 1000.0, r[0].winScore[0], r[0].winScore[1], r[0].winScore[2], r[0].winScore[3], r[0].longest / 1000.0, into);
}

// The rules: a puppet's points mark the grid all the way from where it was, so a head driven into another board's
// trail goes out, and a gap of lost frames is a straight line, not a hole.
void puppetsMark(Round& r) {
  const bool all[MAX_PLAYERS] = {true, true, true, true};
  start(r, 9, all);
  for (int i = 1; i < MAX_PLAYERS; i++) r.p[i].remote = true;
  r.p[0].x = 100; r.p[0].y = 240; r.p[0].a = 0; r.p[0].nextGapMs = 1000000;
  r.p[1].x = 160; r.p[1].y = 150;
  place(r, 1, 160, 330, true);   // one jump of 180 px: a frame's gap bridged
  CHECK(r.p[1].x == 160 && r.p[1].y == 330 && r.inked[1] == 2);
  for (int y = 152; y < 330; y += 4) CHECK(r.own[(y / CELL) * GRID + 160 / CELL] == 1);
  place(r, 2, r.p[2].x + 30, r.p[2].y, false);   // a hole: moved, nothing marked
  CHECK(r.own[(int)(r.p[2].y / CELL) * GRID + (int)((r.p[2].x - 10) / CELL)] != 2);
}
void puppets() {
  Round r;
  puppetsMark(r);
  const float none[MAX_PLAYERS] = {};
  const bool no[MAX_PLAYERS] = {};
  const float x1 = r.p[1].x, y1 = r.p[1].y;
  for (int i = 0; i < 100 && r.p[0].alive; i++) step(r, none, no);
  CHECK(!r.p[0].alive && r.p[0].x > 150 && r.p[0].x < 165);   // into the puppet's line
  CHECK(r.p[1].x == x1 && r.p[1].y == y1 && r.p[1].alive);     // step() never moves a puppet
  const uint32_t out = r.ms + 1;   // on their boards' clocks, after this one's crash
  putOut(r, 2, out);
  CHECK(!r.p[2].alive && r.p[2].outMs == out);
  putOut(r, 3, out + 1);   // the last two out: over, the puppet left takes it
  CHECK(over(r) && r.winner == 1 && points(r, 1) == 3 && points(r, 2) == 1 && points(r, 3) == 2);
}

// The payload: ours, this version, whole; anything from the air held to the glass and the seats.
void wire() {
  together::Wire w{};
  w.magic = together::MAGIC; w.version = together::VERSION;
  CHECK(together::valid(&w, sizeof w));
  CHECK(!together::valid(&w, sizeof w - 1) && !together::valid(&w, 10));
  w.version = together::VERSION + 1;
  CHECK(!together::valid(&w, sizeof w));
  w.version = together::VERSION; w.magic ^= 1;
  CHECK(!together::valid(&w, sizeof w));
  memset(&w, 0xFF, sizeof w);
  together::held(w);
  CHECK(w.stage == (uint8_t)together::Stage::Win && w.tracks == together::TRACKS && w.bots == 15 && w.score[0] == 99);
  for (const together::Track& t : w.track) {
    CHECK(t.seat == 0xFF);
    for (const auto& q : t.pt) { const Ink k = together::unpack(q); CHECK(k.x >= 0 && k.x < 480 && k.y >= 0 && k.y < 480); }
  }
  int16_t q[2];
  together::pack(q, {123.4f, 456.7f, true});
  const Ink k = together::unpack(q);
  CHECK(fabsf(k.x - 123.4f) <= 0.07f && fabsf(k.y - 456.7f) <= 0.07f && k.pen);
  together::pack(q, {-5, 900, false});
  CHECK(together::unpack(q).x == 0 && together::unpack(q).y < 480 && !together::unpack(q).pen);
}

// A board gone quiet mid-round (out of range for good): its trail goes out on the others, who play the match out.
void silentMidRound() {
  chaos::Stats st;
  Room r(3, 21, CLEAN, st);
  r.run(0, 9400);
  uint32_t t = 9400;
  for (; t < 60000 && !(r[2].screen() == Screen::Play && r[2].g->round().ms > 3000); t += 100) r.run(t, 100);
  CHECK(r[2].screen() == Screen::Play);
  r[2].cut();
  const uint32_t at = t;
  r.run(t, party::DROP_MS + together::QUIET_MS + 1000);
  t += party::DROP_MS + together::QUIET_MS + 1000;
  for (int i = 0; i < 2; i++) CHECK(r[i].g->party().member(r[2].g->you()).gone);   // its seat a bot from the next round
  t = toWin(r, t, at + 1200000);
  sameEnd(r);
}

// The host loses power mid-match: the next-lowest address hosts, its bots fill the empty seats from the next round,
// and the match goes on to its end on the boards left.
void hostLeaves() {
  chaos::Stats st;
  Room r(3, 33, CLEAN, st);
  r.run(0, 9400);
  uint32_t t = 9400;
  for (; t < 300000 && !(r[1].rounds >= 2 && r[1].screen() == Screen::Play && r[1].g->round().ms > 2000); t += 100) r.run(t, 100);
  CHECK(r[1].rounds >= 2);
  r[0].off = true; r[0].link.stop();
  r.run(t, party::DROP_MS + 500);
  t += party::DROP_MS + 500;
  CHECK(r[1].g->party().amHost() && !r[2].g->party().amHost());
  const uint32_t before = r[2].rounds;
  t = toWin(r, t, t + 1200000);
  CHECK(r[2].rounds > before);
  sameEnd(r);
}

// Race together off: no TOGETHER, PLAY where it always was, and the radio never started.
void switchedOff() {
  lan::setEnabled(false);
  chaos::Stats st;
  Room r(2, 5, CLEAN, st);
  r.run(0, 3000);
  for (auto& p : r.b) CHECK(p->screen() == Screen::Title && !p->port.on);
  lan::setEnabled(true);
}
}  // namespace

int main() {
  for (int a = 0; a < 4; a++) memset(AVATAR_PX[a], 3 + a, sizeof AVATAR_PX[a]);
  lan::setEnabled(true);   // Race together on (Device 3/3): it is off by default
  puppets();
  wire();
  switchedOff();
  match(2, 1);
  match(3, 2);
  match(4, 3);
  silentMidRound();
  hostLeaves();
  printf("test_tangle_together: all %d checks passed\n", checks);
  return 0;
}
