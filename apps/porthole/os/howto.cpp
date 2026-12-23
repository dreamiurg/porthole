#include "howto.h"
#include <math.h>
#include "canvas.h"
#include "gfx565.h"

namespace howto {
namespace {
constexpr int CX = RING_X, PIC_Y = RING_Y, DOT_R = RING_DOT, DOTS = RING_DOTS;

void hand(int x, int y, int w, int h, const Look& l) { canvas::roundBox({x, y, x + w, y + h}, w / 2, l.skin); }

// An ellipse turned by `deg` (clockwise), filled row by row.
struct Oval { int cx, cy, rx, ry; };
void ellipseTurned(Oval o, float deg, uint16_t c) {
  const int cx = o.cx, cy = o.cy, rx = o.rx, ry = o.ry;
  const float a = deg * 0.017453f, cs = cosf(a), sn = sinf(a);
  const float A = cs * cs / (rx * rx) + sn * sn / (ry * ry), B = 2 * cs * sn * (1.0f / (rx * rx) - 1.0f / (ry * ry)),
              C = sn * sn / (rx * rx) + cs * cs / (ry * ry);
  const int h = rx > ry ? rx : ry;
  for (int y = -h; y <= h; y++) {   // A x^2 + B x y + C y^2 <= 1, solved for x on each row
    const float b = B * y, d = b * b - 4 * A * (C * y * y - 1);
    if (d < 0) continue;
    const float r = sqrtf(d);
    canvas::span(cy + y, cx + (int)floorf((-b - r) / (2 * A)), cx + (int)ceilf((-b + r) / (2 * A)) + 1, c);
  }
}
// A hand gripping at (x, y) on the board's rim.
void grip(int x, int y, int w, int h, const Look& l) { hand(x - w / 2, y - h / 2, w, h, l); }

// One picture language for every game: the board and hands in three poses, in the game's colors. `deg` turns it: the
// lines' state rocks it to show the start move (a wheel turned, a tray tipped).
void picture(Pose p, int cy, const Look& l, float deg) {
  const float a = deg * 0.017453f, cs = cosf(a), sn = sinf(a);
  if (p == TRAY) {
    ellipseTurned({CX, cy, 74, 28}, deg, l.board);
    ellipseTurned({CX, cy - 2, 62, 20}, deg, l.glass);
    grip(CX - (int)(cs * 77), cy + 22 - (int)(sn * 77), 30, 40, l);
    grip(CX + (int)(cs * 77), cy + 22 + (int)(sn * 77), 30, 40, l);
    return;
  }
  canvas::disc(CX, cy, 62, l.board);
  canvas::disc(CX, cy, 50, l.glass);
  if (p == WHEEL) {   // gripped at nine and three o'clock, a dot at twelve to show the turn
    canvas::disc(CX + (int)(sn * 40), cy - (int)(cs * 40), 7, l.accent);
    grip(CX - (int)(cs * 65), cy - (int)(sn * 65), 30, 46, l);
    grip(CX + (int)(cs * 65), cy + (int)(sn * 65), 30, 46, l);
    return;
  }
  for (int i = 0; i < 24; i++) {   // TAP: a ripple where the finger lands, the finger from below
    const float t = i * 6.2832f / 24;
    canvas::disc(CX + (int)(cosf(t) * 22), cy + (int)(sinf(t) * 22), 3, l.accent);
  }
  canvas::roundBox({CX - 13, cy, CX + 13, cy + 100}, 13, l.skin);
}
void ring(float full, const Look& l) {
  for (int i = 0; i < DOTS; i++) {   // fills clockwise from the top
    const float a = -1.5708f + i * 6.2832f / DOTS;
    canvas::disc(CX + (int)(cosf(a) * RING_R), PIC_Y + (int)(sinf(a) * RING_R), DOT_R, i < (int)(full * DOTS + 0.5f) ? l.accent : l.track);
  }
}
}  // namespace

void shade() {
  const canvas::Box& b = canvas::clipBox();
  for (int y = b.y0; y < b.y1; y++) {
    uint16_t* row = gfx565::fb + y * gfx565::W;
    for (int x = b.x0; x < b.x1; x++) row[x] = (uint16_t)((row[x] >> 1) & 0x7BEF);   // half of each channel
  }
}

void draw(const Card& card, const Lines& lines, const Look& l) {
  shade();
  if (card.phase() == HOLD) {
    ring(card.ring(), l);
    picture(card.pose(), PIC_Y, l, 0);
    l.text(card.holdLine(), CX, 306, l.ink, true);
    l.text(card.stillLine(), CX, 352, l.accent, false);
    return;
  }
  picture(card.pose(), PIC_Y - 10, l, card.rock());
  l.text(lines.first, CX, 276, l.ink, false);
  l.text(lines.second, CX, 318, l.ink, false);
  canvas::roundBox({CX - 144, 372, CX + 144, 428}, 28, l.accent);
  l.text(card.startLine(), CX, 387, l.pillInk, false);
}

namespace {
constexpr int CALL_PAD = 14, BUBBLE_W = 300, BUBBLE_H = 52, BUBBLE_GAP = 22;
canvas::Box bubble(canvas::Box b) {
  const int cx = (b.x0 + b.x1) / 2, cy = (b.y0 + b.y1) / 2, below = cy < CX;   // toward the centre (CX is the screen's too)
  if (abs(cx - CX) > abs(cy - CX)) {   // a button by the rim's side (Rally's Boost at 3 o'clock): beside it, inward,
    const int x0 = cx > CX ? b.x0 - CALL_PAD - BUBBLE_GAP - BUBBLE_W : b.x1 + CALL_PAD + BUBBLE_GAP;   // never over the HUD above
    return {x0, cy - BUBBLE_H / 2, x0 + BUBBLE_W, cy + BUBBLE_H / 2};
  }
  const int y0 = below ? b.y1 + CALL_PAD + BUBBLE_GAP : b.y0 - CALL_PAD - BUBBLE_GAP - BUBBLE_H;
  const int x0 = cx - BUBBLE_W / 2 < 90 ? 90 : cx + BUBBLE_W / 2 > 390 ? 390 - BUBBLE_W : cx - BUBBLE_W / 2;
  return {x0, y0, x0 + BUBBLE_W, y0 + BUBBLE_H};
}
int ringR(canvas::Box b) { return (b.x1 - b.x0 > b.y1 - b.y0 ? b.x1 - b.x0 : b.y1 - b.y0) / 2 + CALL_PAD - 4; }
}  // namespace

canvas::Box ringBox(canvas::Box b) {
  const int cx = (b.x0 + b.x1) / 2, cy = (b.y0 + b.y1) / 2, m = ringR(b) + 6 + 6;   // the ring at its widest and its dots
  return {cx - m, cy - m, cx + m + 1, cy + m + 1};
}
canvas::Box calloutBox(canvas::Box b) { return canvas::unite(ringBox(b), bubble(b)); }
void ring(canvas::Box b, uint16_t c, uint32_t ms) {
  const int cx = (b.x0 + b.x1) / 2, cy = (b.y0 + b.y1) / 2;
  const float beat = 0.5f + 0.5f * sinf((float)(ms % 800) * 6.2832f / 800);   // a pulse a little over once a second
  const int r = ringR(b) + (int)(beat * 6);
  for (int i = 0; i < 40; i++) {   // the dots that fit on the glass: a button by the rim gets an arc
    const float a = i * 6.2832f / 40;
    const int x = cx + (int)(cosf(a) * r), y = cy + (int)(sinf(a) * r);
    if (gfx565::inCircle(x, y, 6)) canvas::disc(x, y, 5, c);
  }
}
void callout(const Callout& c, canvas::Box b, const char* line, const Look& l, uint32_t ms) {
  ring(b, l.accent, ms - c.since());
  const int cx = (b.x0 + b.x1) / 2, cy = (b.y0 + b.y1) / 2;
  const canvas::Box bb = bubble(b);
  if (bb.y0 <= cy && cy < bb.y1) {   // beside: points sideways
    const int tip = bb.x0 > cx ? bb.x0 : bb.x1, dir = bb.x0 > cx ? -1 : 1;
    const int tri[] = {tip, cy - 12, tip + dir * (BUBBLE_GAP - 2), cy, tip, cy + 12};
    canvas::poly(tri, 3, l.accent);
  } else {
    const int tip = bb.y0 > cy ? bb.y0 : bb.y1, dir = bb.y0 > cy ? -1 : 1;
    const int bx = cx < bb.x0 + 30 ? bb.x0 + 30 : cx > bb.x1 - 30 ? bb.x1 - 30 : cx;
    const int tri[] = {bx - 12, tip, bx + 12, tip, bx, tip + dir * (BUBBLE_GAP - 2)};   // the bubble points at the ring
    canvas::poly(tri, 3, l.accent);
  }
  canvas::roundBox(bb, BUBBLE_H / 2, l.accent);
  l.text(line, (bb.x0 + bb.x1) / 2, bb.y0 + 13, l.pillInk, false);
}
}  // namespace howto
