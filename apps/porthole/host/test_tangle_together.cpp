// Tangle together: two to four real Games on an in-memory radio (host/tangle_room.h), from TOGETHER on the title
// through the lobby, the lock and whole matches; every board ends with the same scores and winner, no round stalls,
// another board's trail stops a head, a board gone silent mid-round or the host gone mid-match never hangs the rest,
// and the payload check keeps out what is not ours.
#include "host/check.h"
#include "host/tangle_room.h"
#include "utf8.h"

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

// The radio is on in the lobby and a match only: off on the title, on again for the next lobby, and off when a kid
// leaves the lobby, heard out at once by the board still there.
void radioOnlyTogether() {
  chaos::Stats st;
  Room r(2, 6, CLEAN, st);
  const ui::Box sign{ui::SIGN_CX - 12, ui::SIGN_CY - 11, 24, 22};
  r[1].tapAt = 60000;
  r.run(0, 800);
  CHECK(r[0].link.state() == lan::S_OFF && r[1].link.state() == lan::S_OFF);
  r[0].tap(paint::TOGETHER); r[0].tapped = true;
  r[1].tap(paint::TOGETHER); r[1].tapped = true;
  r.run(800, 900);
  CHECK(r[0].screen() == Screen::Lobby && r[0].link.state() == lan::S_READY && r[0].g->view().lobby.n == 1);
  r.run(1700, 1200);
  CHECK(r[0].g->party().amIn() && r[1].g->party().amIn());
  r[1].tap(sign);
  r.run(2900, 800);
  CHECK(r[1].screen() == Screen::Title && r[1].link.state() == lan::S_OFF);
  CHECK(r[0].link.state() == lan::S_READY && !r[0].g->view().lobby.in[0]);
  r[1].tap(paint::TOGETHER);
  r.run(3700, 2500 + party::GATHER_MS);
  for (int i = 0; i < 2; i++) CHECK(r[i].g->together() && r[i].link.state() == lan::S_READY);
  r[1].quit();
  CHECK(r[1].link.state() == lan::S_OFF);
}

// Every string a board draws now sits inside the round glass (the UI audit's boxes, logical px).
void glass(Board& b) {
  gfx::textLogEnabled = true; gfx::textLogReset();
  gfx565::target(fb().data());
  paint::forget();
  b.g->render();
  gfx::textLogEnabled = false;
  for (int i = 0; i < gfx::textLogCount; i++) {
    const gfx::TextBox& t = gfx::textLog[i];
    const bool in = gfx::inCircle(t.x, t.y) && gfx::inCircle(t.x + t.w - 1, t.y) && gfx::inCircle(t.x, t.y + t.h - 1) &&
                    gfx::inCircle(t.x + t.w - 1, t.y + t.h - 1);
    if (!in) printf("  %s: text at %d,%d %dx%d off the glass\n", b.g->screenName(), t.x, t.y, t.w, t.h);
    CHECK(in);
  }
}

// A new kid's first page is the how-to card: another board near (on its own card, or in the lobby) opens the title
// instead, where TOGETHER is, and no name goes out before the lobby. Alone, the radio is off once the round starts.
struct New final : Teach { bool due() const override { return true; } void done() override {} } fresh;
void cardMeetsBoards() {
  chaos::Stats st;
  Room r(2, 6, CLEAN, st, &fresh);
  for (auto& p : r.b) { p->tapAt = 0xFFFFFFFFu; CHECK(p->screen() == Screen::Card); }
  r[0].port.busy = true;   // its radio held by another job until the other board only listens: its call waits for it
  r.run(0, 1600);
  CHECK(r[0].screen() == Screen::Card && r[1].screen() == Screen::Card && r[0].link.state() == lan::S_JOINING);
  r[0].port.busy = false;
  r.run(1600, 600);
  for (auto& p : r.b) {
    CHECK(p->screen() == Screen::Title && p->g->view().near);
    const party::Peer* near[1];
    CHECK(p->g->party().nearby(p->g->view().ms, near, 1) == 1 && !near[0]->name[0]);
    glass(*p);
  }
  r.run(2200, 600);   // past the page's fresh-touch gate
  r[0].tap(paint::TOGETHER);
  r.run(2800, 600);
  CHECK(r[0].screen() == Screen::Lobby && r[0].g->view().lobby.n == 0);   // the other is not in the lobby yet
  r[1].tap(paint::TOGETHER);
  r.run(3400, 600);
  CHECK(r[0].g->view().lobby.n == 1 && !strcmp(r[0].g->view().lobby.name[0], NAMES[1]) && r[0].g->view().lobby.face[0] == &AVATARS[1]);
  glass(r[0]);
  // PLAY after meeting a board still teaches: the card, with the radio off.
  Room s(2, 7, CLEAN, st, &fresh);
  for (auto& p : s.b) p->tapAt = 0xFFFFFFFFu;
  s.run(0, 1800);
  CHECK(s[0].screen() == Screen::Title);
  s[0].tap(paint::PLAY_UP);
  s.run(1800, 400);
  CHECK(s[0].screen() == Screen::Card && s[0].link.state() == lan::S_OFF);
}

