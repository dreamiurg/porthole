#include "render.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "canvas.h"
#include "gfx565.h"
#include "input.h"
#include "launcher_icon.h"
#include "palette.h"
#include "ui.h"

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; this draws every frame
#endif
namespace rimshot::paint {
namespace {
// The concept's palette: aubergine night, cream ink, five warm brick hues in three shades, gold.
enum Col : uint8_t { BLACK, BG, BG2, RING, INK, DIM, PADDLE_D, WHITE, BRICKS, GOLD = BRICKS + 15, COLS = GOLD + 3 };
constexpr uint32_t HEX[COLS] = {
    0x000000, 0x1a1226, 0x140e1e, 0x2c2140, 0xfff1d6, 0x9a86b8, 0xc9a97c, 0xffffff,
    0xe8483c, 0xff8a70, 0x9c2630, 0xf58c28, 0xffc070, 0xa8541a, 0x46bea8, 0x8ae8d0, 0x247868,
    0x5a7ce6, 0x9ab4ff, 0x33449a, 0xd65ca8, 0xff9ad6, 0x8a2e6a, 0xfac846, 0xfff3a8, 0xb07a1c};
struct Palette { uint16_t c[COLS]; constexpr Palette() : c() { for (int i = 0; i < COLS; i++) c[i] = rgb888_to_565(HEX[i]); } };
constexpr Palette PAL;
uint8_t shade(bool gold, uint8_t col, int s) { return (uint8_t)(gold ? GOLD + s : BRICKS + col * 3 + s); }   // s: 0 base, 1 light, 2 dark

// The concept's 3x5 font, rows top to bottom, three bits each.
struct Glyph { char c; uint16_t bits; };
constexpr uint16_t g(const char* s) { uint16_t b = 0; for (int i = 0; i < 15; i++) b = (uint16_t)(b << 1 | (s[i] == '1')); return b; }
constexpr Glyph FONT[] = {
    {'0', g("111101101101111")}, {'1', g("010110010010111")}, {'2', g("111001111100111")}, {'3', g("111001111001111")},
    {'4', g("101101111001001")}, {'5', g("111100111001111")}, {'6', g("111100111101111")}, {'7', g("111001010010010")},
    {'8', g("111101111101111")}, {'9', g("111101111001111")}, {'A', g("010101111101101")}, {'B', g("110101110101110")},
    {'C', g("111100100100111")}, {'D', g("110101101101110")}, {'E', g("111100110100111")}, {'F', g("111100110100100")}, {'G', g("111100101101111")},
    {'H', g("101101111101101")}, {'I', g("111010010010111")}, {'K', g("101110100110101")}, {'L', g("100100100100111")},
    {'M', g("101111111101101")}, {'N', g("110101101101101")}, {'O', g("111101101101111")}, {'P', g("111101111100100")},
    {'R', g("110101110101101")}, {'S', g("111100111001111")}, {'T', g("111010010010010")}, {'U', g("101101101101111")},
    {'V', g("101101101101010")}, {'W', g("101101111111101")}, {'X', g("101101010101101")}, {'Y', g("101101010010010")},
    {'+', g("000010111010000")}, {',', g("000000000010100")}, {'!', g("010010010000010")}, {'.', g("000000000000010")},
    {':', g("000010000010000")}, {' ', 0}};
uint16_t glyph(char c) { for (const Glyph& f : FONT) if (f.c == c) return f.bits; return 0; }
int textWidth(const char* s, int sc) { return (int)strlen(s) * 4 * sc - sc; }
void text(const char* s, int x, int y, int sc, uint8_t col) {   // centred on x
  const int w = textWidth(s, sc);
  x -= w / 2;
  const int logged = gfx::textLogCount;
  gfx::logText(x, y, w, 5 * sc, col);
  if (gfx::textLogCount > logged) {   // the audit reads the shared palette: give it Rimshot's own colors
    gfx::TextBox& e = gfx::textLog[logged];
    e = {e.x, e.y, e.w, e.h, gfx565::rgb888(PAL.c[col]), gfx565::rgb888(PAL.c[e.bg]), true};
  }
  for (int i = 0; s[i]; i++) {
    const uint16_t b = glyph(s[i]);
    for (int p = 0; p < 15; p++) if (b >> (14 - p) & 1) gfx::rect(x + i * 4 * sc + (p % 3) * sc, y + (p / 3) * sc, sc, sc, col);
  }
}
void grouped(char* out, uint32_t n) {   // 4820 -> "4,820"
  char raw[12]; snprintf(raw, sizeof raw, "%lu", (unsigned long)n);
  const int len = (int)strlen(raw);
  int o = 0;
  for (int i = 0; i < len; i++) { if (i && (len - i) % 3 == 0) out[o++] = ','; out[o++] = raw[i]; }
  out[o] = 0;
}
void card(int x, int y, int w, int h) {
  gfx::rect(x, y, w, h, BG);
  gfx::frame(x, y, w, h, DIM);
}
void disc(int cx, int cy, int r, uint8_t col) {
  for (int y = -r; y <= r; y++) {
    const int h = (int)sqrtf((float)(r * r - y * y));
    gfx::rect(cx - h, cy + y, 2 * h + 1, 1, col);
  }
}
void best(uint32_t n, int y) {   // "BEST 4,820" in gold
  char s[24], g[16];
  grouped(g, n);
  snprintf(s, sizeof s, "BEST %s", g);
  text(s, 80, y, 1, GOLD);
}
void frame(Box b, bool pressed) {   // a button's card, filled while pressed, and its place in the UI audit
  UiAudit::add(b.x, b.y, b.w, b.h);
  card(b.x, b.y, b.w, b.h);
  if (pressed) gfx::rect(b.x + 1, b.y + 1, b.w - 2, b.h - 2, RING);
}
void button(Box b, const char* label, bool pressed) {
  frame(b, pressed);
  text(label, b.x + b.w / 2, b.y + (b.h - 10) / 2, 2, INK);
}
// The how-to card (os/api/howto.h) in the arcade's colors and its own 3x5 font, in capitals, drawn on the panel over the
// expanded field: 5 panel px a dot for the hold line, 4 for the rest, so a five-word line fits the glass.
void cardText(const char* s, int cx, int y, uint16_t c, bool big) {
  const int sc = big ? 5 : 4, w = textWidth(s, sc), x = cx - w / 2;
  if (gfx::textLogEnabled && gfx::textLogCount < gfx::TEXT_LOG_MAX)
    gfx::textLog[gfx::textLogCount++] = {(int16_t)(x / 3), (int16_t)(y / 3), (int16_t)((w + 2) / 3), (int16_t)((5 * sc + 2) / 3),
                                         gfx565::rgb888(c), gfx565::rgb888(gfx565::fb[y * gfx565::W + x]), true};
  for (int i = 0; s[i]; i++) {
    const uint16_t b = glyph((char)toupper((unsigned char)s[i]));
    for (int p = 0; p < 15; p++)
      if (b >> (14 - p) & 1)
        for (int k = 0; k < sc; k++) canvas::span(y + (p / 3) * sc + k, x + i * 4 * sc + (p % 3) * sc, x + i * 4 * sc + (p % 3 + 1) * sc, c);
  }
}
void card(const howto::Card& c) {
  static const howto::Look LOOK = {PAL.c[INK], PAL.c[GOLD], PAL.c[RING], PAL.c[PADDLE_D], PAL.c[BG], PAL.c[BRICKS + 1], PAL.c[BG],
                                   cardText};
  howto::draw(c, LINES, LOOK);
}

// The paddle or the rim's track at a point in the rim's band.
// The paddle as a direction and the cosine of its half width: a point is on it when its angle from that direction is
// under the half width, a dot product instead of an atan2 a pixel.
struct Paddle { float cx, sy, c2, guardCos; };
Paddle paddle(const World& w) { const float c = cosf(halfWidth(w)); return {cosf(w.pa), sinf(w.pa), c * c, cosf(opening(w.wave))}; }
uint8_t rimCol(const Paddle& p, float px, float py, float r2) {
  const float d = px * p.cx + py * p.sy;
  if (d > 0 && d * d > p.c2 * r2) return r2 > (RIM - 4) * (RIM - 4) ? PADDLE_D : INK;
  if (py < p.guardCos * sqrtf(r2)) return r2 > (RIM - 4) * (RIM - 4) ? BRICKS + 11 : BRICKS + 10;
  return r2 > (RIM - 3) * (RIM - 3) ? (uint8_t)RING : NONE;
}
// The brick under map pixel i, lit white for a moment when hit; NONE where there is none.
uint8_t brickCol(const View& v, int i) {
  const int k = v.map->brick[i];
  if (k == NONE || !v.w->bricks[k].alive) return NONE;
  const Brick& b = v.w->bricks[k];
  const uint8_t part = v.map->part[i];
  if (v.w->t - b.hitT < 0.08f) return INK;
  if (part == SEAM && b.hp > 1) return shade(b.gold, b.col, 2);
  return shade(b.gold, b.col, part == LIGHT ? 1 : part == DARK ? 2 : 0);
}
// The field: scanlines, the rim's track, the bricks from the map, the paddle. Every pixel, every frame.
void field(const View& v) {
  constexpr float C = 240, S = 3, IN = (RIM - PADDLE_T - 1) * (RIM - PADDLE_T - 1), OUT = (RIM + 1) * (RIM + 1);
  const Paddle p = paddle(*v.w);
  for (int y = 0; y < N; y++) {
    const float py = (y + 0.5f) * S - C;
    for (int x = 0; x < N; x++) {
      const float px = (x + 0.5f) * S - C, r2 = px * px + py * py;
      const uint8_t c = r2 > 238 * 238 ? (uint8_t)BLACK : r2 > IN && r2 < OUT ? rimCol(p, px, py, r2) : brickCol(v, y * N + x);
      gfx::fb[y * N + x] = c != NONE ? c : (uint8_t)(y & 1 ? BG2 : BG);
    }
  }
}
void dot(float x, float y, uint8_t col) {
  const int gx = (int)lroundf((x + 240) / 3), gy = (int)lroundf((y + 240) / 3);
  gfx::pixel(gx, gy, col);
}
void movers(const World& w) {
  for (const Spark& f : w.sparks) if (f.active) dot(f.x, f.y, f.gold ? (uint8_t)GOLD : shade(false, f.col, 1));
  for (const Drop& d : w.drops) {   // a gold capsule with a dark band, falling outward
    if (!d.active) continue;
    const int x = (int)lroundf((cosf(d.a) * d.r + 240) / 3), y = (int)lroundf((sinf(d.a) * d.r + 240) / 3);
    gfx::rect(x - 2, y - 1, 5, 3, GOLD); gfx::rect(x, y - 1, 1, 3, GOLD + 2);
  }
  for (const Ball& b : w.balls) {   // a round 5x5 ball
    if (!b.active) continue;
    const int x = (int)lroundf((b.x + 240) / 3), y = (int)lroundf((b.y + 240) / 3);
    // A dark outline separates the ball from the cream digits as it crosses the score.
    gfx::rect(x - 2, y - 3, 5, 7, BLACK); gfx::rect(x - 3, y - 2, 7, 5, BLACK);
    gfx::rect(x - 1, y - 2, 3, 5, WHITE); gfx::rect(x - 2, y - 1, 5, 3, WHITE);
  }
}
void hud(const View& v) {
  const World& w = *v.w;
  char s[24];
  for (int i = 0; i < LIVES; i++) gfx::rect(72 + i * 6, 154, 3, 2, i < w.lives ? INK : RING);
  if (v.page != Page::Play) return;   // the pause and score cards cover the centre
  if (w.state == State::Clear) {
    card(30, 50, 100, 40);
    snprintf(s, sizeof s, "WAVE %d", w.wave);
    text(s, 80, 56, 2, GOLD);
    text("CLEAR!", 80, 69, 1, INK);
    snprintf(s, sizeof s, "+%lu", (unsigned long)w.bonus);
    text(s, 80, 78, 1, BRICKS + 6 + 1);
    return;
  }
  // The centre disc: score, then the chain or the wave; a pause mark over it (a tap there pauses).
  disc(80, 80, DISC_R, BG);
  gfx::rect(77, 69, 2, 4, DIM); gfx::rect(81, 69, 2, 4, DIM);
  snprintf(s, sizeof s, "%lu", (unsigned long)w.score);
  const int big = w.score > 999 ? 1 : 2;
  text(s, 80, big == 2 ? 75 : 77, big, INK);
  if (w.chain > 1) snprintf(s, sizeof s, "X%d", w.chain < CHAIN_MAX ? w.chain : CHAIN_MAX);
  else snprintf(s, sizeof s, "W%d", w.wave);
  text(s, 80, 86, 1, w.chain > 1 ? GOLD + 1 : DIM);
  if (held(w)) { card(55, 97, 50, 11); text("TAP OR WAIT", 80, 100, 1, INK); }
}
void title(const View& v) {
  card(22, 48, 116, 50);
  text("RIMSHOT", 80, 54, 3, INK);
  if (v.best) best(v.best, 74);
  else text("BREAK THE RING", 80, 74, 1, GOLD);
  text("TILT LEFT AND RIGHT", 80, 84, 1, DIM);
  button(PLAY, "PLAY", v.pressPlay);
}
void pause(const View& v) {
  card(30, 56, 100, 70);
  text("PAUSED", 80, 64, 2, INK);
  text("TILT LEFT AND RIGHT", 80, 82, 1, DIM);
  button(RESUME, "PLAY", v.pressPlay);
}
void over(const View& v) {
  char s[24], n[16];
  const World& w = *v.w;
  card(26, 50, 108, 50);
  grouped(n, w.score);
  text(n, 80, 56, 2, INK);
  if (v.newBest) text("NEW BEST!", 80, 70, 1, GOLD);
  else if (v.best) best(v.best, 70);
  snprintf(s, sizeof s, "WAVE %d", w.wave);
  text(s, 80, 80, 1, DIM);
  button(PLAY, "AGAIN", v.pressPlay);
}
}  // namespace

// Which ring a radius is in, or -1 between rings.
int ringAt(float r) {
  for (int ri = 0; ri < MAX_RINGS; ri++) if (r >= RINGS[ri].r0 && r < RINGS[ri].r1) return ri;
  return -1;
}
void build(Map& m, const World& w) {
  constexpr float C = 240, S = 3;
  uint8_t at[MAX_RINGS][24];   // each ring's slots: the brick there, NONE in a gap
  memset(at, NONE, sizeof at);
  for (int k = 0; k < w.nBricks; k++) {
    const Brick& b = w.bricks[k];
    const int n = RINGS[b.ring].count, slot = (int)lroundf((b.a0 - b.ring * RING_TURN) * n / TAU);
    at[b.ring][((slot % n) + n) % n] = (uint8_t)k;
  }
  memset(m.brick, NONE, sizeof m.brick);
  for (int y = 0; y < N; y++)
    for (int x = 0; x < N; x++) {
      const float px = (x + 0.5f) * S - C, py = (y + 0.5f) * S - C, r = hypotf(px, py);
      const int ri = ringAt(r);
      if (ri < 0) continue;
      const int n = RINGS[ri].count;
      const float a = atan2f(py, px), u = (a - ri * RING_TURN) * n / TAU;
      const int k = at[ri][(((int)floorf(u) % n) + n) % n];
      if (k == NONE) continue;
      const Brick& b = w.bricks[k];
      const float hw = (b.a1 - b.a0) / 2;
      if (fabsf(wrap(a - (b.a0 + b.a1) / 2)) * r > hw * r - 3) continue;   // a one-pixel gap between bricks
      m.brick[y * N + x] = (uint8_t)k;
      m.part[y * N + x] = fabsf(r - (b.r0 + b.r1) / 2) < 1.6f ? SEAM : r > b.r1 - 4 ? LIGHT : r < b.r0 + 4 ? DARK : BODY;
    }
  m.built = w.built;
}
void draw(const View& v) {
  gfx::textLogReset();
  field(v);
  if (v.page != Page::Play) movers(*v.w);
  switch (v.page) {
    case Page::Title: title(v); break;
    case Page::Hold: break;   // the how-to card, on the panel below
    case Page::Play:
      hud(v);
      if (v.w->state == State::Play) movers(*v.w);   // keep the ball visible across the score disc
      break;
    case Page::Pause: hud(v); pause(v); break;
    case Page::Over: hud(v); over(v); break;
  }
  gfx565::expandIndexed3(gfx::fb, PAL.c);
  if (v.card) card(*v.card);
  ui::sign565(false, v.signDown, v.signHold);
}
const gfx::Sprite& icon() { return LAUNCHER_ICON; }
}  // namespace rimshot::paint
