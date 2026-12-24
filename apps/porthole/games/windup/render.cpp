#include "render.h"
#include "utf8.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "crc32.h"
#include "font.h"
#include "generated/fonts.h"
#include "gfx565.h"
#include "howto.h"
#include "palette.h"

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; this draws every frame
#endif

namespace windup::paint {
namespace {
constexpr uint16_t rgb(uint32_t c) { return rgb888_to_565(c); }
constexpr uint16_t BRASS = rgb(0xdcae55), BRASS_L = rgb(0xf3d38c), BRASS_D = rgb(0xa87829), HOLE = rgb(0xbd8a38),
                   HOLE_D = rgb(0x8c611d), CREAM = rgb(0xf9edd3), PAPER = rgb(0xfffaee), SQUARE = rgb(0xeedfbd),
                   FRAME = rgb(0x9c6b33), SHADE = rgb(0xdccba3), INK = rgb(0x44291a), INK_L = rgb(0x6b4630),
                   WHITE = rgb(0xffffff), TEAL = rgb(0x17796e), TEAL_L = rgb(0x3fae9f), TEAL_D = rgb(0x0d4b45),
                   AMBER = rgb(0xc86f0c), AMBER_L = rgb(0xf0a23c), AMBER_D = rgb(0x7c4304), VIOLET = rgb(0x6d43b8),
                   VIOLET_L = rgb(0x9a78dc), VIOLET_D = rgb(0x412477), STRAP = rgb(0xcbb8ee),
                   RED = rgb(0xd63a2c), RED_L = rgb(0xf27a62), RED_D = rgb(0x8f1f1a), GOLD = rgb(0xf6b81f),
                   GOLD_D = rgb(0xb67a08), GOLD_L = rgb(0xffe7a0), GHOST = rgb(0xe0d2ad), WOOD = rgb(0x7d5230),
                   WOOD_L = rgb(0xa5754a), WOOD_D = rgb(0x573517), HALO = rgb(0xfff3b8), GLOW = rgb(0xf4582a),
                   BERRY = rgb(0xb22a68), BERRY_L = rgb(0xe0709f), BERRY_D = rgb(0x6b143c), ROSE = rgb(0xf0b9cd),
                   BLUE = rgb(0x2468c8), BLUE_L = rgb(0x74a8f0), BLUE_D = rgb(0x123a78),
                   IDLE = rgb(0x8d7460), IDLE_L = rgb(0xad9784), IDLE_D = rgb(0x6f5a48);   // nothing to do
constexpr int R_SLOT = 201, TILE_R = 32;                 // the slots' ring, a tile
constexpr int BX = 170, BY = 85, CELL = 28;              // the board's first square, px
constexpr canvas::Box BOARD_PX = {162, 77, 320, 237};    // the board with its frame and its shadow
constexpr float RAD = 0.0174533f;

canvas::Box px(const ui::Box& b) { return {b.x * 3, b.y * 3, (b.x + b.w) * 3, (b.y + b.h) * 3}; }
bool down(const View& v, Spot s) { return v.in && ui::pressing(*v.in, s.x, s.y, HIT); }
void label(const font::Font& f, const char* s, int cx, int cy, uint16_t c) {   // centred, in capitals ("x3" aside)
  font::text(f, s, cx - font::textWidth(f, s) / 2, cy - (f.lineHeight - f.baseLine) / 2 - 1, c);
}
void box(int cx, int cy, canvas::Box b, int r, uint16_t c) { canvas::roundBox({cx + b.x0, cy + b.y0, cx + b.x1, cy + b.y1}, r, c); }
void tri(int cx, int cy, const int (&p)[6], int flip, uint16_t c) {
  const int q[6] = {cx + flip * p[0], cy + p[1], cx + flip * p[2], cy + p[3], cx + flip * p[4], cy + p[5]};
  canvas::poly(q, 3, c);
}

void star(int cx, int cy, float r, uint16_t c) {   // five points: ten triangles from the centre
  int p[20];
  for (int i = 0; i < 10; i++) {
    const float a = i * 36 * RAD, k = i % 2 ? r * 0.5f : r;
    p[2 * i] = cx + (int)lroundf(sinf(a) * k); p[2 * i + 1] = cy - (int)lroundf(cosf(a) * k);
  }
  for (int i = 0; i < 10; i++) {
    const int j = (i + 1) % 10, t[6] = {cx, cy, p[2 * i], p[2 * i + 1], p[2 * j], p[2 * j + 1]};
    canvas::poly(t, 3, c);
  }
}
void goldStar(int cx, int cy, float r) { star(cx, cy + 2 + (int)(r / 12), r, GOLD_D); star(cx, cy, r, GOLD); star(cx, cy, r * 0.55f, GOLD_L); }
void key(int cx, int cy, int s, uint16_t c, uint16_t hole) {   // a wind-up key: two ears, a stem, two teeth; 4s tall
  canvas::disc(cx - s * 4 / 5, cy - s, s, c); canvas::disc(cx + s * 4 / 5, cy - s, s, c);
  canvas::disc(cx - s * 4 / 5, cy - s, s * 2 / 5, hole); canvas::disc(cx + s * 4 / 5, cy - s, s * 2 / 5, hole);
  const int w = s / 3 + 1;
  box(cx, cy, {-w, -s, w, 2 * s}, 0, c);
  box(cx, cy, {0, s, s, s + w}, 0, c); box(cx, cy, {0, 2 * s - w, s, 2 * s}, 0, c);
}
void padlock(int cx, int cy, int s, uint16_t c, uint16_t back) {
  canvas::disc(cx, cy - s / 3, s * 2 / 3, c); canvas::disc(cx, cy - s / 3, s / 3, back);
  box(cx, cy, {-s, -s / 6, s, s}, s / 4, c);
  canvas::disc(cx, cy + s * 2 / 5, s / 5 + 1, back);
}

// The robot from above, `s` px from its middle to its side, turned `deg`: eyes and a nose where it is going, the key on
// its back, thinner as it turns (wind, degrees).
void robot(float cx, float cy, float s, float deg, float wind) {
  const float a = deg * RAD, fx = sinf(a), fy = -cosf(a);
  auto X = [&](float u, float w) { return (int)lroundf(cx + fx * u * s - fy * w * s); };
  auto Y = [&](float u, float w) { return (int)lroundf(cy + fy * u * s + fx * w * s); };
  auto quad = [&](float u0, float u1, float w0, float w1, uint16_t c) {
    const int p[8] = {X(u0, w0), Y(u0, w0), X(u1, w0), Y(u1, w0), X(u1, w1), Y(u1, w1), X(u0, w1), Y(u0, w1)};
    canvas::poly(p, 4, c);
  };
  auto dot = [&](float u, float w, float r, uint16_t c) { canvas::disc(X(u, w), Y(u, w), (int)lroundf(r * s), c); };
  auto body = [&](float k, int dy, uint16_t c) {
    static const float C[8][2] = {{1, .55f}, {.6f, .95f}, {-.7f, .95f}, {-1, .65f}, {-1, -.65f}, {-.7f, -.95f}, {.6f, -.95f}, {1, -.55f}};
    int p[16];
    for (int i = 0; i < 8; i++) { p[2 * i] = X(C[i][0] * k, C[i][1] * k); p[2 * i + 1] = Y(C[i][0] * k, C[i][1] * k) + dy; }
    canvas::poly(p, 8, c);
  };
  body(1.05f, (int)(s * .25f), SHADE);
  const float ear = 0.2f + 0.4f * fabsf(cosf(wind * RAD));
  quad(-1.45f, -.9f, -.13f, .13f, GOLD_D);
  dot(-1.5f, ear * .7f, .3f, GOLD_D); dot(-1.5f, -ear * .7f, .3f, GOLD_D);
  quad(-.7f, .6f, -1.12f, 1.12f, INK);   // the wheels, either side
  const int nose[6] = {X(1.45f, 0), Y(1.45f, 0), X(.9f, .42f), Y(.9f, .42f), X(.9f, -.42f), Y(.9f, -.42f)};
  canvas::poly(nose, 3, INK);
  body(1, 0, RED_D); body(.88f, 0, RED);
  quad(-.72f, -.3f, -.5f, .5f, RED_L);   // the tin plate on its back
  for (const float w : {-.42f, .42f}) { dot(.3f, w, .36f, WHITE); dot(.42f, w, .18f, INK); }
}

// The same robot seen from the front, `s` px from the middle of its head to its side: the face on the map and the prize.
void face(int cx, int cy, int s, float wind) {
  auto part = [&](int x0, int y0, int x1, int y1, int r, uint16_t c) {   // in tenths of s
    canvas::roundBox({cx + x0 * s / 10, cy + y0 * s / 10, cx + x1 * s / 10, cy + y1 * s / 10}, r * s / 10, c);
  };
  const int ear = (int)(s * (0.2f + 0.35f * fabsf(cosf(wind * RAD))));
  part(-1, -15, 2, -8, 0, GOLD_D);
  canvas::disc(cx - ear, cy - s * 15 / 10, s * 35 / 100, GOLD_D); canvas::disc(cx + ear, cy - s * 15 / 10, s * 35 / 100, GOLD_D);
  part(-13, -4, 13, 4, 1, INK);
  part(-10, -10, 10, 11, 3, RED_D); part(-10, -10, 10, 9, 3, RED); part(-7, -9, 7, -7, 1, RED_L);
  for (const int x : {-4, 4}) {
    canvas::disc(cx + x * s / 10, cy - s * 2 / 10, s * 36 / 100, WHITE);
    canvas::disc(cx + x * s / 10, cy - s / 10, s * 18 / 100, INK);
  }
  part(-6, 3, 6, 7, 1, WHITE);   // a grin of tin teeth
  for (const int x : {-3, 0, 3}) box(cx + x * s / 10, cy, {0, s * 3 / 10, s / 12 + 1, s * 7 / 10}, 0, INK);
}

// ---- tiles
void arrowUp(int x, int y, uint16_t c) { tri(x, y, {0, -20, 17, 0, -17, 0}, 1, c); box(x, y, {-6, -2, 7, 19}, 3, c); }
void bend(int x, int y, int side, uint16_t c, uint16_t face) {   // up, then round to a side: turn, do not walk
  auto part = [&](int x0, int y0, int x1, int y1, int r, uint16_t col) {
    canvas::roundBox(side > 0 ? canvas::Box{x + x0, y + y0, x + x1, y + y1} : canvas::Box{x - x1, y + y0, x - x0, y + y1}, r, col);
  };
  part(-15, -13, 7, 19, 11, c);
  part(-4, -2, 8, 20, 4, face);
  tri(x, y, {5, -22, 21, -8, 5, 6}, side, c);
}
void circling(int x, int y, int r, uint16_t c, uint16_t face) {   // a ring that is an arrow, clockwise or (r below 0) back
  const int side = r > 0 ? 1 : -1;
  r *= side;
  canvas::disc(x, y, r, c); canvas::disc(x, y, r - 5, face);
  box(x, y, side > 0 ? canvas::Box{0, -r - 1, r / 2 + 4, -r + 11} : canvas::Box{-r / 2 - 4, -r - 1, 0, -r + 11}, 0, face);
  tri(x, y, {r / 2 + 1, -r + 3, -4, -r - 7, -4, -r + 12}, side, c);
}
void curl(int x, int y, uint16_t c, uint16_t face) {   // a hop back over one tile
  canvas::disc(x, y, 17, c); canvas::disc(x, y, 12, face);
  box(x, y, {-18, 0, 19, 19}, 0, face);
  box(x, y, {12, -1, 17, 5}, 0, c);
  tri(x, y, {-24, -2, -5, -2, -15, 9}, 1, c);
}
void leap(int x, int y, uint16_t c, uint16_t face) {   // an arrow over a block: up, and down on the far side
  canvas::disc(x - 2, y + 2, 18, c); canvas::disc(x - 2, y + 2, 12, face);
  box(x, y, {-22, 3, 20, 22}, 0, face);
  tri(x, y, {3, 0, 24, 0, 13, 14}, 1, c);
  box(x, y, {-9, 6, 5, 18}, 3, c);
}
struct Enamel { uint16_t face, light, dark; };
constexpr Enamel TEAL_E = {TEAL, TEAL_L, TEAL_D}, AMBER_E = {AMBER, AMBER_L, AMBER_D}, VIOLET_E = {VIOLET, VIOLET_L, VIOLET_D},
                 BERRY_E = {BERRY, BERRY_L, BERRY_D}, BLUE_E = {BLUE, BLUE_L, BLUE_D}, INK_E = {INK, INK_L, rgb(0x1f110a)}, IDLE_E = {IDLE, IDLE_L, IDLE_D};
Enamel enamel(uint8_t t) {
  if (t == FORWARD) return TEAL_E;
  if (t == JUMP) return BLUE_E;
  return t == LEFT || t == RIGHT ? AMBER_E : isAll(t) ? BERRY_E : VIOLET_E;
}
void button(int x, int y, Enamel e, bool pressed) {   // a round enamel button, its light on top
  if (!pressed) canvas::disc(x, y + 4, TILE_R - 1, e.dark);
  canvas::disc(x, y + (pressed ? 3 : 0), TILE_R - 1, e.light);
  canvas::disc(x, y + (pressed ? 5 : 2), TILE_R - 3, e.face);
}
void tile(int x, int y, uint8_t t, bool pressed, bool idle = false) {   // idle: a repeat with nothing before it
  const Enamel e = idle ? IDLE_E : enamel(t);
  button(x, y, e, pressed);
  if (pressed) y += 3;
  if (t == FORWARD) arrowUp(x, y, WHITE);
  else if (t == JUMP) leap(x, y, WHITE, e.face);
  else if (t == LEFT || t == RIGHT) bend(x, y, t == RIGHT ? 1 : -1, WHITE, e.face);
  else {
    const uint16_t arrow = idle ? BRASS_L : isAll(t) ? ROSE : STRAP;
    if (isAll(t)) circling(x, y + 1, -26, arrow, e.face); else curl(x, y - 6, arrow, e.face);
    char s[16];
    snprintf(s, sizeof s, "x%d", times(t));
    label(FONT26, s, x, isAll(t) ? y + 1 : y + 12, WHITE);
  }
}

// ---- the brass ring
void at(float deg, float r, int* x, int* y) { *x = 240 + (int)lroundf(sinf(deg * RAD) * r); *y = 240 - (int)lroundf(cosf(deg * RAD) * r); }
void ground() {
  const canvas::Box& c = canvas::clipBox();
  for (int y = c.y0; y < c.y1; y++) canvas::span(y, 0, 480, HOLE_D);
  canvas::disc(240, 240, 237, BRASS_D); canvas::disc(240, 240, 233, BRASS_L); canvas::disc(240, 240, 230, BRASS);
  canvas::disc(240, 240, 164, BRASS_D); canvas::disc(240, 240, 161, SHADE); canvas::disc(240, 242, 158, CREAM);
}
void strap(float from, float to, int half, uint16_t c) {   // a band along the ring, its ends round
  int p[8];
  for (const float end : {from, to}) { at(end, R_SLOT, &p[0], &p[1]); canvas::disc(p[0], p[1], half, c); }
  for (float a = from; a < to; a += 6) {
    const float b = a + 6 < to ? a + 6 : to;
    at(a, R_SLOT - half, &p[0], &p[1]); at(a, R_SLOT + half, &p[2], &p[3]);
    at(b, R_SLOT + half, &p[4], &p[5]); at(b, R_SLOT - half, &p[6], &p[7]);
    canvas::poly(p, 4, c);
  }
}
void straps(const View& v) {   // each repeat's band, behind the tiles it repeats and itself, an outer one first and wider
  const Program& p = *v.prog;
  for (int i = p.n; i--;) {
    if (p.from(i) < 0) continue;
    const bool inner = p.within(p.from(i), i + 1) >= 0;
    strap(slotDeg(seat(v.gaps, p.from(i))), slotDeg(seat(v.gaps, i)), inner ? 24 : 38, i == v.band ? HALO : isAll(p.t[i]) ? ROSE : STRAP);
  }
}
Enamel crossed(const View& v) { return enamel(v.prog->t[tileAt(v.gaps, v.cross)]); }
void cross(const View& v) {   // takes the repeat tile out: its enamel, so it is that tile's and no verdict on the tap (red read as "wrong")
  const Cross& c = CROSS[v.cross];
  const Enamel e = crossed(v);
  const int tx = SLOT[v.cross].x * 3, ty = SLOT[v.cross].y * 3, x = c.x * 3, y = c.y * 3;
  for (int i = TILE_R; i < 60; i += 4) canvas::disc(tx + (x - tx) * i / 60, ty + (y - ty) * i / 60, 9, e.dark);   // a neck, tile to cross
  const bool p = v.in && ui::pressing(*v.in, c.hit);
  const int dy = p ? 3 : 0;
  if (!p) canvas::disc(x, y + 3, 28, e.dark);
  canvas::disc(x, y + dy, 28, e.dark); canvas::disc(x, y + dy, 24, WHITE);
  for (const int s : {-1, 1}) {
    const int q[8] = {x - 14, y + dy - s * 9, x - 9, y + dy - s * 14, x + 14, y + dy + s * 9, x + 9, y + dy + s * 14};
    canvas::poly(q, 4, e.face);
  }
}
void hole(int x, int y, bool next) {   // next: where the next tile drops
  canvas::disc(x, y, TILE_R - 1, next ? WHITE : HOLE_D);
  canvas::disc(x, y + (next ? 0 : 2), TILE_R - (next ? 5 : 3), HOLE);
}
void keyMark(int x, int y) {   // on a tile's inner edge
  const int kx = x + (240 - x) * 24 / R_SLOT, ky = y + (240 - y) * 24 / R_SLOT;
  canvas::disc(kx, ky, 14, GOLD_L); key(kx, ky - 1, 5, GOLD_D, GOLD_L);
}
void halo(const View& v, int i, int x, int y) {   // behind a tile: at work, where the robot stands, or its cross is up
  if (i == v.lit) canvas::disc(x, y, TILE_R + 6, HALO);
  else if (i == v.glow) canvas::disc(x, y + 1, TILE_R + (v.bumped ? 6 : 5), v.bumped ? GLOW : HALO);
  else if (i == v.cross) canvas::disc(x, y + 1, TILE_R + 5, crossed(v).dark);
}
void slots(const View& v) {
  const int open = LEVELS[v.level].slots;
  const bool keyOwed = hasBit(v.save->solved, v.level) && !hasBit(v.save->keys, v.level);
  for (int i = 0; i < SLOTS; i++) {
    const int x = SLOT[i].x * 3, y = SLOT[i].y * 3;
    if (i >= open) { canvas::disc(x, y + 1, 11, BRASS_D); canvas::disc(x, y - 1, 9, BRASS_L); continue; }
    const int k = tileAt(v.gaps, i);
    if (k >= v.prog->n || gapAt(v.gaps, i)) {
      hole(x, y, v.page == Page::Build && i == v.next);
    } else {
      halo(v, i, x, y);
      const uint8_t t = v.prog->t[k];
      tile(x, y, t, v.page == Page::Build && down(v, SLOT[i]), isRepeat(t) && v.prog->from(k) < 0);
    }
    if (keyOwed && i == par(v.level) - 1) keyMark(x, y);   // solved before, no key yet: on the last slot it allows
  }
}
constexpr int HAND_IN = 118, HAND_NECK = 138, HAND_TIP = 163;   // px from the middle
struct Ray {   // points r px out from the middle at an angle, w to its side
  float s, k;
  explicit Ray(float deg) : s(sinf(deg * RAD)), k(-cosf(deg * RAD)) {}
  int x(int r, int w) const { return 240 + (int)lroundf(s * r - k * w); }
  int y(int r, int w) const { return 240 + (int)lroundf(k * r + s * w); }
};
void head(float deg, int base, int tip, int half, uint16_t c) {
  const Ray a(deg);
  const int t[6] = {a.x(tip, 0), a.y(tip, 0), a.x(base, half), a.y(base, half), a.x(base, -half), a.y(base, -half)};
  canvas::poly(t, 3, c);
}
void needle(float deg, int in, int tip, int half, uint16_t c) {   // a stem and an arrowhead that points at a tile
  const Ray a(deg);
  const int stem = half / 3, n = HAND_NECK - (tip - HAND_TIP);
  const int q[8] = {a.x(in, -stem), a.y(in, -stem), a.x(n + 2, -stem), a.y(n + 2, -stem), a.x(n + 2, stem), a.y(n + 2, stem), a.x(in, stem), a.y(in, stem)};
  canvas::poly(q, 4, c);
  head(deg, n, tip, half, c);
}
void hand(const View& v) {   // over the board's corners, which are in its way
  if (v.page == Page::Build) {   // a head alone, at the tile's edge: clear of the buttons' words
    head(v.hand, 150, 173, 15, PAPER);
    return head(v.hand, 153, 168, 10, INK);
  }
  needle(v.hand, HAND_IN - 3, HAND_TIP + 5, 21, PAPER);
  needle(v.hand, HAND_IN, HAND_TIP, 15, INK);
}
canvas::Box handBox(float deg) {
  const int x = 240 + (int)(sinf(deg * RAD) * 142), y = 240 - (int)(cosf(deg * RAD) * 142);
  return {x - 36, y - 36, x + 37, y + 37};
}

// ---- the board
void trail(uint64_t edges, uint16_t c) {
  for (int i = 0; i < GRID * GRID * 2; i++) {
    if (!(edges >> i & 1)) continue;
    const int x = BX + i / 2 % GRID * CELL + CELL / 2, y = BY + i / 2 / GRID * CELL + CELL / 2;
    for (int k = 0; k <= 3; k++) canvas::disc(x + (i & 1 ? 0 : k * CELL / 3), y + (i & 1 ? k * CELL / 3 : 0), 2, c);
  }
}
int lift(float f) { return (int)lroundf(64 * f * (1 - f)); }   // px off the ground, f of the way through a jump
void hops(uint64_t jumps) {   // each an arc of dots over what it cleared
  for (int i = 0; i < GRID * GRID * 2; i++) {
    if (!(jumps >> i & 1)) continue;
    const int x = BX + i / 2 % GRID * CELL + CELL / 2, y = BY + i / 2 / GRID * CELL + CELL / 2;
    for (int k = 0; k <= 8; k++) {
      const int along = k * CELL / 4, off = lift(k / 8.0f);
      canvas::disc(i & 1 ? x - off : x + along, i & 1 ? y + along : y - off, 2, BLUE);
    }
  }
}
void block(int x, int y) {
  canvas::roundBox({x + 1, y + 4, x + CELL - 1, y + CELL + 1}, 6, WOOD_D);
  canvas::roundBox({x + 1, y + 1, x + CELL - 1, y + CELL - 3}, 6, WOOD);
  canvas::roundBox({x + 5, y + 5, x + CELL - 5, y + CELL - 8}, 4, WOOD_L);
}
constexpr uint32_t POPPED_MS = DANCE_MS + 300;   // the card's star is out
int faceX(const View& v) { return earnsKey(*v.prog, v.level) ? 240 : 200; }
constexpr int FACE_Y = 188;
void rewards(const View& v) {   // the star, and the key or where it would be, with the tiles it takes
  const canvas::Box card = {BX + 3, BY + 3, BX + GRID * CELL - 3, BY + GRID * CELL - 3};
  canvas::roundBox(card, 16, PAPER);
  const float pop = v.winMs < POPPED_MS ? (float)(v.winMs - DANCE_MS) / (POPPED_MS - DANCE_MS) : 1;
  goldStar(208, 137, 34 * pop);
  for (int i = 0; i < WORLD_LEVELS; i++) {   // this world's levels, the solved ones gold: how many are left
    const int n = v.world * WORLD_LEVELS + i;
    const int x = 240 + (2 * i - WORLD_LEVELS + 1) * 8;
    if (hasBit(v.save->solved, n)) goldStar(x, 211, 7); else canvas::disc(x, 212, 4, GHOST);
  }
  const bool got = earnsKey(*v.prog, v.level);
  key(276, 137, 16, got ? GOLD_D : GHOST, PAPER);
  if (got) { key(276, 134, 16, GOLD, PAPER); return face(faceX(v), FACE_Y, 12, v.ms / 4 % 360); }
  char s[16];   // a key for a program of this many tiles
  snprintf(s, sizeof s, "%d", par(v.level));
  label(FONT38, s, 256, FACE_Y, INK);
  canvas::disc(285, FACE_Y, 14, HOLE_D); canvas::disc(285, FACE_Y + 2, 11, HOLE);   // slots
  face(faceX(v), FACE_Y, 12, v.ms / 4 % 360);
}
constexpr int LEAP_PX = 20;   // how far up the robot is drawn at the top of a jump
void board(const View& v) {
  constexpr int IN = GRID * CELL;
  canvas::roundBox({BX - 7, BY - 3, BX + IN + 7, BY + IN + 10}, 15, SHADE);
  canvas::roundBox({BX - 7, BY - 7, BX + IN + 7, BY + IN + 7}, 15, FRAME);
  canvas::roundBox({BX - 3, BY - 3, BX + IN + 3, BY + IN + 3}, 11, PAPER);
  if (v.page == Page::Win && v.winMs >= DANCE_MS) { rewards(v); return; }
  for (int i = 0; i < GRID * GRID; i++) {
    const int x = BX + i % GRID * CELL, y = BY + i / GRID * CELL;
    canvas::roundBox({x + 1, y + 1, x + CELL - 1, y + CELL - 1}, 6, SQUARE);
  }
  trail(v.trail, TEAL_L);
  for (int i = 0; i < GRID * GRID; i++)
    if (v.board->block(i % GRID, i / GRID)) block(BX + i % GRID * CELL, BY + i / GRID * CELL);
  hops(v.hops);
  const int sx = BX + v.board->starX * CELL + CELL / 2, sy = BY + v.board->starY * CELL + CELL / 2;
  if (v.page == Page::Win) goldStar(sx, sy, 13 + 11.0f * v.winMs / DANCE_MS);   // behind the robot, growing
  else goldStar(sx, sy, 13);
  const float wind = v.moving ? v.ms * 0.5f : 0;
  const float x = BX + (v.robot.x + 0.5f) * CELL, y = BY + (v.robot.y + 0.5f) * CELL, up = v.robot.up;
  if (up > 0) canvas::disc((int)(x + 15 * up), (int)(y + 3 + 5 * up), (int)(12 - 3 * up), WOOD_D);   // its shadow stays on the ground, clear of it
  robot(x, y - LEAP_PX * up, 11 * (1 + 0.35f * up), v.robot.deg, wind);
}

// ---- under the board: the tray and the button
void go(const View& v, const char* words, Enamel e, const ui::Box& at = GO) {
  const canvas::Box b = px(at);
  const bool p = v.in && ui::pressing(*v.in, at);
  const int dy = p ? 4 : 0;
  if (!p) canvas::roundBox({b.x0, b.y0 + 5, b.x1, b.y1}, 28, e.dark);
  canvas::roundBox({b.x0, b.y0 + dy, b.x1, b.y1 - 5 + dy}, 28, e.face);
  label(FONT26, words, (b.x0 + b.x1) / 2, (b.y0 + b.y1 - 5) / 2 + dy, WHITE);
}
constexpr int FF_X = 328, FF_Y = 196;   // on the board's edge, off its squares
void fastMark(const View& v) {   // two arrowheads: a tap makes it go faster; gold once it does
  canvas::disc(FF_X, FF_Y + 2, 17, v.fast ? GOLD_D : AMBER_D); canvas::disc(FF_X, FF_Y, 16, v.fast ? GOLD : AMBER);
  for (const int x : {-9, 1}) tri(FF_X + x, FF_Y, {10, 0, 0, -8, 0, 8}, 1, v.fast ? INK : WHITE);
}
constexpr canvas::Box COUNTER = {92, 120, 158, 200}, COUNTER_UP = {90, 58, 156, 138};   // beside the board, where no hand goes on a level with repeats, over the tray; higher where a jump tile is
const canvas::Box& counterBox(const View& v) { return taught(v.level, JUMP) ? COUNTER_UP : COUNTER; }
void counter(const View& v) {   // the repeat at work: this time round, of how many, in its tile's enamel
  const uint8_t t = v.prog->t[v.loop];
  const Enamel e = enamel(t);
  const canvas::Box& b = counterBox(v);
  canvas::roundBox(b, 16, e.dark);
  canvas::roundBox({b.x0, b.y0, b.x1, b.y1 - 4}, 16, e.face);
  const int x = (b.x0 + b.x1) / 2;
  char s[16];
  snprintf(s, sizeof s, "%d", v.round);
  label(FONT38, s, x, b.y0 + 24, WHITE);
  snprintf(s, sizeof s, "OF %d", times(t));
  label(FONT26, s, x, b.y0 + 57, WHITE);
}
void under(const View& v) {
  if (v.mark) fastMark(v);
  if (v.page == Page::Run) return go(v, "STOP", {RED_D, RED, INK}, STOP);
  if (v.page == Page::Win) {
    if (v.winMs < DANCE_MS) return;
    const bool p = down(v, AGAIN);
    button(AGAIN.x * 3, AGAIN.y * 3, AMBER_E, p);
    circling(AGAIN.x * 3, AGAIN.y * 3 + (p ? 3 : 0), 17, WHITE, AMBER);
    return go(v, "NEXT", TEAL_E, NEXT);
  }
  const bool full = v.prog->n >= LEVELS[v.level].slots;
  for (int i = 0; i < TRAY; i++) {
    if (!trayShown(v.level, i)) continue;
    const int x = TRAY_AT[i].x * 3, y = TRAY_AT[i].y * 3;
    if (full) {   // nowhere to put it: an outline
      canvas::disc(x, y, TILE_R - 2, SHADE); canvas::disc(x, y, TILE_R - 5, CREAM);
      continue;
    }
    if (v.nudge) canvas::disc(x, y + 1, TILE_R + 4, GOLD);
    tile(x, y, TRAY_TILE[i], down(v, TRAY_AT[i]));
  }
  const Enamel e = v.prog->n ? INK_E : IDLE_E;
  go(v, "WIND UP", e);
  go(v, "STEP", v.askStep ? TEAL_E : e, STEP);
  if (v.reset) go(v, "RESET", v.nudge && full ? TEAL_E : INK_E, RESET);
}

// ---- the level map
int breath(uint32_t ms) { return (int)(ms / 120 % 6); }   // the next level's halo
int wiggle(uint32_t ms) { return ms < WIGGLE_MS ? (int)lroundf(6 * sinf(ms * 0.04f) * (1 - (float)ms / WIGGLE_MS)) : 0; }   // a locked one, tapped
void badge(const View& v, int i) {
  const int n = v.world * WORLD_LEVELS + i, x = BADGE[i].x * 3, y = BADGE[i].y * 3;
  if (!levelOpen(*v.save, n)) {
    const int lx = x + (n == v.locked ? wiggle(v.lockedMs) : 0);
    canvas::disc(lx, y, TILE_R - 1, HOLE_D); canvas::disc(lx, y + 2, TILE_R - 3, HOLE);
    padlock(lx, y - 1, 13, BRASS_L, HOLE);
    return;
  }
  const bool done = hasBit(v.save->solved, n), p = down(v, BADGE[i]);
  if (!done) canvas::disc(x, y + 1, TILE_R + 3 + abs(3 - breath(v.ms)), v.locked >= 0 ? WHITE : HALO);
  button(x, y, done ? Enamel{GOLD_L, WHITE, GOLD_D} : TEAL_E, p);
  char s[16];
  snprintf(s, sizeof s, "%d", n + 1);
  const int dy = p ? 3 : 0;
  if (!done) return label(FONT38, s, x, y + 1 + dy, WHITE);
  label(FONT26, s, x, y - 11 + dy, INK);
  goldStar(x - 11, y + 13 + dy, 11);
  key(x + 12, y + 12 + dy, 5, hasBit(v.save->keys, n) ? GOLD_D : GHOST, GOLD_L);
}
void turnPage(const View& v, Spot s, int side) {
  const int x = s.x * 3, y = s.y * 3;
  const bool p = down(v, s);
  button(x, y, AMBER_E, p);
  tri(x, y + (p ? 3 : 0), {15, 0, -8, -16, -8, 16}, side, WHITE);
}
void tally(int x, int count, bool isKey) {
  char s[16];
  snprintf(s, sizeof s, "%d", count);
  if (isKey) key(x, 338, 7, GOLD_D, CREAM); else goldStar(x, 340, 15);
  font::text(FONT26, s, x + 22, 328, INK);
}
void map(const View& v) {
  for (int i = 0; i < WORLD_LEVELS; i++) badge(v, i);
  static const char* const NAMES[N_WORLDS] = {"STEPS", "AGAIN", "JUMPS"};
  label(FONT38, NAMES[v.world], 240, 138, INK);
  if (solvedIn(*v.save, v.world) == WORLD_LEVELS) for (const int x : {-90, 90}) goldStar(240 + x, 138, 19);   // the whole world is done
  if (v.world > 0) turnPage(v, PREV, -1);
  if (nextPage(*v.save, v.world)) turnPage(v, NEXT_WORLD, 1);
  face(240, 244, 40, 0);
  tally(190, solvedIn(*v.save, v.world), false);
  tally(266, countIn(v.save->keys, v.world), true);
}

// ---- after the last level: every star and key round the rim, world by world, and the robot in the middle
constexpr int END_Y = 212, END_S = 42;   // the robot's face
static_assert(N_WORLDS == 3, "the ending's rim has a third for each of three worlds");
int hop(uint32_t ms) { const float a = sinf(ms % 628 * 0.005f); return (int)(a * a * 12); }
void total(int x, const uint8_t* bits, bool isKey) {   // earned, out of every level
  int n = 0;
  for (int w = 0; w < N_WORLDS; w++) n += countIn(bits, w);
  char s[16];
  snprintf(s, sizeof s, "%d/%d", n, N_LEVELS);
  if (isKey) key(x, 295, 8, GOLD_D, CREAM); else goldStar(x, 297, 17);
  font::text(FONT26, s, x + 22, 285, INK);
}
void ending(const View& v) {
  for (int i = 0; i < N_LEVELS; i++) {
    const float deg = 30 + i / WORLD_LEVELS * 108 + 12 * (i % WORLD_LEVELS);
    int x, y;
    at(deg, 209, &x, &y);
    if (hasBit(v.save->solved, i)) goldStar(x, y, 20); else canvas::disc(x, y, 12, HOLE_D);
    at(deg, 179, &x, &y);
    canvas::disc(x, y, 13, GOLD_L); key(x, y - 1, 5, hasBit(v.save->keys, i) ? GOLD_D : GHOST, GOLD_L);   // as on the map
  }
  face(240, END_Y - hop(v.ms), END_S, v.ms / 4 % 360);
  total(148, v.save->solved, false);
  total(262, v.save->keys, true);
  label(FONT38, "MORE SOON", 240, 343, INK);
}

// ---- the cards
void cardText(const char* s, int cx, int y, uint16_t c, bool big) {
  char up[40];
  utf8::copy(up, sizeof up, s);
  utf8::upper(up);
  const font::Font& f = big ? FONT38 : FONT26;
  font::text(f, up, cx - font::textWidth(f, up) / 2, y, c);
}
void card() {
  static const howto::Look LOOK = {WHITE, GOLD, BRASS_D, BRASS, CREAM, rgb(0xe8b48c), INK, cardText};
  howto::Card c;
  c.begin(howto::TAP, true);
  howto::draw(c, {"Tap an arrow", "Then wind up", howto::TAP}, LOOK);
}
template <class T> uint32_t mix(uint32_t h, const T& t) { return h * 31 + os::crc32(&t, sizeof t); }
}  // namespace

static canvas::Mover robotMover(const View& v) {   // on the board, then on the prize card; the key on it turns all the time
  if (v.winMs >= POPPED_MS) return {{faceX(v) - 20, 163, faceX(v) + 21, 204}, (int)v.ms};
  if (v.winMs) return {canvas::NONE, 0};   // the whole board moves
  const int x = BX + (int)((v.robot.x + 0.5f) * CELL), y = BY + (int)((v.robot.y + 0.5f) * CELL);
  const int up = (int)ceilf(LEAP_PX * v.robot.up), m = 29 + (int)ceilf(8 * v.robot.up);
  return {{x - m, y - m - up, x + m + 1, y + m + 1}, (int)mix(mix(0, v.robot), v.moving ? v.ms : 0)};
}
static canvas::Box badgeBox(int level) {
  const Spot s = BADGE[level % WORLD_LEVELS];
  const int m = TILE_R + 7;
  return {s.x * 3 - m, s.y * 3 - m, s.x * 3 + m + 1, s.y * 3 + m + 1};
}
static int mapMovers(const View& v, canvas::Mover* out) {   // the locked level tapped, and the level to play next, which breathes
  int n = 0;
  if (v.locked >= 0) out[n++] = {badgeBox(v.locked), wiggle(v.lockedMs)};
  const int todo = toSolve(*v.save, v.world);
  if (todo >= 0) out[n++] = {badgeBox(todo), breath(v.ms)};
  return n;
}
static canvas::Box bandBox(const View& v) {
  constexpr int M = 50;   // half the band, and its bend between two slots
  canvas::Box b = canvas::NONE;
  for (int i = seat(v.gaps, v.prog->from(v.band)); i <= seat(v.gaps, v.band); i++) b = canvas::unite(b, {SLOT[i].x * 3 - M, SLOT[i].y * 3 - M, SLOT[i].x * 3 + M, SLOT[i].y * 3 + M});
  return b;
}
static int repeatMovers(const View& v, canvas::Mover* out) {
  out[0] = {v.round ? counterBox(v) : canvas::NONE, v.round << 4 | v.loop};
  out[1] = {v.band >= 0 ? bandBox(v) : canvas::NONE, v.band};
  return 2;
}
static canvas::Mover slotMover(const View& v, int i) {
  const int x = SLOT[i].x * 3, y = SLOT[i].y * 3, m = TILE_R + 7;
  const int state = (i == v.lit) | (i == v.glow) << 1 | (i == v.glow && v.bumped) << 9 | (v.page == Page::Build && down(v, SLOT[i])) << 2;
  return {{x - m, y - m, x + m + 1, y + m + 1}, state};
}
static canvas::Mover underMover(const View& v) {   // the tray and the buttons
  const bool build = v.page == Page::Build;
  int pressed = v.nudge | (v.in && ui::pressing(*v.in, v.page == Page::Run ? STOP : v.page == Page::Win ? NEXT : GO)) << 1 | (v.winMs >= DANCE_MS) << 2;
  for (int i = 0; i < TRAY; i++) pressed |= (build && down(v, TRAY_AT[i])) << (3 + i);
  pressed |= (v.page == Page::Win && down(v, AGAIN)) << 9 | v.fast << 10 | v.mark << 11;
  return {{64, 136, 416, 404}, pressed};
}
static canvas::Mover stepMover(const View& v) {   // by itself: it glows on and off
  if (v.page != Page::Build) return {canvas::NONE, 0};
  return {px(STEP), v.askStep | (v.in && ui::pressing(*v.in, STEP)) << 1};
}
static canvas::Mover resetMover(const View& v) {
  if (!v.reset) return {canvas::NONE, 0};
  return {px(RESET), (v.in && ui::pressing(*v.in, RESET)) | v.nudge << 1};
}
int movers(const View& v, canvas::Mover* out) {
  if (v.card != Card::None) return 0;
  if (v.page == Page::Ending) { out[0] = {{182, END_Y - 90, 299, END_Y + 48}, (int)v.ms}; return 1; }
  if (v.page == Page::Map) return mapMovers(v, out);
  int n = 0;
  out[n++] = {BOARD_PX, (int)mix(mix(mix(0, v.trail), v.hops), v.winMs < POPPED_MS ? v.winMs : POPPED_MS)};
  out[n++] = robotMover(v);
  out[n++] = v.hand >= 0 ? canvas::Mover{handBox(v.hand), (int)mix(0, v.hand)} : canvas::Mover{canvas::NONE, 0};
  for (int i = 0; i < SLOTS; i++) out[n++] = slotMover(v, i);
  out[n++] = underMover(v);
  out[n++] = stepMover(v);
  out[n++] = resetMover(v);
  return n + repeatMovers(v, out + n);
}
uint32_t look(const View& v) {
  uint32_t k = mix(mix(mix(0, v.page), v.card), v.level);
  k = mix(k, v.in && ui::pressingSign(*v.in));
  if (v.page == Page::Ending) return k;
  if (v.page != Page::Map) return mix(mix(mix(mix(mix(mix(k, v.prog->n), v.prog->t), v.gaps), v.next), v.cross), v.cross >= 0 && v.in && ui::pressing(*v.in, CROSS[v.cross].hit));
  k = mix(mix(mix(mix(k, v.world), v.save->solved), v.save->keys), v.locked);
  for (int i = 0; i < WORLD_LEVELS; i++) k = mix(k, down(v, BADGE[i]));
  return mix(mix(k, down(v, PREV)), down(v, NEXT_WORLD));
}
void draw(const View& v) {
  ground();
  if (v.page == Page::Map) map(v);
  else if (v.page == Page::Ending) ending(v);
  else {
    straps(v);
    slots(v);
    board(v);
    if (v.round) counter(v);
    if (v.card == Card::None) under(v);   // the card's words stand where the tray does
    if (v.cross >= 0) cross(v);
  }
  if (v.hand >= 0) hand(v);
  if (v.card != Card::None) card();
  ui::sign565(v.page != Page::Map, v.in && ui::pressingSign(*v.in));
}
}  // namespace windup::paint
