#include "game.h"
#include "art.h"
#include "faces.h"
#include <stdio.h>

namespace dawn {
namespace {
using namespace art;
using namespace gfx;

struct Trip {
  const char* name;
  const char* screen;
  const char* ending;
  bool (*advance)(Run&);
  const char* (*draw)(const View&);
  int stages;
};

// Same order as the saved bells. The bun also visits a separate village scene.
constexpr Trip TRIPS[] = {
  {"Bun", "dawn_bun", "A baby deer!", nullptr, nullptr, 0},
  {"House", "dawn_house", "Home at last!", house, drawHouse, 4},
  {"Shadow", "dawn_shadow", "Bunny is free!", shadow, drawShadow, 4},
  {"Mine", "dawn_mine", "Badger is free!", nullptr, nullptr, 0},
  {"Echo", "dawn_echo", "Four of us!", twins, drawTwins, 5},
  {"Giant", "dawn_giant", "Giant is free!", giant, drawGiant, 5},
};
static_assert(sizeof TRIPS / sizeof *TRIPS == sizeof BELLS / sizeof *BELLS);

// Two, three and two: River comes last in the save and first on the screen.
ui::Box card(int i) {
  constexpr uint8_t at[] = {2, 3, 4, 1, 5, 6, 0};
  const int n = at[i], row = n < 2 ? 0 : n < 5 ? 1 : 2, col = n - (row ? row * 3 - 1 : 0);
  return {(row == 1 ? 15 : 37) + 44 * col, 35 + 34 * row, 42, 32};
}

const char* cardName(int i) {
  static const char* const names[] = {"Bun", "House", "Bunny", "Mine", "Echo", "Giant", "River"};
  return names[i];
}
}  // namespace

float Run::slide(int seat, bool vertical, float lo, float hi) const {
  const Stick& c = input[seat];
  const float pos = vertical ? p[seat].y : p[seat].x;
  const float aim = vertical ? c.aim.y : c.aim.x;
  if (!c.active) return pos;
  const float speed = dt * 0.063f;
  const float lean = std::clamp((fabsf(aim) - DEAD_ZONE) / 255, 0.f, 1.f);
  const float delta = c.tilt ? copysignf(speed * lean, aim) : std::clamp(aim - pos, -speed, speed);
  return std::clamp(pos + delta, lo, hi);
}

void targetRing(int x, int y, int beat) {
  const int r = 12 + (beat / 240) % 3;
  ring(x, y, r + 1, INK);
  ring(x, y, r, SUN);
}

void marker(int x, int y) {
  for (int i = 0; i < 5; ++i) hline(x - 4 + i, y + i, 9 - i * 2, INK);
  hline(x - 2, y + 1, 5, SUN);
  hline(x - 1, y + 2, 3, SUN);
}

void traveler(const View& v, int seat) {
  const int x = v.p[seat].x, y = v.p[seat].y;
  hero(seat ^ v.t.reversed, x, y, v.me == seat && v.beat / 210 % 2);
  if (seat == v.me) marker(x, y - 15);
}

void steps(int done, int total) {
  for (int i = 0; i < total; ++i) {
    int x = 80 + (i * 2 + 1 - total) * 6;
    circle(x, 30, 5, INK);
    circle(x, 30, 3, i < done ? SUN : SLATE);
  }
}

bool Game::Frame::validTrial() const {
  // A vote names a quest on the map, or a job on the river.
  const int choices = phase == FIELD ? 7 : phase == VOYAGE ? SLUICE : 0;
  if (cmd.motion == VOTE && (cmd.x < 1 || cmd.x > choices)) return false;
  if (phase != TRIAL && phase != REWARD) return true;
  const int i = bellIndex(book.zone);
  if (i <= 0 || !TRIPS[i].advance || trial.stage < 1 || trial.stage > TRIPS[i].stages) return false;
  return trial.reversed <= 1 && trial.step <= 2 && trial.choice <= 2 && trial.flags <= 3;
}

int Game::friendVote() const {
  return peer_.epoch == state_.epoch && peer_.cmd.motion == VOTE ? peer_.cmd.x : 0;
}

bool Game::agreed() const {
  return state_.phase == FIELD && input_.motion == VOTE && friendVote() == input_.x;
}

void Game::trips(const Input& in) {
  if (ui::onSign(in)) {
    trips_ = false;
    input_ = {};
    back_ = {};
    fresh_.shown(ms_);
    party_.sendNow();
    return;
  }
  for (int i = 0; i < 7; ++i) if (ui::clicked(in, card(i))) {
    input_ = {(int16_t)(i + 1), 0, VOTE, 0};
    party_.sendNow();
  }
}

void Game::drawTrips() const {
  gfx::clear(SHADE);
  textCentered(80, 25, "Pick together", SUN);
  const int pal = friendVote();
  for (int i = 0; i < 7; ++i) {
    const auto [x, y, w, h] = card(i);
    const bool mine = input_.motion == VOTE && input_.x == i + 1;
    const uint8_t rim = i == 6 ? RIVER_RIM : BELLS[i] == MINE ? MINE_RIM : 0;
    roundRect(x, y, w, h, pal == i + 1 ? WATER : state_.marks.rims & rim ? GOLD : INK);
    roundRect(x + 2, y + 2, w - 4, h - 4, mine ? SUN : MILK);
    rect(x + 4, y + 3, w - 8, 18, LEAF);
    portrait(i == 6 ? (int)KITS : i, x + w / 2, y + 12, state_.beat);
    textCentered(x + w / 2, y + h - 11, cardName(i), INK);
    if (i < 6 && has(state_.book, BELLS[i], 2)) token(7, x + w - 7, y + 8);
  }
  char msg[24];
  if (pal) snprintf(msg, sizeof msg, "Pal: %s", cardName(pal - 1));
  textCentered(80, 139, pal ? msg : input_.motion == VOTE ? "Ask a pal" : "Pick alike", MILK);
}

void Game::beginBell(Zone z) {
  state_.book.zone = z;
  state_.book.visited |= 1 << z;
  state_.notice = 0;
  state_.trial = {};
  if (z == BAKERY) return beginBun();
  if (z == MINE) return descend();
  // On a replay, keep each child's animal and trade their opening jobs.
  state_.trial.reversed = has(state_.book, z, 2);
  change(TRIAL);
  advanceTrial(0);
}

void Game::advanceTrial(uint32_t dt) {
  auto& t = state_.trial;
  t.ms = std::min<uint32_t>(65535, t.ms + dt);
  const Zone z = state_.book.zone;
  if (state_.phase == REWARD) {
    if (t.ms >= 3000) arrive(z, -1);
    return;
  }
  const auto stage = t.stage;
  Run r{t, {}, {}, dt};
  for (int i : {0, 1}) {
    const int role = i ^ t.reversed;
    r.p[role] = player_[i].pos;
    const Command c = i ? peer_.cmd : input_;
    if (i && peer_.epoch != state_.epoch) continue;
    r.input[role] = {{(float)c.x, (float)c.y}, c.motion == AIM || c.motion == TIP, c.motion == TIP};
  }
  const bool won = TRIPS[bellIndex(z)].advance(r);
  for (int i : {0, 1}) player_[i].pos = r.p[i ^ t.reversed];
  publish();
  if (won) {
    state_.book.found[z] |= 2;
    t.ms = 0;
    change(REWARD);
  } else if (stage != t.stage) {
    t.ms = t.hold = 0;
    if (stage) change(TRIAL);
  }
}

const char* Game::tripName() const {
  if (state_.phase == REWARD || state_.phase == FREE) return "dawn_bell";
  return TRIPS[bellIndex(state_.book.zone)].screen;
}

const char* Game::drawTrial() const {
  const auto& trip = TRIPS[bellIndex(state_.book.zone)];
  const int first = state_.trial.reversed;
  const View v{state_.trial, {state_.hero[first].point(), state_.hero[1 - first].point()},
               party_.selfIndex() ^ first, state_.beat};
  const char* hint = trip.draw(v);
  if (state_.phase != REWARD) return hint;
  circle(80, 53, 17, INK);
  targetRing(80, 53, v.beat);
  token(7, 80, 53 + v.beat / 240 % 2);
  return trip.ending;
}
}  // namespace dawn
