#include "launcher_icon.h"
#include "render.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "crc32.h"
#include "canvas.h"
#include "font.h"
#include "generated/fonts.h"
#include "palette.h"
#include "scope.h"

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; this draws every frame
#endif

namespace radar::paint {
using namespace canvas;
namespace {
constexpr uint16_t c565(uint32_t c) { return rgb888_to_565(c); }
constexpr uint16_t BG = c565(0x071B2E), RING_C = c565(0x2F8F72), FAINT = c565(0x1A4F4A), LETTER = c565(0xCFE8E0);
constexpr uint16_t RANGE_C = c565(0x7FD1B9), CALL = c565(0xF4F1DE), ALT = c565(0x8EC5FF), PANEL = c565(0x0E2E4A);
constexpr uint16_t ROUTE = c565(0xFFB86B);
constexpr uint16_t HOME_C = c565(0xFFD166);
constexpr uint16_t KIND_C[] = {c565(0xFFD166), c565(0x7BDFF2), c565(0xFF7B54)};   // airliner, small, military
constexpr int RANGE_X = CX + 10, RANGE_Y = CY + RING - 44;   // the range label, under the middle on the right


struct Pt { int x, y; };
Pt along(Pt from, float screenDeg, float len) {
  return {from.x + (int)lroundf(sinf(screenDeg * DEG) * len), from.y - (int)lroundf(cosf(screenDeg * DEG) * len)};
}
void bar(Pt a, Pt b, int w, uint16_t c) {   // a thick line, w either side
  const float ux = (float)(b.x - a.x), uy = (float)(b.y - a.y), l = fmaxf(1, sqrtf(ux * ux + uy * uy));
  const int nx = (int)lroundf(-uy / l * w), ny = (int)lroundf(ux / l * w);
  const int p[] = {a.x + nx, a.y + ny, b.x + nx, b.y + ny, b.x - nx, b.y - ny, a.x - nx, a.y - ny};
  poly(p, 4, c);
}
void textAt(const font::Font& f, const char* s, int cx, int cy, uint16_t c) {   // centered on (cx, cy)
  font::text(f, s, cx - font::textWidth(f, s) / 2, cy - f.lineHeight / 2, c);
}

void clear() { roundBox(FULL, 0, BG); }

// N, E, S, W around the ring, turned so `up` is at the top; the top one inside the ring, under the home sign.
constexpr int TOP_R = 148;
Pt cardinal(int i, int up) { return along({CX, CY}, screenDeg(i * 90.0f, up), i == up ? TOP_R : CARD_R); }

void scope(const View& v) {
  clear();
  for (int k = 4; k >= 1; k--) {   // outer ring bright, inner ones faint; each a ring, outside in
    disc(CX, CY, RING * k / 4, k == 4 ? RING_C : FAINT);
    disc(CX, CY, RING * k / 4 - 2, BG);
  }
  span(CY - 1, CX - RING, CX + RING, FAINT);
  span(CY, CX - RING, CX + RING, FAINT);
  for (int y = CY - RING; y < CY + RING; y++) span(y, CX - 1, CX + 1, FAINT);
  static const char* const CARD[] = {"N", "E", "S", "W"};
  for (int i = 0; i < 4; i++) {
    const Pt p = cardinal(i, v.up);
    textAt(radar::FONT24, CARD[i], p.x, p.y, LETTER);
  }
  char buf[12];
  rangeText(v.range, v.metric, buf, sizeof buf);
  font::text(radar::FONT24, buf, RANGE_X, RANGE_Y, RANGE_C);
}

// A non-live scope's words, in a panel above the middle (the menu button keeps the middle, home sits low).
constexpr int NOTE_Y = CY - 92;
void note(const char* s) {
  const font::Box b = {&radar::FONT24, 300, 0, 2, font::Align::CENTER};
  const int h = font::textHeight(radar::FONT24, s, b.w, b.spacing);
  roundBox({CX - 166, NOTE_Y - h / 2 - 18, CX + 166, NOTE_Y + h / 2 + 18}, 20, PANEL);
  font::textBox(b, s, CX - b.w / 2, NOTE_Y - h / 2, CALL);
}

void menuButton(bool newColors) {   // the scope's middle: three bars on a small amber disc; it answers taps out to MENU_HIT
  disc(MENU_CX * 3, MENU_CY * 3, MENU_R * 3, HOME_C);
  for (int k = -1; k <= 1; k++) roundBox({CX - 9, CY + k * 6 - 1, CX + 9, CY + k * 6 + 2}, 0, BG);
  constexpr int R = MENU_R + 3;   // the dot on the rim, the bars in sight
  if (newColors) ui::newDot565({MENU_CX - R, MENU_CY - R, 2 * R, 2 * R});
}

void plane(const air::Plane& p, Placed at, int up) {
  const uint16_t c = KIND_C[p.kind <= air::K_MILITARY ? p.kind : 0];
  if (!at.inside) { disc(at.x, at.y, 6, c); return; }
  const float heading = screenDeg(p.trackDeg, up), k = p.kind == air::K_SMALL ? 0.65f : 1.0f;
  const Pt mid = {at.x, at.y}, nose = along(mid, heading, 20 * k), back = along(mid, heading, -10 * k);
  // The speed line: it grows up to 576 knots, past nearly every jet, so any two compare; cut where it leaves the ring.
  Pt end = along(nose, heading, fminf(48, p.knots / 12.0f));
  for (int i = 0; i < 12 && (end.x - CX) * (end.x - CX) + (end.y - CY) * (end.y - CY) > RING * RING; i++)
    end = {(end.x + nose.x) / 2, (end.y + nose.y) / 2};
  if (p.knots > 0) bar(nose, end, 2, c);
  const Pt l = along(back, heading - 90, 8 * k), r = along(back, heading + 90, 8 * k);   // slim: the nose reads at once
  const int tri[] = {nose.x, nose.y, r.x, r.y, l.x, l.y};
  poly(tri, 3, c);
}

int lastSide(const Memory& m, uint32_t key) {
  const int prev = !m.cur;
  for (int i = 0; i < m.count[prev]; i++) if (m.sides[prev][i].key == key) return m.sides[prev][i].side;
  return -1;
}

constexpr uint16_t LINE_C[SHOWS] = {CALL, ROUTE, ALT};   // a label's words

// A plane's label: the lines picked in the menu that it has (flight, route, altitude), one under the other.
void tag(const air::Plane& p, Placed at, const View& v, Memory& m) {
  const bool* show = v.show;
  char alt[12];
  altText(p.altFt, v.metric, alt, sizeof alt);
  const char* line[SHOWS] = {p.call, p.route, alt};
  const font::Font& f = radar::FONT18;
  int w = 0, n = 0;
  for (int i = 0; i < SHOWS; i++)
    if (show[i] && line[i][0]) { n++; const int lw = font::textWidth(f, line[i]); w = lw > w ? lw : w; }
  if (!n) return;
  const uint32_t key = p.call[0] ? os::crc32(p.call, strlen(p.call)) : 0;
  const Tag t = tagFor({at.x, at.y, w, n * f.lineHeight, key ? lastSide(m, key) : -1}, {m.taken, m.nTaken});
  if (!t.ok) return;
  if (key && m.count[m.cur] < air::MAX_PLANES) m.sides[m.cur][m.count[m.cur]++] = {key, (int8_t)t.side};
  m.avoid({t.x - 3, t.y - 2, t.x + w + 3, t.y + n * f.lineHeight + 2});
  roundBox({t.x - 3, t.y - 1, t.x + w + 3, t.y + n * f.lineHeight + 1}, 4, BG);   // a backing: no ring or line through it
  for (int i = 0, y = t.y; i < SHOWS; i++)
    if (show[i] && line[i][0]) { font::text(f, line[i], t.x, y, LINE_C[i]); y += f.lineHeight; }
}

void live(const View& v, bool words) {   // words false: the planes alone (under the how-to card, whose lines go there)
  const air::Snapshot& s = *v.snap;
  Memory& m = *v.mem;
  Placed* at = m.at;
  const float ringKm = rangeKm(v.range, v.metric);
  for (int i = 0; i < s.n; i++) {   // each plane flown on from its last fetch, so they glide instead of jumping
    const air::Plane& p = s.planes[i];
    const float km = p.knots * 1.852f / 3600 * (float)v.ageSec;
    at[i] = place(p.eastKm + sinf(p.trackDeg * DEG) * km, p.northKm + cosf(p.trackDeg * DEG) * km, v.up, ringKm);
  }
  menuButton(v.newColors);   // under the planes: the one right over home stays in sight
  for (int i = 0; i < s.n; i++) plane(s.planes[i], at[i], v.up);
  if (!words) return;
  if (!s.n) { note("No planes nearby right now."); return; }
  if (!v.show[SHOW_CALL] && !v.show[SHOW_ROUTE] && !v.show[SHOW_ALT]) return;
  m.nTaken = 0;
  const int mb = MENU_R * 3 + 4, sx = ui::SIGN_CX * 3;
  m.avoid({CX - mb, CY - mb, CX + mb, CY + mb});
  m.avoid({sx - 36, 0, sx + 38, ui::SIGN_CY * 3 + 38});   // the home sign
  char buf[12];
  rangeText(v.range, v.metric, buf, sizeof buf);
  m.avoid({RANGE_X, RANGE_Y, RANGE_X + font::textWidth(radar::FONT24, buf), RANGE_Y + radar::FONT24.lineHeight});
  for (int i = 0; i < 4; i++) {   // N, E, S, W
    const Pt p = cardinal(i, v.up);
    m.avoid({p.x - 16, p.y - 18, p.x + 16, p.y + 18});
  }
  for (int i = 0; i < s.n; i++) if (at[i].inside) m.avoid({at[i].x - 12, at[i].y - 12, at[i].x + 12, at[i].y + 12});
  m.cur = !m.cur;
  m.count[m.cur] = 0;
  for (int i = 0; i < s.n; i++) if (at[i].inside) tag(s.planes[i], at[i], v, m);
}

// A logical box as a button: amber when picked, night panel otherwise, its word in the middle.
void button(const ui::Box& b, const char* word, bool picked, const font::Font& f = radar::FONT24) {
  const int x = b.x * 3, y = b.y * 3, w = b.w * 3, h = b.h * 3;
  roundBox({x, y, x + w, y + h}, 14, picked ? HOME_C : PANEL);
  textAt(f, word, x + w / 2, y + h / 2, picked ? BG : CALL);
}
void menu(const View& v) {
  clear();
  textAt(radar::FONT18, "Which way is up", CX, 31 * 3, LETTER);
  static const char* const UP[] = {"N", "E", "S", "W"};
  for (int i = 0; i < 4; i++) button(upBox(i), UP[i], v.up == i);
  textAt(radar::FONT18, v.metric ? "Range in km, alt in meters" : "Range in miles, alt in feet", CX, 64 * 3, LETTER);
  char buf[8];
  for (int i = 0; i < RANGES; i++) {
    snprintf(buf, sizeof buf, "%d", v.metric ? RANGE_KM[i] : RANGE_MI[i]);
    button(rangeBox(i), buf, v.range == i);
  }
  button(unitBox(0), "mi", !v.metric);
  button(unitBox(1), "km", v.metric);
  textAt(radar::FONT18, "Show on planes", CX, 97 * 3, LETTER);
  static const char* const SHOW[SHOWS] = {"Flight", "Route", "Alt"};
  for (int i = 0; i < SHOWS; i++) button(showBox(i), SHOW[i], v.show[i], radar::FONT18);
  textAt(radar::FONT18, v.spot, CX, 128 * 3, RANGE_C);
  button(PAGE_BOX, "Colors", false);
  if (v.newColors) ui::newDot565(PAGE_BOX);
}

// What the scope's signs mean, each drawn by the code that draws it there.
constexpr int KEY_X = 74, KEY_WORDS = 126;   // the signs' middle, where the words start
constexpr int keyY(int row) { return 105 + row * 37; }
void keyWords(int row, const char* s) { font::text(radar::FONT24, s, KEY_WORDS, keyY(row) - radar::FONT24.lineHeight / 2, CALL); }
void keySample(int row, const char* sample, const char* s, uint16_t c) {   // a label's line, then what it says
  font::text(radar::FONT18, sample, KEY_X - 24, keyY(row) - radar::FONT18.lineHeight / 2, c);
  font::text(radar::FONT24, s, KEY_WORDS + 24, keyY(row) - radar::FONT24.lineHeight / 2, CALL);
}
void colors(const View& v) {
  clear();
  static const char* const KIND[] = {"Big or other plane", "Small plane", "Military plane"};   // by air::Kind
  air::Plane p{};
  p.trackDeg = 90;
  for (int i = 0; i <= air::K_MILITARY; i++) {
    p.kind = (air::Kind)i;
    plane(p, {KEY_X - 5, keyY(i), true}, 0);
    plane(p, {KEY_X + (i - 1) * 20, keyY(4), false}, 0);
    keyWords(i, KIND[i]);
  }
  p.kind = air::K_AIRLINER;
  p.knots = 450;
  plane(p, {KEY_X - 24, keyY(3), true}, 0);
  keyWords(3, "Goes here. Long=fast");
  keyWords(4, "Plane farther away");
  char alt[12];
  altText(8650, v.metric, alt, sizeof alt);
  keySample(5, "DAL88", "Flight number", LINE_C[SHOW_CALL]);
  keySample(6, "SEA-ATL", "From and to", LINE_C[SHOW_ROUTE]);
  keySample(7, alt, "How high", LINE_C[SHOW_ALT]);
  button(PAGE_BOX, "Options", false);
}

// The how-to card (os/api/howto.h) in the scope's colors: cream words, amber ripple and pill, a sea-green board.
void cardText(const char* s, int cx, int top, uint16_t c, bool big) {
  const font::Font& f = big ? radar::FONT32 : radar::FONT24;
  font::text(f, s, cx - font::textWidth(f, s) / 2, top, c);
}
constexpr howto::Look LOOK = {CALL, HOME_C, FAINT, RING_C, BG, c565(0xE8B890), BG, cardText};
}  // namespace

void draw(const View& v) {   // the menu pages' sign goes back to the scope; everywhere else it goes home
  const bool inMenu = v.page == P_MENU || v.page == P_COLORS;
  if (v.page == P_MENU) menu(v);
  else if (v.page == P_COLORS) colors(v);
  else {
    const bool words = v.page != P_CARD;   // the card's text covers the scope's
    scope(v);
    if (v.snap->state == air::S_LIVE) live(v, words);
    else { menuButton(v.newColors); if (words) note(stateText(v.snap->state)); }
    if (v.page == P_CARD) howto::draw(*v.card, LINES, LOOK);
  }
  ui::sign565(inMenu, v.signDown);
}

const gfx::Sprite& icon() { return LAUNCHER_ICON; }

}  // namespace radar::paint
