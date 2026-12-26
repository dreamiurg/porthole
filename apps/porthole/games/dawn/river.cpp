#include "game.h"

namespace dawn {
namespace {
constexpr int MOVE_MS = 1500, BUMP_MS = 1500, KNOCK_MS = 700, LOOK_MS = 2600, HOME_MS = 3000, TIDE_MS = 7;
constexpr int REACH_X = 17;  // half the house and half an obstacle: closer than this they touch
constexpr uint8_t LENGTH[] = {12, 10, 5};

constexpr Reach RIVER[BOARDS] = {
  {{{-14, 98}, {38, 98}, {82, 98}, {126, 98}},
   {{0, 1}, {1, 2, SAND, 60}, {2, 3}}, 3, 3, false},
  {{{-14, 98}, {38, 98}, {82, 98}, {126, 98}},
   {{0, 1}, {1, 2, BRIDGE, 60}, {2, 3}}, 3, 3, true},
  // The short way has sand right under its bridge. No water is right for it.
  {{{-14, 58}, {31, 58}, {66, 58}, {134, 58}, {36, 104}, {70, 104}, {107, 104}, {143, 104}},
   {{0, 1}, {1, 2}, {2, 3, BOTH, 100}, {1, 4}, {4, 5, SAND, 53}, {5, 6, BRIDGE, 87}, {6, 7, SAND, 125}}, 7, 6, false},
  {{{-14, 98}, {40, 98}, {96, 98}},
   {{0, 1}, {1, 2}}, 2, 0, true},
};

const Link* between(const River& r, int a, int b) {
  for (const Link& k : reach(r).links)
    if (k.a != k.b && ((k.a == a && k.b == b) || (k.a == b && k.b == a))) return &k;
  return nullptr;
}

float along(const River& r) {
  const auto& p = reach(r).pools;
  return p[r.at].x + float(p[r.to].x - p[r.at].x) * r.ms / MOVE_MS;
}

// While the house is over an obstacle the water waits for it.
bool touching(const River& r) {
  const Link* k = r.at == r.to ? nullptr : between(r, r.at, r.to);
  return k && k->block && fabsf(along(r) - k->x) < REACH_X;
}

void sail(River& r, uint32_t dt) {
  const bool before = touching(r);
  r.ms = std::min<uint32_t>(MOVE_MS, r.ms + dt);
  if (!before && touching(r)) {
    if (r.tide != (r.high ? 100 : 0)) { r.ms -= dt; return; }  // still rising or falling: hold short of it
    const Block block = between(r, r.at, r.to)->block;
    if ((r.bump = stops(r, block))) {
      r.tries += r.tries < 255;
      if (block == BOTH) r.shut |= r.bump;
      r.ms = 0;
      return;
    }
  }
  if (r.ms < MOVE_MS) return;
  r.at = r.to;
  r.ms = 0;
}
}  // namespace

const Reach& reach(const River& r) { return RIVER[r.board - 1]; }
Block stops(const River& r, Block b) { return Block(b & (r.high ? BRIDGE : SAND)); }
bool River::knocked() const { return bump && at != to; }
bool River::gateAt(int x, int y) const { return board && !arrived() && x >= GATE.x && x < GATE.x + GATE.w && y >= GATE.y && y < GATE.y + GATE.h; }
int waterline(const River& r, int bed) { return bed - 8 - r.tide * 9 / 100; }
bool River::arrived() const { return board && at == to && at == reach(*this).last; }
int River::kits() const { return board ? board - 1 + (board < BOARDS && at >= reach(*this).baby) : 0; }

// After that the river shows the way back instead.
bool turnedBack(const River& r) { return r.shut == BOTH && r.at < 3; }
bool ahead(const River& r, int pool) {
  if (turnedBack(r)) return pool == (r.at == 2 ? 1 : 4);
  return pool > r.at && between(r, r.at, pool);
}

float hop(const River& r) {
  const int start = MOVE_MS - 500;
  if (r.bump || r.at == r.to || r.to != reach(r).baby || r.at > r.to || r.ms < start) return 0;
  return (r.ms - start) / 500.f;
}

Pool house(const River& r) {
  const auto& p = reach(r).pools;
  float k = (float)r.ms / MOVE_MS;
  if (r.knocked()) {
    // Knock on it, rest there, then slide back to the pool.
    const float stop = fabsf(float(between(r, r.at, r.to)->x - p[r.at].x)) - REACH_X + 2;
    k = stop / abs(p[r.to].x - p[r.at].x);
    if (r.ms > KNOCK_MS) k *= float(BUMP_MS - r.ms) / (BUMP_MS - KNOCK_MS);
  }
  if (r.at == r.to) k = 0;
  const auto mix = [k](int a, int b) { return (int16_t)lroundf(a + (b - a) * k); };
  return {mix(p[r.at].x, p[r.to].x), (int16_t)waterline(r, mix(p[r.at].bed, p[r.to].bed))};
}

void launch(River& r, int board) {
  r.board = board;
  r.at = r.tries = r.shut = 0;
  r.to = 1;
  r.bump = OPEN;
  r.high = reach(r).high;
  r.tide = r.high ? 100 : 0;
  r.ms = MOVE_MS / 3;  // already coming into view
}

static void turnGate(River& r, Touch tap) {
  if (!r.gateAt(tap.x, tap.y)) return;
  r.high = !r.high;
  if (r.at == r.to) r.bump = OPEN;
}

// Never back up a fall, nor back to where a baby beaver already aboard was still waiting.
static bool sails(const River& r, int pool) {
  const Reach& map = reach(r);
  return between(r, r.at, pool) && map.pools[pool].bed >= map.pools[r.at].bed && (r.at < map.baby || pool > r.at);
}

// The nearest pool on that side, so a tap on what is in the way goes for it. On the house itself means stay.
static void steerTo(River& r, Touch tap) {
  if (r.at != r.to || tap.y < 28 || tap.y > 112) return;
  const auto& p = reach(r).pools;
  // The baby beaver on the bank means the water below it.
  const Pool kit = p[reach(r).baby];
  if (abs(tap.x - kit.x - 8) < 14 && abs(tap.y - kit.bed + 39) < 14) tap = {tap.seat, kit.x, kit.bed - 14};
  const auto far = [&](int i) { return abs(tap.x - p[i].x) + abs(tap.y - (p[i].bed - 14)); };
  const Pool here = p[r.at];
  const auto toward = [&](Pool a) { return (tap.x - here.x) * (a.x - here.x) + (tap.y + 14 - here.bed) * (a.bed - here.bed) > 0; };
  if (far(r.at) < 12) return;
  int best = 0;
  for (int i = 1; i <= reach(r).last; ++i)
    if (sails(r, i) && toward(p[i]) && (!best || far(i) < far(best))) best = i;
  if (!best) return;
  r.to = best;
  r.bump = OPEN;
  r.ms = 0;
}

bool River::home() const { return board == BOARDS && arrived() && ms >= HOME_MS; }

void riverTap(River& r, Touch tap) {
  if (!r.board || r.arrived()) return;
  if (r.job[tap.seat] == SLUICE) turnGate(r, tap);
  else steerTo(r, tap);
}

bool drift(River& r, uint32_t dt) {
  if (!touching(r) || r.bump) {
    const int step = std::max<uint32_t>(1, dt / TIDE_MS);
    r.tide = r.high ? std::min(100, r.tide + step) : std::max(0, r.tide - step);
  }
  if (r.arrived()) {
    r.ms = std::min<uint32_t>(HOME_MS, r.ms + dt);
    return r.board < BOARDS && r.ms >= LOOK_MS;
  }
  if (r.at == r.to) { r.ms = std::min<uint32_t>(LOOK_MS, r.ms + dt); return false; }
  if (!r.bump) { sail(r, dt); return false; }
  r.ms += dt;
  if (r.ms < BUMP_MS) return false;
  r.to = r.at;
  r.ms = 0;
  return false;
}

static bool crewed(const River& r) { return r.job[0] && r.job[1] && r.job[0] != r.job[1]; }
static bool afloat(const River& r) {
  const int last = reach(r).last;
  if (r.at > last || r.to > last) return false;
  if (r.at == r.to) return true;
  const Link* k = between(r, r.at, r.to);
  return k && r.ms <= MOVE_MS && (!r.bump || k->block);
}
bool River::valid() const {
  if (board > BOARDS || read > 3 || job[0] > SLUICE || job[1] > SLUICE) return false;
  if (!board) return true;
  return crewed(*this) && bump <= BRIDGE && shut <= BOTH && high <= 1 && tide <= 100 && ms <= HOME_MS && afloat(*this);
}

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
  return log.valid() && marks.valid() && (phase != VOYAGE || river.valid()) && (phase != MINING || mine.valid());
}

