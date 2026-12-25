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
constexpr int NAME = 72;   // from a place to the middle of its name, beside it and clear of the round keys
constexpr int KEY_X = 80, KEY_Y = 117, KEY_R = 36;   // Back, and Notes across from it, in the backdrop
int fromKey(int x, int y) { return square(std::min(x, 480 - x) - KEY_X) + square(y - KEY_Y); }

// The one gold button, at the top edge.
void topButton(const char* title) {
  const int w = font::textWidth(ukfont::FONT24, title), x = 240 - w / 2, left = x - 14, width = w + 28;
  ground::mark(left, 16, width, 52);
  gfx565::roundRect({left, 16, width, 52}, 14, INK);
  gfx565::roundRect({left + 2, 21, width - 4, 44}, 12, rgb888_to_565(0x904d25));
  gfx565::roundRect({left + 2, 18, width - 4, 42}, 12, CREAM);
  gfx565::roundRect({left + 4, 20, width - 8, 38}, 10, GOLD);
  font::text(ukfont::FONT24, title, x, 24, INK);
}

void tag(const char* title, int x, int y, uint16_t color) {
  const int w = font::textWidth(ukfont::FONT24, title), h = font::textHeight(ukfont::FONT24, title, w, -2);
  ground::mark(x - w / 2 - 9, y - h / 2 - 4, w + 18, h + 8);
  gfx565::roundRect({x - w / 2 - 9, y - h / 2 - 4, w + 18, h + 8}, 9, INK);
  font::text(ukfont::FONT24, title, x - w / 2, y - h / 2, color);
}

// One hint or name, as low as its lower corners stay on the glass.
void edgeTag(const char* text) {
  const auto& face = ukfont::FONT24;
  const int w = edgeWidth(text), h = font::textHeight(face, text, w, -2);
  const int bottom = std::min(466, 240 + int(sqrtf(square(234) - square(w / 2 + 14))));
  ground::mark(230 - w / 2, bottom - h - 8, w + 20, h + 8);
  gfx565::roundRect({230 - w / 2, bottom - h - 8, w + 20, h + 8}, 11, INK);
  font::textBox({&face, (int16_t)w, (int16_t)h, -2, font::Align::CENTER}, text, 240 - w / 2, bottom - h - 4, MINT);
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

// Where a place shows free of the edges and the round keys.
bool clear(const Earth::Spot& s) {
  return s.front && s.y > 104 && s.y < 396 && square(s.x - 240) + square(s.y - 240) < square(190) &&
         fromKey(s.x, s.y) > square(KEY_R + 28);
}
}  // namespace

struct Globe::Paint : Look {
  const bool iceland;
  float sine[512];

