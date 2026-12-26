#include "game.h"

namespace dawn {
Point Game::camera() const {
  if (state_.phase >= HONEY && state_.phase <= MINING) return {};
  const auto* p = state_.hero;
  if (state_.phase != FIELD) return {0, p[0].done && p[1].done ? 0.f : (float)scroll(p[0].y, p[1].y)};
  return {(float)((p[0].x + p[1].x + 1) / 2 - 80), (float)((p[0].y + p[1].y + 1) / 2 - 80)};
}

void Game::publish() {
  for (int i : {0, 1}) {
    const Walker& w = player_[i];
    state_.hero[i] = {(int16_t)lroundf(w.pos.x), (int16_t)lroundf(w.pos.y), w.done, w.leveling()};
  }
}

// Before a new scene takes touches.
void Game::settle(Phase next) {
  // A new obstacle in the same encounter is still the same steering surface.
  if (next == TRIAL && state_.phase == TRIAL) return;
  // Whoever is still tapping along the path has to look up first, or the story is gone before they see it.
  if (state_.phase == FIELD && (next == VOYAGE || next == MINING)) fresh_.shownAlone(ms_, {0, 24, 160, 136}, 700);
  else fresh_.shown(ms_);
}

void Game::change(Phase phase) {
  settle(phase);
  state_.phase = phase;
  if (!++state_.epoch) ++state_.epoch;
  input_ = {};
  used_[0] = used_[1] = 0;
  trips_ = map_ = false;
  party_.sendNow();
}

// Land one step inside the door. A parked pair can turn around immediately.
static Cell entrance(const World& w, Cell d) {
  const Cell above = {d.x, d.y - 1};
  if (d.y > w.height / 2 && !solid(w.at(above.x, above.y))) return above;
  return {d.x, d.y + 1};
}

void Game::arrive(Zone z, int from) {
  const World& w = world(z);
  const Cell gate = from < 0 ? Cell{-1, -1} : w.door((Zone)from);
  const Point start = center(from < 0 ? w.start : entrance(w, gate));
  for (int i : {0, 1}) {
    player_[i] = Walker(i);
    const Command& cmd = i ? peer_.cmd : input_;
    player_[i].land({start.x + (i ? 9 : -9), start.y}, center(gate), cmd.motion == TIP ? cmd.y : 0);
  }
  state_.book.zone = z;
  state_.book.visited |= 1 << z;
  door_ = -1;
  change(FIELD);
  flash(SPOTS);
  publish();
}

void Game::motion(int seat, Command cmd, uint32_t dt) {
  if (chasing()) return moveRunner(seat, cmd, dt);
  Walker& w = player_[seat];
  const Walker& other = player_[1 - seat];
  const Point p = {(float)cmd.x, (float)cmd.y};
  if (state_.phase == FIELD) {
    if (cmd.motion == TIP || cmd.motion == AIM) w.roam(world(state_.book.zone), other.pos, p, cmd.motion == TIP, dt);
    return;
  }
  const bool caught = w.parked;
  w.follow(other.pos.y, other.done);
  if (cmd.motion == TIP) w.tip(p, dt);
  if (cmd.motion != AIM) return;
  if (cmd.tap != used_[seat] && !caught) w.aim(p);
  used_[seat] = cmd.tap;
  w.walk(dt);
}

// The quests with a screen of their own.
bool Game::quest(uint32_t dt) {
  switch (state_.phase) {
    case TRIAL: case REWARD: advanceTrial(dt); return true;
    case VOYAGE: paddle(dt); return true;
    case MINING: dig(dt); return true;
    default: return false;
  }
}

// Seat zero alone resolves movement and rewards. A tap from a previous room is never a step in the next.
void Game::simulate(uint32_t dt) {
  if (peer_.cmd.motion == WAIT) return;
  state_.beat += std::min<uint32_t>(dt, 66);
  if (ms_ - noticeMs_ > 1600) state_.notice = 0;
  if (quest(std::min<uint32_t>(dt, 66))) return;
  if (agreed()) {
    if (input_.x == 7) return embark();
    return beginBell(BELLS[input_.x - 1]);
  }
  if (state_.phase == FIELD && state_.request != peer_.request) {
    state_.request = peer_.request;
    state_.book.quest = (Quest)((state_.book.quest + 1) % QUESTS);
  }
  motion(0, input_, dt);
  if (peer_.epoch == state_.epoch) motion(1, peer_.cmd, dt);
  publish();
  if (chasing()) chase(std::min<uint32_t>(dt, 66));
  else if (state_.phase == FIELD) field(dt);
  else {
    state_.flies |= sweep(player_[0].pos, player_[1].pos);
    if (player_[0].done == STAGES && player_[1].done == STAGES) {
      state_.book.found[HOLLOW] |= 2;
      state_.book.awake = 1;
      change(DAWN);
    }
  }
}

int Game::nearDoor() const {
  const World& w = world(state_.book.zone);
  for (auto p : state_.hero) {
    const int to = exitTo(w.at(p.x / TILE, p.y / TILE));
    if (to >= 0) return to;
  }
  return -1;
}

void Game::field(uint32_t dt) {
  discover();  // a parked partner at a door cannot block a nearby delivery
  if (state_.phase != FIELD) return;
  const int to = nearDoor();
  if (to < 0) { door_ = -1; return; }
  const Zone z = state_.book.zone;
  const Point gate = center(world(z).door((Zone)to));
  for (auto p : state_.hero) {
    if (distance(p.point(), gate) > 22) { door_ = -1; return; }
  }
  if (door_ != to) { door_ = to; doorMs_ = 0; }
  doorMs_ += std::min<uint32_t>(dt, 66);
  if (doorMs_ >= 180) arrive((Zone)to, z);
}

void Game::flash(int spot) {
  state_.notice = spot + 1;
  noticeMs_ = ms_;
}

static bool closeEnough(Zone z, int i, Point p, Point a, Point b) {
  const float near = std::min(distance(a, p), distance(b, p));
  // Wide enough for a tap on the star over somebody's head. The bun hops about and has no star.
  if (i == 1 || i == 15 || i == BEAVERS) return near < (z == BAKERY ? 17 : 22) && std::max(distance(a, p), distance(b, p)) < 28;
  if (floats(z, i)) return catches(a, b, p);
  return near < 17;
}

static bool deliver(Book& b) {
  for (int i = 0; i < ZONES; i++) {
    const auto z = (Zone)i;
    if (address(z) == b.zone && has(b, z, 1) && !(b.letters & (1 << z))) {
      b.letters |= 1 << z;
      return true;
    }
  }
  return false;
}

static bool available(const Book& b, int i) {
  const Zone z = b.zone;
  if (has(b, z, 1 << i)) return false;
  if (!i) return has(b, z, FAMILY);
  if (i == 15) return has(b, z, COINS);
  if (i != 1) return true;
  return has(b, z, FOOD) && (z != HOLLOW || bells(b) == 6);
}

Point Game::item(int i) const {
  Point p = center(world(state_.book.zone).place(i));
  if (floats(state_.book.zone, i)) {
    const float angle = state_.beat * (6.2831853f / 4096) + i;
    p.x += roundf(9 * cosf(angle));
    p.y += roundf(6 * sinf(2 * angle));
  }
  return p;
}

void Game::discover() {
  Book& b = state_.book;
  const Zone z = b.zone;
  const Point a = player_[0].pos, c = player_[1].pos;
  if (needs(BEAVERS) && closeEnough(z, BEAVERS, item(BEAVERS), a, c)) return embark();
  for (int i = 0; i < SPOTS; i++) {
    if (!closeEnough(z, i, item(i), a, c)) continue;
    if (!i && deliver(b)) { flash(SPOTS + 1); continue; }
    if (!needs(i) && !available(b, i)) continue;
    if (i == 1 && bellIndex(z) >= 0) return beginBell(z);
    if (i != 1 || z != HOLLOW) b.found[z] |= 1 << i;
    flash(i);
    if (i == 1 && z == HOLLOW) {
      player_[0] = Walker(0);
      player_[1] = Walker(1);
      change(GROVE);
      publish();
    }
  }
}
}  // namespace dawn
