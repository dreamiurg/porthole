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
                   VIOLET_L = rgb(0x9a78dc), VIOLET_D = rgb(0x412477), STRAP = rgb(0xcbb8ee), STRAP_IN = rgb(0x9f83dc),
                   RED = rgb(0xd63a2c), RED_L = rgb(0xf27a62), RED_D = rgb(0x8f1f1a), GOLD = rgb(0xf6b81f),
                   GOLD_D = rgb(0xb67a08), GOLD_L = rgb(0xffe7a0), GHOST = rgb(0xe0d2ad), WOOD = rgb(0x7d5230),
                   WOOD_L = rgb(0xa5754a), WOOD_D = rgb(0x573517), HALO = rgb(0xfff3b8), GLOW = rgb(0xf4582a),
                   TRAIL_OLD = rgb(0x8fbfa9);   // the last run's, faded
constexpr int R_SLOT = 201, TILE_R = 32;                 // the slots' ring, a tile
constexpr int BX = 158, BY = 87, CELL = 33;              // the board's first square, px
constexpr canvas::Box BOARD_PX = {150, 79, 333, 262};    // the board with its frame and its shadow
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
void circling(int x, int y, int r, uint16_t c, uint16_t face) {   // a ring that is an arrow: again
  canvas::disc(x, y, r, c); canvas::disc(x, y, r - 5, face);
  box(x, y, {0, -r - 1, r / 2 + 4, -r + 11}, 0, face);
  tri(x, y, {r / 2 + 1, -r + 3, -4, -r - 7, -4, -r + 12}, 1, c);
}
void bracket(int x, int y, uint16_t c, uint16_t face) {   // ]: the loop reaches to here and no further
  box(x, y, {-11, -18, 12, 19}, 4, c);
  box(x, y, {-11, -10, 3, 11}, 0, face);
}
struct Enamel { uint16_t face, light, dark; };
constexpr Enamel TEAL_E = {TEAL, TEAL_L, TEAL_D}, AMBER_E = {AMBER, AMBER_L, AMBER_D};
Enamel enamel(uint8_t t) {
  if (t == FORWARD) return TEAL_E;
  return t == LEFT || t == RIGHT ? AMBER_E : Enamel{VIOLET, VIOLET_L, VIOLET_D};
}
void button(int x, int y, Enamel e, bool pressed) {   // a round enamel button, its light on top
  if (!pressed) canvas::disc(x, y + 4, TILE_R - 1, e.dark);
  canvas::disc(x, y + (pressed ? 3 : 0), TILE_R - 1, e.light);
  canvas::disc(x, y + (pressed ? 5 : 2), TILE_R - 3, e.face);
}
void tile(int x, int y, uint8_t t, bool pressed) {
  const Enamel e = enamel(t);
  button(x, y, e, pressed);
  if (pressed) y += 3;
  if (t == FORWARD) arrowUp(x, y, WHITE);
  else if (t == LEFT || t == RIGHT) bend(x, y, t == RIGHT ? 1 : -1, WHITE, e.face);
  else if (t == END) bracket(x, y, WHITE, e.face);
  else {
    circling(x, y + 1, 26, STRAP, e.face);
    char s[16];
    snprintf(s, sizeof s, "x%d", times(t));
    label(FONT26, s, x, y + 1, WHITE);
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
int bandEnd(const View& v, int i) {   // the last slot loop i repeats: its end's, or the last one open
  const int end = v.prog->closer(i);
  return end < v.prog->n ? seat(v.gaps, end) : LEVELS[v.level].slots - 1;
}
void straps(const View& v) {   // each loop's band, behind every slot it repeats, the empty ones too: a pocket to fill; one inside another is narrower
  const Program& p = *v.prog;
  for (int i = 0; i < p.n; i++) {
    if (!isLoop(p.t[i])) continue;
    int depth = 0;
    for (int k = 0; k < i; k++) depth += isLoop(p.t[k]) && p.closer(k) > i;
    strap(slotDeg(seat(v.gaps, i)), slotDeg(bandEnd(v, i)), depth ? 22 : 38, i == v.band ? HALO : depth ? STRAP_IN : STRAP);
  }
}
void cross(const View& v) {   // takes the loop tile out: its enamel, so it is that tile's and no verdict on the tap (red read as "wrong")
  const Cross& c = CROSS[v.cross];
  const int tx = SLOT[v.cross].x * 3, ty = SLOT[v.cross].y * 3, x = c.x * 3, y = c.y * 3;
  for (int i = TILE_R; i < 60; i += 4) canvas::disc(tx + (x - tx) * i / 60, ty + (y - ty) * i / 60, 9, VIOLET_D);   // a neck, tile to cross
  const bool p = v.in && ui::pressing(*v.in, c.hit);
  const int dy = p ? 3 : 0;
  if (!p) canvas::disc(x, y + 3, 28, VIOLET_D);
  canvas::disc(x, y + dy, 28, VIOLET_D); canvas::disc(x, y + dy, 24, WHITE);
  for (const int s : {-1, 1}) {
    const int q[8] = {x - 14, y + dy - s * 9, x - 9, y + dy - s * 14, x + 14, y + dy + s * 9, x + 9, y + dy + s * 14};
    canvas::poly(q, 4, VIOLET);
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
      if (i == v.lit) canvas::disc(x, y, TILE_R + 6, HALO);
      else if (i == v.glow) canvas::disc(x, y + 1, TILE_R + (v.bumped ? 7 : 5), v.bumped ? GLOW : HALO);
      else if (i == v.cross) canvas::disc(x, y + 1, TILE_R + 5, VIOLET_D);
      tile(x, y, v.prog->t[k], v.page == Page::Build && down(v, SLOT[i]));
    }
    if (keyOwed && i == par(v.level) - 1) keyMark(x, y);   // solved before, no key yet: on the last slot it allows
  }
}
constexpr int HAND_IN = 118, HAND_NECK = 138, HAND_TIP = 163;   // px from the middle
void needle(float deg, int in, int tip, int half, uint16_t c) {   // a stem and an arrowhead that points at a tile
  const float s = sinf(deg * RAD), k = -cosf(deg * RAD);
  auto X = [&](int r, int w) { return 240 + (int)lroundf(s * r - k * w); };
  auto Y = [&](int r, int w) { return 240 + (int)lroundf(k * r + s * w); };
  const int stem = half / 3, n = HAND_NECK - (tip - HAND_TIP);
  const int q[8] = {X(in, -stem), Y(in, -stem), X(n + 2, -stem), Y(n + 2, -stem), X(n + 2, stem), Y(n + 2, stem), X(in, stem), Y(in, stem)};
  canvas::poly(q, 4, c);
  const int t[6] = {X(tip, 0), Y(tip, 0), X(n, half), Y(n, half), X(n, -half), Y(n, -half)};
  canvas::poly(t, 3, c);
}
void hand(const View& v) {   // over the board's corners, which are in its way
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
    for (int k = 0; k <= 3; k++) canvas::disc(x + (i & 1 ? 0 : k * 11), y + (i & 1 ? k * 11 : 0), 2, c);
  }
}
void block(int x, int y) {
  canvas::roundBox({x + 1, y + 4, x + CELL - 1, y + CELL + 1}, 6, WOOD_D);
  canvas::roundBox({x + 1, y + 1, x + CELL - 1, y + CELL - 3}, 6, WOOD);
  canvas::roundBox({x + 5, y + 5, x + CELL - 5, y + CELL - 8}, 4, WOOD_L);
}
constexpr uint32_t POPPED_MS = DANCE_MS + 300;   // the card's star is out
int faceX(const View& v) { return earnsKey(*v.prog, v.level) ? 240 : 192; }
void rewards(const View& v) {   // the star, and the key or where it would be, with the tiles it takes
  const canvas::Box card = {BX + 3, BY + 3, BX + GRID * CELL - 3, BY + GRID * CELL - 3};
  canvas::roundBox(card, 16, PAPER);
  const float pop = v.winMs < POPPED_MS ? (float)(v.winMs - DANCE_MS) / (POPPED_MS - DANCE_MS) : 1;
  goldStar(203, 146, 40 * pop);
  for (int i = 0; i < WORLD_LEVELS; i++) {   // this world's levels, the solved ones gold: how many are left
    const int n = v.world * WORLD_LEVELS + i;
    const int x = 240 + (2 * i - WORLD_LEVELS + 1) * 9;
    if (hasBit(v.save->solved, n)) goldStar(x, 241, 8); else canvas::disc(x, 242, 5, GHOST);
  }
  const bool got = earnsKey(*v.prog, v.level);
  key(280, 146, 18, got ? GOLD_D : GHOST, PAPER);
  if (got) { key(280, 143, 18, GOLD, PAPER); return face(faceX(v), 210, 15, v.ms / 4 % 360); }
  char s[16];   // a key for a program of this many tiles
  snprintf(s, sizeof s, "%d", par(v.level));
  label(FONT38, s, 262, 208, INK);
  canvas::disc(293, 208, 16, HOLE_D); canvas::disc(293, 210, 13, HOLE);   // slots
  face(faceX(v), 210, 13, v.ms / 4 % 360);
}
void board(const View& v) {
  canvas::roundBox({151, 84, 330, 262}, 15, SHADE);
  canvas::roundBox({151, 80, 330, 259}, 15, FRAME);
  canvas::roundBox({155, 84, 326, 255}, 11, PAPER);
  if (v.page == Page::Win && v.winMs >= DANCE_MS) { rewards(v); return; }
  for (int i = 0; i < GRID * GRID; i++) {
    const int x = BX + i % GRID * CELL, y = BY + i / GRID * CELL;
    canvas::roundBox({x + 1, y + 1, x + CELL - 1, y + CELL - 1}, 6, SQUARE);
  }
  trail(v.trail, v.page == Page::Build ? TRAIL_OLD : TEAL_L);
  for (int i = 0; i < GRID * GRID; i++)
    if (v.board->block(i % GRID, i / GRID)) block(BX + i % GRID * CELL, BY + i / GRID * CELL);
  const int sx = BX + v.board->starX * CELL + CELL / 2, sy = BY + v.board->starY * CELL + CELL / 2;
  if (v.page == Page::Win) goldStar(sx, sy, 15 + 12.0f * v.winMs / DANCE_MS);   // behind the robot, growing
  else goldStar(sx, sy, 15);
  const float wind = v.page == Page::Build ? 0 : v.ms * 0.5f;
  robot(BX + (v.robot.x + 0.5f) * CELL, BY + (v.robot.y + 0.5f) * CELL, 13, v.robot.deg, wind);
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
constexpr int FF_X = 340, FF_Y = 228;   // on the board's edge, off its squares
void fastMark(const View& v) {   // two arrowheads: a tap makes it go faster; gold once it does
  canvas::disc(FF_X, FF_Y + 2, 17, v.fast ? GOLD_D : AMBER_D); canvas::disc(FF_X, FF_Y, 16, v.fast ? GOLD : AMBER);
  for (const int x : {-9, 1}) tri(FF_X + x, FF_Y, {10, 0, 0, -8, 0, 8}, 1, v.fast ? INK : WHITE);
}
constexpr canvas::Box COUNTER = {84, 192, 150, 288};   // beside the board, where no loop level's hand goes
void counter(const View& v) {   // the loop at work: this round, of how many
  canvas::roundBox(COUNTER, 16, VIOLET_D);
  canvas::roundBox({COUNTER.x0, COUNTER.y0, COUNTER.x1, COUNTER.y1 - 4}, 16, VIOLET);
  const int x = (COUNTER.x0 + COUNTER.x1) / 2;
  char s[16];
  snprintf(s, sizeof s, "%d", v.round);
  label(FONT38, s, x, 218, WHITE);
  snprintf(s, sizeof s, "OF %d", v.rounds);
  label(FONT26, s, x, 260, WHITE);
}
constexpr uint32_t RING_MS = 40;   // the ring moves this often: a repaint each
canvas::Box pointBox(int slot) { return {SLOT[slot].x * 3 - TILE_R, SLOT[slot].y * 3 - TILE_R, SLOT[slot].x * 3 + TILE_R, SLOT[slot].y * 3 + TILE_R}; }
void under(const View& v) {
  if (v.mark) fastMark(v);
  if (v.page == Page::Run) return go(v, "STOP", {RED_D, RED, INK}, STOP);
  if (v.page == Page::Win) {
    if (v.winMs < DANCE_MS) return;
    const bool p = down(v, AGAIN);
    button(AGAIN.x * 3, AGAIN.y * 3, AMBER_E, p);
    circling(AGAIN.x * 3, AGAIN.y * 3 + (p ? 3 : 0), 17, WHITE, AMBER);
    return go(v, "NEXT", TEAL_E);
  }
  const int to = tileAt(v.gaps, v.next);
  for (int i = 0; i < TRAY; i++) {
    if (!trayShown(v.level, i)) continue;
    const int x = TRAY_AT[i].x * 3, y = TRAY_AT[i].y * 3;
    if (!v.prog->takes(to, TRAY_TILE[i], LEVELS[v.level].slots)) {   // nowhere to put it: an outline
      canvas::disc(x, y, TILE_R - 2, SHADE); canvas::disc(x, y, TILE_R - 5, CREAM);
      if (TRAY_TILE[i] == END) bracket(x, y, SHADE, CREAM);
      continue;
    }
    if (v.nudge) canvas::disc(x, y + 1, TILE_R + 4, GOLD);
    tile(x, y, TRAY_TILE[i], down(v, TRAY_AT[i]));
  }
  go(v, "WIND UP", v.prog->n ? Enamel{INK, INK_L, rgb(0x1f110a)} : Enamel{rgb(0x8d7460), INK_L, rgb(0x6f5a48)});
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
  label(FONT38, v.world ? "AGAIN" : "STEPS", 240, 138, INK);
  if (solvedIn(*v.save, v.world) == WORLD_LEVELS) for (const int x : {-90, 90}) goldStar(240 + x, 138, 19);   // the whole world is done
  if (v.world > 0) turnPage(v, PREV, -1);
  if (nextPage(*v.save, v.world)) turnPage(v, NEXT_WORLD, 1);
  face(240, 244, 40, 0);
  tally(190, solvedIn(*v.save, v.world), false);
  tally(266, countIn(v.save->keys, v.world), true);
}

// ---- after the last level: every star and key round the rim, a world a side, and the robot in the middle
constexpr int END_Y = 212, END_S = 42;   // the robot's face
static_assert(N_WORLDS == 2, "the ending's rim has a side for each of two worlds");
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
    const float deg = 30 + i / WORLD_LEVELS * 165 + 135.0f / (WORLD_LEVELS - 1) * (i % WORLD_LEVELS);
    int x, y;
    at(deg, 209, &x, &y);
    if (hasBit(v.save->solved, i)) goldStar(x, y, 21); else canvas::disc(x, y, 12, HOLE_D);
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
  if (v.winMs >= POPPED_MS) return {{faceX(v) - 23, 180, faceX(v) + 24, 230}, (int)v.ms};
  if (v.winMs) return {canvas::NONE, 0};   // the whole board moves
  const int x = BX + (int)((v.robot.x + 0.5f) * CELL), y = BY + (int)((v.robot.y + 0.5f) * CELL);
  return {{x - 29, y - 29, x + 30, y + 30}, (int)mix(mix(0, v.robot), v.page == Page::Build ? 0 : v.ms)};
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
  for (int i = v.band; i <= bandEnd(v, v.band); i++) b = canvas::unite(b, {SLOT[i].x * 3 - M, SLOT[i].y * 3 - M, SLOT[i].x * 3 + M, SLOT[i].y * 3 + M});
  return b;
}
static int loopMovers(const View& v, canvas::Mover* out) {
  out[0] = {v.round ? COUNTER : canvas::NONE, v.round << 4 | v.rounds};
  out[1] = v.point >= 0 ? canvas::Mover{howto::ringBox(pointBox(v.point)), (int)(v.ms / RING_MS)} : canvas::Mover{canvas::NONE, 0};
  out[2] = {v.band >= 0 ? bandBox(v) : canvas::NONE, v.band};
  return 3;
}
int movers(const View& v, canvas::Mover* out) {
  if (v.card != Card::None) return 0;
  if (v.page == Page::Ending) { out[0] = {{182, END_Y - 90, 299, END_Y + 48}, (int)v.ms}; return 1; }
  if (v.page == Page::Map) return mapMovers(v, out);
  int n = 0;
  out[n++] = {BOARD_PX, (int)mix(mix(0, v.trail), v.winMs < POPPED_MS ? v.winMs : POPPED_MS)};
  out[n++] = robotMover(v);
  out[n++] = v.hand >= 0 ? canvas::Mover{handBox(v.hand), (int)mix(0, v.hand)} : canvas::Mover{canvas::NONE, 0};
  for (int i = 0; i < SLOTS; i++) {
    const int x = SLOT[i].x * 3, y = SLOT[i].y * 3, m = TILE_R + 7;
    const int state = (i == v.lit) | (i == v.glow) << 1 | v.bumped << 9 | (v.page == Page::Build && down(v, SLOT[i])) << 2;
    out[n++] = {{x - m, y - m, x + m + 1, y + m + 1}, state};
  }
  int pressed = v.nudge | (v.in && ui::pressing(*v.in, v.page == Page::Run ? STOP : GO)) << 1 | (v.winMs >= DANCE_MS) << 2;
  for (int i = 0; i < TRAY; i++) pressed |= (v.page == Page::Build && down(v, TRAY_AT[i])) << (3 + i);
  pressed |= (v.page == Page::Win && down(v, AGAIN)) << 8 | v.fast << 9 | v.mark << 10;
  out[n++] = {{64, 205, 416, 404}, pressed};
  return n + loopMovers(v, out + n);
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
    if (v.point >= 0) howto::ring(pointBox(v.point), WHITE, v.ms / RING_MS * RING_MS);
    if (v.cross >= 0) cross(v);
  }
  if (v.hand >= 0) hand(v);
  if (v.card != Card::None) card();
  ui::sign565(v.page != Page::Map, v.in && ui::pressingSign(*v.in));
}
}  // namespace windup::paint
