#include "globe.h"
#include <algorithm>
#include <cmath>
#include <new>
#include <string_view>
#include "globe_data.h"
#include "gfx565.h"
#include "palette.h"
#include "uk_fonts.h"

namespace island {
namespace {
using namespace earth;
constexpr float RAD = 0.01745329252f;
constexpr int SIDE = 240, STRIDE = SIDE + 4;   // two ocean pixels of padding for shallow water
constexpr int WIDTH = 1080, HEIGHT = 540;
constexpr int EDGE = 242;   // cells half under the edge of the glass turn too
constexpr int STRIP = 16;
constexpr int ICELAND_ID = [] {
  for (int i = 1; i < int(std::size(NAMES)); ++i)
    if (NAMES[i] && std::string_view(NAMES[i]) == "Iceland") return i;
  return 0;
}();
static_assert(ICELAND_ID);
constexpr uint16_t INK = rgb888_to_565(0x0b1926), CREAM = rgb888_to_565(0xfff3cf);
constexpr uint16_t GOLD = rgb888_to_565(0xffd06b), MINT = rgb888_to_565(0x81ebd2);
constexpr uint16_t PICKED = rgb888_to_565(0xf68455);
enum Shade : uint8_t { DEEP, SEA1, SEA2, SEA3, SEA4, SEA5, SEA6, SHELF, SURF, RIM, BORDER, SHINE, FLECK,
                       PINE, MEADOW, LIME, SAND, DUNE, SNOW, HUD };
constexpr uint16_t PALETTE[] = {
  rgb888_to_565(0x082951), rgb888_to_565(0x093a68), rgb888_to_565(0x0a497e), rgb888_to_565(0x0b5890),
  rgb888_to_565(0x0c679b), rgb888_to_565(0x1377a3), rgb888_to_565(0x1785a9), rgb888_to_565(0x2ebcbf),
  rgb888_to_565(0x85e5cd), rgb888_to_565(0x124854), rgb888_to_565(0x357d67), rgb888_to_565(0xffe894),
  rgb888_to_565(0x40adc6), rgb888_to_565(0x1f905d), rgb888_to_565(0x73cc5a), rgb888_to_565(0xb7e163),
  rgb888_to_565(0xeebf6f), rgb888_to_565(0xf6da94), rgb888_to_565(0xe5f6e4)
};

int offset(int x, int y) { return (y + 2) * STRIDE + x + 2; }
int square(int x) { return x * x; }
bool keepKey(int x, int y) {
  return square(std::min(x, 239 - x) - 54) + square(y - 56) < 19 * 19;
}

// The baked header, round buttons and "North of Lisbon". A cell outside their edges must turn with the globe.
bool keepNorthKey(int x, int y) {
  if (y < 45) return true;
  x = 2 * x + 1; y = 2 * y + 1;
  if (square(std::min(x, 480 - x) - 80) + square(y - 117) < 36 * 36) return true;
  return square(x - std::clamp(x, 150, 330)) + square(y - std::clamp(y, 376, 416)) < 16 * 16;
}

void north() {
  gfx565::roundRect({211, 24, 58, 36}, 10, INK);
  for (int y = 0; y < 15; ++y) gfx565::hline(229 - y / 2, 34 + y, 1 + y, GOLD);
  font::text(ukfont::FONT24, "N", 242, 27, GOLD);
}

void link(bool visible) {
  const char* title = visible ? "Portugal" : "Find Portugal";
  int w = font::textWidth(ukfont::FONT24, title), x = 240 - w / 2;
  int pad = visible ? 16 : 8, left = x - pad, width = w + pad * 2;
  gfx565::roundRect({left, 91, width, 60}, 14, INK);
  gfx565::roundRect({left + 2, 96, width - 4, 52}, 12, rgb888_to_565(0x904d25));
  gfx565::roundRect({left + 2, 93, width - 4, 50}, 12, CREAM);
  gfx565::roundRect({left + 4, 95, width - 8, 46}, 10, GOLD);
  font::text(ukfont::FONT24, title, x, 103, INK);
}

void caption(const char* name) {
  const auto& face = ukfont::FONT24;
  const char* text = name ? name : "Drag to spin\nTap a country";
  int w = name ? std::min(font::textWidth(face, text), 282) : 166;
  int h = font::textHeight(face, text, w, -2);
  gfx565::roundRect({230 - w / 2, 357 - h / 2, w + 20, h + 10}, 11, INK);
  font::textBox({&face, (int16_t)w, (int16_t)h, -2, font::Align::CENTER}, text, 240 - w / 2, 362 - h / 2, MINT);
}

void islandRing(int x, int y) {
  for (int dy = -26; dy <= 26; ++dy) for (int dx = -26; dx <= 26; ++dx) {
    const int d = dx * dx + dy * dy;
    if (d >= 18 * 18 && d <= 26 * 26)
      gfx565::pixel(x + dx, y + dy, d >= 20 * 20 && d < 24 * 24 ? GOLD : INK);
  }
}

void marker(int x, int y) {
  for (int i = 0; i < y - 118; i++)
    gfx565::hline(239 + (x - 240) * i / (y - 118), 118 + i, 4, CREAM);
  gfx565::circle(x, y, 14, INK);
  gfx565::circle(x, y, 11, CREAM);
  gfx565::circle(x, y, 8, rgb888_to_565(0xf54432));
}
}  // namespace

struct Globe::Map {
  bool iceland = false;
  // The first run covering each strip and the number of its pixels still ahead.
  // A sample costs one indexed read in open water. The whole raster would use 583 KB.
  uint16_t first[WIDTH * HEIGHT / STRIP];
  uint8_t left[WIDTH * HEIGHT / STRIP];
  uint8_t ids[STRIDE * STRIDE] = {};
  Shade paint[SIDE][SIDE];
  float sine[512], angle[4097];
  uint16_t latitude[8193];

