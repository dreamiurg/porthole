#include "view.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <bitset>
#include <utility>
#include "font.h"
#include "generated/big.h"
#include "generated/fonts.h"
#include "generated/shapes.h"
#include "gfx565.h"
#include "globe.h"
#include "ground.h"
#include "utf8.h"

namespace fifty::view {
namespace {
constexpr int R = 14;        // of every corner
constexpr int TIGHT = -8;    // between lines: Overpass leaves a lot
constexpr int LOWEST = 450;  // of a sign or a button: the dots run along the rim below
int wide(const Box& b) { return b.x1 - b.x0; }
int midX(const Box& b) { return (b.x0 + b.x1) / 2; }
int midY(const Box& b) { return (b.y0 + b.y1) / 2; }
void lay(const Box& b) { ground::mark(b.x0, b.y0, wide(b), b.y1 - b.y0); }   // the map comes back under it next frame
void line(const font::Font& f, const char* s, int cx, int cy, uint16_t ink) {   // cy: of its capitals
  font::text(f, s, cx - font::textWidth(f, s) / 2, cy - f.lineHeight / 2 + 1, ink);
}
// Centered on cx and cy, each line on its own: a space where it breaks would push it aside.
void words(const char* s, int cx, int cy, int w, uint16_t ink) {
  constexpr int LINES = 6;
  uint16_t starts[LINES];
  const int n = std::min(LINES, font::wrap(FONT24, s, w, starts, LINES));
  while (w > 160 && font::wrap(FONT24, s, w - 10, starts, LINES) == n) w -= 10;   // even lines: no word alone on the last
  font::wrap(FONT24, s, w, starts, LINES);
  for (int i = 0; i < n; i++) {
    char one[96];
    int len = std::min<int>((i + 1 < n ? starts[i + 1] : strlen(s)) - starts[i], sizeof one - 1);
    while (len && strchr(" \n", s[starts[i] + len - 1])) len--;
    snprintf(one, sizeof one, "%.*s", len, s + starts[i]);
    line(FONT24, one, cx, cy + (2 * i - n + 1) * (FONT24.lineHeight + TIGHT) / 2, ink);
  }
}
// A road sign: its rim, a line inside it, its face.
struct Face { uint16_t rim, line, face; };
constexpr Face ASKS = {GREEN, WHITE, GREEN}, TELLS = {YELLOW, INK, YELLOW};
void board(const Box& b, const Face& f) {
  lay(b);
  canvas::roundBox(b, R - 2, f.rim);
  canvas::roundBox({b.x0 + 3, b.y0 + 3, b.x1 - 3, b.y1 - 3}, R - 5, f.line);
  canvas::roundBox({b.x0 + 6, b.y0 + 6, b.x1 - 6, b.y1 - 6}, R - 8, f.face);
}
// How far below the middle a box this wide may reach: 12 px from the edge of the glass (one rule for every globe screen).
int reach(int w) {
  const float in = 228 - R, half = std::max(0.f, w / 2.f - R);
  return std::min({226, LOWEST - 240, R + (int)sqrtf(in * in - half * half)});
}
uint16_t mix(uint16_t a, uint16_t b, int of4) {   // of4 quarters of b
  auto part = [&](int shift, int mask) { return (((a >> shift & mask) * (4 - of4) + (b >> shift & mask) * of4 + 2) / 4) << shift; };
  return (uint16_t)(part(11, 31) | part(5, 63) | part(0, 31));
}
constexpr uint32_t RIMS[TINTS] = {0x8a5a12, 0x1f7a4a, 0x1f5fa8, 0x0f7477, 0x6a3d94, 0xb8322a};   // of plates, after the state's tint
uint16_t rimOf(int state) { return rgb888_to_565(RIMS[tint(state)]); }
}  // namespace

Box ask(const char* text) {
  constexpr int TOP = 76, HIGH = 44, MOST = 300;
  char caps[48];
  utf8::copy(caps, sizeof caps, text);
  utf8::upper(caps);
  const font::Font& f = font::textWidth(FONT32, caps) <= MOST ? FONT32 : FONT24;
  const int half = font::textWidth(f, caps) / 2 + 18;
  const Box b = {240 - half, TOP, 240 + half, TOP + HIGH};
  board(b, ASKS);
  line(f, caps, 240, midY(b), WHITE);
  return b;
}

Box hint(const char* text) {
  constexpr int MOST = 268;   // "That is New Hampshire." on one line
  const int w = std::min(MOST, font::textWidth(FONT24, text)), h = font::textHeight(FONT24, text, w + 1, TIGHT);
  const int half = w / 2 + 18, bottom = 240 + reach(2 * half);
  const Box b = {240 - half, bottom - h - 6, 240 + half, bottom};
  board(b, TELLS);
  words(text, 240, midY(b), w + 1, INK);
  return b;
}

Box leave() {   // plain words on a plate, dark as the arrow: no road sign, no button
  constexpr const char* TEXT = "Hold to leave";
  const int half = font::textWidth(FONT24, TEXT) / 2 + 18;
  const Box b = {240 - half, 76, 240 + half, 116};
  lay(b);
  canvas::roundBox(b, R, INK);
  line(FONT24, TEXT, 240, midY(b), WHITE);
  return b;
}

namespace {
int raise(const Box& b, Kind kind, bool down) {   // how far it sinks
  constexpr canvas::Raised BUILT[] = {{MOSS, LEAF, GREEN}, {INK, PAPER, YELLOW}, {INK, WHITE, rgb888_to_565(0xe6ebee)}};
  lay(b);
  return canvas::raised(b, R, BUILT[(int)kind], down);
}
}  // namespace

void button(const Label& l, const Box& b, bool down) {
  const int sink = raise(b, l.kind, down);
  line(FONT24, l.text, midX(b), midY(b) - 2 + sink, l.kind == Kind::GO ? WHITE : INK);
}

void plate(int state, int cx, int cy, bool gold) {
  const Box b = {cx - PLATE_W / 2, cy - PLATE_H / 2, cx + PLATE_W / 2, cy + PLATE_H / 2};
  auto in = [&](int by, int r, uint16_t c) { canvas::roundBox({b.x0 + by, b.y0 + by, b.x1 - by, b.y1 - by}, r, c); };
  lay(b);
  const uint16_t rim = rimOf(state);
  in(0, 9, gold ? GOLD : PAPER);
  if (gold) in(2, 8, YELLOW);
  in(gold ? 5 : 3, 6, rim);
  in(gold ? 7 : 6, 4, PAPER);
  line(FONT24, LANDS[state].code, cx, cy, rim);
}

namespace {
template <class Put> void eachPixel(int state, const Box& b, Put put) {   // put(x, y, quarters of it)
  std::bitset<96 * 96> bits;
  const Shape& s = SHAPES[state];
  for (int i = s.first, at = 0; i < s.first + s.bytes; i += 2) {
    at += SHAPE_RUNS[i];
    for (int n = SHAPE_RUNS[i + 1]; n--;) bits.set(at++);
  }
  const float k = std::max({1.f, (float)s.width / wide(b), (float)s.height / (b.y1 - b.y0)}) / 2;
  const int w = (int)(s.width / k / 2), h = (int)(s.height / k / 2), x0 = midX(b) - w / 2, y0 = midY(b) - h / 2;
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    int on = 0;
    for (int j = 0; j < 4; j++) on += bits[(int)((2 * y + j / 2) * k) * s.width + (int)((2 * x + j % 2) * k)];
    if (on) put(x0 + x, y0 + y, on);
  }
}
}  // namespace

