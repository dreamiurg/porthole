// Whereabouts' look: everything that lies on the globe, painted on gfx565::fb over it. Physical px.
#pragma once
#include <stdint.h>
#include "canvas.h"
#include "generated/flags.h"
#include "palette.h"
#include "rules.h"

namespace whereabouts::view {
constexpr uint16_t NAVY = rgb888_to_565(0x12243f), CREAM = rgb888_to_565(0xfff6e0), WHITE = rgb888_to_565(0xffffff);
constexpr uint16_t SUN = rgb888_to_565(0xffd23f), GOLD = rgb888_to_565(0xf2a900), CORAL = rgb888_to_565(0xf26a4b);
constexpr uint16_t MINT = rgb888_to_565(0x7fdcc4), SLATE = rgb888_to_565(0x3c5476), GREY = rgb888_to_565(0xb9c3cf);

struct Label { const char* text; uint16_t fill; };
struct Flags {                                           // the last ones unpacked; Game keeps them, in PSRAM
  uint16_t px[3][FLAG_W * FLAG_H];
  int8_t place[3] = {-1, -1, -1};
  uint8_t next = 0;
};
void keepFlags(Flags& f);                                // before any flag is drawn
canvas::Box pill(const char* text, uint16_t ink, int cy, int maxW = 330);   // words on the dark; what is bright is a button
void button(const Label& l, const canvas::Box& b, bool down);
void flag(int place, int cx, int cy, int w, bool dim = false);          // 4:3, w up to FLAG_W
void stamp(int place, int cx, int cy, int w, bool gold);                // a flag on a postage stamp; a gold rim for a first tap
void arrow(int x, int y, float dx, float dy, int length);   // dx, dy: one long
void fingertip(int x, int y);                             // on an arrow: drag like this
void dots(int done);                                      // the round so far

// The boxes a finger may hit, x1 and y1 exclusive.
constexpr canvas::Box BAND[3] = {{75, 338, 179, 422}, {188, 338, 292, 422}, {301, 338, 405, 422}};
constexpr canvas::Box NEXT = {150, 408, 330, 474}, LEFT = {84, 312, 234, 378}, RIGHT = {246, 312, 396, 378};
constexpr canvas::Box STAMPS = {150, 392, 330, 458};
constexpr canvas::Box MENU[5] = {{54, 156, 234, 228}, {246, 156, 426, 228}, {54, 240, 234, 312}, {246, 240, 426, 312}, {144, 330, 336, 396}};
using Spot = earth::Earth::Spot;
void menu(int down, bool travelled);                    // travelled: today's trip is done
constexpr int MIDDLE = 100;
void middle();                                          // a soft ring, MIDDLE px round the middle of the glass: look in here
void ring(const Spot& at);                              // round a lit country too small to see at once
void stop(const Spot& at, int number);                  // of the trip, where it stands
void dot(const Spot& at, int radius);                               // of the line between two
void done(const char* title, bool trip, const Stamp* stamps, int down);    // a round is over. down: 0 again, 1 the passport

constexpr canvas::Box CLUE_AGAIN = {150, 78, 330, 144}, ZOOM_OUT = {156, 404, 324, 470};
constexpr canvas::Box AGAIN = {84, 330, 234, 396}, PASSPORT = {246, 330, 396, 396};
constexpr canvas::Box BEFORE = {150, 390, 234, 456}, ONWARD = {246, 390, 330, 456};
constexpr canvas::Box DOTS = {190, 449, 291, 472};        // the round so far
constexpr int BAND_W = 420;                              // of those above the three flags
constexpr int WORDS_W = 290;                             // of the words at the bottom
constexpr canvas::Box WHOSE = {164, 76, 316, 186};   // the card with the question's flag
constexpr int FACT_LINES = 2;                           // on a card this high; a third pushes it up
constexpr int CARD_TOP = 262;
void whoseFlag(int place);                                // the question's flag under the sign
void band(const Question& q, const Round& r, int down, const char* title);   // three flags at the bottom
void factCard(const Stamp& s, const Label& next, bool down);
void clueCard(const Question& q, int clue, int down);    // down: 0 next clue, 1 I know, -1 none

constexpr int BOOK_PAGE = 10, BOOK_PAGES = (N_PLACES + BOOK_PAGE - 1) / BOOK_PAGE;
canvas::Box slot(int i);                                  // of a page's stamps
void cover(const Save& s);                                // how many, and a bar a continent
void bookPage(const Save& s, int page);
void pages(bool onward, int down);                       // down: 0 before, 1 onward
}  // namespace whereabouts::view
