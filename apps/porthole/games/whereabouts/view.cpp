#include "view.h"
#include <stdio.h>
#include <algorithm>
#include "font.h"
#include "generated/flags.h"
#include "generated/fonts.h"
#include "gfx565.h"
#include "packed_image.h"

namespace whereabouts::view {
using canvas::Box;
using font::Align;
namespace {
int wide(const Box& b) { return b.x1 - b.x0; }
// Baloo sits high in its line: a third of the empty descent makes capitals look centred.
void line(const font::Font& f, const char* s, int cx, int cy, uint16_t ink) {
  font::text(f, s, cx - font::textWidth(f, s) / 2, cy - f.lineHeight / 2 + 1, ink);
}
int paragraph(const char* s, int cx, int y, int w, uint16_t ink) {   // returns its bottom
  const int h = font::textHeight(FONT24, s, w, 2);
  while (w > 200 && font::textHeight(FONT24, s, w - 10, 2) == h) w -= 10;   // even lines: no word alone on the last
  return y + font::textBox({&FONT24, (int16_t)w, 0, 2, Align::CENTER}, s, cx - w / 2, y, ink);
}
void shade() {   // the globe steps back behind a page
  for (int i = 0; i < gfx565::W * gfx565::H; i++) gfx565::fb[i] = (uint16_t)(((gfx565::fb[i] >> 2) & 0x39E7) + (NAVY >> 1 & 0x7BEF));
}
void sheet(int top) {   // a cream card that fills the bottom of the glass
  for (int y = top; y < 480; y++) gfx565::hline(0, y, 480, CREAM);
  gfx565::rect(0, top - 5, 480, 5, NAVY);
}
}  // namespace

void pill(const Label& l, int cy, int maxW) {
  const font::Font* f = font::textWidth(FONT34, l.text) <= maxW ? &FONT34 : &FONT24;
  const int w = std::min(font::textWidth(*f, l.text), maxW), h = font::textHeight(*f, l.text, w + 1, 0);
  const Box b = {240 - w / 2 - 20, cy - h / 2 - 7, 240 + w / 2 + 20, cy + h / 2 + 7};
  canvas::roundBox({b.x0 - 3, b.y0 - 3, b.x1 + 3, b.y1 + 3}, 24, NAVY);
  canvas::roundBox(b, 21, l.fill);
  font::textBox({f, (int16_t)(w + 1), 0, 0, Align::CENTER}, l.text, 240 - w / 2, cy - h / 2 + 2, l.ink);
}

void button(const Label& l, const Box& b, bool down) {
  const int sink = down ? 4 : 0;
  canvas::roundBox({b.x0, b.y0 + 4, b.x1, b.y1}, 22, NAVY);
  canvas::roundBox({b.x0 + 3, b.y0 + 3 + sink, b.x1 - 3, b.y1 - 7 + sink}, 19, l.fill);
  const font::Font& f = font::textWidth(FONT34, l.text) <= wide(b) - 24 ? FONT34 : FONT24;
  line(f, l.text, (b.x0 + b.x1) / 2, (b.y0 + b.y1) / 2 - 1 + sink, l.ink);
}

void flag(int place, int cx, int cy, int w, bool dim) {
  static uint16_t px[FLAG_W * FLAG_H];   // one flag at a time; drawing is on the main loop only
  if (!packed565::decode(FLAGS[place], px)) return;
  const int h = w * FLAG_H / FLAG_W;
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      const uint16_t c = px[y * FLAG_H / h * FLAG_W + x * FLAG_W / w];
      if (c != FLAG_CLEAR) gfx565::pixel(cx - w / 2 + x, cy - h / 2 + y, dim ? (uint16_t)((c >> 2 & 0x39E7) + (SLATE >> 1 & 0x7BEF)) : c);
    }
}

