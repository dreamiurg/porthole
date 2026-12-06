// Self-check for Invisible Life (games/invisible-life): every item has a bin and a fact in each city and its art;
// a round deals ten different items with at least two the cities sort differently; a right tap scores and a wrong one
// does not; ten answers end the round; the city screen's buttons, the bins and the home button do what they say; and
// every screen draws.
// Run: make test
#include "host/check.h"
#include <stdio.h>
#include <string.h>
#include "games/invisible-life/game.h"
#include "gfx565.h"

using namespace invisible;
static uint16_t fb[gfx565::W * gfx565::H];
static Game game;

static Input tapAt(int x, int y) { Input in; in.tap = in.released = true; in.x = in.downX = x; in.y = in.downY = y; return in; }
static void frame(const Input& in = Input()) { static uint32_t ms = 1000; ms += 16; game.update(ms / 1000, ms, in); game.render(); }

static void content() {
  assert(ITEM_COUNT >= ROUND);
  int differ = 0;
  for (int i = 0; i < ITEM_COUNT; i++) {
    const Item& it = ITEMS[i];
    assert(it.name && strlen(it.name) > 0 && strlen(it.name) < 20);
    for (int c = 0; c < CITY_COUNT; c++) { assert(it.bin[c] < BIN_COUNT); assert(it.fact[c] && strlen(it.fact[c]) < 80); }
    for (int j = 0; j < i; j++) assert(ITEMS[j].art != it.art);
    differ += citiesDiffer(it);
  }
  assert(differ >= 2);
}

static void round(City city, bool allRight) {
  AppEnter e{}; e.ms = 1000;
  game.enter(e);
  frame();
  assert(game.screen() == Game::SC_CITY);
  frame(tapAt(city == SEATTLE ? 50 : 110, 75));   // the city buttons
  assert(game.screen() == Game::SC_PLAY && game.city() == city);
  int seen[ROUND], differ = 0;
  for (int t = 0; t < ROUND; t++) {
    assert(game.turn() == t);
    const Item& it = game.current();
    seen[t] = (int)(&it - ITEMS);
    for (int k = 0; k < t; k++) assert(seen[k] != seen[t]);
    differ += citiesDiffer(it);
    const Bin want = it.bin[city], pick = allRight ? want : (Bin)((want + 1) % BIN_COUNT);
    const int binX[BIN_COUNT] = {38, 82, 126};
    const int before = game.right();
    frame(tapAt(binX[pick], 110));
    assert(game.screen() == Game::SC_CARD);
    assert(game.right() == before + (allRight ? 1 : 0));
    frame();
    frame(tapAt(80, 60));   // tap the card: on to the next
  }
  assert(differ >= 2);
  assert(game.screen() == Game::SC_DONE);
  assert(game.right() == (allRight ? ROUND : 0));
  frame(tapAt(80, 80));   // play again, same city
  assert(game.screen() == Game::SC_PLAY && game.turn() == 0 && game.right() == 0);
}

int main() {
  gfx565::target(fb);
  content();
  round(SEATTLE, true);
  round(KIRKLAND, false);
  frame(tapAt(80, 12));
  assert(game.wantsHome() && !game.wantsHome());
  printf("invisible life: ok\n");
  return 0;
}