void shape(int state, const Box& b, uint16_t ink, uint16_t paper) {
  eachPixel(state, b, [=](int x, int y, int on) { gfx565::pixel(x, y, mix(paper, ink, on)); });
}

void make(Pictures& p) {
  memset(&p, 0, sizeof p);
  constexpr Box ALL = {0, 0, PICTURE, PICTURE};
  for (Part part : {Part::LOWER, Part::ALASKA}) eachRun(part, PICTURE, [&](int y, int x0, int x1) { memset(p.of4[(int)part][y] + x0, 4, x1 - x0); });
  eachPixel(HAWAII_AT, ALL, [&](int x, int y, int on) { p.of4[(int)Part::HAWAII][y][x] = (uint8_t)on; });
}

void key(const Pictures& p, int i, bool back, bool glows, bool down) {
  const Box& b = KEYS[i];
  lay(b);
  constexpr canvas::Raised PLAIN = {INK, WHITE, rgb888_to_565(0xe6ebee)}, LIT = {INK, WHITE, YELLOW};
  const canvas::Raised& face = glows ? LIT : PLAIN;
  const int x0 = midX(b) - PICTURE / 2, y0 = midY(b) - PICTURE / 2 - 2 + canvas::raised(b, wide(b) / 2, face, down);
  const auto& of4 = p.of4[back ? 0 : i + 1];
  for (int y = 0; y < PICTURE; y++) for (int x = 0; x < PICTURE; x++) if (of4[y][x]) gfx565::pixel(x0 + x, y0 + y, mix(face.face, GREEN, of4[y][x]));
}

