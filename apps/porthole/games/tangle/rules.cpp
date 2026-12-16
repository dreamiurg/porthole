#include "rules.h"
#include <math.h>
#include <string.h>
#include <algorithm>

namespace tangle {
namespace {
constexpr float PI = 3.14159265f;
float rnd(Round& r) { r.rng = r.rng * 1664525u + 1013904223u; return (r.rng >> 8) * (1.0f / 16777216.0f); }
int cellOf(float x, float y) {
  const int cx = (int)floorf(x / CELL), cy = (int)floorf(y / CELL);
  return cx < 0 || cy < 0 || cx >= GRID || cy >= GRID ? -1 : cy * GRID + cx;
}
uint16_t tick(const Round& r) { return (uint16_t)(r.ms / 10); }
void push(Round& r, int i, bool pen) {
  r.ink[i][r.inked[i]++ % INK_RING] = {r.p[i].x, r.p[i].y, pen};
}
void effect(Round& r, FxKind k, int who) {
  r.fx[r.fxCount++ % FX_RING] = {(uint8_t)k, (uint8_t)who, (int16_t)lroundf(r.p[who].x), (int16_t)lroundf(r.p[who].y), r.ms};
}
void hop(Round& r, int i) {
  Player& p = r.p[i];
  if (!p.alive || p.hopped || p.airMs) return;
  p.hopped = true; p.airMs = HOP_MS;
  effect(r, FX_HOP, i);
}
// The bot: the steer of seven whose path runs longest before anything stops it, a little noise, and a hop when
// every way is short.
void think(Round& r, int i) {
  Player& p = r.p[i];
  static const float WAYS[7] = {-1, -0.6f, -0.25f, 0, 0.25f, 0.6f, 1};
  float best = -1, pick = 0;
  for (float s : WAYS) {
    float x = p.x, y = p.y, a = p.a, d = 0;
    for (; d < BOT_LOOK; d += BOT_STEP) {
      a += s * TURN * BOT_STEP / SPEED; x += cosf(a) * BOT_STEP; y += sinf(a) * BOT_STEP;
      if (blocked(r, x, y, i)) break;
    }
    const float score = d + (s == p.way ? 6 : 0) + rnd(r) * 8;
    if (score > best) { best = score; pick = s; }
  }
  p.way = pick;
  p.steer = pick * p.skill + (rnd(r) - 0.5f) * 0.3f * (1 - p.skill);
  if (best < 14 && !p.hopped && rnd(r) < 0.6f) hop(r, i);
}
void ink(Round& r, int i, int c, bool pen) {
  Player& p = r.p[i];
  if (pen && p.cell >= 0 && c != p.cell) {   // a diagonal step also takes a corner cell: no squeezing between two
    const int ox = p.cell % GRID, oy = p.cell / GRID, nx = c % GRID, ny = c / GRID;
    const int s = oy * GRID + nx;
    if (ox != nx && oy != ny && r.own[s] < 0) { r.own[s] = (int8_t)i; r.at[s] = tick(r); }
  }
  p.cell = c;
  if (pen) { r.own[c] = (int8_t)i; r.at[c] = tick(r); }
}
// The holes in a trail: a gap of GAP_MS now and then, at a random spacing.
void gapStep(Round& r, Player& p) {
  if (p.gapMs) { p.gapMs = p.gapMs > STEP_MS ? p.gapMs - STEP_MS : 0; if (!p.gapMs) p.nextGapMs = GAP_EVERY_MS + (uint32_t)(rnd(r) * GAP_SPREAD_MS); }
  else if (p.nextGapMs > STEP_MS) p.nextGapMs -= STEP_MS;
  else p.gapMs = GAP_MS;
}
void move(Round& r, int i, float steer, bool tapped) {
  Player& p = r.p[i];
  if (tapped) hop(r, i);
  p.steer = steer;
  p.a += std::clamp(steer, -1.0f, 1.0f) * TURN * DT;
  p.x += cosf(p.a) * SPEED * DT; p.y += sinf(p.a) * SPEED * DT;
  const bool landed = p.airMs && p.airMs <= STEP_MS;   // a hop ends on this step: where it lands counts, same cell or not
  if (p.airMs) p.airMs = p.airMs > STEP_MS ? p.airMs - STEP_MS : 0;
  gapStep(r, p);
  const int c = cellOf(p.x, p.y);
  const float dx = p.x - CX, dy = p.y - CY, w = wall(r) - TRAIL_HALF;
  if (c < 0 || dx * dx + dy * dy > w * w || ((c != p.cell || landed) && !p.airMs && blocked(r, p.x, p.y, i))) {
    p.alive = false; p.outMs = r.ms;
    effect(r, FX_CRASH, i);
    return;
  }
  const bool pen = !p.airMs && !p.gapMs;
  ink(r, i, c, pen);
  push(r, i, pen);
}
void decide(Round& r) {   // over: the last one left takes the round
  r.winner = -1;
  for (int i = 0; i < MAX_PLAYERS; i++) if (r.p[i].alive) r.winner = i;
}
}  // namespace

float wall(const Round& r) {
  if (r.ms <= WALL_AT_MS) return ARENA_R;
  if (r.ms >= WALL_END_MS) return WALL_MIN;
  return ARENA_R - (ARENA_R - WALL_MIN) * (float)(r.ms - WALL_AT_MS) / (WALL_END_MS - WALL_AT_MS);
}
bool blocked(const Round& r, float x, float y, int who) {
  const float dx = x - CX, dy = y - CY, w = wall(r) - TRAIL_HALF;
  if (dx * dx + dy * dy > w * w) return true;
  const int c = cellOf(x, y);
  if (c < 0) return true;
  const int o = r.own[c];
  return o >= 0 && (o != who || (uint32_t)(tick(r) - r.at[c]) * 10 > SELF_GRACE_MS);
}
int alive(const Round& r) {
  int n = 0;
  for (const Player& p : r.p) n += p.alive;
  return n;
}
void start(Round& r, uint32_t seed, const bool human[MAX_PLAYERS]) {
  memset(&r, 0, sizeof r);
  memset(r.own, -1, sizeof r.own);
  r.rng = seed ? seed : 1;
  r.winner = -1;
  // On the diagonals, so no start sits under the score row or the home sign; who starts where is the seed's.
  const float a0 = PI / 4 + (float)(int)(rnd(r) * 4) * PI / 2;
  for (int i = 0; i < MAX_PLAYERS; i++) {
    Player& p = r.p[i];
    const float a = a0 + i * PI / 2;
    p.x = CX + cosf(a) * SPAWN_R; p.y = CY + sinf(a) * SPAWN_R;
    p.a = a + PI * 0.62f + (rnd(r) - 0.5f) * 0.4f;   // mostly along the circle, a little inward
    p.alive = true; p.bot = !human[i]; p.cell = -1; p.way = 0;
    p.skill = BOT_SKILL_MIN + rnd(r) * (1 - BOT_SKILL_MIN);
    p.nextGapMs = GAP_EVERY_MS / 2 + (uint32_t)(rnd(r) * GAP_SPREAD_MS);
    ink(r, i, cellOf(p.x, p.y), true);
    push(r, i, true);
  }
}
void step(Round& r, const float steer[MAX_PLAYERS], const bool hopTap[MAX_PLAYERS]) {
  if (over(r)) return;
  r.ms += STEP_MS;
  for (int i = 0; i < MAX_PLAYERS; i++) {
    Player& p = r.p[i];
    if (!p.alive || p.remote) continue;
    if (p.bot) {
      p.thinkMs = p.thinkMs > STEP_MS ? p.thinkMs - STEP_MS : 0;
      if (!p.thinkMs) { p.thinkMs = BOT_THINK_MS; think(r, i); }
      move(r, i, p.steer, false);
    } else move(r, i, steer ? steer[i] : 0, hopTap && hopTap[i]);
  }
  if (over(r)) decide(r);
}
void place(Round& r, int i, float x, float y, bool pen) {
  Player& p = r.p[i];
  if (!p.alive || over(r)) return;
  const float dx = x - p.x, dy = y - p.y;
  const int n = std::max(1, (int)ceilf(sqrtf(dx * dx + dy * dy) * 2 / CELL));   // half a cell a step: none skipped
  for (int k = 1; k <= n; k++) {
    const int c = cellOf(p.x + dx * k / n, p.y + dy * k / n);
    if (c < 0) break;
    if (pen) ink(r, i, c, true); else p.cell = c;
  }
  p.x = x; p.y = y;
  push(r, i, pen);
}
void putOut(Round& r, int i, uint32_t outMs) {
  Player& p = r.p[i];
  if (!p.alive || over(r)) return;
  p.alive = false; p.outMs = outMs;
  effect(r, FX_CRASH, i);
  if (over(r)) decide(r);
}
int points(const Round& r, int i) {
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; j++)
    if (j != i && !r.p[j].alive && (r.p[i].alive || r.p[j].outMs < r.p[i].outMs)) n++;
  return n;
}
int leader(const uint8_t* score) {
  int best = 0, ties = 0;
  for (int i = 1; i < MAX_PLAYERS; i++) {
    if (score[i] > score[best]) { best = i; ties = 0; }
    else if (score[i] == score[best]) ties++;
  }
  return ties ? -1 : best;
}
}  // namespace tangle
