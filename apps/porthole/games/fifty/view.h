// Fifty's look: road signs, plates and the car, painted on gfx565::fb over the map. Physical px.
#pragma once
#include <stdint.h>
#include "canvas.h"
#include "palette.h"
#include "parts.h"
#include "rules.h"
#include "spin.h"

namespace fifty::view {
using canvas::Box;
constexpr uint16_t ROAD = rgb888_to_565(0x232f38), KERB = rgb888_to_565(0x44545f), INK = rgb888_to_565(0x14191d), WHITE = rgb888_to_565(0xffffff);
constexpr uint16_t GREEN = rgb888_to_565(0x1f7a4a), MOSS = rgb888_to_565(0x0b3d24), LEAF = rgb888_to_565(0x6fc296);
constexpr uint16_t YELLOW = rgb888_to_565(0xf8c630), PAPER = rgb888_to_565(0xfffaf0), GOLD = rgb888_to_565(0xf2a900), RED = rgb888_to_565(0xd8352a);
constexpr uint16_t MUTED = rgb888_to_565(0xa9b7bf);

enum class Kind : uint8_t { GO, MAIN, PLAIN };             // green, yellow, white
struct Label { const char* text; Kind kind; };
constexpr int PLATE_W = 76, PLATE_H = 48;
struct Bench { uint16_t px[PLATE_W * PLATE_H]; };        // where a plate is turned before it goes on the wall; Game keeps it, in PSRAM

constexpr int PICTURE = 46;
struct Pictures { uint8_t of4[3][PICTURE][PICTURE]; };   // on the keys, by Part, quarters of a pixel: drawing them anew would slow the map; Game keeps them

// Flat: words. A green sign asks, at the top; a yellow one tells, as low as the round glass lets it.
Box ask(const char* text);
Box hint(const char* text);
Box leave();                           // how to, right under the arrow it is about
void button(const Label& l, const Box& b, bool down);     // raised: it can be pressed
void make(Pictures& p);
void key(const Pictures& p, int i, bool back, bool glows, bool down);        // back: it shows, and leads to, the other 48
void plate(int state, int cx, int cy, bool gold);
void shape(int state, const Box& b, uint16_t ink, uint16_t paper);   // as large as fits
void dots(int done);                   // the round so far, along the rim

using Spot = earth::Earth::Spot;
void arrow(int x, int y, earth::Lead::Step way, int length, float along);   // dashes like a road's middle line, and a fingertip on them
void ring(const Spot& at, int radius);
void dash(const Spot& at, int radius, bool shortest = false);       // of the way driven
void car(const Spot& at);
void star(const Spot& at, int radius, uint16_t ink = YELLOW);
void goalSign(const Spot& goal, int low);                // at the rim, where the goal lies out of view, or beside the words over it; low: the top of those below

// The boxes a finger may hit, x1 and y1 exclusive.
constexpr Box MENU[5] = {{45, 141, 234, 207}, {246, 141, 435, 207}, {45, 300, 234, 366}, {246, 300, 435, 366}, {156, 384, 324, 450}};
constexpr Box NEXT = {156, 390, 324, 450}, LEFT = {84, 318, 234, 384}, RIGHT = {246, 318, 396, 384};
constexpr Box CLUE_AGAIN = {150, 75, 330, 141}, ZOOM_OUT = {150, 390, 330, 450};
constexpr Box KEYS[2] = {{27, 138, 99, 210}, {27, 270, 99, 342}};   // to Alaska and to Hawaii, round: north and south in the west, as they lie
constexpr Box AGAIN = {90, 354, 234, 414}, PLATES = {246, 354, 390, 414};
constexpr Box BAND[3] = {{87, 327, 183, 405}, {192, 327, 288, 405}, {297, 327, 393, 405}};
constexpr Box BEFORE = {162, 387, 234, 453}, ONWARD = {246, 387, 318, 453};
constexpr int BAND_TOP = 285;
constexpr Box WHOSE = {240 - CARD_HALF, 76, 240 + CARD_HALF, 240 - CARD_FOOT};

void page();                                             // the road, for what needs no map
void menu(int down, bool travelled);                     // travelled: today's trip is done
void whoseShape(int state);
void band(const Question& q, const Round& r, int down, const char* title);
void factCard(const Plate& p, const Label& next, bool down);
void clueCard(const Question& q, int clue, int down);     // down: 0 next clue, 1 I know, -1 none
void done(const char* title, const Plate* plates, int down);        // a round is over. down: 0 again, 1 the plates
void arrived(const char* title, const char* ways, int down);        // so is a trip, over the map
constexpr int SLOTS = 10, PAGES = N_STATES / SLOTS;     // of the plate wall
Box slot(int i);
int stateAt(int page, int i);
void wall(const Save& s, int page, int missing, int down, Bench& bench);   // missing: the empty place tapped, -1: none. down: 0 before, 1 onward
}  // namespace fifty::view
