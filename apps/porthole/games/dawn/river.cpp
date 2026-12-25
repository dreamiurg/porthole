#include "game.h"
#include "art.h"
#include "bun_art.h"
#include <stdio.h>

namespace dawn {
namespace {
using namespace gfx;
using namespace art;

enum Work { PILOT, GATES, CARGO, CHOOSE };
constexpr uint8_t LENGTH[] = {12, 10, 5};
struct Stop { const char* title; Work work; const char* result; };
constexpr Stop LANDINGS[] = {
  {"Shoals", PILOT, "We float!"}, {"Low bridge", PILOT, "Kits safe!"},
  {"Dam burst", GATES, "Dam fixed!"}, {"Apple", CARGO, "Crunch!"},
  {"To dock", PILOT, "At the dock!"}, {"Tow wheel", CARGO, "A wheel!"},
  {"Try ferry", PILOT, "We can sail!"}, {"Try mill", GATES, "Dry steps!"},
  {"Wheel", CARGO, "Where to?"}, {"Pick a job", CHOOSE, ""},
};
constexpr Stop ROUTES[2][5] = {
  {{"Upstream", PILOT, "An island!"}, {"Gangway", GATES, "Walk across!"},
   {"Parents", CARGO, "Hop on!"}, {"Reeds", PILOT, "I see home!"}, {"Last ride", PILOT, "A bell!"}},
  {{"Mill race", GATES, "It turns!"}, {"Save den", GATES, "Dry beds!"},
   {"Grain", CARGO, "Up we go!"}, {"Flour", GATES, "Secret steps!"}, {"Chimney", CARGO, "A bell!"}}
};

Stop stop(const River& r) {
  if (r.stage <= 10) return LANDINGS[r.stage - 1];
  if (r.stage <= 15) return ROUTES[r.route - 1][r.stage - 11];
  return {r.route == FERRY ? "All aboard!" : "Dry steps!", CHOOSE, ""};
}

void wheel(int x, int y, int beat) {
  circle(x, y, 12, BARK);
  circle(x, y, 10, OAK);
  circle(x, y, 8, WOOD);
  constexpr Cell rim[] = {{0,-10},{7,-7},{10,0},{7,7},{0,10},{-7,7},{-10,0},{-7,-7}};
  for (int i = 0; i < 8; ++i) {
    const int a = x + rim[i].x, b = y + rim[i].y;
    line(x, y, a, b, OAK);
    roundRect(a - 2, b - 2, 5, 5, BARK);
    rect(a - 1, b - 1, 3, 3, (i + beat / 150) % 4 ? PATH : SUN);
  }
  circle(x, y, 3, INK);
  circle(x, y, 2, GOLD);
}

void landing(int x, int job, int beat, bool lit) {
  const int y = 44 + (lit && job == FERRY ? beat / 320 % 2 : 0);
  if (job == MILL) {
    for (int k = 0; k < 4; ++k) {
      roundRect(x - 20 + 6 * k, 87 - 4 * k, 33, 6, SLATE);
      hline(x - 19 + 6 * k, 88 - 4 * k, 31, QUARTZ);
    }
    if (!lit) {
      roundRect(x - 21, 81, 54, 13, WATER);
      hline(x - 19, 83, 10, FOAM);
      hline(x + 11, 87, 16, FOAM);
    }
  } else {
    roundRect(x - 22, y + 32, 47, 6, BARK);
    hline(x - 21, y + 33, 45, PATH);
    kit(x - 8, lit ? 45 : 86);
    kit(x + 8, lit ? 45 : 86);
  }
  cabin(x, y, beat, lit);
  wheel(x + 16, y + 25, lit ? beat : 0);
}

void placard(int i, const River& r, int me, const Logbook& log, int beat) {
  const int x = i == 1 ? 50 : 110;
  const bool mine = r.data[me] == i, pal = r.data[1 - me] == i;
  const bool end = r.stage == 16;
  if (!end) {
    landing(x, i, beat, mine || pal);
    if (log.clear[i] == LENGTH[i]) token(7, x - 20, 52);
  }
  roundRect(x - 28, 96, 56, 30, pal ? FOAM : INK);
  roundRect(x - 25, 99, 50, 24, mine ? SUN : MILK);
  const char* title = end ? (i == 1 ? "Fork" : "Home") : (i == 1 ? "Ferry" : "Mill");
  textCentered(x, 107, title, INK);
  if (mine || pal) hero(mine ? me : 1 - me, x, 96, false);
}

const char* choose(const River& r, int me, int beat, const Logbook& log) {
  stream(beat / 130);
  const bool end = r.stage == 16;
  if (end) {
    landing(80, r.route, beat, true);
    targetRing(51, 62, beat);
    token(7, 51, 61 + beat / 180 % 2);
  }
  for (int i : {1, 2}) placard(i, r, me, log, beat);
  if (r.data[me] && r.data[1 - me]) return "Talk it over";
  return r.data[me] ? "Ask your pal!" : "Pick together";
}

}  // namespace

bool Logbook::valid() const {
  for (int i = 0; i < 3; ++i) if (clear[i] > LENGTH[i]) return false;
  if ((clear[FERRY] || clear[MILL]) && clear[FORK] != LENGTH[FORK]) return false;
  if (ending) return ending <= MILL && clear[ending] == LENGTH[ending];
  return clear[FERRY] < LENGTH[FERRY] && clear[MILL] < LENGTH[MILL];
}

void Logbook::merge(const Logbook& other) {
  for (int i = 0; i < 3; ++i) clear[i] = std::max(clear[i], other.clear[i]);
  if (!ending) ending = other.ending;
}

bool Game::Frame::validRiver() const {
  if (!log.valid()) return false;
  if (phase != VOYAGE) return true;
  if (!river.stage || river.stage > 16 || river.route > MILL) return false;
  if ((river.stage <= 10) != (river.route == FORK)) return false;
  switch (stop(river).work) {
    case PILOT: return validRapids(river);
    case GATES: return validLocks(river);
    case CARGO: return validCargo(river);
    case CHOOSE: return river.data[0] <= 2 && river.data[1] <= 2;
  }
  return false;
}

void Game::embark(Route route, int completed) {
  change(VOYAGE);
  state_.trial = {};
  state_.trial.stage = completed;
  state_.hero[0] = state_.hero[1] = {};
  auto& r = state_.river;
  r = {(uint8_t)(route == FORK ? 1 : 11), route, {}, 0};
  while (completed > 0 && stop(r).work != CHOOSE) {
    const int count = stop(r).work == PILOT ? bends(r) : 1;
    if (completed < count) break;
    completed -= count;
    ++r.stage;
  }
  r.bend = completed;
  switch (stop(r).work) {
    case PILOT: castOff(r); break;
    case GATES: openLocks(r); break;
    case CARGO: loadCargo(r); break;
    case CHOOSE: break;
  }
}

void Game::voteAtDock(Touch tap) {
  auto& r = state_.river;
  if (tap.y < (r.stage == 16 ? 96 : 40) || tap.y > 126 || abs(tap.x - 80) > 58) return;
  const Route vote = tap.x < 80 ? FERRY : MILL;
  r.data[tap.seat] = vote;
  if (r.data[1 - tap.seat] != vote) return;
  if (r.stage == 16) {
    if (vote == FERRY) return embark(FORK, LENGTH[FORK]);
    return arrive(state_.book.zone, -1);
  }
  return embark(vote, state_.log.clear[vote] % LENGTH[vote]);
}

void Game::riverTap(Touch tap) {
  auto& r = state_.river;
  auto& log = state_.log;
  const int before = r.bend;
  bool done = false;
  switch (stop(r).work) {
    case PILOT: done = steerHouse(r, tap); break;
    case GATES: done = turnLock(r, tap); break;
    case CARGO: done = moveCargo(r, tap); break;
    case CHOOSE: return voteAtDock(tap);
  }
  if (!done && before == r.bend) return;
  auto& clear = log.clear[r.route];
  clear = std::max(clear, ++state_.trial.stage);
  if (!done) {
    change(VOYAGE);
    return;
  }
  if (r.stage == 15) {
    if (!log.ending) log.ending = r.route;
    state_.book.found[WOODS] |= 2;
    state_.book.visited |= 1 << WOODS;
  }
  state_.trial.ms = 1350;  // Show the solved crossing before trading jobs.
}

void Game::riverTouch(const Input& in) {
  if (in.tap && !buttonTouch(in) && !state_.trial.ms) {
    input_ = {(int16_t)in.x, (int16_t)in.y, AIM, (uint8_t)(input_.tap + 1)};
    party_.sendNow();
  }
}

void Game::paddle(uint32_t dt) {
  auto& remaining = state_.trial.ms;
  if (remaining) {
    if (dt >= remaining) return embark(state_.river.route, state_.trial.stage);
    remaining -= dt;
    return;
  }
  for (int seat : {0, 1}) {
    if (seat && peer_.epoch != state_.epoch) continue;
    const Command& c = seat ? peer_.cmd : input_;
    if (c.motion != AIM || used_[seat] == c.tap) continue;
    used_[seat] = c.tap;
    riverTap({seat, c.x, c.y});
    party_.sendNow();
    if (remaining) break;
  }
}

const char* Game::drawVoyage() const {
  const auto& r = state_.river;
  const int me = party_.selfIndex();
  const Stop here = stop(r);
  const char* hint = nullptr;
  switch (here.work) {
    case PILOT: hint = drawRapids(r, me, state_.beat); break;
    case GATES: hint = drawLocks(r, me, state_.beat); break;
    case CARGO: hint = drawCargo(r, me, state_.beat); break;
    case CHOOSE: hint = choose(r, me, state_.beat, state_.log); break;
  }
  char title[24];
  snprintf(title, sizeof title, "%d %s", std::min<int>(15, r.stage), here.title);
  const int w = textWidth(title) + 8;
  roundRect(80 - w / 2, 23, w, 12, INK);
  textCentered(80, 25, title, SUN);
  if (!state_.trial.ms) return hint;
  for (int x : {20, 140}) {
    circle(x, 81, 11, INK);
    kit(x, 82 - state_.trial.ms / 150 % 3);
  }
  return here.result;
}
}  // namespace dawn
