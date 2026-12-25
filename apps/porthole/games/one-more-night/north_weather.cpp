#include "north_weather.h"
#include "gfx565.h"
#include "ground.h"
#include "palette.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace island {
namespace {
constexpr auto light = rgb888_to_565(0xfff9cf), foam = rgb888_to_565(0xace8f5);

// Weather and wildlife share the browser's half-size art grid.
void dot(int x, int y, int w, int h, uint16_t colour) {
  ground::mark(2*x, 2*y, 2*w, 2*h);
  gfx565::rect(2*x, 2*y, 2*w, 2*h, colour);
}

// A plume climbs from the moving blowhole and falls back, carried to the left.
void plume(int t, int x, int y, int size) {
  for (int i = 0; i < 72; ++i) {
    int age = t - 16 - i % 11;
    if (age <= 0 || age >= 34) continue;
    int h = age * (34-age) * size * (10 + i%8) / 2400;
    int drift = (i*17%25 - 19) * age / 32;
    dot(x+drift, y-h, 1, 2, i%3 ? light : foam);
  }
}

// The waterline stays still. As the back rises, progressively more of it breaks the surface.
void whale(int t, int x, int y, int size) {
  if (t < 0 || t > 110) return;
  x += t/4;
  int rise = t * (110-t) * size / 3025;
  for (int u = -3*size; u <= 3*size; ++u) {
    int fin = std::max(0, size/3 - std::abs(u+size));
    int h = rise + fin - u*u/(9*size) - size/4;
    if (h <= 0) continue;
    dot(x+u, y-h, 1, h, rgb888_to_565(0x13203e));
    dot(x+u, y-h, 1, std::min(h,3), rgb888_to_565(0x5a5391));
    dot(x+u, y-h, 1, 1, rgb888_to_565(0xffd599));
  }
  for (int i = 0; i < 24; ++i)
    dot(x+(i*17%47-23)*rise/8, y+(t/3+i)%4, 3, 1, i%2 ? light : foam);
  plume(t, x+size, y-std::max(0, rise-size/4-size/9), size);
}

enum Effect { RIPPLE, STARS, RAIN, SPRAY, PETALS, STEAM, DUST, GULL };
struct Patch { const char* art; Effect effect; int x,y,w,h; };
// Coordinates on the final, framed picture. Keep the moving areas clear of portraits and controls.
constexpr Patch scenery[] = {
  {"quiet",RIPPLE,22,102,193,71}, {"title",RIPPLE,45,171,147,4},
  {"night",STARS,53,36,110,14}, {"night",RIPPLE,145,148,58,58},
  {"mail",STARS,60,43,92,54}, {"mail",RIPPLE,57,150,71,25},
  {"table",PETALS,20,28,27,78}, {"table",RIPPLE,148,55,55,8},
  {"ines",DUST,35,66,23,47}, {"town",RIPPLE,155,140,47,10},
  {"town",GULL,138,40,54,1}, {"jon",GULL,168,37,52,1}, {"port",GULL,148,48,60,1},
  {"port",RIPPLE,192,139,27,45},
  {"drive",RIPPLE,132,85,78,8}, {"jon",RIPPLE,191,129,26,19},
  {"wheelman",DUST,42,95,22,46}, {"sol",RIPPLE,171,110,20,9},
  {"falls",SPRAY,150,62,48,35}, {"jonsnap",SPRAY,42,57,23,38},
  {"pair",SPRAY,103,36,31,10}, {"museum",DUST,160,93,38,51},
  {"cabin",RIPPLE,106,113,35,8}, {"passenger",RIPPLE,194,88,20,22},
  {"whales",RIPPLE,127,74,66,18}, {"whales",RIPPLE,50,159,134,35},
  {"window",RIPPLE,169,118,20,7},
  {"trio",RIPPLE,79,36,72,13}, {"cafe",RAIN,40,40,140,47},
  {"cafe",STEAM,86,143,8,31}, {"cafe",STEAM,150,143,8,31},
  {"laugh",RAIN,123,37,50,26}, {"laugh",STEAM,106,165,8,17},
  {"laugh",STEAM,163,165,8,16}
};

void drift(const Patch& p, int tick, int bottom) {
  const int count = std::min(28, p.w*p.h/50 + 4);
  for (int i = 0; i < count; ++i) {
    int t = tick+i*17;
    int x = p.x + (i*73)%p.w;
    int y = p.y + (t*3)%p.h;
    if (p.effect == RIPPLE || p.effect == STARS) {
      int phase = t%31;
      if (phase > 10) continue;
      x = p.x + (i*73+t/31*11)%p.w;
      y = p.y + (i*23)%p.h;
      if (y+3 >= bottom || (bottom < 240 && y+30 >= bottom && (x<44 || x>190))) continue;
      int w = p.effect == STARS ? 1 : 1+(5-std::abs(phase-5));
      dot(x,y,w,1,phase<3 ? foam : light);
      if (phase == 5) dot(x+w/2,y-1,1,3,light);
    } else if (y+3 < bottom) {
      dot(x,y,1,3,p.effect == RAIN ? rgb888_to_565(0x89aecf) : foam);
    }
  }
}

// The browser's gull: bent wings, a body and a beak, so it never flattens into a bar.
void gull(const Patch& p, int tick) {
  static constexpr int8_t wings[][7] = {{0,-1,-2,-3,-4,-5,-5}, {0,-1,-2,-3,-3,-3,-2}, {0,-1,-1,-1,-1,-1,0}, {0,0,1,2,3,3,4}};
  static constexpr uint8_t beat[] = {0,0,1,2,3,2,1};
  const uint16_t ink = rgb888_to_565(0x273952);
  const int travel = tick % (2*p.w), ahead = travel < p.w ? -1 : 1;
  const int x = p.x+std::abs(travel-p.w), y = p.y+std::abs(travel-p.w/2)/7;
  const auto& wing = wings[beat[tick%7]];
  for (int dx = -6; dx <= 6; ++dx) {
    const int top = y+wing[std::abs(dx)];
    dot(x+dx,top+1,1,1,ink);
    dot(x+dx,top,1,1,light);
  }
  dot(x-1,y+2,3,1,ink);
  dot(x-2,y,4,2,light);
  dot(ahead < 0 ? x-3 : x+2,y+1,1,1,rgb888_to_565(0xffab31));
}

void motes(const Patch& p, int tick, int bottom) {
  for (int i = 0; i < 6; ++i) {
    int t = tick + i*17;
    int x = p.x + (i*11)%p.w + std::abs(t%10-5);
    int y = p.y + (p.effect == PETALS ? t%p.h : -(t/2%p.h));
    if (y+2 >= bottom) continue;
    if (p.effect == PETALS) dot(x,y,2,2,rgb888_to_565(0xff96ad));
    else dot(x,y,1,1,light);
  }
}
}  // namespace

void northWeather(const char* art, uint32_t ms, int bottom) {
  if (!art) return;
  // Navigation buttons straddle the caption edge.
  int limit = bottom/2;
  for (const Patch& p : scenery) {
    if (std::strcmp(art,p.art)) continue;
    if (p.effect == GULL) gull(p,ms/90);
    else if (p.effect >= PETALS) motes(p,ms/90,limit);
    else drift(p,ms/90,limit);
  }
  if (!std::strcmp(art,"quiet")) {
    int frame = ms/55%158;
    whale(frame+18,70,134,18);
    whale(frame,148,149,12);
  }
}
}  // namespace island
