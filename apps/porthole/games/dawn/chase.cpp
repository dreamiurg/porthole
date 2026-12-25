#include "game.h"
#include "art.h"
#include "bun_art.h"

namespace dawn {
namespace {
constexpr Point JAR{80, 86};
constexpr Point POSTS[] = {{32, 81}, {128, 81}};
constexpr Point GATES[] = {{54, 49}, {106, 49}};
constexpr int BEND_MS = 4500, BENDS = 3;

bool gapLeft(int ms, int gate) {
  return (gate == 1) != (ms / BEND_MS % 2 != 0);
}

Point toward(Point p, Point target, float step) {
  const float len = distance(p, target);
  if (len <= step) return target;
  return {p.x + (target.x - p.x) * step / len, p.y + (target.y - p.y) * step / len};
}

Point pullEnd(Point p) {
  const bool left = p.x < 80;
  return {left ? (p.x <= 41 ? 37.f : std::min(p.x, 58.f))
               : (p.x >= 119 ? 123.f : std::max(p.x, 102.f)), 82};
}

bool atGate(Point carrier, int gate) {
  return gate && distance(carrier, GATES[gate - 1]) <= 18;
}

}  // namespace

// A single fixed view keeps the bun, both ends of the thread and the fork on the glass.
void Game::beginBun() {
  change(HONEY);
  state_.bun = {0, 80, 53, 0, 0};
  state_.notice = 0;
  for (int i : {0, 1}) player_[i].pos = {i ? 106.f : 54.f, 110};
  publish();
}

void Game::moveRunner(int seat, Command cmd, uint32_t dt) {
  if (state_.phase == FREE || (cmd.motion != TIP && cmd.motion != AIM)) return;
  Point& pos = player_[seat].pos;
  Point goal{(float)cmd.x, (float)cmd.y};
  float step = 0.063f * std::min<uint32_t>(dt, 66);
  if (cmd.motion == TIP) {
    if (state_.phase == RIVER) goal.x = 0;
    if (state_.phase == PULL) goal.y = 0;
    goal.x += pos.x;
    goal.y += pos.y;
    const float len = distance(pos, goal);
    if (len <= DEAD_ZONE) return;
    step *= std::min(1.f, (len - DEAD_ZONE) / 255);
  }
  if (state_.phase == RIVER) {
    pos.y = std::clamp(goal.y, std::max(67.f, pos.y - step), std::min(103.f, pos.y + step));
    return;
  }
  Point next = toward(pos, goal, step);
  if (state_.phase == PULL) {
    if (fabsf(pos.x - 80) < 43) pos = pullEnd(next);
    return;
  }
  next.x = std::clamp(next.x, 30.f, 130.f);
  next.y = std::clamp(next.y, 44.f, 113.f);
  if (state_.phase == NET && abs(lroundf(next.x) - 80) >= 33) next.y = 82;
  const Point peer = player_[1 - seat].pos;
  pos = toward(peer, next, REACH);
}

void Game::lure(uint32_t dt) {
  auto& bun = state_.bun;
  const Point friendPos = player_[1 - bun.lure].pos;
  // The latch stays open. The partner can change their mind without racing a timer.
  for (int i : {0, 1}) if (distance(friendPos, POSTS[i]) <= 15) bun.gate = i + 1;
  const Point jar = state_.hero[bun.lure].point();
  // Leave a nose of daylight between the two sprites while the carrier waits.
  const bool ready = atGate(jar, bun.gate);
  const float step = dt * 0.032f;
  if (ready) roll_ = toward(roll_, GATES[bun.gate - 1], step);
  else roll_ = toward(roll_, jar, std::clamp(distance(roll_, jar) - 26.f, 0.f, step));
  bun.x = lroundf(roll_.x);
  bun.y = lroundf(roll_.y);
  if (!ready) return;
  const Point gate = GATES[bun.gate - 1];
  if (distance(roll_, gate) > 14) return;
  change(NET);
  bun.ms = 0;
  bun.x = gate.x;
  bun.y = 49;
  for (int i : {0, 1}) player_[i].pos = {i ? 100.f : 60.f, 110};
  publish();
}

void Game::snare() {
  auto& bun = state_.bun;
  const float t = bun.ms * (6.2831853f / 4800);
  bun.x = lroundf(80 + (bun.gate == 1 ? -24 : 24) * cosf(t));
  bun.y = lroundf(80 - 30 * cosf(2 * t));
  const Point a = player_[0].pos, b = player_[1].pos;
  // The middle of the cord has to catch it, not a single hero standing on top.
  if (std::min(a.x, b.x) > 58 || std::max(a.x, b.x) < 102) return;
  if (std::min(a.x, b.x) > bun.x - 17 || std::max(a.x, b.x) < bun.x + 17) return;
  if (!catches(a, b, {(float)bun.x, bun.y - 4.f})) return;
  change(RIVER);
  bun.ms = 0;
  bun.x = 80;
  bun.y = 81;
  player_[0].pos = {a.x < b.x ? 38.f : 122.f, 85};
  player_[1].pos = {160 - player_[0].pos.x, 85};
  publish();
}

// Bank runners tilt the cord. Neither end on its own can roll the bun past a rock.
void Game::carry(uint32_t dt) {
  auto& b = state_.bun;
  const int left = player_[0].pos.x < 80 ? 0 : 1;
  const float slope = player_[1 - left].pos.y - player_[left].pos.y;
  const int offset = b.ms % BEND_MS;
  if (offset <= 1600 || offset > 3400)
    b.x = lroundf(80 + std::clamp(slope * 0.68f, -20.f, 20.f));
  b.y = lroundf(player_[left].pos.y + (b.x - 38) * slope / 84 - 6);
  const bool clear = gapLeft(b.ms, b.gate) ? b.x <= 64 : b.x >= 96;
  if (offset < 1600 && !clear) dt = std::min<uint32_t>(dt, 1600 - offset);
  if (offset == 1600 && !clear) return;
  b.ms += dt;
  if (b.ms < BENDS * BEND_MS) return;
  change(PULL);
  b.ms = 0;
  b.x = 80;
  b.y = 82;
  player_[left].pos = {58, 82};
  player_[1 - left].pos = {102, 82};
  publish();
}

void Game::chase(uint32_t dt) {
  auto& bun = state_.bun;
  if (state_.phase == RIVER) return carry(dt);
  if (state_.phase == NET || state_.phase == FREE) bun.ms += dt;
  switch (state_.phase) {
    case HONEY:
      for (int i : {0, 1}) if (distance(player_[i].pos, JAR) <= 14) {
        bun.lure = i;
        roll_ = {(float)bun.x, (float)bun.y};
        change(CHASE);
        break;
      }
      break;
    case CHASE: lure(dt); break;
    case NET:
      if (bun.ms >= 4800) bun.ms -= 4800;
      snare();
      break;
    case PULL:
      if (distance(player_[0].pos, player_[1].pos) < 86) return;
      state_.book.found[BAKERY] |= 2;
      bun.ms = 0;
      change(FREE);
      break;
    case FREE:
      if (bun.ms >= 3600) arrive(VILLAGE, BAKERY);
      break;
    default: break;
  }
}

namespace {
using namespace art;
using namespace gfx;

void forkPath(int side, bool open, int beat) {
  const Point p = POSTS[side], g = GATES[side];
  for (int i = 1; i < 6; i++) {
    const int x = p.x + (g.x - p.x) * i / 6, y = p.y - 5 * i;
    circle(x, y, 2, INK);
    circle(x, y, 1, open ? SUN : MILK);
  }
  post(p.x, p.y, open);
  for (int d : {-14, 14}) {
    roundRect(g.x + d - 2, g.y - 7, 5, 15, BARK);
    rect(g.x + d - 1, g.y - 6, 3, 10, WOOD);
    circle(g.x + d, g.y - 7, 3, open ? SUN : POPPY);
  }
  if (!open) {
    roundRect(g.x - 14, g.y - 4, 29, 9, BARK);
    for (int i = -12; i < 14; i += 5) rect(g.x + i, g.y - 2, 4, 5, i % 2 ? MILK : POPPY);
  } else {
    targetRing(g.x, g.y, beat);
    for (int d = -6; d <= 6; d++) rect(g.x + d, g.y - 5 + abs(d), 1, 4, INK);
    for (int d = -5; d <= 5; d++) rect(g.x + d, g.y - 4 + abs(d), 1, 2, SUN);
  }
}

void forkView(Point p, bool carrying, int gate, int beat) {
  // The scout knows the route. Reveal it to the carrier when they try either gate.
  const bool ask = gate && carrying && !atGate(p, 1) && !atGate(p, 2);
  for (int i : {0, 1}) {
    forkPath(i, ask || gate == i + 1, beat);
    if (!gate && !carrying) targetRing(POSTS[i].x, POSTS[i].y, beat);
  }
}

const char* gateHint(Point p, bool carrying, int gate) {
  if (!carrying) return !gate ? "Pick a stump" : gate == 1 ? "Say LEFT!" : "Say RIGHT!";
  if (!gate) return "Bun follows you";
  if (atGate(p, 3 - gate)) return "Other gate!";
  return atGate(p, gate) ? "Wait for bun!" : "Ask your pal!";
}

void edges(bool pull, int beat, bool left) {
  for (int d : {-1, 1}) {
    const int x = 80 + d * (pull ? 44 : 36);
    if (left == (d < 0)) targetRing(x, 82, beat);
    for (int i = -6; i <= 6; i++) {
      const int tip = x + d * (5 - abs(i));
      hline(tip - 2, 82 + i, 5, INK);
      hline(tip - 1, 82 + i, 3, MILK);
    }
  }
}
}  // namespace

const char* Game::riverHint() const {
  const auto& b = state_.bun;
  if (b.ms % BEND_MS > 1600) return "All clear!";
  const auto& h = state_.hero[party_.selfIndex()];
  const bool down = (h.x < 80) == gapLeft(b.ms, b.gate);
  if (down ? h.y >= 99 : h.y <= 71) return "Hold there!";
  return down ? "Go down!" : "Go up!";
}

bool Game::leftEnd() const {
  return (state_.hero[0].x <= state_.hero[1].x) == (party_.selfIndex() == 0);
}

const char* Game::chaseHint() const {
  const int me = party_.selfIndex();
  const auto& b = state_.bun;
  const auto& h = state_.hero[me];
  if (state_.phase == HONEY) return "One gets honey";
  if (state_.phase == NET) {
    if (leftEnd() ? h.x <= 47 : h.x >= 113) return "Hold the net!";
    return "Spread out!";
  }
  if (state_.phase == RIVER) return riverHint();
  if (state_.phase == PULL) {
    if (abs(h.x - 80) >= 43) return "End tied!";
    return h.x < 80 ? "Pull left!" : "Pull right!";
  }
  if (state_.phase == FREE) return "A baby deer!";
  return gateHint(h.point(), me == b.lure, b.gate);
}

void Game::drawRiver() const {
  const auto& b = state_.bun;
  const bool left = gapLeft(b.ms, b.gate);
  const int y = b.ms % BEND_MS / 30;
  stream(b.ms / 30);
  shoal(y, left);
  if (y <= 53) {
    for (int i : {0, 1}) {
      const auto& h = state_.hero[i];
      const int dir = (h.x < 80) == left ? 1 : -1;
      const int at = 85 + 32 * dir;
      if (i == party_.selfIndex()) targetRing(h.x, at, state_.beat);
      for (int j = -7; j <= 7; ++j) {
        const int tip = at + dir * (3 - abs(j));
        rect(h.x + j, tip - 2, 1, 6, INK);
        rect(h.x + j, tip - 1, 1, 4, i == party_.selfIndex() ? SUN : MILK);
      }
    }
  }
  for (int i = 0; i < BENDS; i++) {
    circle(68 + i * 12, 29, 5, INK);
    circle(68 + i * 12, 29, 3, b.ms > i * BEND_MS + 1600 ? SUN : SLATE);
  }
  drawHeroes({});
  bun(b.x, b.y, state_.beat, 0);
}

void Game::drawChase() const {
  if (state_.phase == RIVER) return drawRiver();
  const auto& b = state_.bun;
  const int beat = state_.beat;
  lane(state_.phase >= NET, beat);
  if (state_.phase == HONEY) {
    targetRing(JAR.x, JAR.y, beat);
    honey(JAR.x, JAR.y);
  } else if (state_.phase == CHASE) {
    forkView(state_.hero[b.lure].point(), party_.selfIndex() == b.lure, b.gate, beat);
  } else if (state_.phase != FREE) edges(state_.phase == PULL, beat, leftEnd());
  if (state_.phase == FREE) {
    const int r = 12 + b.ms / 16 % 82;
    ring(80, 53, r, SUN);
    token(7, 80 + (b.ms / 180 % 2 ? 2 : -2), 50);
  }
  bun(b.x, b.y, beat, state_.phase == FREE ? 2 : state_.phase == PULL ? 1 : 0);
  drawHeroes({});
  if (state_.phase == CHASE) {
    const auto& h = state_.hero[b.lure];
    honey(h.x + (h.x < 80 ? 14 : -14), h.y - 13);
  }
}
}  // namespace dawn