void dots(int done) {
  for (int i = 0; i < STOPS; i++) {
    const float a = ((STOPS - 1) / 2.f - i) * 0.085f;
    const int x = 240 + (int)lroundf(224 * sinf(-a)), y = 240 + (int)lroundf(224 * cosf(a));
    lay({x - 8, y - 8, x + 9, y + 9});
    gfx565::circle(x, y, 8, INK);
    gfx565::circle(x, y, 5, i < done ? YELLOW : KERB);
  }
}

// ---- on the map

void ring(const Spot& at, int radius) {
  lay({at.x - radius - 5, at.y - radius - 5, at.x + radius + 6, at.y + radius + 6});
  const int n = radius * 4;
  for (int fat : {4, 2}) for (int i = 0; i < n; i++) {
    const float a = i * 6.2832f / n;
    gfx565::circle(at.x + (int)lroundf(radius * cosf(a)), at.y + (int)lroundf(radius * sinf(a)), fat, fat == 4 ? INK : WHITE);
  }
}

void arrow(int x, int y, earth::Lead::Step way, int length, float along) {
  constexpr int HEAD = 34, HALF = 24, DASH = 17, GAP = 11, FAT = 6;
  const int tx = x + way.x * length, ty = y + way.y * length;
  lay({std::min(x, tx) - 34, std::min(y, ty) - 34, std::max(x, tx) + 35, std::max(y, ty) + 35});
  auto quad = [&](int from, int to, int half, uint16_t c) {   // along the way, across it
    const int ax = x + way.x * from, ay = y + way.y * from, bx = x + way.x * to, by = y + way.y * to;
    const int px = way.y ? half : 0, py = way.x ? half : 0;
    gfx565::rect(std::min(ax, bx) - px, std::min(ay, by) - py, abs(bx - ax) + 2 * px, abs(by - ay) + 2 * py, c);
  };
  auto tip = [&](int grow, uint16_t c) {
    const int foot = length - HEAD - grow, half = HALF + 2 * grow, end = length + 2 * grow;
    const int p[] = {x + way.x * foot - way.y * half, y + way.y * foot + way.x * half, x + way.x * end, y + way.y * end, x + way.x * foot + way.y * half, y + way.y * foot - way.x * half};
    canvas::poly(p, 3, c);
  };
  quad(-3, length - HEAD, FAT + 5, INK);   // a strip of road
  tip(4, INK);
  for (int at = 0; at < length - HEAD - 4; at += DASH + GAP) quad(at, std::min(at + DASH, length - HEAD), FAT, WHITE);
  tip(0, WHITE);
  const int fx = x + (int)(way.x * along * (length - 20)), fy = y + (int)(way.y * along * (length - 20));
  gfx565::circle(fx, fy, 19, INK);
  gfx565::circle(fx, fy, 16, YELLOW);
  gfx565::circle(fx, fy, 9, PAPER);
}

