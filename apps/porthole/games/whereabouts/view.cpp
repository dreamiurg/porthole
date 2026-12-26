#include "view.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <algorithm>
#include "font.h"
#include "generated/fonts.h"
#include "gfx565.h"
#include "ground.h"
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
bool splitsNumber(const char* s, int w) {   // "1," at the end of a line and "400" on the next: a font line may end at any comma
  uint16_t starts[16];
  const int n = std::min(font::wrap(FONT24, s, w, starts, 16), 16);
  for (int i = 1; i < n; i++) if (isdigit(s[starts[i]]) && s[starts[i] - 1] != ' ') return true;
  return false;
}
void paragraph(const char* s, int cx, int y, int most, uint16_t ink) {
  const int w = evenWidth(s, most);
  font::textBox({&FONT24, (int16_t)w, 0, 2, Align::CENTER}, s, cx - w / 2, y, ink);
}
Flags* flags = nullptr;
const uint16_t* unpacked(int place) {   // three stay, so a band of flags over a turning globe unpacks once
  for (int i = 0; i < 3; i++) if (flags->place[i] == place) return flags->px[i];
  const int i = flags->next++ % 3;
  flags->place[i] = -1;
  if (!packed565::decode(FLAGS[place], flags->px[i])) return nullptr;
  flags->place[i] = (int8_t)place;
  return flags->px[i];
}
int foot(int w, int r) {   // how low a box so wide may reach: its corners stay 12 px inside the glass
  const float side = (float)std::max(0, w / 2 - r), in = 228.f - r;
  return 240 + std::min(226, r + (int)sqrtf(in * in - side * side));
}
void lay(const Box& b) { ground::mark(b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0); }   // the globe comes back under it next frame
void sheet(int top) {   // a cream card that fills the bottom of the glass
  lay({0, top - 5, 480, 480});
  gfx565::rect(0, top, 480, 480 - top, CREAM);
  gfx565::rect(0, top - 5, 480, 5, NAVY);
}
void heading(int place, int cy) {   // "the United States" with a capital
  char title[40];
  snprintf(title, sizeof title, "%s", PLACES[place].name);
  title[0] = (char)toupper(title[0]);
  line(FONT34, title, 240, cy, NAVY);
}
}  // namespace

void keepFlags(Flags& f) { flags = &f; }

int evenWidth(const char* s, int most) {
  const int h = font::textHeight(FONT24, s, most, 2);
  int w = most;
  for (int narrow = most - 10; narrow >= 200 && font::textHeight(FONT24, s, narrow, 2) == h; narrow -= 10) if (!splitsNumber(s, narrow)) w = narrow;
  return w;
}

Box pill(const char* text, uint16_t ink, int cy, int maxW) {
  const font::Font* f = font::textWidth(FONT34, text) <= maxW ? &FONT34 : &FONT24;
  int w = std::min(font::textWidth(*f, text), maxW);
  const int h = font::textHeight(*f, text, w + 1, 0), tall = h / 2 + 5, r = std::min(21, tall);
  while (h > f->lineHeight && font::textHeight(*f, text, w - 9, 0) == h) w -= 10;   // as narrow as its lines allow: it reaches lower
  if (cy == FOOT) cy = foot(w + 28, r) - tall;
  const Box b = {240 - w / 2 - 14, cy - tall, 240 + w / 2 + 14, cy + tall};
  lay(b);
  canvas::roundBox(b, r, NAVY);
  font::textBox({f, (int16_t)(w + 1), 0, 0, Align::CENTER}, text, 240 - w / 2, cy - h / 2 + 2, ink);
  return b;
}

void button(const Label& l, const Box& b, bool down) {
  const int sink = down ? 3 : 0;   // as ui::drawButton: an outline, a line of light, and a ledge it sinks onto
  const Box face = {b.x0 + 3, b.y0 + 3 + sink, b.x1 - 3, b.y1 - 9 + sink};
  lay(b);
  canvas::roundBox({b.x0, b.y0 + sink, b.x1, b.y1 - sink}, 22, NAVY);
  canvas::roundBox(face, 19, WHITE);
  canvas::roundBox({face.x0, face.y0 + 3, face.x1, face.y1}, 19, l.fill);
  const font::Font& f = font::textWidth(FONT34, l.text) <= wide(b) - 24 ? FONT34 : FONT24;
  line(f, l.text, (b.x0 + b.x1) / 2, (face.y0 + face.y1) / 2 + 1, NAVY);
}

