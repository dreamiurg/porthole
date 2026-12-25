// Whereabouts' look: everything that lies on the globe, painted on gfx565::fb over whatever is there. Physical px.
#pragma once
#include <stdint.h>
#include "canvas.h"
#include "palette.h"
#include "rules.h"

namespace whereabouts::view {
constexpr uint16_t NAVY = rgb888_to_565(0x12243f), CREAM = rgb888_to_565(0xfff6e0), WHITE = rgb888_to_565(0xffffff);
constexpr uint16_t SUN = rgb888_to_565(0xffd23f), GOLD = rgb888_to_565(0xf2a900), CORAL = rgb888_to_565(0xf26a4b);
constexpr uint16_t MINT = rgb888_to_565(0x7fdcc4), SLATE = rgb888_to_565(0x3c5476), GREY = rgb888_to_565(0xb9c3cf);

struct Label { const char* text; uint16_t fill, ink; };
void pill(const Label& l, int cy, int maxW = 330);        // one or two lines, as wide as they need, centred
void button(const Label& l, const canvas::Box& b, bool down);
void flag(int place, int cx, int cy, int w, bool dim = false);          // 4:3, w up to FLAG_W
void stamp(int place, int cx, int cy, int w, bool gold);                // a flag on a postage stamp; a gold rim for a first tap
void arrow(int x, int y, Compass to);                     // from where the finger was
void dots(int done);                                      // the round so far

// The boxes a finger may hit, x1 and y1 exclusive.
constexpr canvas::Box BAND[3] = {{75, 338, 179, 422}, {188, 338, 292, 422}, {301, 338, 405, 422}};
constexpr canvas::Box NEXT = {150, 408, 330, 474}, LEFT = {84, 312, 234, 378}, RIGHT = {246, 312, 396, 378};
constexpr int CARD_TOP = 262;
void whoseFlag(int place);                                // the question's flag under the sign
void band(const Question& q, const Round& r, int down);   // three flags at the bottom
void factCard(const Stamp& s, bool down);
void clueCard(const Question& q, int clues, int down);    // down: 0 next clue, 1 I know, -1 none

constexpr int BOOK_PAGE = 10, BOOK_PAGES = (N_PLACES + BOOK_PAGE - 1) / BOOK_PAGE;
canvas::Box slot(int i);                                  // of a page's stamps
void cover(const Save& s);                                // how many, and a bar a continent
void bookPage(const Save& s, int page);
void placeCard(const Save& s, int place);                 // a stamp opened: both facts
}  // namespace whereabouts::view
