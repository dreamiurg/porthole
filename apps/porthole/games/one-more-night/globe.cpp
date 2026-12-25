#include "globe.h"
#include <algorithm>
#include <cmath>
#include <new>
#include <string_view>
#include "earth_data.h"
#include "gfx565.h"
#include "ground.h"
#include "palette.h"
#include "uk_fonts.h"

namespace island {
namespace {
using namespace earth;
constexpr float RAD = 0.01745329252f;
constexpr int numberOf(std::string_view name) {
  for (int i = 1; i < int(std::size(NAMES)); ++i)
    if (NAMES[i] && NAMES[i] == name) return i;
  return 0;
}
constexpr int PORTUGAL_ID = numberOf("Portugal"), ICELAND_ID = numberOf("Iceland");
static_assert(PORTUGAL_ID != 0 && ICELAND_ID != 0);
constexpr uint16_t INK = rgb888_to_565(0x0b1926), CREAM = rgb888_to_565(0xfff3cf);
constexpr uint16_t GOLD = rgb888_to_565(0xffd06b), MINT = rgb888_to_565(0x81ebd2);
constexpr uint16_t PICKED = rgb888_to_565(0xf68455);
enum : uint8_t { DEEP = OWN, SEA1, SEA2, SEA3, SEA4, SEA5, SEA6, FLECK, PINE, MEADOW, LIME, SAND, DUNE, SNOW };
constexpr uint16_t PALETTE[] = {
  rgb888_to_565(0x2ebcbf), rgb888_to_565(0x85e5cd), rgb888_to_565(0x124854), rgb888_to_565(0x357d67),
  rgb888_to_565(0xffe894), PICKED, 0,
  rgb888_to_565(0x082951), rgb888_to_565(0x093a68), rgb888_to_565(0x0a497e), rgb888_to_565(0x0b5890),
  rgb888_to_565(0x0c679b), rgb888_to_565(0x1377a3), rgb888_to_565(0x1785a9), rgb888_to_565(0x40adc6),
  rgb888_to_565(0x1f905d), rgb888_to_565(0x73cc5a), rgb888_to_565(0xb7e163), rgb888_to_565(0xeebf6f),
  rgb888_to_565(0xf6da94), rgb888_to_565(0xe5f6e4)
};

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
  ground::mark(211, 24, 58, 36);
  gfx565::roundRect({211, 24, 58, 36}, 10, INK);
  for (int y = 0; y < 15; ++y) gfx565::hline(229 - y / 2, 34 + y, 1 + y, GOLD);
  font::text(ukfont::FONT24, "N", 242, 27, GOLD);
}

void link(bool visible) {
  const char* title = visible ? "Portugal" : "Find Portugal";
  int w = font::textWidth(ukfont::FONT24, title), x = 240 - w / 2;
  int pad = visible ? 16 : 8, left = x - pad, width = w + pad * 2;
  ground::mark(left, 91, width, 60);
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
  ground::mark(230 - w / 2, 357 - h / 2, w + 20, h + 10);
  gfx565::roundRect({230 - w / 2, 357 - h / 2, w + 20, h + 10}, 11, INK);
  font::textBox({&face, (int16_t)w, (int16_t)h, -2, font::Align::CENTER}, text, 240 - w / 2, 362 - h / 2, MINT);
}

void islandRing(int x, int y) {
  ground::mark(x - 26, y - 26, 53, 53);
  for (int dy = -26; dy <= 26; ++dy) for (int dx = -26; dx <= 26; ++dx) {
    const int d = dx * dx + dy * dy;
    if (d >= 18 * 18 && d <= 26 * 26)
      gfx565::pixel(x + dx, y + dy, d >= 20 * 20 && d < 24 * 24 ? GOLD : INK);
  }
}

void pin(int x, int y, uint16_t color) {
  ground::mark(x - 14, y - 14, 29, 29);
  gfx565::circle(x, y, 14, INK);
  gfx565::circle(x, y, 11, CREAM);
  gfx565::circle(x, y, 8, color);
}

void marker(int x, int y) {
  ground::mark(std::min(x, 240) - 1, 118, abs(x - 240) + 5, y - 118);
  for (int i = 0; i < y - 118; i++)
    gfx565::hline(239 + (x - 240) * i / (y - 118), 118 + i, 4, CREAM);
  pin(x, y, rgb888_to_565(0xf54432));
}
}  // namespace

struct Globe::Paint : Look {
  const bool iceland;
  float sine[512];

  explicit Paint(bool north) : Look(PALETTE, PORTUGAL_ID), iceland(north) {
    for (int i = 0; i < 512; ++i) sine[i] = sinf(i * (360 * RAD / 512));
  }
  bool keep(int x, int y) const override { return iceland ? keepNorthKey(x, y) : keepKey(x, y); }
  float wave(float x) const { return sine[int(x * (512 / (360 * RAD))) & 511]; }
  uint8_t land(uint8_t, int x, int y) const override {
    // Keep the geography and texture in the same coordinates as atlas.js.
    constexpr float quarter = 90 * RAD;
    float patch = wave(x / 7.f + wave(y / 5.f)) + wave(quarter + y / 6.f + wave(x / 4.f)) +
                  0.42f * wave(quarter + (x - y) / 3.f) + 0.16f * wave(x + y);
    float lat = fabsf(90 - y / 3.f);
    if (lat > 68 + 3 * patch) return SNOW;
    if (fabsf(lat - 24) < 8 + patch) return patch > 0.2f ? SAND : DUNE;
    return patch > 0.9f ? LIME : patch < -0.4f ? PINE : MEADOW;
  }

