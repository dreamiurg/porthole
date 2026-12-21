// Self-check for Invisible Life (games/invisible-life): every item has a bin and a fact in each city and its art, and
// every fact fits the end card; a round deals ten different items with at least two the cities sort differently; a
// falling item lands in the bin a tap picks, a right one scores and a wrong one does not (it hops over to the right
// bin by itself); tilting steers it; ten items end the round; the city screen's buttons, the bins and the home button
// (a tap off the play screen, a hold on it) do what they say; and every screen draws.
// Run: make test
#include "host/check.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "font.h"
#include "games/invisible-life/game.h"
#include "gfx565.h"
#include "host/grip.h"
#include "uk_fonts.h"

using namespace invisible;
static uint16_t fb[gfx565::W * gfx565::H];
static Game game;
static int16_t g_tilt[3] = {0, 1000, 0};   // held upright, as the sim starts
static void lean(int tx, int ty = 0) {   // tilted tx milli-g sideways (ty toward the bottom) from upright
  const grip::Grav g = grip::gravityFor(tx, ty, grip::UPRIGHT);
  g_tilt[0] = (int16_t)g.x; g_tilt[1] = (int16_t)g.y; g_tilt[2] = (int16_t)g.z;
}

static void frame(Input in = Input()) {
  static uint32_t ms = 1000;
  ms += 16;
  in.gx = g_tilt[0]; in.gy = g_tilt[1]; in.gz = g_tilt[2];
  game.update(ms / 1000, ms, in);
  game.render();
}
static void frames(int n) { for (int i = 0; i < n; i++) frame(); }
// A finger: down for a frame, then lifted with little movement (a tap).
static void tap(int x, int y) {
  Input in; in.down = in.pressed = true; in.x = in.downX = x; in.y = in.downY = y;
  frame(in);
  in.down = in.pressed = false; in.tap = in.released = true;
  frame(in);
}

static void content() {
  assert(ITEM_COUNT >= ROUND);
  int differ[CITY_COUNT] = {}, dealt[CITY_COUNT] = {};
  for (int i = 0; i < ITEM_COUNT; i++) {
    const Item& it = ITEMS[i];
    assert(it.name && strlen(it.name) > 0 && strlen(it.name) < 20);
    for (int c = 0; c < CITY_COUNT; c++) {
      assert(it.bin[c] < BIN_COUNT || (c != SEATTLE && it.bin[c] == NOT_HERE));   // Seattle takes everything
      dealt[c] += sortedIn(it, (City)c);
      differ[c] += citiesDiffer(it, (City)c);
      assert(it.fact[c] && strlen(it.fact[c]) < 80);
      assert(font::textHeight(ukfont::FONT24, it.fact[c], 340, 0) <= 3 * ukfont::FONT24.lineHeight);   // the end card
    }
    for (int j = 0; j < i; j++) assert(ITEMS[j].art != it.art);
  }
  for (int c = 0; c < CITY_COUNT; c++) assert(dealt[c] >= ROUND && differ[c] >= 2);
}

// A kid who has played a round: the city question first. One being taught gets the how-to card.
struct Kid final : Teach { bool learned = true; bool due() const override { return !learned; } void done() override { learned = true; } };
static Kid kid;
static void open() {
  AppEnter e{}; e.ms = 1000; e.teach = &kid;
  game.enter(e);
  frames(40);   // past the fresh screen's guard
  assert(game.screen() == Game::SC_CITY);
}

// The how-to card: the ring fills while the board is still, then its line, and a tip starts Seattle's bins.
static void throughCard() {
  frames(2);
  assert(game.screen() == Game::SC_CARD);
  frames(100);   // still: the ring fills (1.4 s)
  assert(game.screen() == Game::SC_CARD);
  lean(400);   // tipped from that grip
  frames(15);
  lean(0);
  assert(game.screen() == Game::SC_PLAY && game.city() == SEATTLE);
}
// Demo mode: no "Where do you live?", the card then Seattle's bins, and again after the round.
static void demo() {
  AppEnter e{}; e.ms = 1000; e.demo = true; e.teach = &kid;
  game.enter(e);
  throughCard();
}
// Waits (a few seconds at most) until the item in play is a new one, or the round is over.
static void untilNext(int turn) {
  for (int i = 0; i < 600 && game.screen() == Game::SC_PLAY && game.turn() == turn; i++) frame();
}

// Taps the bin to drop the falling item in (its own, or the next one over), and watches it land and score.
static void sortOne(Bin want, bool allRight) {
  const int binX[BIN_COUNT] = {38, 82, 126};   // logical px: over each bin
  const Bin pick = allRight ? want : (Bin)((want + 1) % BIN_COUNT);
  const int before = game.right();
  tap(binX[pick], 100);
  for (int i = 0; i < 300 && game.phase() == Game::FALL; i++) frame();   // it drops into that bin
  assert(game.phase() == Game::SINK);
  frames(30);
  assert(game.right() == before + (allRight ? 1 : 0));
  if (allRight) return;
  bool hopped = false;   // the wrong bin spits it out and it hops into the right one
  for (int i = 0; i < 200 && game.phase() != Game::GAP; i++) { frame(); hopped |= game.phase() == Game::HOP; }
  assert(hopped);
}

