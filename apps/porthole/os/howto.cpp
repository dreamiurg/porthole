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
}  // namespace howto