  uint8_t water(int x, int y) const override {
    if ((x / 3 * 127 + y * 43) % 139 == 1) return FLECK;
    float swell = wave(y * .25f + wave(x * .12f)) + wave(90 * RAD + (x + y) * .13f);
    int band = std::max(0, int((square(x - 99) + square(y - 99)) / 2850.f + swell * .2f));
    int light = (x / 4 * 7 + y * 19) % 47 < 2 ? SEA6 : SEA5;
    return std::max<int>(DEEP, light - band);
  }
};

Globe::Globe() = default;
Globe::~Globe() = default;

bool Globe::reset(const pt_services* svc, bool iceland) {
  close();
  paint_.reset(new (std::nothrow) Paint(iceland));
  if (!paint_ || !earth_.open(svc, *paint_)) return false;
  turning_ = false;
  turn(-11, iceland ? 16 : 21);
  startLon_ = earth_.lon();
  startLat_ = earth_.lat();
  return true;
}
void Globe::close() { earth_.close(); paint_.reset(); }

void Globe::turn(float lon, float lat) {
  earth_.turn(lon, lat);
  picked_ = 0;
  pin_ = earth_.spot(-9.1498f, 38.72509f);
  if (!paint_->iceland) {
    visible_ = pin_.front && abs(pin_.x - 240) < 76 && pin_.y > 160 && pin_.y < 274;
    return;
  }
  auto clear = [](const Earth::Spot& s) { return s.front && abs(s.x - 240) < 110 && s.y > 132 && s.y < 274; };
  island_ = earth_.spot(-19, 65);
  islandVisible_ = clear(island_);
  visible_ = !islandVisible_ && clear(pin_);
}

const char* Globe::country() const { return earth_.isOpen() && picked_ ? NAMES[picked_] : nullptr; }

Globe::Result Globe::pickIceland(int x, int y) {
  if (y < 90) { picked_ = 0; return MISS; }
  if (picked_ == ICELAND_ID) return ICELAND;
  if (visible_ && abs(y - pin_.y) < 23 && abs(x - pin_.x - (pin_.x < 240 ? 80 : -80)) < 60)
    picked_ = PORTUGAL_ID;
  const int dx = x - island_.x, dy = y - island_.y;
  const bool tag = abs(dx - (island_.x < 240 ? 80 : -80)) <= 54 && abs(dy) <= 23;
  if (islandVisible_ && (square(dx) + square(dy) <= square(34) || tag)) return ICELAND;
  return picked_ ? INSPECT : MISS;
}

Globe::Result Globe::pick(int x, int y, bool linkTap) {
  if (paint_->iceland && linkTap) { turn(-16, 59); return SPIN; }
  if (linkTap) {
    if (visible_) return PORTUGAL;
    turn(-11, 21);
    return SPIN;
  }
  if (x < 0 || y < 0 || x >= 480 || y >= 480) return MISS;
  picked_ = earth_.pick(x, y);
  if (paint_->iceland) return pickIceland(x, y);
  if (picked_ == PORTUGAL_ID) return PORTUGAL;
  if (visible_ && square(x - pin_.x) + square(y - pin_.y) < square(picked_ ? 14 : 28)) return PORTUGAL;
  return picked_ ? INSPECT : MISS;
}

Globe::Result Globe::update(const Input& in, uint32_t) {
  if (!earth_.isOpen()) return NONE;
  bool linkTap = paint_->iceland ? in.tapIn(45, 120, 70, 23) : in.tapIn(visible_ ? 57 : 50, 28, visible_ ? 46 : 60, 23);
  if (in.pressed) { startLon_ = earth_.lon(); startLat_ = earth_.lat(); turning_ = false; }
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
  ground::mark(x - w / 2 - 9, y - h / 2 - 4, w + 18, h + 8);
  gfx565::roundRect({x - w / 2 - 9, y - h / 2 - 4, w + 18, h + 8}, 9, INK);
  font::textBox({&ukfont::FONT24, int16_t(w), int16_t(h), -2, font::Align::CENTER},
                title, x - w / 2, y - h / 2, color);
}
}  // namespace

void Globe::drawIceland() const {
  if (islandVisible_ || visible_) {
    int x = islandVisible_ ? island_.x : pin_.x, y = islandVisible_ ? island_.y : pin_.y;
    int side = x < 240 ? 1 : -1;
    const int radius = islandVisible_ ? 24 : 13;
    ground::mark(x - 40, y - 2, 80, 4);
    gfx565::rect(side > 0 ? x + radius : x - 40, y - 2, 40 - radius, 4, CREAM);
    if (islandVisible_) islandRing(x, y);
    else pin(x, y, PICKED);
    tag(islandVisible_ ? "Iceland" : "Portugal", x + side * 80, y, islandVisible_ ? GOLD : CREAM);
  }
  const char* hint = islandVisible_ ? "Tap the island" : earth_.lat() < 36 ? "Drag down to go north" : "Drag to spin Earth";
  tag(country() ? country() : hint, 240, 320, MINT);
}

void Globe::draw(uint32_t) const {
  if (!earth_.isOpen()) return;
  uint8_t lit[std::size(NAMES)] = {};
  lit[picked_] = CHOSEN;
  earth_.draw(picked_ ? lit : nullptr);
  if (paint_->iceland) return drawIceland();
  if (visible_) marker(pin_.x, pin_.y);
  link(visible_);
  north();
  caption(country());
}
}  // namespace island