  Map() {
    int n = 0;
    for (unsigned i = 0; i < sizeof RUNS; i += 2) {
      int end = n + RUNS[i];
      for (int at = (n + STRIP - 1) / STRIP; at * STRIP < end; at++) {
        first[at] = i;
        left[at] = end - at * STRIP;
      }
      n = end;
    }
    // No transcendental functions per cell on the board's hot path.
    for (int i = 0; i < 512; ++i) sine[i] = sinf(i * (360 * RAD / 512));
    for (int i = 0; i <= 4096; ++i) angle[i] = atan2f(i, 4096 - i) * (3 / RAD);
    for (int i = 0; i <= 8192; ++i)
      latitude[i] = std::min(HEIGHT - 1, int(acosf((i - 4096) / 4096.f) * (3 / RAD)));
  }

  uint8_t countryAt(int n) const {
    int i = first[n / STRIP], delta = n % STRIP - left[n / STRIP];
    while (delta >= 0) { i += 2; delta -= RUNS[i]; }
    return RUNS[i + 1];
  }

  float wave(float x) const { return sine[int(x * (512 / (360 * RAD))) & 511]; }
  Shade terrain(int x, int y) const {
    // Keep the geography and texture in the same coordinates as atlas.js.
    constexpr float quarter = 90 * RAD;
    float patch = wave(x / 7.f + wave(y / 5.f)) + wave(quarter + y / 6.f + wave(x / 4.f)) +
                  0.42f * wave(quarter + (x - y) / 3.f) + 0.16f * wave(x + y);
    float lat = fabsf(90 - y / 3.f);
    if (lat > 68 + 3 * patch) return SNOW;
    if (fabsf(lat - 24) < 8 + patch) return patch > 0.2f ? SAND : DUNE;
    return patch > 0.9f ? LIME : patch < -0.4f ? PINE : MEADOW;
  }

  Shade water(int x, int y, const uint8_t* p) const {
    if (p[-1] || p[1] || p[-STRIDE] || p[STRIDE]) return SURF;
    if (p[-2] || p[2] || p[-2 * STRIDE] || p[2 * STRIDE]) return SHELF;
    if ((x / 3 * 127 + y * 43) % 139 == 1) return FLECK;
    float swell = wave(y * .25f + wave(x * .12f)) + wave(90 * RAD + (x + y) * .13f);
    int band = std::max(0, int((square(x - 99) + square(y - 99)) / 2850.f + swell * .2f));
    int light = (x / 4 * 7 + y * 19) % 47 < 2 ? SEA6 : SEA5;
    return Shade(std::max(0, light - band));
  }

  Shade color(int x, int y) const {
    if (square(2 * x - 239) + square(2 * y - 239) >= EDGE * EDGE || (iceland ? keepNorthKey(x, y) : keepKey(x, y))) return HUD;
    const uint8_t* p = ids + offset(x, y);
    if (!*p) return water(x, y, p);
    if (!p[-1] || !p[-STRIDE]) return *p == PORTUGAL_ID ? SHINE : SURF;
    if (!p[1] || !p[STRIDE]) return RIM;
    if (NAMES[*p] && (p[1] != *p || p[STRIDE] != *p)) return BORDER;
    return paint[y][x];
  }

