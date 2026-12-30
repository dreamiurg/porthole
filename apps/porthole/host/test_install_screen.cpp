// The picture shown during a USB install, and the header of the published program that the website trusts.
#include "host/check.h"
#include <stdio.h>
#include <string.h>
#include <vector>
#include "install_screen/picture.h"

using install_screen::Header;
using install_screen::Picture;
static Picture picture;

static bool onGlass(int x, int y) { return (x - 240) * (x - 240) + (y - 240) * (y - 240) < 230 * 230; }

static void checkPicture() {
  picture.draw();
  int ink = 0;
  for (int y = 0; y < Picture::H; y++)
    for (int x = 0; x < Picture::W; x++) {
      if (!picture.row(y)[x]) continue;
      ink++;
      assert(onGlass(x, y));
    }
  assert(ink > Picture::BAR_W * Picture::BAR_H);
  for (int i = 0; i < Picture::LINE_COUNT; i++) {   // a text row is not shared with the bar or another line
    const auto& line = Picture::LINES[i];
    assert(picture.row(line.y) == picture.ink[i][0] && picture.row(line.y + Picture::GLYPH - 1) == picture.ink[i][7]);
    assert(picture.row(line.y - 1) == picture.black && picture.row(line.y + Picture::GLYPH) == picture.black);
  }
  // The bar's words, as the website fills them, are the bar and nothing else.
  uint32_t words[Picture::BAR_WORDS];
  memcpy(words, &picture.bar[Picture::BAR_X], sizeof words);
  for (uint32_t w : words) assert(w == (uint32_t)Picture::TRACK * 0x10001);
  assert(!picture.bar[Picture::BAR_X - 1] && !picture.bar[Picture::BAR_X + Picture::BAR_W]);
}

// The website loads the file at a fixed address, between the flasher's code and its data (screen.ld).
static void checkProgram() {
  constexpr uint32_t DRAM = 0x3FC8C000, LIMIT = 0x3FCA0000, IBUS = 0x6F0000;
  FILE* f = fopen("install_screen/install_screen.bin", "rb");
  assert(f);
  std::vector<uint8_t> bytes(65536);
  bytes.resize(fread(bytes.data(), 1, bytes.size(), f));
  fclose(f);
  Header h;
  assert(bytes.size() > sizeof h && bytes.size() % 4 == 0);
  memcpy(&h, bytes.data(), sizeof h);
  const uint32_t end = DRAM + (uint32_t)bytes.size();
  assert(h.magic == install_screen::MAGIC);
  assert(h.entry - IBUS > DRAM && h.entry - IBUS < end);
  assert(h.status >= end && h.status < LIMIT && h.status % 4 == 0);
  assert(h.barWords == Picture::BAR_WORDS && h.bar >= end && h.bar % 4 == 0 && h.bar + h.barWords * 4 <= LIMIT);
}

int main(int argc, char** argv) {
  checkPicture();
  checkProgram();
  if (argc > 1) {   // test_install_screen out.ppm: the picture, to look at
    FILE* f = fopen(argv[1], "wb");
    assert(f);
    fprintf(f, "P6 %d %d 255\n", Picture::W, Picture::H);
    for (int y = 0; y < Picture::H; y++)
      for (int x = 0; x < Picture::W; x++) {
        const uint16_t c = picture.row(y)[x];
        const uint8_t rgb[3] = {(uint8_t)((c >> 11) * 255 / 31), (uint8_t)((c >> 5 & 63) * 255 / 63), (uint8_t)((c & 31) * 255 / 31)};
        fwrite(rgb, 1, 3, f);
      }
    fclose(f);
  }
  puts("install_screen: the picture fits the glass, and the program fits beside the flasher");
}