void dash(const Spot& at, int radius, bool shortest) {
  lay({at.x - radius - 2, at.y - radius - 2, at.x + radius + 3, at.y + radius + 3});
  gfx565::circle(at.x, at.y, radius + 2, INK);
  gfx565::circle(at.x, at.y, radius, shortest ? YELLOW : WHITE);
}

void car(const Spot& at) {
  const int x = at.x, y = at.y;
  lay({x - 22, y - 22, x + 23, y + 23});
  gfx565::circle(x, y, 22, INK);
  gfx565::circle(x, y, 19, PAPER);
  canvas::roundBox({x - 9, y - 11, x + 9, y + 2}, 4, RED);
  gfx565::rect(x - 6, y - 8, 5, 6, KERB);
  gfx565::rect(x + 1, y - 8, 5, 6, KERB);
  canvas::roundBox({x - 14, y - 2, x + 14, y + 8}, 4, RED);
  for (int side : {-8, 8}) { gfx565::circle(x + side, y + 8, 5, INK); gfx565::circle(x + side, y + 8, 2, MUTED); }
}

void star(const Spot& at, int radius, uint16_t ink) {
  const int out = radius + 4;
  lay({at.x - out - 2, at.y - out - 2, at.x + out + 3, at.y + out + 3});
  for (int fat : {4, 0}) for (int i = 0; i < 5; i++) {
    const float a = i * 1.25664f - 1.5708f, r = radius + fat * 1.6f, in = radius * 0.42f + fat * 0.9f;
    auto x = [&](float turn, float by) { return at.x + (int)lroundf(by * cosf(a + turn)); };
    auto y = [&](float turn, float by) { return at.y + (int)lroundf(by * sinf(a + turn)); };
    const int p[] = {at.x, at.y, x(-0.62832f, in), y(-0.62832f, in), x(0, r), y(0, r), x(0.62832f, in), y(0.62832f, in)};
    canvas::poly(p, 4, fat ? INK : ink);
  }
}

void goalSign(const Spot& goal, int low) {
  constexpr int RADIUS = 27, OFF = 46;       // OFF: from the words, its point included
  auto toward = [&](float x, float y) {
    const float dx = goal.x - x, dy = goal.y - y, far = std::max(1.f, hypotf(dx, dy));
    return std::pair{dx / far, dy / far};
  };
  const auto [outX, outY] = toward(240, 240);
  int x = 240 + (int)(outX * 182), y = 240 + (int)(outY * 182);
  if (gfx565::inCircle(goal.x, goal.y, 24)) { x = goal.x; y = goal.y; }   // words lie on it
  if (y < 160 || y > low - OFF) {            // between the green sign and the yellow one
    y = std::clamp(y, 160, low - OFF);
    const int rim = (int)sqrtf(182.f * 182 - (y - 240) * (y - 240));
    x = x == goal.x ? std::clamp(x, 240 - rim, 240 + rim) : 240 + (outX < 0 ? -1 : 1) * rim;
  }
  const auto [ux, uy] = toward(x, y);
  lay({x - 44, y - 44, x + 45, y + 45});
  auto tip = [&, ux = ux, uy = uy](float grow, uint16_t c) {
    const float end = RADIUS + 14 + grow * 1.5f, foot = RADIUS - 6, half = 17 + grow;
    const int p[] = {x + (int)(ux * foot - uy * half), y + (int)(uy * foot + ux * half), x + (int)(ux * end), y + (int)(uy * end), x + (int)(ux * foot + uy * half), y + (int)(uy * foot - ux * half)};
    canvas::poly(p, 3, c);
  };
  tip(3, WHITE);
  gfx565::circle(x, y, RADIUS + 3, WHITE);
  tip(0, GREEN);
  gfx565::circle(x, y, RADIUS, GREEN);
  star({x, y, true}, 14);
}

