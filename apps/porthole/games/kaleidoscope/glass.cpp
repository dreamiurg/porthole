#include "glass.h"
#include "fastmath.h"
#include <math.h>
#include <string.h>
#include <algorithm>

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2,no-schedule-insns")   // the board builds -Os; every pixel, every frame. Unscheduled, the fold's loop fits the registers
#endif
namespace kaleido {
using fastmath::invSqrt; using fastmath::root;
const Set SET[SETS] = {
  {"jewels", 6, 0x0a0714, false, {0xff2e63, 0xffb400, 0x17c3b2, 0x3a86ff, 0xb15cff, 0xffe9b8}, {4, 3, 2, 1}, 66},
  {"sunrise", 8, 0x1d0b1f, false, {0xff7a59, 0xffd166, 0xff4f8b, 0xffdc9e, 0xc94fd8, 0xff9e2c}, {2, 2, 5, 1}, 62},
  {"lagoon", 5, 0x03121f, false, {0x00d4c8, 0x38a3ff, 0x7cf0c0, 0x1b5cff, 0xa8e8ff, 0x00a6a6}, {5, 1, 2, 3}, 64},
  {"sweets", 6, 0xfff6ea, true, {0xff8fb1, 0xffd45e, 0x7fe0c4, 0x8fb8ff, 0xc79bff, 0xff9a6b}, {5, 1, 3, 2}, 88},
  {"aurora", 12, 0x020409, false, {0x39ff9c, 0x00e5ff, 0x9d6bff, 0xff5fd2, 0x8cffd2, 0x2a7bff}, {1, 7, 1, 1}, 88},
};

namespace {
constexpr float TAU = 6.2831853f;
// 8x8 ordered dither, 0..63: RGB565 has 32 reds and blues, and glass is all slow gradients.
constexpr uint8_t BAYER[8][8] = {{0, 32, 8, 40, 2, 34, 10, 42}, {48, 16, 56, 24, 50, 18, 58, 26}, {12, 44, 4, 36, 14, 46, 6, 38}, {60, 28, 52, 20, 62, 30, 54, 22},
                                 {3, 35, 11, 43, 1, 33, 9, 41}, {51, 19, 59, 27, 49, 17, 57, 25}, {15, 47, 7, 39, 13, 45, 5, 37}, {63, 31, 55, 23, 61, 29, 53, 21}};
int channel(uint32_t c, int k) { return (int)(c >> (16 - 8 * k) & 255); }
}  // namespace

// ---------------------------------------------------------------- the chamber
float Chamber::rnd() { seed = seed * 1664525 + 1013904223; return (float)(seed >> 8) * (1.0f / 16777216); }

// Spread evenly, not merely at random: each piece takes the best of a few places, the one furthest from the pieces
// already in, so a fresh picture has neither holes nor heaps.
void Chamber::pour(int which) {
  const Set& s = SET[which];
  set = which; n = s.n;
  uint8_t bag[16]; int in = 0;
  for (int k = 0; k < 4; k++) for (int i = 0; i < s.mix[k]; i++) bag[in++] = (uint8_t)k;
  for (int i = 0; i < n; i++) {
    float bx = 0, by = 0, best = -1;
    for (int t = 0; t < 6; t++) {
      const float a = rnd() * TAU, r = sqrtf(rnd()) * CHAMBER, x = cosf(a) * r, y = sinf(a) * r;
      float near = 1e9f;
      for (int j = 0; j < i; j++) { const float dx = p[j].x - x, dy = p[j].y - y; near = fminf(near, dx * dx + dy * dy); }
      if (near > best) { best = near; bx = x; by = y; }
    }
    const float a = rnd() * TAU, w = (rnd() - 0.5f) * 2, size = 16 + rnd() * 34, m = 0.6f + rnd() * 0.8f;
    const Kind kind = (Kind)bag[(int)(rnd() * (float)in)];
    p[i] = {bx, by, 0, 0, a, w, size, m, kind, (uint8_t)(rnd() * COLS)};
  }
}

namespace {
constexpr float ROLL = 0.006f;   // a piece carried a pixel rolls this much (rad)
void around(Piece& q) {   // out on one side, in on the other
  const float d2 = q.x * q.x + q.y * q.y;
  if (d2 <= CHAMBER * CHAMBER) return;
  const float k = fmaxf(-1, 1 - 2 * CHAMBER * invSqrt(d2));
  q.x *= k; q.y *= k;
}
void turnBy(float& rot, float by) {
  rot += by;
  if (rot > TAU) rot -= TAU; else if (rot < 0) rot += TAU;
}
}  // namespace

void Chamber::step(float dt, float gx, float gy) {
  const float ease = fminf(1, EASE * dt), spin = 1 - (1 - SPIN_KEEP) * dt;
  for (int i = 0; i < n; i++) {
    Piece& q = p[i];
    q.vx += (gx * DRIFT * q.m - q.vx) * ease; q.vy += (gy * DRIFT * q.m - q.vy) * ease;
    q.x += q.vx * dt; q.y += q.vy * dt;
    q.w *= spin;
    q.a += (q.w + 0.25f * (q.m - 1) + (q.vx - q.vy) * ROLL) * dt;
    if (q.a > TAU) q.a -= TAU; else if (q.a < -TAU) q.a += TAU;
    around(q);
  }
  turnBy(rot, TURN * dt);
}

// The mirrors fold a place on the panel into the wedge as fold() reads it: its way along and away from the nearest even
// mirror. So the glass must go as far as the fold of the finger's place did; that holds across a mirror too, where the
// picture under the finger runs the other way. What goes round the middle turns the pattern first, all of it far out.
Flow Chamber::drag(float x0, float y0, float x1, float y1) const {
  const float turn = (x0 * y1 - y0 * x1) / ((x0 * x0 + y0 * y0 + x1 * x1 + y1 * y1) * 0.5f + TUBE * TUBE);
  const float pair = TAU / (float)SET[set].mirrors;
  const float a0 = fabsf(remainderf(atan2f(y0, x0) - rot, pair)), a1 = fabsf(remainderf(atan2f(y1, x1) - rot - turn, pair));
  const float r0 = hypotf(x0, y0), r1 = hypotf(x1, y1);
  return {r1 * cosf(a1) - r0 * cosf(a0), r1 * sinf(a1) - r0 * sinf(a0), turn};
}

void Chamber::carry(const Flow& f) {
  for (int i = 0; i < n; i++) {
    Piece& q = p[i];
    const float pace = 0.7f + 0.3f * q.m;   // near the finger's own, but the glass still has depth
    q.x += f.x * pace; q.y += f.y * pace;
    q.a += (f.x - f.y) * ROLL;
    around(q);
  }
  turnBy(rot, f.turn);
}

void Chamber::shake() {
  for (int i = 0; i < n; i++) {
    p[i].vx += (rnd() - 0.5f) * 2 * KICK; p[i].vy += (rnd() - 0.5f) * 2 * KICK;
    p[i].w += (rnd() - 0.5f) * 2 * KICK_SPIN;
  }
}

// ---------------------------------------------------------------- the wedge
void Wedge::shape(int m) {
  mirrors = m;
  const float th = TAU / 2 / (float)m, cot = cosf(th) / sinf(th);
  const int top = (int)ceilf(R * sinf(th)) + 2;   // the last v a fold can read
  rows = top + 2;
  for (int k = 0; k < rows; k++) {
    const float v = (float)(k - 1), chord = R * R - v * v;
    u0[k] = (int16_t)(floorf(fmaxf(0, v - 1.5f) * cot) - 2);
    u1[k] = (int16_t)(ceilf(sqrtf(fmaxf(0, chord))) + 3);
    if (u1[k] < u0[k] + 4) u1[k] = (int16_t)(u0[k] + 4);
  }
  on(tex);
}
void Wedge::on(uint16_t* t) {
  tex = t;
  for (int k = 0; k < rows; k++) { line[k] = t - u0[k]; t += u1[k] - u0[k]; }
}

// Laying a piece on is to = to * keep + add. Glowing glass adds its light (a screen blend) but also takes some of the light
// behind it (STAIN), so overlaps turn deep instead of burning white; a row holds the dark that is left (1 - light), which
// cannot run over. Sweets lays candy on cream, mostly a mix with a little multiply: more of it turns overlaps olive and grey.
constexpr float STAIN = 0.3f, CANDY_MULTIPLY = 0.25f;
namespace {
// One colour at one depth of the glass (0 its white hot spot, DEPTHS its pale edge, past it a ring's even tint).
void tint(uint16_t* lay, uint32_t col, int d, bool candy) {
  const bool ring = d > DEPTHS;
  const float t = (float)d / DEPTHS, white = ring ? 0 : fmaxf(0, 1 - t / 0.18f), out = ring ? 0.5f : fmaxf(0, (t - 0.18f) / 0.82f);
  const float alpha = ring ? 0.8f : candy ? 0.8f + 0.12f * out : 0.86f * (1 - 0.6f * out) + 0.12f * white;
  const float top = (float)std::max({channel(col, 0), channel(col, 1), channel(col, 2)});
  for (int k = 0; k < 3; k++) {   // richer toward the edge, so pale glass dims to its tint, not to grey
    const float deep = powf((float)channel(col, k) / top, 1 + 2 * out) * top / 255, light = deep + (1 - deep) * white;
    const float glow = alpha * light, stain = STAIN * alpha * (1 - white);
    const float keep = candy ? 1 - alpha + CANDY_MULTIPLY * glow : (1 - glow) * (1 - stain);
    const float add = candy ? (1 - CANDY_MULTIPLY) * glow : (1 - glow) * stain;
    lay[k] = (uint16_t)(65535 * keep);
    lay[k + 3] = (uint16_t)(65535 * add);
  }
}
}  // namespace

void Paint::mix(const Set& s) {
  flip = s.candy ? 0 : 65535;
  for (int k = 0; k < 3; k++) {
    const int g = channel(s.bg, k) * 257;
    ground[k] = (uint16_t)(s.candy ? g : 65535 - g);
  }
  for (int c = 0; c < COLS; c++)
    for (int d = 0; d <= DEPTHS + 1; d++) tint(lay[c][d], s.cols[c], d, s.candy);
  for (int i = 0; i < RIMS; i++) {   // the picture melts into the bezel from 0.78 R out
    const float t = fminf(1, fmaxf(0, (sqrtf((float)i * 64 + 32) / R - 0.78f) / 0.22f)), a = t * (s.candy ? 0.3f : 0.75f);
    const int shade[3] = {170, 90, 70};
    for (int k = 0; k < 3; k++) {   // glass dims toward its background's hue, never to brown or grey
      const float hue = s.candy ? 0 : 0.4f * (float)channel(s.bg, k) / (float)(s.bg & 255);
      rim[i][k] = (uint8_t)(255 * (1 - a * (1 - hue)));
      rimAdd[i][k] = (uint8_t)(s.candy ? a * (float)shade[k] : 0);
    }
  }
}

namespace {
struct Rgb16 { uint16_t r, g, b; };
constexpr float RING_MID = 0.7f, RING_HALF = 0.11f, DISC_R = 0.6f;
float inverse(float v) { return fabsf(v) < 1e-5f ? 0 : 1 / v; }
float square(float v) { return v > 0 ? v * v : 0; }

Cut cutOf(const Chamber& c, const Paint& paint, int i, float mx, float my) {
  static constexpr float HX[4] = {0.6f, 1.5f, 1, 0.81f}, HY[4] = {0.6f, 0.22f, 0.45f, 0.81f};
  const Piece& p = c.p[i];
  const float d2 = p.x * p.x + p.y * p.y, left = CHAMBER - root(d2);
  const float size = p.s * (left < RIM ? fmaxf(0, left) * (1 / RIM) : 1);
  if (size < 1) return {};
  const float inv = 1 / size, pad = 0.75f * inv;   // the smooth edge reaches half a pixel out
  const float c0 = cosf(p.a) * inv, s0 = sinf(p.a) * inv, e = 0.501f * inv;
  const bool ring = p.kind == RING;
  const float mid = ring ? RING_MID : 0, half = ring ? RING_HALF : DISC_R;
  return {mx + p.x, my + p.y, c0, s0, size, HX[p.kind] * size + 1, HX[p.kind] + pad, HY[p.kind] + pad, inverse(c0), inverse(s0),
          square(mid - half - e), square(mid + half + e), ring ? square(mid - half + e) : 0, square(mid + half - e),
          paint.lay[p.col], (int)((p.m - 0.6f) * 24), p.kind};
}

// [*lo, *hi) cut to where |at + i / k| <= h; k 0: at does not change along the row.
inline void slab(float at, float k, float h, int* lo, int* hi) {
  if (k == 0) { if (fabsf(at) > h) *hi = *lo; return; }
  const float a = (-h - at) * k, b = (h - at) * k;
  const float first = a < b ? a : b, last = a < b ? b : a;
  if (last < (float)*lo || first > (float)*hi) { *hi = *lo; return; }
  if (first > (float)*lo) *lo = (int)first;
  if (last < (float)(*hi - 1)) *hi = (int)last + 1;
}

// How far inside the shape (x, y in sizes) is, in sizes: exact enough within a pixel of the edge.
inline float inside(Kind kind, float x, float y) {
  if (kind == DISC) return DISC_R - root(x * x + y * y);
  if (kind == RING) return RING_HALF - fabsf(root(x * x + y * y) - RING_MID);
  const float ax = fabsf(x), ay = fabsf(y);
  if (kind == SHARD) return (0.33f - 0.22f * ax - 1.5f * ay) * 0.6596f;           // a long diamond; 1 / hypot(0.22, 1.5)
  const float f = 0.45f * (1 - x * x) - ay, g = 0.9f * ax;                        // a petal: two parabolas
  return f * invSqrt(1 + g * g);
}
// How deep into the glass's gradient: a white hot spot up and left of the middle, the pale edge at 1.1 sizes.
inline int depth(float x, float y) {
  const float hx = x + 0.25f, hy = y + 0.25f, b = 0.25f * (hx + hy) + 0.0525f, c = hx * hx + hy * hy - 0.0025f;
  const int d = (int)((root(b * b + 0.9775f * c) - b) * (DEPTHS / 0.9775f));
  return d < 0 ? 0 : d > DEPTHS ? DEPTHS : d;
}

inline uint16_t over(uint32_t under, uint32_t keep, uint32_t add) { return (uint16_t)((under * keep >> 16) + add); }
inline void lay(Rgb16& to, const uint16_t* k) { to = {over(to.r, k[0], k[3]), over(to.g, k[1], k[4]), over(to.b, k[2], k[5])}; }

// Pixels lo..hi of a row through one piece; x0, y0 is where its first texel is in the piece, in sizes.
struct Run { const Cut& q; float x0, y0; Rgb16* line; };
// Any of them may be on the edge or outside.
void layEdge(const Run& r, int lo, int hi) {
  const Cut& q = r.q;
  float x = r.x0 + (float)lo * q.c, y = r.y0 - (float)lo * q.s;
  for (int i = lo; i < hi; i++, x += q.c, y -= q.s) {
    const float in = inside(q.kind, x, y) * q.size + 0.5f;
    if (in <= 0) continue;
    const uint16_t* k = q.lay[q.kind == RING ? DEPTHS + 1 : std::min(depth(x, y) + q.soft, DEPTHS)];
    Rgb16& to = r.line[i];
    if (in >= 1) { lay(to, k); continue; }
    const uint32_t part = (uint32_t)(in * 256);   // the edge's pixel, partly covered
    const auto some = [k, part](uint32_t v, int c) { return over(v, 65535 - ((65535u - k[c]) * part >> 8), k[c + 3] * part >> 8); };
    to = {some(to.r, 0), some(to.g, 1), some(to.b, 2)};
  }
}
// root() with one Newton step, within 0.2%: a quarter of a depth step.
inline float nearRoot(float x) {
  union { float f; uint32_t i; } u = {x};
  u.i = 0x5f3759df - (u.i >> 1);
  return x * u.f * (1.5f - 0.5f * x * u.f * u.f);
}
// All of them wholly inside. depth()'s b and the square under its root go along a row by plain sums.
void layFull(const Run& r, int lo, int hi) {
  if (lo >= hi) return;
  const Cut& q = r.q;
  Rgb16* to = r.line + lo; Rgb16* const end = r.line + hi;
  if (q.kind == RING) { for (const uint16_t* k = q.lay[DEPTHS + 1]; to < end; to++) lay(*to, k); return; }
  const float hx = r.x0 + (float)lo * q.c + 0.25f, hy = r.y0 - (float)lo * q.s + 0.25f;
  const float db = 0.25f * (q.c - q.s), bend = db * db + 0.9775f * (q.c * q.c + q.s * q.s);
  float b = 0.25f * (hx + hy) + 0.0525f, sq = b * b + 0.9775f * (hx * hx + hy * hy - 0.0025f);
  float dsq = 2 * (b * db + 0.9775f * (hx * q.c - hy * q.s)) + bend;
  for (; to < end; to++, b += db, sq += dsq, dsq += 2 * bend) {
    const int d = (int)((nearRoot(sq) - b) * (DEPTHS / 0.9775f));
    lay(*to, q.lay[std::min((d < 0 ? 0 : d) + q.soft, DEPTHS)]);
  }
}
// How far along a row a circle reaches either side of its middle: r2 its radius squared, in sizes.
inline float chord(const Cut& q, float r2, float dy) { return root(r2 * q.size * q.size - dy * dy); }

void layRow(const Cut& q, float v, int u0, int u1, Rgb16* line) {
  const float dx = (float)u0 - q.x, dy = v - q.y;
  const Run r = {q, dx * q.c + dy * q.s, dy * q.c - dx * q.s, line};
  int lo = 0, hi = u1 - u0;
  if (q.kind != DISC && q.kind != RING) {
    slab(r.x0, q.ic, q.hx, &lo, &hi);
    slab(r.y0, -q.is, q.hy, &lo, &hi);
    layEdge(r, lo, hi);
    return;
  }
  // Round: edge, glass, the ring's edge, its hole, and the same again.
  const auto within = [lo, hi](float u) { return std::clamp((int)u, lo, hi); };   // u >= -1 rounds up: one more pixel for an edge
  const float out = chord(q, q.none1, dy), full = chord(q, q.all1, dy);
  const int a = within(-dx - out), b = within(-dx - full + 1), c = within(-dx + full), d = within(-dx + out + 1);
  if (b >= c) { layEdge(r, a, d); return; }
  layEdge(r, a, b);
  const float rim = q.kind == RING ? chord(q, q.all0, dy) : 0, hole = rim > 0 ? chord(q, q.none0, dy) : 0;
  if (rim > 0) {
    const int e = within(-dx - rim), f = within(-dx + rim + 1);
    layFull(r, b, std::max(b, e));
    const int g = std::min(c, hole > 0 ? within(-dx - hole + 1) : within(-dx));   // a hole under a pixel wide: none is laid twice
    layEdge(r, std::max(b, e), g);
    layEdge(r, std::max({b, g, within(-dx + hole)}), std::min(c, f));
    layFull(r, std::min(c, f), c);
  } else layFull(r, b, c);
  layEdge(r, c, d);
}

inline uint32_t shaded(uint32_t v, uint32_t rim, uint32_t add) { return (v * (rim + 1) >> 8) + (add << 8); }
inline uint16_t dithered(uint32_t r, uint32_t g, uint32_t b, uint32_t d) {   // 16 bits a channel to RGB565
  return (uint16_t)((r - (r >> 5) + d * 32) >> 11 << 11 | (g - (g >> 6) + d * 16) >> 10 << 5 | (b - (b >> 5) + d * 32) >> 11);
}
constexpr int CLEAR = 547 * 64;   // u * u + v * v below this is inside the rim's shade (0.78 R): most of the texture
}  // namespace

void Cuts::cut(const Chamber& c, const Paint& paint, const Wedge& to) {
  const float half = TAU / 4 / (float)to.mirrors, mx = cosf(half) * R * VIEW, my = sinf(half) * R * VIEW;
  n = 0;
  for (int i = 0; i < c.n; i++) {
    const Cut q = cutOf(c, paint, i, mx, my);
    if (q.size > 0 && q.y + q.reach > -1 && q.y - q.reach < (float)(to.rows - 1)) of[n++] = q;
  }
}

void drawWedge(const Cuts& cuts, const Paint& paint, const Wedge& to, int part) {
  const uint32_t flip = paint.flip;
  Rgb16 line[(int)R + 8];
  for (int k = part; k < to.rows; k += 2) {
    const int u0 = to.u0[k], w = to.u1[k] - u0, vi = k - 1;
    const float v = (float)vi;
    for (int i = 0; i < w; i++) line[i] = {paint.ground[0], paint.ground[1], paint.ground[2]};
    for (int i = 0; i < cuts.n; i++)
      if (fabsf(v - cuts.of[i].y) < cuts.of[i].reach) layRow(cuts.of[i], v, u0, u0 + w, line);
    uint16_t* out = to.line[k] + u0;
    const uint8_t* bayer = BAYER[k & 7];
    const int clear = vi * vi < CLEAR ? std::clamp((int)root((float)(CLEAR - vi * vi)) - u0, 0, w) : 0;
    for (int i = 0; i < clear; i++) out[i] = dithered(line[i].r ^ flip, line[i].g ^ flip, line[i].b ^ flip, bayer[i & 7]);
    for (int i = clear; i < w; i++) {
      const int u = u0 + i, rr = (u * u + vi * vi) >> 6, ring = rr < RIMS ? rr : RIMS - 1;
      const uint8_t* rim = paint.rim[ring]; const uint8_t* add = paint.rimAdd[ring];
      out[i] = dithered(shaded(line[i].r ^ flip, rim[0], add[0]), shaded(line[i].g ^ flip, rim[1], add[1]), shaded(line[i].b ^ flip, rim[2], add[2]), bayer[i & 7]);
    }
  }
}

// ---------------------------------------------------------------- the fold
namespace {
// A texel's three channels apart in one word, with five bits of room over each: a weighted sum of four, weights adding
// up to 32, is four multiplies, and the dither goes into the room before it is cut off.
constexpr uint32_t APART = 0x07E0F81F;
inline uint32_t apart(uint32_t c) { return (c | c << 16) & APART; }
inline uint16_t joined(uint32_t v) { v = v >> 5 & APART; return (uint16_t)(v | v >> 16); }
constexpr uint32_t SPREAD = 1u << 21 | 1u << 11 | 1u;   // one unit of dither in each channel's room

struct Dither {   // BAYER in every channel's room at once
  uint32_t d[8][8];
  constexpr Dither() : d() { for (int i = 0; i < 64; i++) d[i / 8][i % 8] = (uint32_t)(BAYER[i / 8][i % 8] >> 1) * SPREAD; }
};
constexpr Dither DITHER;

struct Walk { uint32_t u, v, du, dv; const uint32_t* dither; };   // 16.16 texels: where a stretch starts, and its step a pixel
// The four texels are mixed across by eighths, then down by quarters. A difference may borrow from the channel above it:
// the sum puts that back. Its own function, so that the whole loop fits the board's registers
// and its zero-cost loop instruction: another order of arguments has lost that, so look at the disassembly after a change.
[[gnu::noinline]] void walk(uint16_t* const* line, uint16_t* out, int x, int to, const Walk& k) {
  uint32_t u = k.u + (1u << 12), v = k.v + (1u << 13);   // to the nearest eighth and quarter
  const uint32_t du = k.du, dv = k.dv; const uint32_t* const dither = k.dither;
  for (; x < to; x++, u += du, v += dv) {
    uint16_t* const* row = line + ((int32_t)v >> 16);
    const uint16_t* a = row[0] + ((int32_t)u >> 16); const uint16_t* b = row[1] + ((int32_t)u >> 16);
    const uint32_t across = u >> 13 & 7, down = v >> 14 & 3, a0 = apart(a[0]), b0 = apart(b[0]);
    const uint32_t top = a0 * 8 + (apart(a[1]) - a0) * across, low = b0 * 8 + (apart(b[1]) - b0) * across;
    out[x] = joined(top * 4 + (low - top) * down + dither[x & 7]);
  }
}
int32_t fixed(float v) { return (int32_t)lroundf(v * 65536); }
}  // namespace

void Fan::open(int mirrors, float turn) {
  n = 2 * mirrors; rot = turn; th = TAU / (float)n;
  for (int k = 0; k <= n; k++) {
    c[k] = cosf(turn + (float)k * th); s[k] = sinf(turn + (float)k * th);
    cot[k] = fabsf(s[k]) > 1e-7f ? c[k] / s[k] : 0;
    du[k] = fixed(c[k]); dv[k] = fixed(s[k]);
  }
}

// Along a panel row the angle only ever falls (below the middle) or rises (above it), so the row is one stretch a
// wedge, and in each the place in the texture moves in a straight line: along the wedge's even mirror (u) and away
// from it (v).
void fold(const Wedge& w, const Fan& f, int y, uint16_t* row) {
  const float py = (float)y - (R - 0.5f), half = sqrtf(R * R - py * py);
  int x = (int)ceilf(R - 0.5f - half);
  const int end = 480 - x;
  memset(row, 0, (size_t)x * 2); memset(row + end, 0, (size_t)(480 - end) * 2);
  const bool below = py > 0;
  int k = (int)floorf((atan2f(py, (float)x - (R - 0.5f)) - f.rot) / f.th) % f.n;
  if (k < 0) k += f.n;
  while (x < end) {
    const int edge = below ? k : k + 1;   // the mirror this stretch ends at, if the row meets it
    int to = end;
    if (f.s[edge] * py > 1e-4f) {
      const float xb = py * f.cot[edge] + R - 0.5f;
      if (xb < (float)end) to = (int)ceilf(xb);
    }
    if (to > x) {
      const bool odd = k & 1;
      const int m = odd ? k + 1 : k;
      const float px = (float)x - (R - 0.5f), flip = odd ? -1 : 1;
      const float v = flip * (py * f.c[m] - px * f.s[m]);
      const Walk start = {(uint32_t)fixed(px * f.c[m] + py * f.s[m]), (uint32_t)fixed(v), (uint32_t)f.du[m], (uint32_t)(odd ? f.dv[m] : -f.dv[m]), DITHER.d[y & 7]};
      walk(w.line + 1, row, x, to, start);   // v is one row on
      x = to;
    }
    if (below) k = (k ? k : f.n) - 1; else if (++k == f.n) k = 0;
  }
}

void crossFade(uint16_t* row, const uint16_t* over, int share, int n) {
  for (int x = 0; x < n; x++)
    row[x] = joined(apart(row[x]) * (uint32_t)(32 - share) + apart(over[x]) * (uint32_t)share + 15 * SPREAD);
}
}  // namespace kaleido