  void cell(int x, int y, int col, int row) {
    uint8_t id = countryAt(row * WIDTH + col);
    ids[offset(x, y)] = id;
    if (id) paint[y][x] = terrain(col, row);
  }

  // Orthographic inverse. East and west at equal distances share depth and latitude.
  void project(float lon, float s, float c) {
    float center = (lon + 540) * 3;
    for (int y = 0; y < SIDE; ++y) {
      float dy = 119.5f - y;
      for (int x = 120; x < SIDE; ++x) {
        float dx = x - 119.5f;
        float z2 = 120 * 120 - dx * dx - dy * dy;
        if (z2 <= 120 * 120 - EDGE * EDGE / 4) break;
        float z = sqrtf(std::max(z2, 0.f)), forward = c * z - s * dy;
        int row = latitude[std::clamp(int((s * z + c * dy) * (4096 / 120.f) + 4096.5f), 0, 8192)];
        float d = angle[int(dx * 4096.f / (dx + fabsf(forward)) + .5f)];
        if (forward < 0) d = 540 - d;
        cell(x, y, int(center + d) % WIDTH, row);
        cell(239 - x, y, int(center - d) % WIDTH, row);
      }
    }
    for (int y = 0; y < SIDE; ++y)
      for (int x = 0; x < SIDE; ++x) paint[y][x] = color(x, y);
  }

  uint8_t pick(int x, int y) const {
    const uint8_t* p = ids + offset(x, y);
    uint8_t id = *p;
    if (!id) {
      for (int delta : {-1, 1, -STRIDE, STRIDE}) {
        if (!p[delta]) continue;
        if (id && p[delta] != id) return 0;
        id = p[delta];
      }
    }
    return NAMES[id] ? id : 0;
  }