void stamp(int place, int cx, int cy, int w, bool gold) {
  const int h = w * FLAG_H / FLAG_W, rim = w / 10 + 2, bump = rim / 2 + 1;
  const int x0 = cx - w / 2 - rim, x1 = cx + w / 2 + rim, y0 = cy - h / 2 - rim, y1 = cy + h / 2 + rim;
  const int nx = (x1 - x0) / (bump * 3), ny = (y1 - y0) / (bump * 3);
  for (int ring = 0; ring < 2; ring++) {   // an outline, then the paper
    const uint16_t c = ring ? gold ? SUN : WHITE : gold ? GOLD : SLATE;
    const int r = bump + (ring ? 0 : 2);
    for (int i = 0; i <= nx; i++) for (int y : {y0, y1}) gfx565::circle(x0 + (x1 - x0) * i / nx, y, r, c);
    for (int i = 0; i <= ny; i++) for (int x : {x0, x1}) gfx565::circle(x, y0 + (y1 - y0) * i / ny, r, c);
    if (ring) gfx565::rect(x0, y0, x1 - x0, y1 - y0, c);
  }
  gfx565::rect(cx - w / 2 - 2, cy - h / 2 - 2, w + 4, h + 4, gold ? GOLD : GREY);   // or a white flag has no edge
  gfx565::rect(cx - w / 2, cy - h / 2, w, h, WHITE);
  flag(place, cx, cy, w);
}

void arrow(int x, int y, Compass to) {
  const int dx = to == Compass::EAST ? 1 : to == Compass::WEST ? -1 : 0, dy = to == Compass::SOUTH ? 1 : to == Compass::NORTH ? -1 : 0;
  for (int fat : {4, 0}) {
    const uint16_t c = fat ? NAVY : SUN;
    auto at = [&](int along, int across, int* p) { p[0] = x + dx * along - dy * across; p[1] = y + dy * along + dx * across; };
    int shaft[8], head[6];
    at(16 - fat, -7 - fat, shaft); at(50, -7 - fat, shaft + 2); at(50, 7 + fat, shaft + 4); at(16 - fat, 7 + fat, shaft + 6);
    at(46 - fat, -21 - 2 * fat, head); at(78 + 2 * fat, 0, head + 2); at(46 - fat, 21 + 2 * fat, head + 4);
    canvas::poly(shaft, 4, c);
    canvas::poly(head, 3, c);
    gfx565::circle(x, y, 8 + fat, c);
  }
}

void dots(int done) {
  for (int i = 0; i < STOPS; i++) {
    const int x = 240 + (i - STOPS / 2) * 18;
    gfx565::circle(x, 460, 7, NAVY);
    gfx565::circle(x, 460, 5, i < done ? SUN : SLATE);
  }
}

void whoseFlag(int place) {
  canvas::roundBox({168, 76, 312, 186}, 16, NAVY);
  flag(place, 240, 118, 96);
  line(FONT24, "Whose flag?", 240, 170, SUN);
}

void band(const Question& q, const Round& r, int down) {
  for (int y = 306; y < 480; y++) gfx565::hline(0, y, 480, NAVY);
  line(FONT24, "Which flag is mine?", 240, 322, SUN);
  for (int i = 0; i < 3; i++) {
    const Box& b = BAND[i];
    if (i == down && !r.dimmed(i)) canvas::roundBox(b, 8, SUN);
    flag(q.choice[i], (b.x0 + b.x1) / 2, (b.y0 + b.y1) / 2, FLAG_W, r.dimmed(i));
  }
}

void factCard(const Stamp& s, bool down) {
  sheet(CARD_TOP);
  stamp(s.place, 240, CARD_TOP - 14, FLAG_W, s.gold);
  const char* name = PLACES[s.place].name;
  char title[40];
  snprintf(title, sizeof title, "%c%s", name[0] == 't' ? 'T' : name[0], name + 1);   // "the United States" opens the card
  line(font::textWidth(FONT34, title) <= 330 ? FONT34 : FONT24, title, 240, 328, NAVY);
  paragraph(PLACES[s.place].facts[s.fact], 240, 346, 350, NAVY);
  button({"Next", SUN, NAVY}, NEXT, down);
}

