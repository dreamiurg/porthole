// Plane Radar's look: a night-navy scope with sea-green rings, B612 Mono lettering (the cockpit typeface), planes as
// amber, cyan or coral arrowheads by kind. paint::draw paints a whole page from a View; the game repaints only when
// the View changes (canvas::Frames). Layout boxes are logical px (the game hit-tests them); drawing is physical.
#pragma once
#include "air.h"
#include "gfx.h"
#include "howto.h"
#include "scope.h"
#include "ui.h"

namespace radar::paint {

enum Page : uint8_t { P_SCOPE, P_MENU, P_CARD, P_COLORS };   // P_CARD: the how-to card over the scope; P_COLORS: the menu's second page

// The scope: the shell's one way home at 12 o'clock (ui::sign565), the menu button in the middle.
constexpr int MENU_CX = 80, MENU_CY = 80, MENU_R = 7, MENU_HIT = 14;   // drawn radius, touch radius
// The menu: the sign's back arrow on top, which way is up, the range and its units, what a plane's label shows (flight,
// route, altitude), where home is (read only: a grown-up sets it), then the way to the second page, what the colors mean.
inline ui::Box upBox(int i) { return {26 + 28 * i, 36, 24, 22}; }
inline ui::Box rangeBox(int i) { return {2 + 26 * i, 69, 24, 22}; }
inline ui::Box unitBox(int metric) { return {108 + 26 * metric, 69, 24, 22}; }
enum { SHOW_CALL, SHOW_ROUTE, SHOW_ALT, SHOWS };
inline ui::Box showBox(int i) { return {26 + 36 * i, 102, 34, 22}; }
constexpr ui::Box PAGE_BOX = {52, 132, 56, 22};   // to the other menu page, on both of them

// What the scope keeps between repaints and scribbles on during one. The Game owns it, so it lives in PSRAM with the
// game instead of in 3 KB of static internal RAM.
struct Memory {
  // Each plane's label side last repaint, by callsign, so a label stays put while its plane moves: sides[cur] is being
  // written, sides[!cur] read. A plane with no flight number has no side to keep.
  struct Side { uint32_t key; int8_t side; };
  Side sides[2][air::MAX_PLANES];
  int cur = 0, count[2] = {0, 0};
  Placed at[air::MAX_PLANES];   // where this repaint put each plane
  // What a tag must not cover; each tag placed joins it. 3 fixed, 4 letters, a symbol and a label per plane.
  canvas::Box taken[air::MAX_PLANES * 2 + 8];
  int nTaken = 0;
  void avoid(canvas::Box b) { if (nTaken < (int)(sizeof taken / sizeof taken[0])) taken[nTaken++] = b; }
};

struct View {
  Page page;
  const air::Snapshot* snap;
  int range, up;            // scope.h RANGE_MI index; Save::up (which way is at the top)
  bool metric;              // Save::metric
  bool show[SHOWS];         // what a plane's label shows, by SHOW_*
  bool newColors;           // Kid news: a red dot on the menu button and the Colors button
  bool signDown;            // the sign at 12 o'clock pressed
  int ageSec;               // whole seconds since the planes were fetched: they are drawn flown on that far
  const char* spot;         // the menu's "Home 47.62, -122.35"
  Memory* mem;
  const howto::Card* card;  // P_CARD: the how-to card
};
constexpr howto::Lines LINES = {"Real planes near you.", "Tap to zoom.", howto::TAP};   // the how-to card

void draw(const View& v);
const gfx::Sprite& icon();   // the launcher's, in the shell's indexed palette

}  // namespace radar::paint
