#include "globe.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>
#include <string_view>
#include "globe_data.h"
#include "both.h"
#include "gfx565.h"
#include "ground.h"
#include "palette.h"
#include "uk_fonts.h"

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; a turn projects 45,000 cells
#endif

namespace island {
namespace {
using namespace earth;
constexpr float RAD = 0.01745329252f;
constexpr int SIDE = 240, STRIDE = SIDE + 8;   // ocean around the edge for shallow water, a whole word each side
constexpr int WIDTH = 1080, HEIGHT = 540;
constexpr int EDGE = 242;   // cells half under the edge of the glass turn too
// The world is stored in tiles of 8x4, a cache line each: a row on the screen crosses many of its rows.
int rowCell(int row) { return (row >> 2) * (WIDTH * 4) + (row & 3) * 8; }
int columnCell(int col) { return col + (col >> 3) * 24; }

// A step function of 0..n - 1 that never falls, as the first input of each step: 1 KB of stack in place of a 16 KB
// table in PSRAM, where every read of a scattered table is a cache miss. A row on the screen moves through it slowly.
template <int STEPS> struct Steps {
  int base = 0;
  uint16_t first[STEPS + 2];   // first[k]: the smallest input whose value is at least base + k; never past the last
  template <class F> void fill(int n, F value) {
    base = value(0);
    int k = 0;
    for (int i = 0; i < n; ++i)
      for (const int v = value(i) - base; k <= v; ++k) first[k] = i;
    for (; k < STEPS + 2; ++k) first[k] = 0xffff;
  }
  int at(int& k, int input) const {
    while (input >= first[k + 1]) ++k;
    while (input < first[k]) --k;
    return base + k;
  }
};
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
                       PINE, MEADOW, LIME, SAND, DUNE, SNOW, CHOSEN, HUD };
constexpr uint16_t PALETTE[] = {
  rgb888_to_565(0x082951), rgb888_to_565(0x093a68), rgb888_to_565(0x0a497e), rgb888_to_565(0x0b5890),
  rgb888_to_565(0x0c679b), rgb888_to_565(0x1377a3), rgb888_to_565(0x1785a9), rgb888_to_565(0x2ebcbf),
  rgb888_to_565(0x85e5cd), rgb888_to_565(0x124854), rgb888_to_565(0x357d67), rgb888_to_565(0xffe894),
  rgb888_to_565(0x40adc6), rgb888_to_565(0x1f905d), rgb888_to_565(0x73cc5a), rgb888_to_565(0xb7e163),
  rgb888_to_565(0xeebf6f), rgb888_to_565(0xf6da94), rgb888_to_565(0xe5f6e4), PICKED
};

using Word = uint32_t __attribute__((__may_alias__));   // four cells, or two pixels
int offset(int x, int y) { return (y + 2) * STRIDE + x + 4; }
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

struct Globe::Map {
  const pt_services* svc;
  bool iceland;
  struct Turn {
    float s, c;
    Steps<HEIGHT> row;                // by -sin(latitude), north first
    float center;                     // the column in the middle, a whole turn or two up
    float coarse[4096 / 16 + 1];      // every sixteenth angle
    // The angle table, near enough to tell most columns, without its cache misses.
    float nearly(int i) const {
      const float* a = coarse + (i >> 4);
      return i < 4096 ? a[0] + (a[1] - a[0]) * ((i & 15) * (1 / 16.f)) : a[0];
    }
  };
  struct Sea { uint32_t tile[(WIDTH / 8 * HEIGHT / 4 + 31) / 32]; };
  // Small blocks, which the board's heap keeps in internal RAM: these are read for every cell.
  std::unique_ptr<Turn> turn{new (std::nothrow) Turn};
  std::unique_ptr<Sea> open{new (std::nothrow) Sea};   // a bit for each tile of the world with no land in it
  alignas(4) uint8_t ids[STRIDE * (SIDE + 4)] = {};
  alignas(4) Shade paint[SIDE][SIDE];
  alignas(4) Shade glass[2][SIDE][SIDE];   // what each of the panel's buffers shows (ground.h)
  alignas(4) Shade sea[SIDE][SIDE];              // a cell with no land near: it never changes with the turn
  alignas(32) uint8_t country[WIDTH * HEIGHT];
  uint8_t soil[WIDTH * HEIGHT];   // the land's shade, once a turn has asked for it
  float depth[SIDE / 2][SIDE / 2];
  float sine[512], angle[4097];

  Map(const pt_services* services, bool north) : svc(services), iceland(north) {
    if (!turn || !open) return;
    both::run(svc, [](void* map, int part) {
      if (part) static_cast<Map*>(map)->unpackWorld(); else static_cast<Map*>(map)->tabulate();
    }, this);
    memset(glass, HUD, sizeof glass);
  }

