#include "render.h"
#include <stdio.h>
#include <string.h>
#include "canvas.h"
#include "font.h"
#include "uk_fonts.h"
#include "gfx.h"
#include "gfx565.h"
#include "palette.h"

#if !defined(HOST_BUILD)
#pragma GCC optimize("O2")
#endif

namespace kiwi::paint {
namespace {
// Andika Bold, the reading font of the books (os/api/uk_fonts.h): plain letters a beginning reader knows.
constexpr const font::Font& FONT24 = ukfont::FONT24;
constexpr const font::Font& FONT30 = ukfont::FONT36;
constexpr uint16_t rgb(uint32_t c) { return rgb888_to_565(c); }
// The pixel world's palette (the 160 grid): sky, cloud, branch, leaves and Kiwi.
enum Ix : uint8_t { SKY, SKY_LOW, CLOUD, BARK_D, BARK, BARK_L, LEAF_D, LEAF, OUT, GREEN, LIGHT, TAIL, BELLY, BEAK,
                    BEAK_D, EYE_W, EYE, CHEEK, FEET, N_IX };
struct Palette {
  uint16_t c[256] = {};
  constexpr Palette() {
    const uint32_t v[N_IX] = {0xbfeaf2, 0x8fd3e6, 0xf6fcfd, 0x5a3a22, 0x8a5a32, 0xc08a55, 0x2c6b3c, 0x4fa24f,
                              0x1d4426, 0x37a848, 0x86d86c, 0x2a7a6a, 0xf4d24a, 0xf3902a, 0xb85a18, 0xffffff,
                              0x1a1a2a, 0xe24c3c, 0x8a7a78};
    for (int i = 0; i < N_IX; i++) c[i] = rgb(v[i]);
  }
};
constexpr Palette PAL;
// The native panels' colors: ink on cream, white words on deep fills.
constexpr uint16_t INK = rgb(0x24304a), HINT = rgb(0x5a6378), CREAM = rgb(0xfffbef), SHADOW = rgb(0x4b8fa6),
                   WHO_C = rgb(0xc8432a), DOING_C = rgb(0x5d47a8), GO_C = rgb(0x2a7f3a), BTN = rgb(0x2f8f8a),
                   BTN_D = rgb(0x1c5c58), WHITE = rgb(0xffffff), PRESS = rgb(0x1d3550),
                   KIWI_INK = rgb(0x1f7a35);   // Kiwi's half of the line, in Kiwi's green

// Kiwi, 18 x 24, facing right; the second frame has the beak open.
constexpr int KW = 18, KH = 24, KX = 42, KY = 15;   // Kiwi stands on the branch left of the sign at 12 o'clock
constexpr const char* KIWI_ROWS[KH] = {
    "......KKKKKK......", "....KKLLLLLLKK....", "...KLLLLLLLLGGK...", "..KGLLLLLLWWWGK...",
    "..KGLLLLLWWBBWK...", "..KGGLLLLWWBBWKK..", "..KGGGLLLLWWWKOOK.", "..KGGGGRRGGGKOOOOK",
    "..KGGGRRRGGGKOOOK.", "..KGGGGGGGGGKooK..", "..KGGGGGYYYGGKK...", ".KGGGGGYYYYYGK....",
    ".KGGGGYYYYYYGK....", "KDGGGGYYYYYYGK....", "KDDGGGYYYYYYGK....", "KDDGGGGYYYYGGK....",
    "KDDDGGGGYYGGK.....", ".KDDDGGGGGGK......", "..KDDKKFKKFK......", "..KDK..FF.FF......",
    ".KDDK.............", ".KDK..............", "KDDK..............", "KKK..............."};
constexpr const char* OPEN_ROWS[2] = {"..KGGGRRRGGGK.KKK.", "..KGGGGGGGGGKoooK."};   // rows 8 and 9, beak open
uint8_t ix(char c) {
  switch (c) {
    case 'K': return OUT; case 'G': return GREEN; case 'L': return LIGHT; case 'D': return TAIL; case 'Y': return BELLY;
    case 'O': return BEAK; case 'o': return BEAK_D; case 'W': return EYE_W; case 'B': return EYE; case 'R': return CHEEK;
    case 'F': return FEET; default: return 255;
  }
}
using gfx::pixel;
constexpr auto fill = gfx::rect;
void cloud(int x, int y) { fill(x + 3, y, 8, 2, CLOUD); fill(x, y + 2, 16, 3, CLOUD); }
void leaves(int x, int y, int dir) {   // a cluster at a branch's end, dark under light
  fill(x, y + 1, 8, 4, LEAF_D); fill(x + dir, y, 6, 3, LEAF); fill(x + 2 * dir + 1, y - 1, 3, 2, LEAF);
}
void scene(const View& v) {
  fill(0, 0, 160, 94, SKY); fill(0, 94, 160, 66, SKY_LOW);
  cloud(24, 8); cloud(120, 12);
  fill(30, 38, 100, 1, BARK_L); fill(30, 39, 100, 2, BARK); fill(30, 41, 100, 1, BARK_D);   // under the sign
  fill(112, 35, 2, 3, BARK); fill(86, 35, 2, 3, BARK);   // twigs
  leaves(24, 36, 1); leaves(128, 36, -1);
  for (int x = 0; x < 160; x += 12) {   // treetops along the bottom of the glass
    const int top = 148 - (x / 12 % 3) * 2;
    fill(x - 1, top + 2, 14, 160 - top, LEAF_D);
    fill(x + 2, top, 8, 2, LEAF_D);
    fill(x + 3, top + 2, 5, 2, LEAF);
  }
  const bool think = v.page == Page::Think;
  const int bob = think && (v.ms / 220) % 2 ? 1 : 0;   // thinking: a little bob of the head
  const bool open = v.talking && (v.ms / 140) % 2;
  for (int r = 0; r < KH; r++) {
    const char* row = open && (r == 8 || r == 9) ? OPEN_ROWS[r - 8] : KIWI_ROWS[r];
    const int dy = (r < 12 ? bob : 0) - (v.hop ? 3 : 0);
    for (int c = 0; c < KW; c++) if (const uint8_t p = ix(row[c]); p != 255) pixel(KX + c, KY + r + dy, p);
  }
}

canvas::Box px(const ui::Box& b) { return {b.x * 3, b.y * 3, (b.x + b.w) * 3, (b.y + b.h) * 3}; }
bool down(const View& v, const ui::Box& b) { return v.in && ui::pressing(*v.in, b); }
void centered(const font::Font& f, const char* s, int cx, int cy, uint16_t c) {
  font::text(f, s, cx - font::textWidth(f, s) / 2, cy - f.lineHeight / 2, c);
}
void tile(const View& v, const ui::Box& lb, const char* word, uint16_t fill, const font::Font& f) {
  const canvas::Box b = px(lb);
  const bool p = down(v, lb);
  if (!p) canvas::roundBox({b.x0, b.y0 + 5, b.x1, b.y1 + 5}, 18, SHADOW);
  const int dy = p ? 4 : 0;
  canvas::roundBox({b.x0, b.y0 + dy, b.x1, b.y1 + dy}, 18, p ? PRESS : fill);
  centered(f, word, (b.x0 + b.x1) / 2, (b.y0 + b.y1) / 2 + dy, WHITE);
}
void roundButton(const View& v, const ui::Box& lb) {   // the corner button: a disc, its sign drawn over it
  const canvas::Box b = px(lb);
  const int cx = (b.x0 + b.x1) / 2, cy = (b.y0 + b.y1) / 2;
  canvas::disc(cx, cy + 4, 31, BTN_D);
  canvas::disc(cx, cy, 31, down(v, lb) ? PRESS : BTN);
}
void restart(const View& v) {   // a circling arrow: start over
  roundButton(v, RESTART);
  const canvas::Box b = px(RESTART);
  const int cx = (b.x0 + b.x1) / 2, cy = (b.y0 + b.y1) / 2;
  const uint16_t back = down(v, RESTART) ? PRESS : BTN;
  canvas::disc(cx, cy, 16, WHITE);
  canvas::disc(cx, cy, 10, back);
  canvas::roundBox({cx - 18, cy - 18, cx, cy}, 0, back);   // a gap at the top left
  const int head[] = {cx - 2, cy - 22, cx - 2, cy - 4, cx - 14, cy - 13};
  canvas::poly(head, 3, WHITE);
}
void more(const View& v) {
  const canvas::Box b = px(MORE);
  const bool p = down(v, MORE);
  if (!p) canvas::roundBox({b.x0, b.y0 + 5, b.x1, b.y1 + 5}, 18, SHADOW);
  const int dy = p ? 4 : 0, cx = (b.x0 + b.x1) / 2, cy = (b.y0 + b.y1) / 2 + dy;
  canvas::roundBox({b.x0, b.y0 + dy, b.x1, b.y1 + dy}, 18, p ? PRESS : v.page == Page::Doing ? DOING_C : WHO_C);
  const int arrow[] = {cx - 8, cy - 14, cx + 10, cy, cx - 8, cy + 14};
  canvas::poly(arrow, 3, WHITE);
}
// s wrapped and centered in w like font::textBox, in ink up to byte `split`, then in KIWI_INK.
struct TwoTone { const font::Font& f; const char* s; int split; uint16_t ink; };
void twoTone(const TwoTone& t, int x, int w, int y) {
  const font::Font& f = t.f;
  const char* s = t.s;
  const int split = t.split;
  const uint16_t ink = t.ink;
  uint16_t starts[6];
  const int lines = font::wrap(f, s, w, starts, 6), len = (int)strlen(s);
  for (int i = 0; i < lines && i < 6; i++, y += f.lineHeight) {
    const int a = starts[i];
    int e = i + 1 < lines && i + 1 < 6 ? starts[i + 1] : len;
    while (e > a && (s[e - 1] == ' ' || s[e - 1] == '\n')) e--;
    char line[96], head[96];
    snprintf(line, sizeof line, "%.*s", e - a, s + a);
    const int cut = split <= a ? 0 : split >= e ? e - a : split - a;
    snprintf(head, sizeof head, "%.*s", cut, line);
    const int x0 = x + (w - font::textWidth(f, line)) / 2;
    const int x1 = font::text(f, head, x0, y, ink);
    font::text(f, line + cut, cut ? x1 : x0, y, KIWI_INK);
  }
}
void bubble(const View& v) {
  const canvas::Box b = px(BUBBLE);
  const int tx = (KX + KW / 2) * 3;   // the tail points up at Kiwi
  const int tail[] = {tx, b.y0 - 24, tx - 18, b.y0 + 6, tx + 18, b.y0 + 6};
  canvas::poly(tail, 3, INK);
  canvas::roundBox(b, 30, INK);
  canvas::roundBox({b.x0 + 4, b.y0 + 4, b.x1 - 4, b.y1 - 4}, 26, CREAM);
  const int tailIn[] = {tx, b.y0 - 16, tx - 13, b.y0 + 8, tx + 13, b.y0 + 8};
  canvas::poly(tailIn, 3, CREAM);
  char text[160];
  const char* hint = nullptr;
  if (v.page == Page::Who) hint = "Who is it?";
  else if (v.page == Page::Think) snprintf(text, sizeof text, "%s%.*s", v.start, (int)(v.ms / 300 % 4), "...");
  else if (v.page == Page::Say) snprintf(text, sizeof text, "%s %s", v.start, v.said);
  else snprintf(text, sizeof text, "%s ...", v.start);
  const char* s = hint ? hint : text;
  const int w = b.x1 - b.x0 - 40, room = b.y1 - b.y0 - 16;
  const font::Font& f = font::textHeight(FONT30, s, w, 0) <= room ? FONT30 : FONT24;
  const int h = font::textHeight(f, s, w, 0);
  const int kiwiFrom = v.page == Page::Say ? (int)strlen(v.start) + 1 : (int)strlen(s);   // the kid's start, then Kiwi's
  twoTone({f, s, kiwiFrom, hint ? HINT : INK}, b.x0 + 20, w, (b.y0 + b.y1 - h) / 2);
}
}  // namespace

void draw(const View& v) {
  scene(v);
  gfx565::expandIndexed3(gfx::fb, PAL.c);
  canvas::clip(canvas::FULL);
  ui::sign565(false, down(v, HOME));   // the one way home
  if (v.page != Page::Who) restart(v);
  bubble(v);
  switch (v.page) {
    case Page::Who:
    case Page::Doing:
      for (int i = 0; i < PER_PAGE; i++) if (v.tiles[i]) tile(v, TILE[i], v.tiles[i], v.page == Page::Doing ? DOING_C : WHO_C, FONT24);
      more(v);
      break;
    case Page::Ready: tile(v, GO, "Go, Kiwi!", GO_C, FONT30); break;
    case Page::Think: break;
    case Page::Say:
      tile(v, AGAIN, "Again!", GO_C, FONT24);
      tile(v, NEW, "New", WHO_C, FONT24);
      break;
  }
}
}  // namespace kiwi::paint
