// Kiwi's look: a green parrot on a branch in a bright tropical sky, drawn on the 160 grid with its own palette, and
// the speech bubble and word tiles as solid native panels over it in Andika Bold, the books' reading font. Nothing borrowed from another game.
#pragma once
#include <stdint.h>
#include "ui.h"

namespace kiwi::paint {
enum class Page : uint8_t { Who, Doing, Ready, Think, Say };
// Tap targets, logical px (160 across); every one is at least 24x22 and inside the glass.
constexpr ui::Box HOME = {68, 2, 24, 22};       // the shell's house at 12 o'clock (ui::sign565): to the launcher
constexpr ui::Box RESTART = {108, 24, 24, 22};  // a new start: the tiles cleared
constexpr ui::Box KIWI = {38, 14, 26, 28};      // Kiwi on the branch, left of the sign: go, or a new ending
constexpr ui::Box BUBBLE = {12, 48, 136, 44};   // the line; a tap types it again
constexpr ui::Box TILE[3] = {{12, 96, 66, 22}, {82, 96, 66, 22}, {34, 120, 66, 22}};
constexpr ui::Box MORE = {104, 120, 24, 22};    // the next words
constexpr ui::Box GO = {26, 100, 108, 34};      // "Go, Kiwi!"
constexpr ui::Box AGAIN = TILE[0], NEW = TILE[1];   // where the first two tiles were
constexpr int PER_PAGE = 3;                     // word tiles a page; MORE shows the next ones

struct View {
  Page page = Page::Who;
  uint32_t ms = 0;
  const char* start = "";      // the start built so far
  const char* said = "";       // what Kiwi has said of its ending so far (the typewriter)
  const char* tiles[PER_PAGE] = {};   // the words on the tiles (nullptr: no tile)
  bool talking = false;        // Kiwi's beak moves
  bool hop = false;            // Kiwi hops (tapped before there is a start)
  const Input* in = nullptr;   // for pressed looks
};
void draw(const View& v);
}  // namespace kiwi::paint