// ---- pages and cards

void page() {
  lay(canvas::FULL);
  gfx565::clear(ROAD);
}

namespace {
void picture(int mode, int x, int y) {   // what a way to play is about, for who does not read yet
  constexpr int TEXAS = 2;
  switch (mode) {
    case 0:   // a magnifying glass
      for (int i = 0; i < 14; i++) gfx565::circle(x + 7 + i * 2 / 3, y + 7 + i * 2 / 3, 4, WHITE);
      gfx565::circle(x - 3, y - 3, 14, WHITE);
      gfx565::circle(x - 3, y - 3, 9, GREEN);
      return;
    case 1: shape(TEXAS, {x - 20, y - 20, x + 20, y + 20}, WHITE, GREEN); return;
    case 2: gfx565::circle(x, y, 19, YELLOW); line(FONT32, "?", x, y, INK); return;
    default: car({x, y, true});
  }
}
}  // namespace

void menu(int down, bool travelled) {
  ask("Fifty states");
  static constexpr const char* MODES[4] = {"Find it", "Shapes", "Mystery", "Road trip"};
  for (int i = 0; i < 4; i++) {
    const Box& b = MENU[i];
    const int y = midY(b) - 2 + raise(b, Kind::GO, down == i);
    picture(i, b.x0 + 36, y);
    line(FONT24, MODES[i], b.x0 + 64 + (wide(b) - 74) / 2, y, WHITE);
  }
  button({"My plates", Kind::PLAIN}, MENU[4], down == 4);
  if (!travelled) return;   // today's trip is done: a tick on its corner
  const int x = MENU[3].x1 - 8, y = MENU[3].y0 + 6;
  lay({x - 16, y - 16, x + 17, y + 17});
  gfx565::circle(x, y, 15, INK);
  gfx565::circle(x, y, 12, YELLOW);
  for (int i = 0; i < 4; i++) gfx565::circle(x - 6 + i, y + i, 2, INK);
  for (int i = 0; i < 9; i++) gfx565::circle(x - 2 + i, y + 3 - i, 2, INK);
}

void whoseShape(int state) {
  board(WHOSE, ASKS);
  shape(state, {WHOSE.x0 + 14, WHOSE.y0 + 10, WHOSE.x1 - 14, WHOSE.y1 - 32}, WHITE, GREEN);
  line(FONT24, "Who is it?", 240, WHOSE.y1 - 20, WHITE);
}

void band(const Question& q, const Round& r, int down, const char* title) {
  lay({0, BAND_TOP - 4, 480, 480});
  gfx565::rect(0, BAND_TOP - 4, 480, 4, WHITE);
  gfx565::rect(0, BAND_TOP, 480, 480 - BAND_TOP, ROAD);
  line(FONT24, title, 240, BAND_TOP + 21, YELLOW);
  for (int i = 0; i < 3; i++) {
    const Box& b = BAND[i];
    const bool out = r.dimmed(i);
    const uint16_t paper = out ? KERB : i == down ? YELLOW : PAPER;
    canvas::roundBox(b, 10, paper);
    shape(q.choice[i], {b.x0 + 7, b.y0 + 7, b.x1 - 7, b.y1 - 7}, out ? ROAD : GREEN, paper);
  }
}

namespace {
void fresh(int cx, int cy) {   // hung on a plate that was not on the wall before
  const Box b = {cx - 33, cy - 13, cx + 33, cy + 13};
  lay(b);
  canvas::roundBox(b, 9, INK);
  canvas::roundBox({b.x0 + 2, b.y0 + 2, b.x1 - 2, b.y1 - 2}, 7, YELLOW);
  line(FONT24, "NEW", cx, cy, INK);
}
}  // namespace

