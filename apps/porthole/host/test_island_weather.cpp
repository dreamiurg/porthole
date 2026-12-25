#include "host/check.h"
#include "games/one-more-night/north_weather.h"
#include "gfx565.h"
#include "palette.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {
int checks;
uint16_t pixels[480*480];

// Accumulate the sweep of every particle to check even briefly obscured controls.
void checkScene(const char* art, int bottom) {
  gfx565::clear(0);
  for (unsigned t = 0; t < 9000; t += 55) island::northWeather(art, t, bottom);
  auto end = pixels + 480*480;
  CHECK(std::find_if(pixels, end, [](uint16_t p){ return p; }) != end);
  auto blank = [](int x, int y, int w, int h) {
    for (int j = y; j < y+h; ++j)
      for (int i = x; i < x+w; ++i)
        if (pixels[j*480+i]) return false;
    return true;
  };
  if (!std::strcmp(art,"title")) CHECK(blank(0,266,480,72) && blank(0,354,480,74));
  if (!std::strcmp(art,"quiet")) CHECK(blank(0,360,480,76));
  if (bottom == 480) return;
  CHECK(blank(0,bottom,480,480-bottom));
  CHECK(blank(135,30,210,36));  // Picture hint
  bool group = !std::strcmp(art,"trio");
  int x = group ? 109 : 48, y = group ? 91 : bottom-19;
  CHECK(blank(x-34,y-34,68,68) && blank(480-x-34,y-34,68,68));
}

void whales() {
  gfx565::clear(0);
  island::northWeather("quiet",2000,480);
  const auto back = rgb888_to_565(0x13203e);
  CHECK(pixels[264*480+160] == back && pixels[296*480+310] == back);
  gfx565::clear(0);
  island::northWeather("quiet",7000,480);
  CHECK(std::find(pixels,pixels+480*480,back) == pixels+480*480);
}
}  // namespace

int main() {
  gfx565::target(pixels);
  for (const char* art : {"night","mail","table","ines","town","port","drive","jon","wheelman",
                          "sol","falls","jonsnap","pair","museum","cabin","passenger","whales",
                          "window","trio","cafe","laugh"})
    for (int bottom : {281,304,480}) checkScene(art,bottom);
  checkScene("title",480);
  checkScene("quiet",480);
  whales();
  printf("test_island_weather: %d checks passed\n",checks);
}