void Game::embark() {
  change(VOYAGE);
  state_.trial = {};
  state_.hero[0] = state_.hero[1] = {};
  state_.river = {};
  startRiverStats();
}

void Game::questTouch(const Input& in) {
  const River& r = state_.river;
  const int me = party_.selfIndex();
  const bool river = state_.phase == VOYAGE, picking = river && !r.board && (r.read & (1 << me));
  const Job job = picking ? jobTouch(in, save_.job) : NO_JOB;  // these two also count a tap that wobbles
  const bool gate = river && r.board && !r.arrived() && r.job[me] == SLUICE && ui::clicked(in, GATE);
  if (picking ? !job : !in.tap && !gate) return;
  if (buttonTouch(in)) return;
  const uint8_t tap = input_.tap + 1;
  if (job) input_ = {job, 0, VOTE, tap};
  else input_ = {(int16_t)in.x, (int16_t)in.y, AIM, tap};
  party_.sendNow();
}

// Whether this seat has tapped the screen the pair is on since it was last asked.
bool Game::tapped(int seat) {
  if (seat && peer_.epoch != state_.epoch) return false;
  const Command& c = seat ? peer_.cmd : input_;
  if ((c.motion != AIM && c.motion != VOTE) || used_[seat] == c.tap) return false;
  used_[seat] = c.tap;
  return true;
}

