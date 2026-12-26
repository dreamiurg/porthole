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
constexpr int ASK = 97, FOOT = 0;                        // cy of a pill: right under the home sign; down at the edge of the glass
canvas::Box pill(const char* text, uint16_t ink, int cy, int maxW = 330);   // words on the dark, flat; what is bright and has a ledge is a button
void button(const Label& l, const canvas::Box& b, bool down);
void flag(int place, int cx, int cy, int w, bool dim = false);          // 4:3, w up to FLAG_W
void stamp(int place, int cx, int cy, int w, bool gold);                // a flag on a postage stamp; a gold rim for a first tap
void arrow(int x, int y, float dx, float dy, int length);   // dx, dy: one long
void fingertip(int x, int y);                             // on an arrow: drag like this
int evenWidth(const char* s, int most);                   // of a paragraph: no word alone on its last line, no number over two
void dots(int done);                                      // the round so far

// The boxes a finger may hit, x1 and y1 exclusive. The lowest keep 12 px to the edge of the glass, corners included.
constexpr canvas::Box BAND[3] = {{75, 338, 179, 422}, {188, 338, 292, 422}, {301, 338, 405, 422}};
constexpr canvas::Box NEXT = {150, 390, 330, 456}, LEFT = {84, 312, 234, 378}, RIGHT = {246, 312, 396, 378};
constexpr canvas::Box STAMPS = {150, 390, 330, 456};
constexpr canvas::Box MENU[5] = {{54, 156, 234, 228}, {246, 156, 426, 228}, {54, 240, 234, 312}, {246, 240, 426, 312}, {144, 330, 336, 396}};
using Spot = earth::Earth::Spot;
void menu(int down, bool travelled);                    // travelled: today's trip is done
constexpr int MIDDLE = 100;
void middle();                                          // a soft ring, MIDDLE px round the middle of the glass: look in here
void ring(const Spot& at);                              // round a lit country too small to see at once
void stop(const Spot& at, int number);                  // of the trip, where it stands
void dot(const Spot& at, int radius);                               // of the line between two
void done(const char* title, bool trip, const Stamp* stamps, int down);    // a round is over. down: 0 again, 1 the passport

constexpr canvas::Box CLUE_AGAIN = {27, 135, 99, 207};     // the clue card again; across the glass from the magnifier
constexpr canvas::Box KEY = {384, 264, 456, 336};         // flies in and out: clear of the question, the pull arrows and the words
constexpr canvas::Box AGAIN = {84, 351, 234, 417}, PASSPORT = {246, 351, 396, 417};
constexpr canvas::Box BEFORE = {150, 390, 234, 456}, ONWARD = {246, 390, 330, 456};
constexpr canvas::Box DOTS = {190, 441, 291, 464};        // the round so far
constexpr int BAND_W = 420;                              // of those above the three flags
constexpr int WORDS_W = 270;                             // of the words at the bottom
constexpr canvas::Box WHOSE = {144, 75, 336, 147};   // the card with the question's flag
constexpr int FACT_LINES = 2;                           // on a card this high; a third pushes it up
constexpr int CARD_TOP = 248;
constexpr int MORE_W = 376, MORE_Y = 244;               // of the page behind a fact: its lines, and their middle
void key(bool out, bool down);                            // a magnifier, + or -
void clueKey(bool down);
void whoseFlag(int place);                                // the question's flag under the sign
void band(const Question& q, const Round& r, int down, const char* title);   // three flags at the bottom
void factCard(const Stamp& s, const char* next, int down);   // down: 0 more, 1 next, -1 none
void morePage(int place, int fact, bool down);              // the whole glass is the page
void clueCard(const Question& q, int clue, int down);    // down: 0 next clue, 1 I know, -1 none

constexpr int BOOK_PAGE = 8, BOOK_PAGES = (N_PLACES + BOOK_PAGE - 1) / BOOK_PAGE;
canvas::Box slot(int i);                                  // of a page's stamps
void cover(const Save& s);                                // how many, and a bar a continent
void bookPage(const Save& s, int page);
void pages(bool onward, int down);                       // down: 0 before, 1 onward
}  // namespace whereabouts::view