// Two boards, the second closed; the first past its how-to card, in its first match. Returns the room's clock.
uint32_t firstMatchAlone(Room& r) {
  for (auto& p : r.b) p->tapAt = 0xFFFFFFFFu;
  r[1].quit();
  uint32_t t = 0;
  for (; t < 20000 && r[0].screen() == Screen::Card; t += 100) { r.run(t, 100); if (t > 6000) r[0].turn = 30; }
  r[0].turn = 0;
  return t;
}

// A friend opens Tangle after the first kid's card is done: that kid's first round listens on, and both find the title.
void friendOpensLater(uint32_t late) {
  chaos::Stats st;
  Room r(2, 6, CLEAN, st, &fresh);
  uint32_t t = firstMatchAlone(r);
  CHECK(r[0].screen() == Screen::Play && r[0].link.state() == lan::S_READY);
  for (; t < 200000 && r[0].rounds < late; t += 100) r.run(t, 100);
  r[1].open(&fresh, t);
  r.run(t, 600); t += 600;
  CHECK(r[1].screen() == Screen::Title && r[1].g->view().near);
  for (; t < 300000 && r[0].screen() != Screen::Title; t += 100) r.run(t, 100);
  CHECK(r[0].screen() == Screen::Title && r[0].g->view().near && r[0].rounds <= late + 1);
  r[1].tap(paint::TOGETHER);
  r.run(t, 1200); t += 1200;
  CHECK(r[1].g->view().lobby.n == 0 && r[1].g->view().lobby.near);   // near, with no name before its lobby
  glass(r[1]);
  r[0].tap(paint::TOGETHER);
  r.run(t, 3000 + party::GATHER_MS);
  for (auto& p : r.b) CHECK(p->g->together());
}

// The first match, alone: up to the round that ends it. A friend who opens Tangle on that round's card takes no win away.
void friendOpensAtTheEnd() {
  chaos::Stats st;
  Room r(2, 6, CLEAN, st, &fresh);
  uint32_t t = firstMatchAlone(r);
  const auto done = [&] {
    const int best = leader(r[0].g->score());
    return r[0].screen() == Screen::Over && best >= 0 && r[0].g->score()[best] >= WIN_POINTS;
  };
  for (; t < 1200000 && !done(); t += 100) r.run(t, 100);
  r[1].open(&fresh, t);
  r.run(t, OVER_MS + 200); t += OVER_MS + 200;
  CHECK(r[0].screen() == Screen::Win && r[0].g->view().near);
}

// A board in a match with another cannot be joined: coming into range it ends no first match, only says so in the lobby.
void othersInAMatch() {
  chaos::Stats st;
  Room r(3, 8, CLEAN, st);
  r[0].quit();
  r[0].apart(1);
  r[0].open(&fresh, 0);
  uint32_t t = 0;
  for (; t < 20000 && r[0].screen() == Screen::Card; t += 100) { r.run(t, 100); if (t > 6000) r[0].turn = 30; }
  r[0].turn = 0;
  for (; !r[1].g->together() && t < 20000; t += 100) r.run(t, 100);
  CHECK(r[1].g->together() && r[2].g->together() && r[0].screen() == Screen::Play);
  r[0].apart(0);
  const uint32_t rounds = r[0].rounds;
  for (; t < 200000 && r[0].rounds < rounds + 2; t += 100) { r.run(t, 100); CHECK(r[0].screen() != Screen::Title); }
  CHECK(r[0].rounds == rounds + 2);
}

