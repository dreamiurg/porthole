// Test build only: the drawing as it was, to measure before and after in one image.
#include "glass.h"
#include "fastmath.h"
#include <math.h>
#include <string.h>
#include <algorithm>

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; every pixel, every frame
#endif
namespace kaleido {
using fastmath::invSqrt; using fastmath::root;
namespace {
constexpr float TAU = 6.2831853f;
// 8x8 ordered dither, 0..63: RGB565 has 32 reds and blues, and glass is all slow gradients.
constexpr uint8_t BAYER[8][8] = {{0, 32, 8, 40, 2, 34, 10, 42}, {48, 16, 56, 24, 50, 18, 58, 26}, {12, 44, 4, 36, 14, 46, 6, 38}, {60, 28, 52, 20, 62, 30, 54, 22},
                                 {3, 35, 11, 43, 1, 33, 9, 41}, {51, 19, 59, 27, 49, 17, 57, 25}, {15, 47, 7, 39, 13, 45, 5, 37}, {63, 31, 55, 23, 61, 29, 53, 21}};
}  // namespace

namespace {
struct Rgb16 { uint16_t r, g, b; };
constexpr float RING_MID = 0.7f, RING_HALF = 0.11f, DISC_R = 0.6f;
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

void layRow(const Cut& q, float v, int u0, int u1, Rgb16* line) {
  const float dx = (float)u0 - q.x, dy = v - q.y;
  const float x0 = dx * q.c + dy * q.s, y0 = dy * q.c - dx * q.s;
  int lo = 0, hi = u1 - u0;
  slab(x0, q.ic, q.hx, &lo, &hi);
  slab(y0, -q.is, q.hy, &lo, &hi);
  const bool round = q.kind == DISC || q.kind == RING;
  float x = x0 + (float)lo * q.c, y = y0 - (float)lo * q.s;
  for (int i = lo; i < hi; i++, x += q.c, y -= q.s) {
    float in = 1;
    const float d2 = x * x + y * y;
    if (round && (d2 < q.none0 || d2 > q.none1)) continue;
    if (!round || d2 < q.all0 || d2 > q.all1) in = inside(q.kind, x, y) * q.size + 0.5f;   // a root only at the edge
    if (in <= 0) continue;
    const uint16_t* k = q.lay[q.kind == RING ? DEPTHS + 1 : std::min(depth(x, y) + q.soft, DEPTHS)];
    Rgb16& to = line[i];
    if (in >= 1) {
      to = {over(to.r, k[0], k[3]), over(to.g, k[1], k[4]), over(to.b, k[2], k[5])};
      continue;
    }
    const uint32_t part = (uint32_t)(in * 256);   // the edge's pixel, partly covered
    const auto some = [k, part](uint32_t v, int c) { return over(v, 65535 - ((65535u - k[c]) * part >> 8), k[c + 3] * part >> 8); };
    to = {some(to.r, 0), some(to.g, 1), some(to.b, 2)};
  }
}

inline uint32_t shaded(uint32_t v, uint32_t rim, uint32_t add) { return (v * (rim + 1) >> 8) + (add << 8); }
inline uint16_t dithered(uint32_t r, uint32_t g, uint32_t b, uint32_t d) {   // 16 bits a channel to RGB565
  return (uint16_t)((r - (r >> 5) + d * 32) >> 11 << 11 | (g - (g >> 6) + d * 16) >> 10 << 5 | (b - (b >> 5) + d * 32) >> 11);
}
constexpr int CLEAR = 547 * 64;   // u * u + v * v below this is inside the rim's shade (0.78 R): most of the texture
}  // namespace

void drawWedgeWas(const Cuts& cuts, const Paint& paint, const Wedge& to, int part) {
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

struct Weights {   // the four texels' shares of 32 at each sixteenth of a texel, across then down, a byte each
  uint32_t w[256];
  constexpr Weights() : w() {
    for (int v = 0; v < 16; v++)
      for (int u = 0; u < 16; u++) {
        const int b = u * (16 - v) / 8, c = (16 - u) * v / 8, d = u * v / 8;
        w[v * 16 + u] = (uint32_t)(32 - b - c - d) | (uint32_t)b << 8 | (uint32_t)c << 16 | (uint32_t)d << 24;
      }
  }
};
constexpr Weights WEIGHTS;

struct Dither {   // BAYER in every channel's room at once
  uint32_t d[8][8];
  constexpr Dither() : d() { for (int i = 0; i < 64; i++) d[i / 8][i % 8] = (uint32_t)(BAYER[i / 8][i % 8] >> 1) * SPREAD; }
};
constexpr Dither DITHER;

struct Walk { int32_t u, v, du, dv; int from, to; };   // 16.16 texels, over these pixels of the row
void walk(const Wedge& w, Walk k, const uint32_t* dither, uint16_t* out) {
  uint16_t* const* line = w.line + 1;   // v is one row on
  for (int x = k.from; x < k.to; x++, k.u += k.du, k.v += k.dv) {
    uint16_t* const* row = line + (k.v >> 16);
    const int u = k.u >> 16;
    const uint16_t* a = row[0] + u; const uint16_t* b = row[1] + u;
    const uint32_t s = WEIGHTS.w[((uint32_t)k.v >> 12 & 15) << 4 | ((uint32_t)k.u >> 12 & 15)];
    uint32_t sum = dither[x & 7] + apart(a[0]) * (s & 255);
    sum += apart(a[1]) * (s >> 8 & 255);
    sum += apart(b[0]) * (s >> 16 & 255);
    sum += apart(b[1]) * (s >> 24);
    out[x] = joined(sum);
  }
}
int32_t fixed(float v) { return (int32_t)lroundf(v * 65536); }
}  // namespace

// Along a panel row the angle only ever falls (below the middle) or rises (above it), so the row is one stretch a
// wedge, and in each the place in the texture moves in a straight line: along the wedge's even mirror (u) and away
// from it (v).
void foldWas(const Wedge& w, const Fan& f, int y, uint16_t* row) {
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
      walk(w, {fixed(px * f.c[m] + py * f.s[m]), fixed(v), f.du[m], odd ? f.dv[m] : -f.dv[m], x, to}, DITHER.d[y & 7], row);
      x = to;
    }
    if (below) k = (k ? k : f.n) - 1; else if (++k == f.n) k = 0;
  }
}

}  // namespace kaleido