void factCard(const Plate& p, const Label& next, bool down) {
  constexpr int HALF = 170, FOOT = 382, TEXT = 300;
  const char* text = STATES[p.state].facts[p.fact];
  const int high = font::textHeight(FONT24, text, TEXT, TIGHT), top = FOOT - high - 72;
  board({240 - HALF, top, 240 + HALF, FOOT}, ASKS);
  char caps[48];
  utf8::copy(caps, sizeof caps, STATES[p.state].name);
  utf8::upper(caps);
  line(FONT32, caps, 240, top + 46, WHITE);
  words(text, 240, FOOT - 9 - high / 2, TEXT, WHITE);
  plate(p.state, 240, top, p.gold);
  if (p.first) fresh(240 + PLATE_W / 2 + 22, top);
  button(next, NEXT, down);
}

void clueCard(const Question& q, int clue, int down) {
  const Box b = {66, 136, 414, 300};
  board(b, TELLS);
  char count[16];
  snprintf(count, sizeof count, "Clue %d of %d", clue, CLUES);
  line(FONT24, count, 240, b.y0 + 28, INK);
  words(STATES[q.state].clues[clue - 1], 240, b.y0 + 96, 300, INK);
  const bool more = clue < CLUES;
  button({more ? "Next clue" : "First clue", Kind::PLAIN}, LEFT, down == 0);
  button({more ? "I know!" : "Let's look!", Kind::MAIN}, RIGHT, down == 1);
}

void done(const char* title, const Plate* plates, int down) {
  page();
  ask(title);
  for (int i = 0; i < STOPS; i++) {   // 3 over 2
    const int row = i / 3, n = row ? STOPS - 3 : 3;
    const int x = 240 + (2 * (i % 3) - n + 1) * 52, y = 184 + row * 80;
    plate(plates[i].state, x, y, plates[i].gold);
    if (plates[i].first) fresh(x, y + 32);
  }
  button({"Again", Kind::MAIN}, AGAIN, down == 0);
  button({"Plates", Kind::PLAIN}, PLATES, down == 1);
}

void arrived(const char* title, const char* ways, int down) {
  ask(title);
  const int w = font::textWidth(FONT24, ways) / (strchr(ways, '\n') ? 2 : 1);
  const Box b = {240 - std::max(150, w / 2 + 30), 276, 240 + std::max(150, w / 2 + 30), 346};
  board(b, TELLS);
  words(ways, 240, midY(b), wide(b) - 20, INK);
  button({"New trip", Kind::MAIN}, AGAIN, down == 0);
  button({"Plates", Kind::PLAIN}, PLATES, down == 1);
}

// ---- the plate wall