// A kid who left the match and came back: the lobby says who is playing, and the friend's AGAIN goes there.
void comesBack(Teach* teach) {
  chaos::Stats st;
  Room r(2, 6, CLEAN, st);
  r.run(0, 9400);
  uint32_t t = 9400;
  CHECK(r[0].g->together());
  r[1].quit();
  r.run(t, 5000); t += 5000;
  r[1].open(teach, t);
  r.run(t, 1200); t += 1200;
  CHECK(r[1].screen() == Screen::Title);
  r[1].tap(paint::TOGETHER);
  r.run(t, 1500); t += 1500;
  const auto l = r[1].g->view().lobby;
  CHECK(r[1].screen() == Screen::Lobby && !l.n && l.busy && !strcmp(l.busy, NAMES[0]));
  glass(r[1]);
  for (; t < 1200000 && r[0].screen() != Screen::Win; t += 100) r.run(t, 100);
  r.run(t, 1000); t += 1000;
  CHECK(r[0].screen() == Screen::Win && r[0].g->view().near);
  glass(r[0]);
  r[0].tap(paint::MAIN);
  r.run(t, 1200); t += 1200;
  CHECK(r[0].screen() == Screen::Lobby && r[1].g->view().lobby.n == 1);
  r.run(t, 3000 + party::GATHER_MS);
  for (auto& p : r.b) CHECK(p->g->together());
}

// One of three leaves and comes back: Win says so on both boards left, and the host's AGAIN brings everyone to the lobby.
// One who leaves again just then strands nobody.
void comesBackToTwo(int gone, uint32_t odd, bool guest, bool again = false) {
  chaos::Stats st;
  Room r(3, 8, CLEAN, st);
  r.run(0, 9400);
  uint32_t t = 9400;
  CHECK(r[gone].g->together());
  r[gone].quit();
  const int a = gone ? 0 : 1, b = 3 - gone - a;
  for (; t < 1200000 && !(r[a].screen() == Screen::Win && r[b].screen() == Screen::Win); t += 100) r.run(t, 100);
  r.run(t, 1000); t += 1000;
  CHECK(!r[a].g->view().near);
  r[gone].open(&learned, t);
  r.run(t, 600); t += 600;
  r[gone].tap(paint::TOGETHER);
  r.run(t, 2500); t += 2500;
  CHECK(r[gone].g->view().lobby.busy && r[a].g->view().near && r[b].g->view().near);
  if (guest) r[b].tap(paint::MAIN);   // the guest's waits for the host's, which needs none
  r.run(t, 500); t += 500;
  CHECK(r[b].screen() == Screen::Win);
  r[a].clock0 = (r[a].clock0 & ~1u) + odd;   // on an even and an odd millisecond
  r[a].tap(paint::MAIN);
  r.run(t, 200); t += 200;
  if (again) r[gone].quit();
  r.run(t, 1300); t += 1300;
  for (auto& p : r.b) CHECK(p->off || p->screen() == Screen::Lobby);
  r.run(t, 5000 + party::GATHER_MS);
  for (auto& p : r.b) CHECK(p->off || (p->g->together() && p->g->party().count() == (again ? 2 : 3)));
}

// A friend who leaves from Win is no friend waiting: AGAIN plays on.
void leavesFromWin() {
  chaos::Stats st;
  Room r(2, 6, CLEAN, st);
  r.run(0, 9400);
  uint32_t t = toWin(r, 9400, 1200000);
  r.run(t, 1000); t += 1000;
  r[1].quit();
  for (int i = 0; i < 40; i++, t += 100) { r.run(t, 100); CHECK(!r[0].g->view().near); }
  r[0].tap(paint::MAIN);
  r.run(t, 800);
  CHECK(r[0].screen() == Screen::Count);
}