void key(bool out, bool down) {
  lay(KEY);
  const int sink = canvas::raised(KEY, wide(KEY) / 2, {NAVY, WHITE, MINT}, down);
  const int x = (KEY.x0 + KEY.x1) / 2 - 4, y = (KEY.y0 + KEY.y1) / 2 - 6 + sink;   // the middle of the lens
  const int handle[] = {x + 9, y + 14, x + 14, y + 9, x + 24, y + 19, x + 19, y + 24};
  canvas::poly(handle, 4, NAVY);
  gfx565::circle(x, y, 17, NAVY);
  gfx565::circle(x, y, 13, WHITE);
  gfx565::rect(x - 8, y - 2, 17, 5, NAVY);
  if (!out) gfx565::rect(x - 2, y - 8, 5, 17, NAVY);
}

void clueKey(bool down) {
  const Box& b = CLUE_AGAIN;
  lay(b);
  const int sink = canvas::raised(b, wide(b) / 2, {NAVY, WHITE, MINT}, down);
  line(FONT24, "Clue", (b.x0 + b.x1) / 2, (b.y0 + b.y1) / 2 - 2 + sink, NAVY);
}

void flag(int place, int cx, int cy, int w, bool dim) {
  const uint16_t* px = unpacked(place);
  if (!px) return;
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
  lay({x0 - bump - 3, y0 - bump - 3, x1 + bump + 4, y1 + bump + 4});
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

void arrow(int x, int y, float dx, float dy, int length) {
  constexpr int FAT = 34;   // half its head, with the outline
  const int tx = x + (int)(dx * length), ty = y + (int)(dy * length);
  lay({std::min(x, tx) - FAT, std::min(y, ty) - FAT, std::max(x, tx) + FAT, std::max(y, ty) + FAT});
  for (int fat : {4, 0}) {
    const uint16_t c = fat ? NAVY : SUN;
    auto at = [&](int along, int across, int* p) { p[0] = x + (int)lroundf(dx * along - dy * across); p[1] = y + (int)lroundf(dy * along + dx * across); };
    int shaft[8], head[6];
    at(0, -7 - fat, shaft); at(length - 28, -7 - fat, shaft + 2); at(length - 28, 7 + fat, shaft + 4); at(0, 7 + fat, shaft + 6);
    at(length - 32 - fat, -21 - 2 * fat, head); at(length + 2 * fat, 0, head + 2); at(length - 32 - fat, 21 + 2 * fat, head + 4);
    canvas::poly(shaft, 4, c);
    canvas::poly(head, 3, c);
    gfx565::circle(x, y, 8 + fat, c);
  }
}

void fingertip(int x, int y) {
  lay({x - 16, y - 16, x + 17, y + 17});
  gfx565::circle(x, y, 16, NAVY);
  gfx565::circle(x, y, 12, WHITE);
}

void dots(int done) {
  lay(DOTS);
  canvas::roundBox(DOTS, 11, NAVY);
  for (int i = 0; i < STOPS; i++) {
    const int x = 240 + (i - STOPS / 2) * 18;
    gfx565::circle(x, 452, 5, i < done ? SUN : SLATE);
  }
}

void whoseFlag(int place) {
  lay(WHOSE);
  canvas::roundBox(WHOSE, 16, NAVY);
  flag(place, 196, 111, 80);
  line(FONT24, "Whose", 286, 99, SUN);
  line(FONT24, "flag?", 286, 123, SUN);
}

void band(const Question& q, const Round& r, int down, const char* title) {
  lay({0, 306, 480, 480});
  gfx565::rect(0, 306, 480, 174, NAVY);
  line(FONT24, title, 240, 322, SUN);
  for (int i = 0; i < 3; i++) {
    const Box& b = BAND[i];
    if (i == down && !r.dimmed(i)) canvas::roundBox(b, 8, SUN);
    flag(q.choice[i], (b.x0 + b.x1) / 2, (b.y0 + b.y1) / 2, FLAG_W, r.dimmed(i));
  }
}

void factCard(const Stamp& s, const char* next, int down) {
  const char* text = PLACES[s.place].facts[s.fact];
  const int top = CARD_TOP + FACT_LINES * 24 - font::textHeight(FONT24, text, 350, 2);   // a long fact pushes the card up
  sheet(top);
  stamp(s.place, 240, top - 14, FLAG_W, s.gold);
  heading(s.place, top + 66);
  paragraph(text, 240, top + 84, 350, NAVY);
  button({"More", CREAM}, BEFORE, down == 0);
  button({next, SUN}, ONWARD, down == 1);
}

void morePage(int place, int fact, bool down) {
  const char* text = PLACES[place].more[fact];
  lay({0, 0, 480, 480});
  gfx565::rect(0, 0, 480, 480, CREAM);
  heading(place, 96);
  paragraph(text, 240, MORE_Y - font::textHeight(FONT24, text, MORE_W, 2) / 2, MORE_W, NAVY);
  button({"Back", SUN}, NEXT, down);
}

void clueCard(const Question& q, int clue, int down) {
  pill("Mystery place", MINT, ASK);
  lay({52, 142, 428, 296});
  canvas::roundBox({52, 142, 428, 296}, 22, NAVY);
  canvas::roundBox({56, 146, 424, 292}, 19, CREAM);
  char count[16];
  snprintf(count, sizeof count, "Clue %d of %d", clue, CLUES);
  line(FONT24, count, 240, 168, SLATE);
  const char* text = PLACES[q.place].clues[clue - 1];
  paragraph(text, 240, 234 - font::textHeight(FONT24, text, 330, 2) / 2, 330, NAVY);
  button({clue < CLUES ? "Next clue" : "First clue", CREAM}, LEFT, down == 0);
  button({clue < CLUES ? "I know!" : "Let's look!", SUN}, RIGHT, down == 1);
}

void cover(const Save& s) {
  lay({60, 130, 450, 400});
  char text[24];
  snprintf(text, sizeof text, "%d of %d places", count(s.found), N_PLACES);
  pill("My passport", SUN, ASK);
  line(FONT34, text, 240, 150, WHITE);
  int y = 186;
  for (int c = 0; c < (int)(sizeof CONTINENTS / sizeof *CONTINENTS); c++, y += 34) {
    int have = 0, all = 0;
    for (int p = 0; p < N_PLACES; p++) if (PLACES[p].continent == c) { all++; have += has(s.found, p); }
    font::text(FONT24, CONTINENTS[c], 228 - font::textWidth(FONT24, CONTINENTS[c]), y, WHITE);
    canvas::roundBox({244, y + 3, 374, y + 21}, 9, SLATE);
    snprintf(text, sizeof text, "%d/%d", have, all);
    font::text(FONT24, text, 384, y, WHITE);
    if (have) canvas::roundBox({244, y + 3, 244 + std::max(18, 130 * have / all), y + 21}, 9, have == all ? SUN : MINT);
  }
}

Box slot(int i) {   // 2, 4 and 2: the glass is round
  const int row = i < 2 ? 0 : i < 6 ? 1 : 2, col = row == 0 ? i : row == 1 ? i - 2 : i - 6, n = row == 1 ? 4 : 2;
  const int cx = 240 + (2 * col - n + 1) * 51, cy = 134 + row * 92;
  return {cx - 48, cy - 43, cx + 48, cy + 43};
}

void bookPage(const Save& s, int page) {
  for (int i = 0; i < BOOK_PAGE && page * BOOK_PAGE + i < N_PLACES; i++) {
    const int p = page * BOOK_PAGE + i;
    const Box b = slot(i);
    const int cx = (b.x0 + b.x1) / 2, cy = (b.y0 + b.y1) / 2;
    if (has(s.found, p)) { stamp(p, cx, cy, 64, has(s.gold, p)); continue; }
    lay(b);
    canvas::roundBox({cx - 38, cy - 30, cx + 38, cy + 30}, 10, SLATE);
    canvas::roundBox({cx - 35, cy - 27, cx + 35, cy + 27}, 8, NAVY);
  }
}


void menu(int down, bool travelled) {
  pill("Where in the world?", CREAM, 112);
  static constexpr Label MODES[4] = {{"Find it", SUN}, {"Whose flag?", MINT}, {"Mystery place", CORAL}, {"Trip of the day", WHITE}};
  for (int i = 0; i < 4; i++) button(MODES[i], MENU[i], down == i);
  button({"My passport", CREAM}, MENU[4], down == 4);
  if (travelled) {   // today's trip is done: a tick on its corner
    gfx565::circle(412, 246, 15, NAVY);
    gfx565::circle(412, 246, 12, MINT);
    for (int i = 0; i < 4; i++) gfx565::circle(406 + i, 246 + i, 2, NAVY);
    for (int i = 0; i < 9; i++) gfx565::circle(410 + i, 249 - i, 2, NAVY);
    lay({396, 230, 428, 262});
  }
}

void middle() {
  lay({240 - MIDDLE - 4, 240 - MIDDLE - 4, 240 + MIDDLE + 5, 240 + MIDDLE + 5});
  for (int fat : {1, 0}) for (int i = 0; i < 360; i++) {
    const float a = i * (6.2832f / 360);
    gfx565::circle(240 + (int)lroundf(MIDDLE * cosf(a)), 240 + (int)lroundf(MIDDLE * sinf(a)), 1 + 2 * fat, fat ? NAVY : CREAM);
  }
}

void ring(const Spot& at) {
  lay({at.x - 32, at.y - 32, at.x + 33, at.y + 33});
  for (int i = 0; i < 40; i++) {
    const float a = i * (6.2832f / 40);
    gfx565::circle(at.x + (int)lroundf(28 * cosf(a)), at.y + (int)lroundf(28 * sinf(a)), 3, WHITE);
  }
}

void stop(const Spot& at, int number) {
  char text[4];
  snprintf(text, sizeof text, "%d", number);
  lay({at.x - 18, at.y - 18, at.x + 19, at.y + 19});
  gfx565::circle(at.x, at.y, 17, NAVY);
  gfx565::circle(at.x, at.y, 14, SUN);
  line(FONT24, text, at.x, at.y, NAVY);
}
void dot(const Spot& at, int radius) {
  lay({at.x - radius, at.y - radius, at.x + radius + 1, at.y + radius + 1});
  gfx565::circle(at.x, at.y, radius, WHITE);
}

void done(const char* title, bool trip, const Stamp* stamps, int down) {
  pill(title, SUN, ASK);
  for (int i = 0; i < STOPS && !trip; i++) {   // 3 over 2; a trip shows its line instead
    const int row = i / 3, n = row ? STOPS - 3 : 3;
    stamp(stamps[i].place, 240 + (2 * (i % 3) - n + 1) * 56, 186 + row * 92, 66, stamps[i].gold);
  }
  button({trip ? "Find it" : "Again", SUN}, AGAIN, down == 0);
  button({"Passport", CREAM}, PASSPORT, down == 1);
}

void pages(bool onward, int down) {
  auto turn = [](const Box& b, int way, bool sunk) {
    button({"", CREAM}, b, sunk);
    const int x = (b.x0 + b.x1) / 2, y = (b.y0 + b.y1) / 2 - 2 + (sunk ? 3 : 0);
    const int tip[] = {x - way * 10, y - 16, x + way * 14, y, x - way * 10, y + 16};
    canvas::poly(tip, 3, NAVY);
  };
  turn(BEFORE, -1, down == 0);
  if (onward) turn(ONWARD, 1, down == 1);
}
}  // namespace whereabouts::view