  void tabulate() {
    // No transcendental functions per cell on the board's hot path.
    for (int i = 0; i < 512; ++i) sine[i] = sinf(i * (360 * RAD / 512));
    for (int i = 0; i <= 4096; ++i) angle[i] = atan2f(i, 4096 - i) * (3 / RAD);
    for (int i = 0; i <= 4096; i += 16) turn->coarse[i / 16] = angle[i];
    turn->row.fill(8193, [](int i) { return std::min(HEIGHT - 1, int(acosf((4096 - i) / 4096.f) * (3 / RAD))); });
    for (int y = 0; y < SIDE / 2; ++y) for (int x = 0; x < SIDE / 2; ++x) {
      const float dx = x + .5f, dy = y + .5f, z2 = 120 * 120 - dx * dx - dy * dy;
      depth[y][x] = z2 > 0 ? sqrtf(z2) : z2 > 120 * 120 - EDGE * EDGE / 4 ? 1e-6f : 0;   // 0: off the globe
    }
    for (int y = 0; y < SIDE; ++y) for (int x = 0; x < SIDE; ++x)
      sea[y][x] = square(2 * x - 239) + square(2 * y - 239) >= EDGE * EDGE ||
                  (iceland ? keepNorthKey(x, y) : keepKey(x, y)) ? HUD : water(x, y);
  }