void Game::obeyCrew() {
  River& r = state_.river;
  for (int seat : {0, 1}) {
    if (!tapped(seat)) continue;
    const Command& c = seat ? peer_.cmd : input_;
    if (r.home()) return arrive(state_.book.zone, -1);
    const River before = r;
    if (r.board) riverTap(r, {seat, c.x, c.y});
    else if (c.motion == VOTE) r.job[seat] = (Job)c.x;
    else r.read |= 1 << seat;
    riverAction(seat, before);
    party_.sendNow();
  }
}

// Credit it on arrival: a pair that leaves during the party has still brought the house home.
void Game::creditBoard() {
  const int board = state_.river.board;
  state_.marks.river = board % BOARDS;
  if (board == BOARDS) {
    state_.marks.rims |= RIVER_RIM;
    state_.book.found[WOODS] |= 2;
    state_.book.visited |= 1 << WOODS;
  }
  party_.sendNow();
}

void Game::riverLaunch(int board) {
  change(VOYAGE);
  launch(state_.river, board);
  voyage_.stage = {ms_};
}

void Game::paddle(uint32_t dt) {
  River& r = state_.river;
  obeyCrew();
  if (!r.board) {
    if (!crewed(r)) return;
    riverJobs(true);
    return riverLaunch(state_.marks.river + 1);
  }
  const bool sailing = !r.arrived();
  const bool done = drift(r, dt);
  if (sailing) riverProgress();
  if (sailing && r.arrived()) {
    creditBoard();
    riverStage("done");
    if (r.board == BOARDS) riverEnd("done");
  }
  if (done) riverLaunch(r.board + 1);
}

const char* Game::drawVoyage() const {
  const River& r = state_.river;
  const int me = party_.selfIndex();
  return r.board ? riverView(r, me, state_.beat) : riverStory(r, me, save_.job, state_.beat);
}
}  // namespace dawn