  void draw(uint8_t selected) const {
    for (int y = 0; y < SIDE; y++) {
      uint16_t* dst = gfx565::fb + y * 2 * gfx565::W;
      for (int x = 0; x < SIDE; x++) {
        const Shade shade = paint[y][x];
        if (shade == HUD) continue;
        uint16_t col = selected && ids[offset(x, y)] == selected ? PICKED : PALETTE[shade];
        dst[2*x] = dst[2*x + 1] = dst[2*x + gfx565::W] = dst[2*x + gfx565::W + 1] = col;
      }
    }
  }
};

Globe::Globe() = default;
Globe::~Globe() = default;

bool Globe::reset(bool iceland) {
  if (!map_) map_.reset(new (std::nothrow) Map);
  if (!map_) return false;
  map_->iceland = iceland;
  turning_ = false;
  turn(-11, iceland ? 16 : 21);
  startLon_ = lon_;
  startLat_ = lat_;
  return true;
}
void Globe::close() { map_.reset(); }

void Globe::turn(float lon, float lat) {
  lon_ = lon < -180 ? lon + 360 : lon > 180 ? lon - 360 : lon;
  lat_ = std::clamp(lat, -90.f, 90.f);
  picked_ = 0;
  float s = sinf(lat_ * RAD), c = cosf(lat_ * RAD);
  map_->project(lon_, s, c);
  float dx = (-9.1498f - lon_) * RAD, cl = cosf(38.72509f * RAD), sl = sinf(38.72509f * RAD);
  pinX_ = int(240.5f + 240 * cl * sinf(dx));
  pinY_ = int(240.5f - 240 * (c * sl - s * cl * cosf(dx)));
  const bool front = s * sl + c * cl * cosf(dx) > 0;
  visible_ = front && abs(pinX_ - 240) < 76 && pinY_ > 160 && pinY_ < 274;
  if (!map_->iceland) return;

  dx = (-19.f - lon_) * RAD;
  cl = cosf(65.f * RAD);
  sl = sinf(65.f * RAD);
  islandX_ = int(240.5f + 240 * cl * sinf(dx));
  islandY_ = int(240.5f - 240 * (c * sl - s * cl * cosf(dx)));
  islandVisible_ = s * sl + c * cl * cosf(dx) > 0 && abs(islandX_ - 240) < 110 &&
                   islandY_ > 132 && islandY_ < 274;
  visible_ = front && !islandVisible_ && abs(pinX_ - 240) < 110 && pinY_ > 132 && pinY_ < 274;
}

const char* Globe::country() const { return map_ && picked_ ? NAMES[picked_] : nullptr; }

Globe::Result Globe::pickIceland(int x, int y) {
  if (y < 90) { picked_ = 0; return MISS; }
  if (picked_ == ICELAND_ID) return ICELAND;
  if (visible_ && abs(y - pinY_) < 23 && abs(x - pinX_ - (pinX_ < 240 ? 80 : -80)) < 60)
    picked_ = PORTUGAL_ID;
  const int dx = x - islandX_, dy = y - islandY_;
  const bool tag = abs(dx - (islandX_ < 240 ? 80 : -80)) <= 54 && abs(dy) <= 23;
  if (islandVisible_ && (square(dx) + square(dy) <= square(34) || tag)) return ICELAND;
  return picked_ ? INSPECT : MISS;
}

Globe::Result Globe::pick(int x, int y, bool linkTap) {
  if (map_->iceland && linkTap) { turn(-16, 59); return SPIN; }
  if (linkTap) {
    if (visible_) return PORTUGAL;
    turn(-11, 21);
    return SPIN;
  }
  if (x < 0 || y < 0 || x >= 480 || y >= 480) return MISS;
  picked_ = map_->pick(x / 2, y / 2);
  if (map_->iceland) return pickIceland(x, y);
  if (picked_ == PORTUGAL_ID) return PORTUGAL;
  if (visible_ && square(x - pinX_) + square(y - pinY_) < square(picked_ ? 14 : 28)) return PORTUGAL;
  return picked_ ? INSPECT : MISS;
}

Globe::Result Globe::update(const Input& in, uint32_t) {
  if (!map_) return NONE;
  bool linkTap = map_->iceland ? in.tapIn(45, 120, 70, 23) : in.tapIn(visible_ ? 57 : 50, 28, visible_ ? 46 : 60, 23);
  if (in.pressed) { startLon_ = lon_; startLat_ = lat_; turning_ = false; }
  int dx = in.x - in.downX, dy = in.y - in.downY;
  if (in.down && (turning_ || square(dx) + square(dy) >= 9)) {
    bool start = !turning_;
    turning_ = true;
    if (start || in.x != in.px || in.y != in.py) turn(startLon_ - dx * .93f, startLat_ + dy * .93f);
    return start ? SPIN : NONE;
  }
  if (!in.tap || turning_) return NONE;
  return pick(in.x * 3 + 1, in.y * 3 + 1, linkTap);
}

namespace {
void tag(const char* title, int x, int y, uint16_t color) {
  const int w = std::min(font::textWidth(ukfont::FONT24, title), 280);
  const int h = font::textHeight(ukfont::FONT24, title, w, -2);
  gfx565::roundRect({x - w / 2 - 9, y - h / 2 - 4, w + 18, h + 8}, 9, INK);
  font::textBox({&ukfont::FONT24, int16_t(w), int16_t(h), -2, font::Align::CENTER},
                title, x - w / 2, y - h / 2, color);
}
}  // namespace

void Globe::drawIceland() const {
  if (islandVisible_ || visible_) {
    int x = islandVisible_ ? islandX_ : pinX_, y = islandVisible_ ? islandY_ : pinY_;
    int side = x < 240 ? 1 : -1;
    const int radius = islandVisible_ ? 24 : 13;
    gfx565::rect(side > 0 ? x + radius : x - 40, y - 2, 40 - radius, 4, CREAM);
    if (islandVisible_) islandRing(x, y);
    else {
      gfx565::circle(x, y, 14, INK);
      gfx565::circle(x, y, 11, CREAM);
      gfx565::circle(x, y, 8, PICKED);
    }
    tag(islandVisible_ ? "Iceland" : "Portugal", x + side * 80, y, islandVisible_ ? GOLD : CREAM);
  }
  const char* hint = islandVisible_ ? "Tap the island" : lat_ < 36 ? "Drag down to go north" : "Drag to spin Earth";
  tag(country() ? country() : hint, 240, 320, MINT);
}

void Globe::draw(uint32_t) const {
  if (!map_) return;
  map_->draw(picked_);
  if (map_->iceland) return drawIceland();
  if (visible_) marker(pinX_, pinY_);
  link(visible_);
  north();
  caption(country());
}
}  // namespace island
