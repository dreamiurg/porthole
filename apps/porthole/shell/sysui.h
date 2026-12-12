// The grown-ups' look (sysmenu.cpp, setup.cpp): navy screens drawn at native 480x480 in the anti-aliased reading font,
// with logical (160 x 160) geometry, so drawing and touch targets share one layout.
#pragma once
#include <stdio.h>
#include <string.h>
#include "adult_fonts.h"
#include "canvas.h"
#include "gfx565.h"
#include "palette.h"
#include "ui.h"
#include "uk_fonts.h"
#include "utf8.h"

namespace sysui {
// ---------------------------------------------------------------- the menu's font and widgets
// Geometry remains logical (160 x 160) so drawing and touch targets share one layout. Only this adult renderer
// scales it to physical pixels; font glyphs are rasterized at their final size, never enlarged pixel art.
inline uint16_t scol(uint8_t c) { return rgb888_to_565(PALETTE_RGB[c]); }
inline void sclear(uint8_t c) { canvas::clip(canvas::FULL); gfx565::clear(scol(c)); }
inline void srect(int x, int y, int w, int h, uint8_t c) { gfx565::rect(x * 3, y * 3, w * 3, h * 3, scol(c)); }
inline void sframe(int x, int y, int w, int h, uint8_t c) {
  srect(x, y, w, 1, c); srect(x, y + h - 1, w, 1, c); srect(x, y, 1, h, c); srect(x + w - 1, y, 1, h, c);
}
inline void scircle(int x, int y, int r, uint8_t c) { gfx565::circle(x * 3, y * 3, r * 3, scol(c)); }
inline void sround(int x, int y, int w, int h, uint8_t c) { gfx565::roundRect({x * 3, y * 3, w * 3, h * 3}, 9, scol(c)); }
inline void spanel(const ui::Box& b, uint8_t fill, uint8_t border) {
  sround(b.x, b.y, b.w, b.h, border); sround(b.x + 1, b.y + 1, b.w - 2, b.h - 2, fill);
}
// Atkinson has no Cyrillic, so a kid's Ukrainian name is drawn in the Ukrainian font (Andika) instead.
inline const font::Font& sfont(const char* s) {
  for (; *s; s++) if ((uint8_t)*s >= 0x80) return ukfont::FONT24;
  return adult::FONT24;
}
inline int stextW(const char* s) { return (font::textWidth(sfont(s), s) + 2) / 3; }
inline void stext(int x, int y, const char* s, uint8_t c) { font::text(sfont(s), s, x * 3, y * 3, scol(c)); }
inline void stextC(int cx, int y, const char* s, uint8_t c) {
  font::text(sfont(s), s, cx * 3 - font::textWidth(sfont(s), s) / 2, y * 3, scol(c));
}
inline void shead(int cx, int y, const char* s, uint8_t c) {
  font::text(adult::FONT28, s, cx * 3 - font::textWidth(adult::FONT28, s) / 2, y * 3, scol(c));
}
inline void sback() {   // ui::drawBack at native size: every grown-up screen goes back to an earlier one
  scircle(80, 12, 11, C_DKBROWN); scircle(80, 11, 10, C_ORANGE);
  const int head[] = {226, 33, 240, 19, 240, 47}; canvas::poly(head, 3, scol(C_WHITE));
  gfx565::rect(238, 29, 17, 9, scol(C_WHITE));
}
// s cut to room px, its last two letters ".." when cut: "HomeNe..".
inline void fit(char* out, size_t n, const char* s, int room) {
  snprintf(out, n, "%s", s);
  for (int k = (int)strlen(out); k > 0 && stextW(out) > room;) {
    utf8::popLetter(out, k);   // whole letters: a Ukrainian letter is two bytes
    if (k > 2) { utf8::popLetter(out, k); utf8::popLetter(out, k); out[k++] = '.'; out[k++] = '.'; out[k] = 0; }
  }
}
inline bool down(const Input& in, const ui::Box& b) { return ui::pressing(in, b); }   // a press begun on it
inline bool tapped(const Input& in, const ui::Box& b) { return in.tapIn(b.x, b.y, b.w, b.h); }
// ui::drawButton's look in the menu's font. A keyboard key is the same with a 1 px shadow, yellow while pressed.
inline void sbutton(const ui::Box& b, const char* label, uint8_t col, bool pressed, int shadow = 2) {
  const int dy = pressed ? 1 : 0;
  if (!pressed) sround(b.x, b.y + shadow, b.w, b.h, C_DKBROWN);
  sround(b.x, b.y + dy, b.w, b.h, C_DKBROWN);
  const uint8_t fill = pressed && shadow == 1 ? (uint8_t)C_YELLOW : col;
  sround(b.x + 1, b.y + 1 + dy, b.w - 2, b.h - 2, fill);
  if (shadow == 2) srect(b.x + 2, b.y + 1 + dy, b.w - 4, 1, C_WHITE);
  stextC(b.x + b.w / 2, b.y + dy + (b.h - 8) / 2, label, ui::inkOn(fill));
}

}  // namespace sysui
