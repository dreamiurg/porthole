#include "rules.h"
#include <math.h>

namespace rimshot {
float rand01(uint32_t& s) {   // mulberry32, as the reference engine
  s += 0x6D2B79F5u;
  uint32_t t = s;
  t = (t ^ (t >> 15)) * (t | 1);
  t ^= t + (t ^ (t >> 7)) * (t | 61);
  return (float)((t ^ (t >> 14)) >> 0) / 4294967296.0f;
}
float halfWidth(const World& w) { return ((w.wide > 0 ? WIDE_DEG : HALF_DEG) + extraWidth(w.wave)) * PI_F / 180; }
float speed(const World& w) { const float s = SPEED0 + SPEED_WAVE * (w.wave - 1); return s > SPEED_MAX ? SPEED_MAX : s; }
int alive(const World& w) {
  int n = 0;
  for (int i = 0; i < w.nBricks; i++) n += w.bricks[i].alive;
  return n;
}
bool held(const World& w) {
  for (const Ball& b : w.balls) if (b.active && b.held) return true;
  return false;
}

static void buildWave(World& w) {
  const int rings = w.wave < MAX_RINGS ? w.wave : MAX_RINGS;
  w.nBricks = 0;
  for (int ri = 0; ri < rings; ri++) {
    const Ring& r = RINGS[ri];
    const float off = ri * RING_TURN;
    for (int i = 0; i < r.count; i++) {
      if (ri > 0 && rand01(w.seed) < GAP_P) continue;
      Brick& b = w.bricks[w.nBricks++];
      b = Brick{};
      b.r0 = r.r0; b.r1 = r.r1; b.a0 = off + i * TAU / r.count; b.a1 = off + (i + 1) * TAU / r.count;
      b.ring = (uint8_t)ri; b.gold = rand01(w.seed) < GOLD_P;
      b.hp = (!b.gold && ri == rings - 1 && w.wave >= 4) ? 2 : 1;   // the outer ring is tough from wave 4
      b.col = (uint8_t)((i + ri * 2) % 5); b.alive = true;
    }
  }
  w.wide = 0; w.chain = 0; w.built++;
  for (Drop& d : w.drops) d.active = false;
}
static void onPaddle(Ball& b, float pa) {
  constexpr float rest = RIM - PADDLE_T - BALL_R - 1;
  b.x = cosf(pa) * rest; b.y = sinf(pa) * rest;
}
static void resetBall(World& w) {
  for (Ball& b : w.balls) b.active = false;
  w.balls[0] = Ball{0, 0, 0, 0, true, true};
  onPaddle(w.balls[0], w.pa);
  w.heldT = 0;
  for (Drop& d : w.drops) d.active = false;
}
void newGame(World& w, uint32_t seed, bool attract) {
  const float pa = w.pa;
  const uint32_t built = w.built;
  w = World{};
  w.seed = seed ? seed : 1; w.attract = attract; w.pa = pa; w.built = built;
  buildWave(w); resetBall(w);
}
void launch(World& w) {
  for (Ball& b : w.balls) {
    if (!b.active || !b.held) continue;
    onPaddle(b, w.pa);
    const float a = w.pa + PI_F + (rand01(w.seed) - 0.5f) * 0.5f, s = speed(w);
    b.vx = cosf(a) * s; b.vy = sinf(a) * s; b.held = false;
  }
}
static void burst(World& w, const Brick& k, float x, float y) {
  int made = 0;
  for (Spark& f : w.sparks) {
    if (f.active) continue;
    const float a = rand01(w.seed) * TAU, s = 30 + rand01(w.seed) * 90;
    f = Spark{x, y, cosf(a) * s, sinf(a) * s, 0, 0.7f + rand01(w.seed) * 0.5f, k.col, k.gold, true};
    if (++made == 6) return;
  }
}
static void power(World& w, uint8_t kind) {
  if (kind == WIDE) w.wide = WIDE_S;
  if (kind == SLOWER) for (Ball& b : w.balls) if (b.active) { b.vx *= SLOW; b.vy *= SLOW; }
  if (kind != MULTI) return;
  const Ball* from = nullptr;
  for (const Ball& b : w.balls) if (b.active && !b.held) { from = &b; break; }
  if (!from) return;
  for (Ball& b : w.balls) if (!b.active) { b = Ball{from->x, from->y, -from->vy, from->vx, false, true}; return; }
}
// Where a ball is, in the rim's terms: radius, angle, the outward unit vector and the speed along it.
struct Polar { float r, a, ux, uy, vr; };
static Polar polar(const Ball& b) {
  const float r = hypotf(b.x, b.y), ux = r > 0 ? b.x / r : 1, uy = r > 0 ? b.y / r : 0;
  return {r, atan2f(b.y, b.x), ux, uy, b.vx * ux + b.vy * uy};
}
// The heading from (x, y) to the middle of the farthest brick left (the longest flight: time to get back under it);
// false with none.
static bool farthest(const World& w, float x, float y, float* heading) {
  float bd = -1;
  for (int i = 0; i < w.nBricks; i++) {
    const Brick& k = w.bricks[i];
    if (!k.alive) continue;
    const float ac = (k.a0 + k.a1) / 2, rm = (k.r0 + k.r1) / 2, dx = cosf(ac) * rm - x, dy = sinf(ac) * rm - y;
    const float d = hypotf(dx, dy);
    if (d > bd) { bd = d; *heading = atan2f(dy, dx); }
  }
  return bd >= 0;
}
// Each half of the guard banks the ball toward the opposite side of the opening.
// Aiming through the field prevents glancing loops along the wall. The player still
// needs to catch the return before getting the paddle's last-brick aim assist.
static void guard(const World& w, Ball& b, const Polar& p) {
  const float target = HOME_ANGLE + copysignf(opening(w.wave) * GUARD_BANK, p.ux);
  const float dx = cosf(target) - p.ux, dy = sinf(target) - p.uy;
  const float scale = hypotf(b.vx, b.vy) / hypotf(dx, dy);
  b.vx = dx * scale; b.vy = dy * scale;
}
// Off the paddle at an angle that follows where it hit; false when the ball is not on the paddle. With LAST_FEW
// bricks left it goes off toward the farthest one, the hit only nudging it: the last bricks of a wave never turn into a
// long hunt (a tilt is not a precise aim, and a ball bent in flight can circle a brick for minutes).
static bool offRim(World& w, Ball& b, const Polar& p) {
  if (p.vr <= 0 || p.r + BALL_R < RIM - PADDLE_T || p.r >= RIM + 2) return false;
  const float off = wrap(p.a - w.pa), half = halfWidth(w) + BALL_R / p.r;
  if (fabsf(off) > half) {
    if (fabsf(wrap(p.a - HOME_ANGLE)) <= opening(w.wave)) return false;
    guard(w, b, p);
    return true;
  }
  const float k = off / half, s = hypotf(b.vx, b.vy), jitter = (rand01(w.seed) - 0.5f) * 2 * BOUNCE_JITTER;
  float aim = 0;
  const float na = alive(w) <= LAST_FEW && farthest(w, b.x, b.y, &aim) ? aim + k * AIM_STEER + jitter * AIM_STEER
                                                                      : p.a + PI_F + k * BOUNCE_STEER + jitter;
  b.vx = cosf(na) * s; b.vy = sinf(na) * s;
  b.x = p.ux * (RIM - PADDLE_T - BALL_R - 0.5f); b.y = p.uy * (RIM - PADDLE_T - BALL_R - 0.5f);
  w.chain = 0; w.catches++;
  return true;
}
static void broken(World& w, Brick& k) {   // its points, its sparks, and a gold one's power
  k.alive = false; w.chain++;
  if (!w.attract) w.score += (k.gold ? GOLD_POINTS : BRICK_POINTS) * (w.chain < CHAIN_MAX ? w.chain : CHAIN_MAX);
  const float ac = (k.a0 + k.a1) / 2, rm = (k.r0 + k.r1) / 2;
  burst(w, k, cosf(ac) * rm, sinf(ac) * rm);
  if (!k.gold) return;
  // A capsule from behind the guard must still be reachable.
  const float offset = wrap(ac - HOME_ANGLE), limit = opening(w.wave);
  const float drift = (fmaxf(-limit, fminf(limit, offset)) - offset) / (RIM - PADDLE_T - rm);
  for (Drop& d : w.drops)
    if (!d.active) { d = Drop{ac, rm, (uint8_t)((int)(rand01(w.seed) * (float)POWERS) % POWERS), true, drift}; break; }
}
// The ball off brick k, if it touches it: back along whichever axis it went in least.
static bool hitBrick(World& w, Ball& b, Brick& k, const Polar& p, float h) {
  if (!k.alive || p.r < k.r0 - BALL_R || p.r > k.r1 + BALL_R) return false;
  const float half = (k.a1 - k.a0) / 2, dd = wrap(p.a - (k.a0 + half)), pad = BALL_R / (p.r > 1 ? p.r : 1);
  if (fabsf(dd) > half + pad) return false;
  const float tx = -p.uy, ty = p.ux, vt = b.vx * tx + b.vy * ty;
  const float penR = p.vr > 0 ? p.r + BALL_R - k.r0 : k.r1 - (p.r - BALL_R);
  const float penT = vt > 0 ? (dd + half) * p.r + BALL_R : (half - dd) * p.r + BALL_R;
  const float nvr = penR <= penT ? -p.vr : p.vr, nvt = penR <= penT ? vt : -vt;
  b.vx = nvr * p.ux + nvt * tx; b.vy = nvr * p.uy + nvt * ty;
  b.x += b.vx * h * 1.5f; b.y += b.vy * h * 1.5f;
  k.hitT = w.t;
  if (--k.hp <= 0) broken(w, k);
  return true;
}
// One substep of one ball: the paddle on the rim first, then the bricks (one a substep, as the reference).
static void moveBall(World& w, Ball& b, float h) {
  if (b.held) { onPaddle(b, w.pa); return; }
  b.x += b.vx * h; b.y += b.vy * h;
  const Polar p = polar(b);
  if (offRim(w, b, p)) return;
  if (p.r > LOST_R) { b.active = false; return; }
  for (int i = 0; i < w.nBricks; i++) if (hitBrick(w, b, w.bricks[i], p, h)) return;
}
static void sparks(World& w, float dt) {
  for (Spark& f : w.sparks) {
    if (!f.active) continue;
    f.age += dt;
    if (f.age >= f.life) { f.active = false; continue; }
    f.x += f.vx * dt; f.y += f.vy * dt;
    const float r = hypotf(f.x, f.y);
    if (r > 0) { f.vx += f.x / r * 160 * dt; f.vy += f.y / r * 160 * dt; }   // flung outward, toward the rim
  }
}
static void ballsLost(World& w) {
  for (const Ball& b : w.balls) if (b.active) return;
  w.chain = 0; w.lost++;
  if (!w.attract && --w.lives == 0) w.state = State::Over;
  resetBall(w);
}
static void drops(World& w, float dt) {   // falling powers: caught by the paddle, or gone past the rim
  const float reach = halfWidth(w) + 0.08f;
  for (Drop& d : w.drops) {
    if (!d.active) continue;
    if (d.r < RIM - PADDLE_T) d.a += d.drift * fminf(DROP_SPEED * dt, RIM - PADDLE_T - d.r);
    d.r += DROP_SPEED * dt;
    if (d.r > RIM - PADDLE_T && d.r < RIM + 4 && fabsf(wrap(d.a - w.pa)) < reach) { d.active = false; power(w, d.kind); }
    else if (d.r >= 245) d.active = false;
  }
}
static void cleared(World& w) {   // the last brick gone: the bonus, then the wave's card (attract: straight on)
  if (w.attract) { buildWave(w); return; }
  w.bonus = WAVE_BONUS * w.wave + LIFE_BONUS * w.lives; w.score += w.bonus; w.waves++;
  w.state = State::Clear; w.clearUntil = w.t + CLEAR_S;
}
static void balls(World& w, float dt) {
  if (held(w) && (w.heldT += dt) >= AUTO_LAUNCH_S) launch(w);
  const float h = dt / SUBSTEPS;
  for (int s = 0; s < SUBSTEPS; s++) for (Ball& b : w.balls) if (b.active) moveBall(w, b, h);
}
void step(World& w) {
  const float dt = STEP_S;
  w.t += dt;
  sparks(w, dt);
  if (w.state == State::Over) return;
  if (w.state == State::Clear) {
    if (w.t < w.clearUntil) return;
    w.wave++; buildWave(w); resetBall(w); w.state = State::Play;
    return;
  }
  if (w.wide > 0) w.wide -= dt;
  balls(w, dt);
  drops(w, dt);
  ballsLost(w);
  if (w.state == State::Play && !alive(w)) cleared(w);
}
}  // namespace rimshot
