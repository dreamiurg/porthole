#include "game.h"

namespace dawn {
namespace {
constexpr int SAGGING_MS = 1900, DROP_MS = 3300, HELD_MS = 1500, STEP = 7;  // tenths of a pixel in 10 ms

struct Roof { Post need; uint8_t lie; };  // a bit for each post on the grass
constexpr Roof ROOFS[][PILES] = {
  {{SHORT, 1 << SHORT}, {TALL, 1 << MIDDLE | 1 << TALL}, {MIDDLE, 0xe}},
  {{SHORT, 1 << SHORT}, {MIDDLE, 1 << SHORT | 1 << MIDDLE}, {TALL, 0xe}},
  {{SHORT, 1 << SHORT}, {MIDDLE, 1 << MIDDLE | 1 << TALL}, {SHORT, 0xe}},
};

bool walk(int16_t& x, int to, uint32_t dt) {
  const int step = std::max<int>(1, dt * STEP / 10), gap = to * 10 - x;
  x += std::clamp(gap, -step, step);
  return x == to * 10;
}

void settle(Mine& m) {
  m.ms = 0;
  if (m.post == needed(m)) { m.act = Mine::HELD; return; }
  m.tries += m.tries < 255;
  m.act = Mine::HOLE;
  m.post = NO_POST;
}

void fetch(Mine& m, uint32_t dt) {
  if (!m.post) return;
  if (!m.carried) { m.carried = walk(m.x[0], lying(m, m.post), dt); return; }
  if (!m.going || !walk(m.x[0], brink(m), dt)) return;
  m.act = Mine::DROP;
  m.ms = 0;
  m.carried = m.going = false;
}

// The dig ends when the digger has walked on past the post.
bool onward(Mine& m, uint32_t dt) {
  if (m.ms < HELD_MS || !walk(m.x[1], SPAN[m.pile].rocks, dt)) return false;
  m.ms = 0;
  m.post = NO_POST;
  m.read = 0;
  if (m.pile == PILES) { m.act = Mine::FREE; return true; }
  m.act = m.pile == 2 ? Mine::LIFT : Mine::DIG;
  if (m.pile != 2) { ++m.pile; m.tries = 0; }
  return false;
}
}  // namespace

static const Roof& roof(const Mine& m) { return ROOFS[m.mix][m.pile - 1]; }
Post needed(const Mine& m) { return roof(m).need; }

int lying(const Mine& m, Post p) {
  if (!p || !(roof(m).lie & 1 << p)) return 0;
  if (m.pile == 1) return 100;
  if (m.pile == 2) return roof(m).lie >> (p + 1) ? 30 : 112;  // the longer one on the right, clear of the sign
  constexpr int at[] = {0, 72, 24, 48};
  return at[p];
}

void enterMine(Mine& m, int mix) {
  m = {};
  m.mix = mix % 3;
  m.x[0] = 700;
  m.x[1] = 180;
}

static void begin(Mine& m) {
  m.act = Mine::DIG;
  if (++m.pile == PILES) m.x[0] = brink(m) * 10;  // the lift lets them out there
  m.tries = 0;
  m.ms = 0;
}

static void choose(Mine& m, int x) {
  if (abs(x - SPAN[m.pile].hole) <= 12) { m.going = m.carried; return; }
  for (Post p : {SHORT, MIDDLE, TALL}) {
    const int at = lying(m, p);
    if (!at || abs(x - at) > 13 || p == m.post) continue;
    m.post = p;  // any other one goes back where it was
    m.carried = m.going = false;
  }
}

void mineTap(Mine& m, int seat, int x, int y) {
  if (m.card()) {
    m.read |= 1 << seat;
    if (m.read == 3) begin(m);
    return;
  }
  if (seat == m.digger()) {
    if (m.act != Mine::DIG || y < 72 || y > 128 || abs(x - SPAN[m.pile].rocks) > 20) return;
    m.act = Mine::SAGGING;
    m.ms = 0;
  } else if (m.act == Mine::HOLE && y < 72) choose(m, x);
}

bool work(Mine& m, uint32_t dt) {
  if (m.card()) return false;
  m.ms = std::min<uint32_t>(60000, m.ms + dt);
  const Stretch& at = SPAN[m.pile];
  switch (m.act) {
    case Mine::DIG: walk(m.x[1], at.rocks - 19, dt); return false;
    case Mine::SAGGING:
      // Dig, then step back from under the roof.
      walk(m.x[1], m.ms < SAG_MS ? at.rocks - 14 : at.hole - 23, dt);
      if (m.ms >= SAGGING_MS) { m.act = Mine::HOLE; m.ms = 0; }
      return false;
    case Mine::HOLE: fetch(m, dt); return false;
    case Mine::DROP: if (m.ms >= DROP_MS) settle(m); return false;
    case Mine::HELD: return onward(m, dt);
    default: return false;
  }
}

// The act fits the pile, and the post fits the act.
static bool sound(const Mine& m) {
  if (!m.pile) return m.act == Mine::DIG && !m.post;
  if ((m.act == Mine::LIFT && m.pile != 2) || (m.act == Mine::FREE && m.pile != PILES)) return false;
  const bool dropped = m.act == Mine::DROP || m.act == Mine::HELD;
  return m.post ? lying(m, m.post) && (dropped || m.act == Mine::HOLE) : !dropped;
}

bool Mine::valid() const {
  if (pile > PILES || read > 3 || act > FREE || mix > 2 || post > TALL || carried > 1 || going > 1) return false;
  for (int at : x) if (at < 0 || at > 1600) return false;
  return ms <= 60000 && sound(*this);
}

void Game::descend() {
  state_.hero[0] = state_.hero[1] = {};  // a place in the valley is off this screen
  change(MINING);
  enterMine(state_.mine, has(state_.book, MINE, 2) ? 1 + ms_ % 2 : 0);
}

// The badger waves until both have tapped, so nobody misses it.
void Game::dig(uint32_t dt) {
  Mine& m = state_.mine;
  for (int seat : {0, 1}) {
    if (seat && peer_.epoch != state_.epoch) continue;
    const Command& c = seat ? peer_.cmd : input_;
    if (c.motion != AIM || used_[seat] == c.tap) continue;
    used_[seat] = c.tap;
    if (m.act == Mine::FREE) {
      if (m.ms >= FREE_MS) m.read |= 1 << seat;
      if (m.read == 3) return arrive(MINE, -1);
      continue;
    }
    const bool card = m.card();
    mineTap(m, seat, c.x, c.y);
    if (card && !m.card()) return change(MINING);
    party_.sendNow();
  }
  const bool lifted = m.act == Mine::LIFT, freed = work(m, dt);
  if (m.act == Mine::LIFT && !lifted) return change(MINING);  // a tap from before the card doesn't count as reading it
  if (!freed) return;
  state_.book.found[MINE] |= 2;
  state_.marks.rims |= MINE_RIM;
  party_.sendNow();
}

const char* Game::drawMine() const {
  const int me = party_.selfIndex();
  return state_.mine.card() ? mineCard(state_.mine, me, state_.beat) : mineView(state_.mine, me, state_.beat);
}
}  // namespace dawn
