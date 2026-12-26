// Shared by touch handling, drawing and host/test_shell.cpp. Players see a ring of six games around their captain.
// The demo keeps two rows of three pictures below "What is this?" and a QR key between the arrows.
#pragma once
#include "ui.h"

namespace launcher {
constexpr uint32_t DELETE_HOLD_MS = 3000, DELETE_HINT_MS = 1000;
constexpr ui::Box picker(int i, int rows) {   // includes the + if there is room for another player
  if (rows == 1) return {32, 92, 96, 28};
  int x = 80 + 34 * i - 17 * (rows - 1);
  int offset = x < 80 ? 80 - x : x - 80;
  return {x - 14, 94 - offset * offset / 180, 28, 38};
}
constexpr ui::Box PROFILE = {57, 49, 46, 63}, CHANGE_AVATAR = {43, 119, 74, 22}, LIGHT = {103, 31, 24, 24};
constexpr ui::Box pageArrow(bool right, bool demo = false) {
  if (demo) return {right ? 96 : 40, 124, 24, 22};
  return {right ? 90 : 46, 127, 24, 22};
}
// A page runs down the left arc first. A single game on either side sits at the widest part of the screen.
constexpr ui::Box wheel(int i, int m) {
  const int left = (m + 1) / 2;
  const bool right = i >= left;
  const int count = right ? m - left : left, pos = right ? i - left : i;
  if (count == 1 || (count == 3 && pos == 1)) return {right ? 122 : 6, 56, 32, 33};
  if (pos) return {right ? 106 : 26, 91, 28, 34};
  return {right ? 105 : 29, 21, 26, 33};
}

// Persistent species IDs in crew.png order. Each scarf color adds a bank of FACES to the avatar byte.
constexpr uint8_t SPECIES[] = {3, 8, 5, 2, 4, 1, 9, 6, 10, 0, 11, 7};
constexpr int FACES = sizeof SPECIES / sizeof SPECIES[0], COLORS = 4;
constexpr int speciesAt(int i) { return SPECIES[i]; }
constexpr int portrait(uint8_t avatar) {
  for (int i = 0; i < FACES; i++) if (speciesAt(i) == avatar % FACES) return i;
  return 0;
}
constexpr ui::Box faceArrow(bool right) { return {right ? 123 : 7, 57, 30, 30}; }
constexpr ui::Box scarf(int i) { return {29 + i * 26, 100, 24, 22}; }
constexpr ui::Box ROLL = {40, 124, 24, 22}, SAVE = {69, 124, 50, 22};

constexpr ui::Box CAPTION = {21, 30, 117, 24};   // a pressed game's name in demo mode
constexpr ui::Box LIGHT_AUTO = {50, 108, 60, 30};   // the light screen's Auto, under its row of three suns
constexpr int GRASS_Y = 123;
constexpr int PER_PAGE = 6, PER_ROW = 3;
constexpr int TILE_W = 40, TILE_H = 30, GAP_X = 4, GAP_Y = 2, TOP = 57;   // a picture is TILE_W - 2 by TILE_H - 2

inline int pages(int n) { return n > PER_PAGE ? (n + PER_PAGE - 1) / PER_PAGE : 1; }   // no games is one empty page
inline int count(int n, int page) { const int left = n - page * PER_PAGE; return left <= 0 || page >= pages(n) ? 0 : left < PER_PAGE ? left : PER_PAGE; }
inline int first(int, int page) { return page * PER_PAGE; }
inline int pageOf(int, int k) { return k / PER_PAGE; }

// Tile i of the m on a page: rows of three, the last row centered under the one above.
inline ui::Box tile(int i, int m) {
  const int row = i / PER_ROW, inRow = m - row * PER_ROW < PER_ROW ? m - row * PER_ROW : PER_ROW;
  const int width = inRow * TILE_W + (inRow - 1) * GAP_X;
  return {80 - width / 2 + (i % PER_ROW) * (TILE_W + GAP_X), TOP + row * (TILE_H + GAP_Y), TILE_W, TILE_H};
}

// The Workshop: maker add-ons (App::addon()), after the games on pages of their own. A Workshop page holds one row of
// three in the grid's second row, under its title in the first (WORKSHOP_Y). A board with no add-on has no Workshop.
constexpr int WORKSHOP_Y = TOP + 11;   // the title's 8 px text, centered in the first row's 30
struct Pages {
  int games, addons;   // the launcher's list: the games first, then the add-ons
  int gamePages() const { return pages(games); }
  int total() const { return gamePages() + (addons + PER_ROW - 1) / PER_ROW; }
  bool workshop(int p) const { return p >= gamePages(); }
  int first(int p) const { return workshop(p) ? games + (p - gamePages()) * PER_ROW : launcher::first(games, p); }
  int count(int p) const {
    if (!workshop(p)) return launcher::count(games, p);
    const int left = games + addons - first(p);
    return p >= total() || left <= 0 ? 0 : left < PER_ROW ? left : PER_ROW;
  }
  int pageOf(int k) const { return k < games ? launcher::pageOf(games, k) : gamePages() + (k - games) / PER_ROW; }
  ui::Box tile(int p, int i) const {
    if (!workshop(p)) return launcher::tile(i, count(p));
    ui::Box b = launcher::tile(i, count(p)); b.y += TILE_H + GAP_Y; return b;   // the second row
  }
};
// The light screen's three suns, big to small: 44 px tiles 50 apart in the row under the header.
inline ui::Box sun(int i) { return {8 + i * 50, 57, 44, 44}; }
constexpr ui::Box DEMO_WHAT = {26, CAPTION.y, 108, CAPTION.h}, DEMO_QR = {68, 124, 24, 22};
// A name fits the caption with a 2 px margin each side (the sim asserts this for every game at boot).
inline bool nameFits(const char* name) { return gfx::textWidth(name) <= CAPTION.w - 4; }
}  // namespace launcher