  explicit Paint(bool north) : Look(PALETTE, PORTUGAL_ID), iceland(north) {
    for (int i = 0; i < 512; ++i) sine[i] = sinf(i * (360 * RAD / 512));
  }
  bool keep(int x, int y) const override { return fromKey(2 * x + 1, 2 * y + 1) < square(KEY_R); }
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

// Up to 250 px on a line. A longer text takes two even lines, which sit lower than a full one with a short tail.
int edgeWidth(const char* text) {
  const auto& face = ukfont::FONT24;
  int w = font::textWidth(face, text);
  if (w <= 250) return w;
  w = 250;
  while (font::wrap(face, text, w - 8, nullptr, 0) <= 2) w -= 8;
  return w;
}

Globe::Globe() = default;
Globe::~Globe() = default;

bool Globe::reset(const pt_services* svc, bool iceland) {
  close();
  paint_.reset(new (std::nothrow) Paint(iceland));
  if (!paint_ || !earth_.open(svc, *paint_)) return false;
  turning_ = caught_ = touched_ = dragged_ = tapped_ = false;
  ms_ = touchAt_ = 0;
  glide_.stop();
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
  island_ = earth_.spot(-19, 65);
  islandVisible_ = paint_->iceland && clear(island_);
  visible_ = !islandVisible_ && clear(pin_);
}

const char* Globe::country() const { return earth_.isOpen() && picked_ ? NAMES[picked_] : nullptr; }

// Iceland needs directions, not only the moves.
const char* Globe::hint() const {
  if (!paint_->iceland) return !dragged_ ? "Drag to spin" : !tapped_ ? "Tap a country" : nullptr;
  if (islandVisible_) return "Tap the island";
  if (!touched_) return "North of Lisbon";
  return earth_.lat() < 36 ? "Drag down to go north" : nullptr;
}

// Left alone for a while, the hint is back.
void Globe::remind(const Input& in) {
  if (in.down || in.released) touchAt_ = ms_;
  if (in.pressed) touched_ = true;
  if (ms_ - touchAt_ < 15000) return;
  touched_ = false;
  picked_ = 0;
  if (dragged_ && tapped_) dragged_ = tapped_ = false;
}

Globe::Result Globe::pickIceland(int x, int y) {
  if (picked_ == ICELAND_ID) return ICELAND;
  if (visible_ && abs(y - pin_.y) < 23 && abs(x - pin_.x - (pin_.x < 240 ? NAME : -NAME)) < 60)
    picked_ = PORTUGAL_ID;
  const int dx = x - island_.x, dy = y - island_.y;
  const bool tag = abs(dx - (island_.x < 240 ? NAME : -NAME)) <= 54 && abs(dy) <= 23;
  if (islandVisible_ && (square(dx) + square(dy) <= square(34) || tag)) return ICELAND;
  return picked_ ? INSPECT : MISS;
}

Globe::Result Globe::goal() {
  if (paint_->iceland) {
    if (islandVisible_) return ICELAND;
    turn(-16, 59);
  } else {
    if (visible_) return PORTUGAL;
    turn(-11, 21);
  }
  return SPIN;
}

Globe::Result Globe::pick(int x, int y) {
  if (x < 0 || y < 0 || x >= 480 || y >= 480) return MISS;
  picked_ = earth_.pick(x, y);
  if (paint_->iceland) return pickIceland(x, y);
  if (picked_ == PORTUGAL_ID) return PORTUGAL;
  if (visible_ && square(x - pin_.x) + square(y - pin_.y) < square(picked_ ? 14 : 28)) return PORTUGAL;
  return picked_ ? INSPECT : MISS;
}

Globe::Result Globe::update(const Input& in, uint32_t ms) {
  if (!earth_.isOpen()) return NONE;
  const uint32_t dt = ms - ms_;
  ms_ = ms;
  remind(in);
  const bool goalTap = in.tapIn(47, 3, 66, 22);
  if (in.pressed) {
    startLon_ = earth_.lon(); startLat_ = earth_.lat();
    caught_ = glide_.fast();
    turning_ = false;
    glide_.stop();
  }
  int dx = in.x - in.downX, dy = in.y - in.downY;
  if (in.down && (turning_ || square(dx) + square(dy) >= 9)) {
    bool start = !turning_;
    turning_ = dragged_ = true;
    if (start || in.x != in.px || in.y != in.py) turn(startLon_ - dx * Glide::PULL, startLat_ + dy * Glide::PULL);
    glide_.follow(in.x - in.px, in.y - in.py, dt);
    return start ? SPIN : NONE;
  }
  if (!in.down && glide_.moving()) {
    const Earth::Geo by = glide_.step(dt);
    turn(earth_.lon() + by.lon, earth_.lat() + by.lat);
  }
  if (!in.tap || turning_) return NONE;
  if (goalTap) return goal();
  if (caught_) return NONE;   // it stopped the globe
  const Result result = pick(in.x * 3 + 1, in.y * 3 + 1);
  if (result == INSPECT) tapped_ = true;
  return result;
}

void Globe::drawIceland() const {
  if (!islandVisible_ && !visible_) return;
  const auto& [x, y, front] = islandVisible_ ? island_ : pin_;
  tag(islandVisible_ ? "Iceland" : "Portugal", x + (x < 240 ? NAME : -NAME), y, islandVisible_ ? GOLD : CREAM);
  if (islandVisible_) islandRing(x, y); else pin(x, y, PICKED);
}

void Globe::draw(uint32_t) const {
  if (!earth_.isOpen()) return;
  uint8_t lit[std::size(NAMES)] = {};
  lit[picked_] = CHOSEN;
  earth_.draw(picked_ ? lit : nullptr);
  if (paint_->iceland) drawIceland();
  else if (visible_) pin(pin_.x, pin_.y, rgb888_to_565(0xf54432));
  if (paint_->iceland) topButton(islandVisible_ ? "Iceland" : "Find Iceland");
  else topButton(visible_ ? "Portugal" : "Find Portugal");
  if (const char* words = country() ? country() : hint()) edgeTag(words);
}
}  // namespace island