// The home sign held from the round's card on into the count: the hold runs on and leaves; so does one begun on the count.
void signBetweenRounds() {
  chaos::Stats st;
  Room r(2, 6, CLEAN, st);
  const ui::Box sign{ui::SIGN_CX - 12, ui::SIGN_CY - 11, 24, 22};
  r.run(0, 9400);
  uint32_t t = 9400;
  for (; t < 200000 && !(r[1].screen() == Screen::Over && r[1].g->view().pageMs > OVER_MS - 500); t += 20) r.run(t, 20);
  CHECK(r[1].screen() == Screen::Over);
  r[1].tap(sign);   // a tap only says so
  r.run(t, 200); t += 200;
  CHECK(!r[1].off && r[1].g->view().holdHome);
  r[1].px = ui::SIGN_CX; r[1].py = ui::SIGN_CY; r[1].press = 1000;
  r.run(t, 450); t += 450;
  CHECK(!r[1].off && r[1].screen() == Screen::Count);
  r.run(t, 250);
  CHECK(r[1].off && !r[0].off);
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
  CHECK(w.stage == (uint8_t)together::Stage::Lobby && w.tracks == together::TRACKS && w.bots == 15 && w.score[0] == 99);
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

// A guest out of range mid-round long enough to be dropped and to play on alone into a round of its own, then back:
// it gives way to the party, every board has one host, and every board ends the match with the same scores.
void splitHeals() {
  chaos::Stats st;
  Room r(3, 22, CLEAN, st);
  r.run(0, 9400);
  uint32_t t = 9400;
  for (; t < 60000 && !(r[2].screen() == Screen::Play && r[2].g->round().ms > 3000); t += 100) r.run(t, 100);
  CHECK(r[2].screen() == Screen::Play);
  r[2].apart(1);
  r.run(t, party::DROP_MS + 8000);
  t += party::DROP_MS + 8000;
  CHECK(r[2].g->party().amHost());   // alone, it hosts its own match
  r[2].apart(0);
  r.run(t, 2000);
  t += 2000;
  CHECK(r[2].g->party().gaveWay() == 1 && !r[2].g->party().amHost());
  for (int i = 0; i < 3; i++) CHECK(r[i].g->party().hostIndex() == r[0].g->you());   // board 0, the lowest address
  t = toWin(r, t, t + 1200000);
  sameEnd(r);
}

// Four split two and two, then heal: the pair that gives way takes the host's word on who is gone, and never says of the
// friend it kept hearing that they left (nor gives their seat to a bot).
void healKeepsFriend() {
  chaos::Stats st;
  Room r(4, 23, CLEAN, st);
  r.run(0, 9400);
  uint32_t t = 9400;
  for (; t < 60000 && !(r[2].screen() == Screen::Play && r[2].g->round().ms > 3000); t += 100) r.run(t, 100);
  r[2].apart(1); r[3].apart(1);
  r.run(t, party::DROP_MS + together::LEFT_MS + 2000);
  t += party::DROP_MS + together::LEFT_MS + 2000;
  CHECK(r[2].g->party().amHost() && r[0].g->party().amHost());
  r[2].apart(0); r[3].apart(0);
  bool flagged = false;
  for (const uint32_t end = t + 4000; t < end; t += 10) {
    r.run(t, 10);
    for (int i : {2, 3}) {
      const int mate = r[5 - i].g->you();
      flagged = flagged || r[i].g->party().member(mate).gone;
      CHECK(r[i].g->view().leftSeat != mate);
    }
  }
  CHECK(flagged && r[2].g->party().gaveWay() == 1);   // the party did mark one so: the case this is about
  t = toWin(r, t, t + 1200000);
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

// The bot's head on each board that follows it, close to where the board that moves it has it.
void followed(Room& r, int bot) {
  const Player& now = r[1].g->round().p[bot];
  for (int i = 2; i < r.n(); i++) {
    const Player& p = r[i].g->round().p[bot];
    CHECK(p.remote && (!now.alive || hypotf(now.x - p.x, now.y - p.y) < 12));
  }
}

// The first board leaves mid-round: the next host moves its bots on from where they are, the others follow them there,
// and the round is played out. gap: the next host had lost some of their points.
void hostLeavesItsBots(int n, bool inCount, bool gap, bool cut = false) {
  chaos::Stats st;
  Room r(n, 33, CLEAN, st);
  r.run(0, 9400);
  uint32_t t = 9400;
  const Screen at = inCount ? Screen::Count : Screen::Play;
  for (; t < 300000 && (r[1].screen() != at || r[1].g->round().ms < (inCount ? 0 : 1500)); t += 100) r.run(t, 100);
  if (gap) { r[1].apart(1); r.run(t, 1500); t += 1500; r[1].apart(0); r.run(t, 200); t += 200; }
  const int bot = MAX_PLAYERS - 1;
  CHECK(r[1].screen() == at && r[1].g->round().p[bot].remote);
  if (cut) { r[0].cut(); r[0].off = true; r.run(t, party::DROP_MS); t += party::DROP_MS; } else r[0].quit();
  r.run(t, 300); t += 300;
  const Player was = r[1].g->round().p[bot];
  CHECK(r[1].g->party().amHost() && was.alive && !was.remote);
  if (inCount) { r.run(t, COUNT_MS); t += COUNT_MS; }
  r.run(t, 500); t += 500;
  const Player& now = r[1].g->round().p[bot];
  CHECK(!now.alive || hypotf(now.x - was.x, now.y - was.y) > 5);
  followed(r, bot);
  while (r[1].screen() == Screen::Play) { r.run(t, 10); t += 10; }
  CHECK(r[1].screen() == Screen::Over && r[1].g->round().ms > 2500);
  t = toWin(r, t, t + 1200000);
  sameEnd(r);
}

// A friend's board brings the title up under a finger that keeps tapping where TAP TO SKIP was: PLAY waits for it to stop.
void tapsAsTitleComes() {
  chaos::Stats st;
  Room r(2, 6, CLEAN, st, &fresh);
  uint32_t t = firstMatchAlone(r);
  r[1].open(&fresh, t);
  const auto taps = [&] { r[0].tap(paint::PLAY_UP); r.run(t, 800); t += 800; };
  while (t < 300000 && r[0].screen() != Screen::Title) taps();
  for (int i = 0; i < 12; i++) { taps(); CHECK(r[0].screen() == Screen::Title); }
  r.run(t, 500); t += 500;
  r[0].tap(paint::PLAY_UP);
  r.run(t, 300);
  CHECK(r[0].screen() == Screen::Count);
}

// A hold on the sign as that title is due still leaves the game.
void holdAsTitleComes() {
  chaos::Stats st;
  Room r(2, 6, CLEAN, st, &fresh);
  uint32_t t = firstMatchAlone(r);
  r[1].open(&fresh, t);
  while (r[0].screen() != Screen::Over || r[0].g->view().pageMs < OVER_MS - 300) { r.run(t, 20); t += 20; }
  r[0].px = ui::SIGN_CX; r[0].py = ui::SIGN_CY; r[0].press = 1000;
  r.run(t, 800);
  CHECK(r[0].off);
}

void labels() {
  CHECK(!strcmp(paint::label("Brisa", 1), "Brisa"));
  for (uint16_t cp = 0x400; cp < 0x500; cp++) {   // every letter the name keyboard types
    char s[3]; int n = 0;
    utf8::append(s, n, sizeof s, cp);
    CHECK((paint::label(s, 1) == s) == utf8::ukrainian(cp));
  }
  CHECK(!strcmp(paint::label(nullptr, 3), "AMBER") && !strcmp(paint::label("Ann-2", 0), "Ann-2") && !strcmp(paint::label("A&B", 2), "LIME"));
}

// Names with colours: each seat's player's name on Win, Over and the score row; a Ukrainian one too;
// a bot's seat is its colour word. The longest names (eight letters, five Ukrainian) stay inside the glass.
void names() {
  const char* was[4] = {NAMES[0], NAMES[1], NAMES[2], NAMES[3]};
  NAMES[0] = "Marisol"; NAMES[1] = "\xD0\xA9\xD0\xA9\xD0\xA9\xD0\xA9\xD0\xA9";   /* ЩЩЩЩЩ */ NAMES[2] = "WWWWWWWW";
  labels();
  chaos::Stats st;
  Room r(3, 7, CLEAN, st);
  r.run(0, 9400);
  int pages = 0;
  for (uint32_t t = 9400; t < 1200000 && !r.allOn(Screen::Win); t += 250) {
    r.run(t, 250);
    const Screen s = r[2].screen();
    if (s == Screen::Play || (s == Screen::Over && r[2].g->view().pageMs >= OVER_CARD_MS)) { glass(r[2]); pages++; }
  }
  CHECK(pages > 10);
  for (auto& p : r.b) {
    const paint::View v = p->g->view();
    CHECK(v.page == paint::Page::Win);
    for (int s = 0; s < 3; s++) {
      const char* name = p->g->party().member(s).name;
      CHECK(v.name[s] == name && paint::label(name, s) == name);
    }
    CHECK(!v.name[3] && !strcmp(paint::label(v.name[3], 3), "AMBER"));   // a bot
    glass(*p);
  }
  for (int i = 0; i < 4; i++) NAMES[i] = was[i];
}

// A board leaves mid-round: every board left says so ("<NAME> LEFT  A BOT PLAYS") for LEFT_MS, then not.
void leftNotice() {
  chaos::Stats st;
  Room r(3, 11, CLEAN, st);
  r.run(0, 9400);
  uint32_t t = 9400;
  for (; t < 60000 && !(r[1].screen() == Screen::Play && r[1].g->round().ms > 2000); t += 100) r.run(t, 100);
  const int seat = r[1].g->you();
  r[1].quit();
  r.run(t, 300); t += 300;
  for (int i : {0, 2}) { CHECK(r[i].g->view().leftSeat == seat); glass(r[i]); }
  r.run(t, together::LEFT_MS); t += together::LEFT_MS;
  for (int i : {0, 2}) CHECK(r[i].g->view().leftSeat == -1);
  toWin(r, t, t + 1200000);
  sameEnd(r);
}

// Again keeps the party: a guest's AGAIN waits for the host ("WAITING FOR <HOST>", the others see it wants one), the
// host's starts the next match for every board, and it ends the same everywhere.
void rematch(int n, uint32_t seed) {
  chaos::Stats st;
  Room r(n, seed, CLEAN, st);
  r.run(0, 9400);
  uint32_t t = toWin(r, 9400, 1200000);
  sameEnd(r);
  r.run(t, 1000); t += 1000;   // past the page's fresh-touch gate on every board
  for (int i = 1; i < n; i++) r[i].tap(paint::MAIN);
  r.run(t, 3000); t += 3000;
  for (int i = 1; i < n; i++) {
    const paint::View v = r[i].g->view();
    CHECK(r[i].screen() == Screen::Win && r[i].g->wantsAgain() && v.waitSeat == r[0].g->you() && v.pressedMain);
    CHECK(r[i].g->party().locked());
  }
  CHECK(r[0].screen() == Screen::Win && r[0].g->view().againSeat >= 0 && r[0].g->view().againSeat != r[0].g->you());
  CHECK(r[0].g->view().waitSeat < 0);
  glass(r[0]); glass(r[n - 1]);
  for (auto& p : r.b) p->won = false;
  r[0].tap(paint::MAIN);
  r.run(t, 1000); t += 1000;
  for (auto& p : r.b) {
    CHECK(p->screen() == Screen::Count || p->screen() == Screen::Play);
    CHECK(p->g->score()[0] + p->g->score()[1] + p->g->score()[2] + p->g->score()[3] == 0 && p->g->roundsPlayed() == 1);
  }
  toWin(r, t, t + 1200000);
  sameEnd(r);
}

// The host goes Home on the Win page: the next host takes the rule over, and its AGAIN (tapped while waiting) starts the
// next match for the board left, which had not tapped.
void hostLeavesOnWin() {
  chaos::Stats st;
  Room r(3, 17, CLEAN, st);
  r.run(0, 9400);
  uint32_t t = toWin(r, 9400, 1200000);
  r.run(t, 1000); t += 1000;
  r[1].tap(paint::MAIN);
  r.run(t, 1500); t += 1500;
  CHECK(r[1].screen() == Screen::Win && r[1].g->view().waitSeat == r[0].g->you() && r[2].g->view().againSeat == r[1].g->you());
  const int gone = r[0].g->you();
  r[0].quit();
  r.run(t, 1500); t += 1500;
  CHECK(r[1].g->party().amHost());
  for (int i : {1, 2}) CHECK(r[i].screen() == Screen::Count || r[i].screen() == Screen::Play);
  r.run(t, together::LEFT_MS); t += together::LEFT_MS;
  for (int i : {1, 2}) CHECK(!r[i].g->view().name[gone]);   // a bot plays the seat now: its colour, not the name
  for (auto& p : r.b) p->won = false;
  toWin(r, t, t + 1200000);
  sameEnd(r);
}

// A board's Lab choice (USE THESE: touch, a faster trail) is for its own solo rounds: a round together runs at the
// defaults on every board, so every board's rules stay the same.
void labIgnored() {
  chaos::Stats st;
  Room r(2, 6, CLEAN, st);
  r[0].tapAt = 5000;
  r.run(0, 600);
  r[0].g->debugCmd("lab");
  uint32_t t = 600;
  r.run(t, 600); t += 600;
  for (const ui::Box& b : {paint::labStep(0), paint::labStep(3), paint::labStep(3), paint::LAB_USE, paint::LAB_USE, ui::Box{ui::SIGN_CX - 12, ui::SIGN_CY - 11, 24, 22}}) {
    r[0].tap(b);
    r.run(t, 300); t += 300;
  }
  CHECK(r[0].g->boardTune().control == TOUCH && r[0].g->boardTune().pace.speed == SPEED + 4 && r[0].screen() == Screen::Title);
  for (; t < 30000 && !(r[0].g->together() && r[0].screen() == Screen::Play); t += 100) r.run(t, 100);
  CHECK(r[0].g->together() && r[0].screen() == Screen::Play);
  for (auto& p : r.b) {
    const Round& rd = p->g->round();
    CHECK(rd.speed == SPEED && rd.turn == TURN && rd.gapMs == GAP_MS && p->g->tune().control == BY_GRIP);
  }
}
}  // namespace

int main() {
  for (int a = 0; a < 4; a++) memset(AVATAR_PX[a], 3 + a, sizeof AVATAR_PX[a]);
  puppets();
  wire();
  radioOnlyTogether();
  cardMeetsBoards();
  friendOpensLater(0);
  friendOpensLater(2);
  for (int gone : {0, 1, 2})
    for (uint32_t odd : {0u, 1u}) {
      comesBackToTwo(gone, odd, true);
      comesBackToTwo(gone, odd, false);
    }
  comesBack(&learned);
  comesBack(&fresh);   // its how-to card gives way to the title at once
  comesBackToTwo(0, 0, true, true);
  comesBackToTwo(2, 1, false, true);
  friendOpensAtTheEnd();
  othersInAMatch();
  leavesFromWin();
  signBetweenRounds();
  match(2, 6);   // a seed whose two players meet each other's trail (which seeds do moves with the steering)
  match(3, 2);
  match(4, 3);
  silentMidRound();
  splitHeals();
  healKeepsFriend();
  hostLeaves();
  for (int n : {2, 3}) for (bool inCount : {false, true}) hostLeavesItsBots(n, inCount, false);
  hostLeavesItsBots(3, false, true);
  hostLeavesItsBots(3, false, false, true);
  tapsAsTitleComes();
  holdAsTitleComes();
  names();
  leftNotice();
  rematch(2, 4);
  rematch(3, 5);
  hostLeavesOnWin();
  labIgnored();
  printf("test_tangle_together: all %d checks passed\n", checks);
  return 0;
}