static void round(City city, bool allRight) {
  open();
  tap(city % 2 ? 110 : 50, city < 2 ? 73 : 98);   // the city buttons, two rows of two
  assert(game.screen() == Game::SC_PLAY && game.city() == city);
  frames(30);   // past the fresh screen's guard
  int seen[ROUND], differ = 0;
  for (int t = 0; t < ROUND; t++) {
    assert(game.turn() == t && game.phase() == Game::FALL);
    const Item& it = game.current();
    seen[t] = (int)(&it - ITEMS);
    for (int k = 0; k < t; k++) assert(seen[k] != seen[t]);
    assert(sortedIn(it, city));
    differ += citiesDiffer(it, city);
    sortOne(it.bin[city], allRight);
    untilNext(t);
  }
  assert(differ >= 2);
  assert(game.screen() == Game::SC_DONE);
  assert(game.right() == (allRight ? ROUND : 0));
  frames(40);
  tap(80, 80);   // play again, same city
  assert(game.screen() == Game::SC_PLAY && game.turn() == 0 && game.right() == 0);
}

// Being taught: the card, Seattle's round, and only then the city question; the round taught it.
static void taught() {
  kid.learned = false;
  AppEnter e{}; e.ms = 1000; e.teach = &kid;
  game.enter(e);
  throughCard();
  frames(30);
  for (int t = 0; t < ROUND; t++) { sortOne(game.current().bin[SEATTLE], true); untilNext(t); }
  assert(game.screen() == Game::SC_DONE && kid.learned);
  frames(40);
  tap(80, 80);
  assert(game.screen() == Game::SC_CITY);
  open();
  assert(game.screen() == Game::SC_CITY);
}

// Tilting right moves the item right, left moves it left; held, it lands in the bin it reached.
static void steering() {
  open();
  tap(50, 75);
  frames(30);
  const int x0 = game.itemX();
  lean(400);
  frames(20);
  assert(game.itemX() > x0 + 40);
  lean(-400);
  frames(40);
  assert(game.itemX() < x0 - 40);
  const int turn = game.turn();
  for (int i = 0; i < 400 && game.phase() == Game::FALL; i++) frame();   // held, it falls into the bin it reached
  assert(game.phase() != Game::FALL || game.turn() != turn);
  lean(0);
  untilNext(turn);
  assert(game.turn() == turn + 1);
}

// The middle bin by tilt: a tip toward the bins pours the item into the bin under it, a short one does not.
static void pouring() {
  open();
  tap(50, 75);
  frames(60);
  const int x0 = game.itemX(), turn = game.turn();
  lean(0, 300);
  frames(8);   // a third of a second: a bump
  lean(0);
  frames(300);
  assert(game.phase() == Game::FALL && game.turn() == turn);
  lean(0, 300);
  for (int i = 0; i < 300 && game.phase() == Game::FALL; i++) frame();
  assert(game.phase() != Game::FALL && abs(game.itemX() - x0) < 10);
  lean(0);
  untilNext(turn);
}

// The home button: a tap leaves the city screen; in play a brush does nothing, a hold leaves.
static void home() {
  open();
  tap(80, 12);
  assert(game.wantsHome() && !game.wantsHome());
  open();
  tap(50, 75);
  frames(40);
  tap(80, 12);
  assert(!game.wantsHome());
  Input in; in.down = in.pressed = true; in.x = in.downX = 80; in.y = in.downY = 12;
  frame(in);
  in.pressed = false;
  for (int i = 0; i < 60 && !game.wantsHome(); i++) frame(in);
  assert(game.screen() == Game::SC_PLAY);
  game.leave();
}

// Left alone, an item never lands (nothing is lost for being away): it waits over the bins until the kid acts.
// A tilt still held from the last item does not steer the next one until it is let go.
static void waiting() {
  open();
  tap(50, 75);
  frames(30);
  for (int i = 0; i < 600; i++) frame();   // 20 s with nobody there
  assert(game.phase() == Game::FALL && game.turn() == 0 && game.right() == 0);
  tap(80, 70);   // a tap on the item itself, and one between two bins, decide nothing
  tap(60, 104);
  frames(300);
  lean(110);   // a bump, about 6 degrees for a third of a second, decides nothing either
  frames(10);
  lean(0);
  frames(300);
  assert(game.phase() == Game::FALL && game.turn() == 0);
  lean(130);   // nor a grip shift: a small tilt for a second, then level again
  frames(30);
  lean(0);
  frames(300);
  assert(game.phase() == Game::FALL && game.turn() == 0);
  lean(80);   // nor a board set down a little crooked
  frames(600);
  lean(0);
  assert(game.phase() == Game::FALL && game.turn() == 0);
  assert(game.phase() == Game::FALL && game.turn() == 0);
  const int x0 = game.itemX();
  lean(-400);   // a tilt now steers it, and it can land
  frames(20);
  assert(game.itemX() < x0 - 40);
  const int turn = game.turn();
  for (int i = 0; i < 300 && game.phase() == Game::FALL; i++) frame();
  assert(game.phase() != Game::FALL);
  untilNext(turn);
  assert(game.turn() == turn + 1 && game.phase() == Game::FALL);
  frames(20);   // still held: the new item stays put for a moment
  assert(abs(game.itemX() - gfx565::CX) < 30);
  lean(0);
}

int main() {
  gfx565::target(fb);
  content();
  round(SEATTLE, true);
  round(KIRKLAND, false);
  round(BELLEVUE, true);
  round(TACOMA, true);
  steering();
  waiting();
  pouring();
  home();
  demo();
  taught();
  printf("invisible life: ok\n");
  return 0;
}
