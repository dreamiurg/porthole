#include "howto.h"
#include <math.h>
#include "canvas.h"
#include "gfx565.h"

namespace howto {
namespace {
constexpr int CX = RING_X, PIC_Y = RING_Y, DOT_R = RING_DOT, DOTS = RING_DOTS;

void ellipse(int cx, int cy, int rx, int ry, uint16_t c) {
  for (int y = -ry; y <= ry; y++) {
    const float f = 1 - (float)(y * y) / (float)(ry * ry);
    const int w = (int)(rx * sqrtf(f > 0 ? f : 0));
    canvas::span(cy + y, cx - w, cx + w + 1, c);
  }
}
void hand(int x, int y, int w, int h, const Look& l) { canvas::roundBox({x, y, x + w, y + h}, w / 2, l.skin); }

// One picture language for every game: the board and hands in three poses, in the game's colors.
void picture(Pose p, int cy, const Look& l) {
  if (p == TRAY) {
    ellipse(CX, cy, 74, 28, l.board);
    ellipse(CX, cy - 2, 62, 20, l.glass);
    hand(CX - 92, cy + 2, 30, 40, l);
    hand(CX + 62, cy + 2, 30, 40, l);
    return;
  }
  canvas::disc(CX, cy, 62, l.board);
  canvas::disc(CX, cy, 50, l.glass);
  if (p == WHEEL) {   // gripped at nine and three o'clock
    hand(CX - 80, cy - 22, 30, 46, l);
    hand(CX + 50, cy - 22, 30, 46, l);
    return;
  }
  for (int i = 0; i < 24; i++) {   // TAP: a ripple where the finger lands, the finger from below
    const float a = i * 6.2832f / 24;
    canvas::disc(CX + (int)(cosf(a) * 22), cy + (int)(sinf(a) * 22), 3, l.accent);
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
    picture(card.pose(), PIC_Y, l);
    l.text(card.holdLine(), CX, 306, l.ink, true);
    l.text(card.stillLine(), CX, 352, l.accent, false);
    return;
  }
  picture(card.pose(), PIC_Y - 10, l);
  l.text(lines.first, CX, 276, l.ink, false);
  l.text(lines.second, CX, 318, l.ink, false);
  canvas::roundBox({CX - 144, 372, CX + 144, 428}, 28, l.accent);
  l.text(card.startLine(), CX, 387, l.pillInk, false);
}

namespace {
constexpr int CALL_PAD = 14, BUBBLE_W = 300, BUBBLE_H = 52, BUBBLE_GAP = 22;
canvas::Box bubble(canvas::Box b) {
  const int cx = (b.x0 + b.x1) / 2, below = (b.y0 + b.y1) / 2 < CX;   // toward the centre (CX is the screen's too)
  const int y0 = below ? b.y1 + CALL_PAD + BUBBLE_GAP : b.y0 - CALL_PAD - BUBBLE_GAP - BUBBLE_H;
  const int x0 = cx - BUBBLE_W / 2 < 90 ? 90 : cx + BUBBLE_W / 2 > 390 ? 390 - BUBBLE_W : cx - BUBBLE_W / 2;
  return {x0, y0, x0 + BUBBLE_W, y0 + BUBBLE_H};
}
int ringR(canvas::Box b) { return (b.x1 - b.x0 > b.y1 - b.y0 ? b.x1 - b.x0 : b.y1 - b.y0) / 2 + CALL_PAD - 4; }
}  // namespace

canvas::Box calloutBox(canvas::Box b) {
  const int cx = (b.x0 + b.x1) / 2, cy = (b.y0 + b.y1) / 2, m = ringR(b) + 6 + 6;   // the ring at its widest and its dots
  const canvas::Box ring = {cx - m, cy - m, cx + m + 1, cy + m + 1};
  return canvas::unite(ring, bubble(b));
}
void callout(const Callout& c, canvas::Box b, const char* line, const Look& l, uint32_t ms) {
  const int cx = (b.x0 + b.x1) / 2, cy = (b.y0 + b.y1) / 2;
  const float beat = 0.5f + 0.5f * sinf((float)(ms - c.since()) * 6.2832f / 800);   // a pulse a little over once a second
  const int r = ringR(b) + (int)(beat * 6);
  for (int i = 0; i < 40; i++) {   // the dots that fit on the glass: a button by the rim gets an arc
    const float a = i * 6.2832f / 40;
    const int x = cx + (int)(cosf(a) * r), y = cy + (int)(sinf(a) * r);
    if (gfx565::inCircle(x, y, 6)) canvas::disc(x, y, 5, l.accent);
  }
  const canvas::Box bb = bubble(b);
  const int tip = bb.y0 > cy ? bb.y0 : bb.y1, dir = bb.y0 > cy ? -1 : 1;
  const int bx = cx < bb.x0 + 30 ? bb.x0 + 30 : cx > bb.x1 - 30 ? bb.x1 - 30 : cx;
  const int tri[] = {bx - 12, tip, bx + 12, tip, bx, tip + dir * (BUBBLE_GAP - 2)};   // the bubble points at the ring
  canvas::poly(tri, 3, l.accent);
  canvas::roundBox(bb, BUBBLE_H / 2, l.accent);
  l.text(line, (bb.x0 + bb.x1) / 2, bb.y0 + 13, l.pillInk, false);
}
}  // namespace howto