  void unpackWorld() {
    memset(country, 0, sizeof country);
    memset(soil, 0, sizeof soil);
    memset(open->tile, 0xff, sizeof open->tile);
    int cell = 0;
    for (unsigned i = 0; i < sizeof RUNS; cell += RUNS[i], i += 2) {
      if (!RUNS[i + 1]) continue;
      int col = cell % WIDTH, row = cell / WIDTH;
      for (int n = RUNS[i]; n; --n) {
        const int at = columnCell(col) + rowCell(row);
        country[at] = RUNS[i + 1];
        open->tile[at >> 10] &= ~(1u << (at >> 5 & 31));
        if (++col == WIDTH) { col = 0; ++row; }
      }
    }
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

  Shade water(int x, int y) const {
    if ((x / 3 * 127 + y * 43) % 139 == 1) return FLECK;
    float swell = wave(y * .25f + wave(x * .12f)) + wave(90 * RAD + (x + y) * .13f);
    int band = std::max(0, int((square(x - 99) + square(y - 99)) / 2850.f + swell * .2f));
    int light = (x / 4 * 7 + y * 19) % 47 < 2 ? SEA6 : SEA5;
    return Shade(std::max(0, light - band));
  }

  Shade color(int x, int y) const {
    if (sea[y][x] == HUD) return HUD;
    const uint8_t* p = ids + offset(x, y);
    if (!*p) {
      if (p[-1] || p[1] || p[-STRIDE] || p[STRIDE]) return SURF;
      if (p[-2] || p[2] || p[-2 * STRIDE] || p[2 * STRIDE]) return SHELF;
      return sea[y][x];
    }
    return coast(p, paint[y][x]);
  }
  static Shade coast(const uint8_t* p, Shade inland) {
    if (!p[-1] || !p[-STRIDE]) return *p == PORTUGAL_ID ? SHINE : SURF;
    if (!p[1] || !p[STRIDE]) return RIM;
    if (NAMES[*p] && (p[1] != *p || p[STRIDE] != *p)) return BORDER;
    return inland;
  }

  void land(int x, int y, int at, int col, int row) {
    const uint8_t id = country[at];
    if (!id) return;
    ids[offset(x, y)] = id;
    if (!soil[at]) soil[at] = terrain(col, row);
    paint[y][x] = Shade(soil[at]);
  }
  void cell(int x, int y, int col, int row, int rowAt) {
    const int at = columnCell(col) + rowAt;
    if (!(open->tile[at >> 10] >> (at >> 5 & 31) & 1)) land(x, y, at, col, row);
  }

  // Whether a value within SLACK of the right one may truncate to another whole number.
  static constexpr float SLACK = 1 / 64.f;
  static bool close(float v) { const float f = v - int(v); return f < SLACK || f > 1 - SLACK; }
  static int wrap(int col) { while (col >= WIDTH) col -= WIDTH; return col; }

  // Orthographic inverse. East and west at equal distances share depth and latitude. The board divides in software, so
  // the divisor's inverse is refined from the pixel before, and only a value too close to call is divided.
  void projectRow(int y) {
    const Turn& t = *turn;
    memset(ids + offset(0, y), 0, SIDE);
    const float dy = 119.5f - y;
    const float* z = depth[y < 120 ? 119 - y : y - 120];
    const float along = t.c * dy, away = t.s * dy;
    int row = HEIGHT / 2;
    float inverse = 0;
    for (int x = 120; x < SIDE && z[x - 120] > 0; ++x) {
      const float dx = x - 119.5f, deep = z[x - 120], forward = t.c * deep - away;
      const int lat = t.row.at(row, 8192 - std::clamp(int((t.s * deep + along) * (4096 / 120.f) + 4096.5f), 0, 8192));
      const float whole = dx + fabsf(forward);
      inverse *= 2 - whole * inverse;
      inverse *= 2 - whole * inverse;
      const float off = 1 - whole * inverse;
      if (fabsf(off) > 1e-3f) inverse = 1 / whole;
      else inverse += inverse * off;
      float at = dx * 4096.f * inverse + .5f;
      if (close(at)) at = dx * 4096.f / whole + .5f;
      const int i = int(at);
      float d = t.nearly(i);
      if (forward < 0) d = 540 - d;
      float east = t.center + d, west = t.center - d;
      if (close(east) || close(west)) {
        d = forward < 0 ? 540 - angle[i] : angle[i];
        east = t.center + d;
        west = t.center - d;
      }
      const int e = wrap(int(east)), w = wrap(int(west)), rowAt = rowCell(lat);
      cell(x, y, e, lat, rowAt);
      cell(239 - x, y, w, lat, rowAt);
    }
  }

  void colorRow(int y) {
    constexpr int NEXT = STRIDE / 4;
    const Word* p = reinterpret_cast<const Word*>(ids + offset(0, y));
    const Word* open = reinterpret_cast<const Word*>(sea[y]);
    Word* out = reinterpret_cast<Word*>(paint[y]);
    for (int i = 0; i < SIDE / 4; ++i, ++p) {
      if (!(p[-1] | p[0] | p[1] | p[-NEXT] | p[NEXT] | p[-2 * NEXT] | p[2 * NEXT])) { out[i] = open[i]; continue; }
      for (int x = i * 4; x < i * 4 + 4; ++x) paint[y][x] = color(x, y);
    }
  }

  // Each core takes every other row.
  template <class F> void eachRow(F row) {
    both::run(svc, [](void* ctx, int part) { for (int y = part; y < SIDE; y += 2) (*static_cast<F*>(ctx))(y); }, &row);
  }

  // A row's color needs the rows beside it, so all are projected first.
  void project(float lon, float sinLat, float cosLat) {
    Turn& t = *turn;
    t.s = sinLat; t.c = cosLat; t.center = (lon + 540) * 3;
    eachRow([this](int y) { projectRow(y); });
    eachRow([this](int y) { colorRow(y); });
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

  // Only the cells that differ from this buffer's, and those in a tile this frame has already touched.
  void drawRow(int y, uint8_t selected) {
    const uint32_t touched = ground::touched(y * 2 / ground::TILE);
    Shade* was = glass[ground::buffer()][y];
    Word* dst = reinterpret_cast<Word*>(gfx565::fb + y * 2 * gfx565::W);
    for (int x = 0; x < SIDE; x += 4) {
      const bool all = touched >> (x * 2 / ground::TILE) & 1;
      if (!all && !selected && *reinterpret_cast<const Word*>(&paint[y][x]) == *reinterpret_cast<const Word*>(was + x)) continue;
      for (int i = x; i < x + 4; ++i) {
        const Shade shade = paint[y][i] != HUD && selected && ids[offset(i, y)] == selected ? CHOSEN : paint[y][i];
        if (shade == HUD || (!all && shade == was[i])) continue;
        was[i] = shade;
        dst[i] = dst[i + gfx565::W / 2] = PALETTE[shade] * 0x10001u;
      }
    }
  }
  void draw(uint8_t selected) { ground::keep(); eachRow([this, selected](int y) { drawRow(y, selected); }); }
};

Globe::Globe() = default;
Globe::~Globe() = default;

bool Globe::reset(const pt_services* svc, bool iceland) {
  map_.reset(new (std::nothrow) Map(svc, iceland));
  if (!map_ || !map_->turn || !map_->open) { map_.reset(); return false; }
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
  ground::mark(x - w / 2 - 9, y - h / 2 - 4, w + 18, h + 8);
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
    ground::mark(x - 40, y - 2, 80, 4);
    gfx565::rect(side > 0 ? x + radius : x - 40, y - 2, 40 - radius, 4, CREAM);
    if (islandVisible_) islandRing(x, y);
    else pin(x, y, PICKED);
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