void clueCard(const Question& q, int clues, int down) {
  shade();
  pill({"Mystery place", MINT, NAVY}, 100);
  canvas::roundBox({52, 142, 428, 296}, 22, NAVY);
  canvas::roundBox({56, 146, 424, 292}, 19, CREAM);
  char count[16];
  snprintf(count, sizeof count, "Clue %d of %d", clues, CLUES);
  line(FONT24, count, 240, 168, CORAL);
  const char* text = PLACES[q.place].clues[clues - 1];
  paragraph(text, 240, 234 - font::textHeight(FONT24, text, 330, 2) / 2, 330, NAVY);
  if (clues < CLUES) button({"Next clue", CREAM, NAVY}, LEFT, down == 0);
  button({"I know!", SUN, NAVY}, clues < CLUES ? RIGHT : Box{165, 312, 315, 378}, down == 1);
}

void cover(const Save& s) {
  shade();
  char text[24];
  snprintf(text, sizeof text, "%d of %d places", count(s.found), N_PLACES);
  pill({"My passport", SUN, NAVY}, 100);
  line(FONT34, text, 240, 150, WHITE);
  int y = 186;
  for (int c = 0; c < (int)(sizeof CONTINENTS / sizeof *CONTINENTS); c++, y += 34) {
    int have = 0, all = 0;
    for (int p = 0; p < N_PLACES; p++) if (PLACES[p].continent == c) { all++; have += has(s.found, p); }
    font::text(FONT24, CONTINENTS[c], 228 - font::textWidth(FONT24, CONTINENTS[c]), y, WHITE);
    canvas::roundBox({244, y + 3, 404, y + 21}, 9, SLATE);
    if (have) canvas::roundBox({244, y + 3, 244 + std::max(18, 160 * have / all), y + 21}, 9, have == all ? SUN : MINT);
  }
}

Box slot(int i) {   // 3, 4 and 3: the glass is round
  const int row = i < 3 ? 0 : i < 7 ? 1 : 2, col = row == 0 ? i : row == 1 ? i - 3 : i - 7, n = row == 1 ? 4 : 3;
  const int cx = 240 + (2 * col - n + 1) * 51, cy = 134 + row * 92;
  return {cx - 48, cy - 43, cx + 48, cy + 43};
}

void bookPage(const Save& s, int page) {
  shade();
  for (int i = 0; i < BOOK_PAGE && page * BOOK_PAGE + i < N_PLACES; i++) {
    const int p = page * BOOK_PAGE + i;
    const Box b = slot(i);
    const int cx = (b.x0 + b.x1) / 2, cy = (b.y0 + b.y1) / 2;
    if (has(s.found, p)) { stamp(p, cx, cy, 64, has(s.gold, p)); continue; }
    canvas::roundBox({cx - 38, cy - 30, cx + 38, cy + 30}, 10, SLATE);
    canvas::roundBox({cx - 35, cy - 27, cx + 35, cy + 27}, 8, NAVY);
  }
}

void placeCard(const Save& s, int place) {
  gfx565::clear(CREAM);
  stamp(place, 240, 130, FLAG_W, has(s.gold, place));
  const char* name = PLACES[place].name;
  char title[40];
  snprintf(title, sizeof title, "%c%s", name[0] == 't' ? 'T' : name[0], name + 1);
  line(font::textWidth(FONT34, title) <= 380 ? FONT34 : FONT24, title, 240, 206, NAVY);
  const int y = paragraph(PLACES[place].facts[0], 240, 232, 390, NAVY);
  paragraph(PLACES[place].facts[1], 240, y + 16, 370, NAVY);
}
}  // namespace whereabouts::view