int stateAt(int page, int i) {   // in the order they are met: pack after pack
  int at = page * SLOTS + i, pack = 0;
  while (at >= count(packBits(pack))) at -= count(packBits(pack++));
  uint64_t set = packBits(pack);
  while (at--) set &= set - 1;
  return __builtin_ctzll(set);
}
namespace {
struct At { int x, y; float tilt; };
At place(int i) {   // down the right side, up the left, clear of the sign home and of the arrows
  constexpr int SIDE = SLOTS / 2;
  constexpr float TOP = -160, FOOT = 140, RIM_X = 184, RIM_Y = 190;   // from the middle
  const float y = i < SIDE ? TOP + (FOOT - TOP) * i / (SIDE - 1) : FOOT - (FOOT - TOP) * (i - SIDE) / (SIDE - 1);
  const float c = -y / RIM_Y, w = sqrtf(1 - c * c), side = i < SIDE ? 1 : -1;
  return {240 + (int)(side * RIM_X * w), 240 + (int)y, 0.32f * side * w * c};
}
// Drawn straight in the middle of the page, then turned a little and set down.
void hang(const At& at, Bench& bench) {
  const int x0 = 240 - PLATE_W / 2, y0 = 240 - PLATE_H / 2;
  for (int y = 0; y < PLATE_H; y++) memcpy(bench.px + y * PLATE_W, gfx565::fb + (y0 + y) * gfx565::W + x0, PLATE_W * 2);
  const float c = cosf(at.tilt), s = sinf(at.tilt);
  auto from = [&](int x, int y) {
    return (unsigned)x < PLATE_W && (unsigned)y < PLATE_H ? bench.px[y * PLATE_W + x] : ROAD;
  };
  for (int y = -PLATE_H / 2 - 7; y < PLATE_H / 2 + 7; y++) for (int x = -PLATE_W / 2 - 5; x < PLATE_W / 2 + 5; x++) {
    const float u = x * c + y * s + PLATE_W / 2, v = y * c - x * s + PLATE_H / 2;
    const int i = (int)floorf(u), j = (int)floorf(v), du = (int)((u - i) * 4 + 0.5f), dv = (int)((v - j) * 4 + 0.5f);
    const uint16_t px = mix(mix(from(i, j), from(i + 1, j), du), mix(from(i, j + 1), from(i + 1, j + 1), du), dv);
    if (px != ROAD) gfx565::pixel(at.x + x, at.y + y, px);
  }
}
void blank(const At& at) {   // where a plate will hang
  constexpr int HALF_W = PLATE_W / 2 - 3, HALF_H = PLATE_H / 2 - 3;
  const float c = cosf(at.tilt), s = sinf(at.tilt);
  auto dot = [&](int x, int y) { gfx565::circle(at.x + (int)lroundf(x * c - y * s), at.y + (int)lroundf(x * s + y * c), 1, KERB); };
  for (int x = -HALF_W; x <= HALF_W; x++) if ((x + HALF_W) % 12 < 7) { dot(x, -HALF_H); dot(x, HALF_H); }
  for (int y = -HALF_H; y <= HALF_H; y++) if ((y + HALF_H) % 12 < 7) { dot(-HALF_W, y); dot(HALF_W, y); }
}
void turner(const Box& b, int way, bool sunk) {
  const int x = midX(b), y = midY(b) - 2 + raise(b, Kind::PLAIN, sunk);
  const int tip[] = {x - way * 9, y - 14, x + way * 13, y, x - way * 9, y + 14};
  canvas::poly(tip, 3, INK);
}
}  // namespace

Box slot(int i) {
  const At at = place(i);
  return {at.x - 39, at.y - 30, at.x + 39, at.y + 30};
}

void wall(const Save& s, int page, int missing, int down, Bench& bench) {
  view::page();
  for (int i = 0; i < SLOTS; i++) {
    const int state = stateAt(page, i);
    if (has(s.found, state)) plate(state, 240, 240, has(s.gold, state));
    else line(FONT24, LANDS[state].code, 240, 240, state == missing ? YELLOW : MUTED);
    hang(place(i), bench);
    gfx565::rect(240 - PLATE_W / 2, 240 - PLATE_H / 2, PLATE_W, PLATE_H, ROAD);
  }
  for (int i = 0; i < SLOTS; i++) if (!has(s.found, stateAt(page, i))) blank(place(i));
  char text[24];
  snprintf(text, sizeof text, "%d", count(s.found));
  line(FONT72, text, 240, 148, count(s.found) == N_STATES ? YELLOW : WHITE);
  snprintf(text, sizeof text, "of %d states", N_STATES);
  line(FONT24, missing < 0 ? text : STATES[missing].name, 240, 204, missing < 0 ? MUTED : YELLOW);
  for (int r = 0, y = 228; r < (int)(sizeof REGIONS / sizeof *REGIONS); r++, y += 30) {
    int have = 0, all = 0;
    for (int p = 0; p < N_STATES; p++) if (STATES[p].region == r) { all++; have += has(s.found, p); }
    line(FONT24, REGIONS[r], 238 - font::textWidth(FONT24, REGIONS[r]) / 2, y + 10, MUTED);
    canvas::roundBox({250, y + 2, 340, y + 18}, 6, KERB);
    if (have) canvas::roundBox({250, y + 2, 250 + std::max(12, 90 * have / all), y + 18}, 6, have == all ? YELLOW : LEAF);
  }
  turner(BEFORE, -1, down == 0);
  turner(ONWARD, 1, down == 1);
}
}  // namespace fifty::view
