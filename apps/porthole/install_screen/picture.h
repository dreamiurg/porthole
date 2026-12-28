// What the screen says during a USB install. Rows, not a frame: the DMA list names a row buffer for each line of the
// glass, so a letter's row is stored once and shown three times, and the whole picture takes 33 KB of internal RAM.
#pragma once
#include <stdint.h>
#include "os/api/font8x8_basic.h"

namespace install_screen {
struct Picture {
  static constexpr int W = 480, H = 480, SCALE = 3, GLYPH = 8 * SCALE;
  static constexpr int BAR_X = 120, BAR_W = 240, BAR_Y = 232, BAR_H = 16;
  static constexpr int BAR_WORDS = BAR_W / 2;   // the installer fills the bar with 32-bit writes, two pixels each
  static constexpr uint16_t WHITE = 0xffff, TRACK = 0x4208;
  struct Line { int y; const char* text; };
  static constexpr Line LINES[] = {{136, "Installing"}, {172, "Porthole"}, {284, "Keep the cable"}, {320, "connected"}};
  static constexpr int LINE_COUNT = sizeof LINES / sizeof LINES[0];

  uint16_t black[W], bar[W], ink[LINE_COUNT][8][W];   // all zero before draw()

  const uint16_t* row(int y) const {
    if (y >= BAR_Y && y < BAR_Y + BAR_H) return bar;
    for (int i = 0; i < LINE_COUNT; i++)
      if (y >= LINES[i].y && y < LINES[i].y + GLYPH) return ink[i][(y - LINES[i].y) / SCALE];
    return black;
  }

  void draw() {
    for (int x = 0; x < BAR_W; x++) bar[BAR_X + x] = TRACK;
    for (int i = 0; i < LINE_COUNT; i++) drawLine(ink[i], LINES[i].text);
  }

  static void drawLine(uint16_t (*rows)[W], const char* text) {
    int length = 0;
    while (text[length]) length++;
    const int left = (W - length * GLYPH) / 2;
    for (int r = 0; r < 8; r++)
      for (int x = 0; x < length * GLYPH; x++)
        if (font8x8_basic[(unsigned char)text[x / GLYPH]][r] >> (x % GLYPH / SCALE) & 1) rows[r][left + x] = WHITE;
  }
};
static_assert(Picture::BAR_X % 2 == 0 && Picture::BAR_W % 2 == 0, "the bar is filled in whole words");

// The start of the published file. The website reads it to know what to run and where to write.
struct Header {
  uint32_t magic, entry, status, bar, barWords;
};
constexpr uint32_t MAGIC = 0x31534950;   // "PIS1"
enum Status : uint32_t { NOT_RUN = 0, SHOWN = 1, OTHER_BOARD = 2 };
}  // namespace install_screen
