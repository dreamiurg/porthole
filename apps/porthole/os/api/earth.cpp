#include "earth.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>
#include "both.h"
#include "earth_data.h"
#include "gfx565.h"
#include "ground.h"

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; a turn projects 45,000 cells
#endif

namespace earth {
namespace {
constexpr float RAD = 0.01745329252f;
constexpr int STRIDE = SIDE + 8;   // ocean around the edge for shallow water, a whole word each side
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

using Word = uint32_t __attribute__((__may_alias__));   // four cells, or two pixels
int offset(int x, int y) { return (y + 2) * STRIDE + x + 4; }
int square(int x) { return x * x; }
}  // namespace

// A finer map, unpacked, and where on it the glass looks. So close to the globe a line on the glass is nearly straight
// on the map: the place is worked out every STEP cells, and in between it moves evenly.
struct Closer {
  static constexpr int STEP = 8, POINTS = SIDE / STEP + 1, MAX = 3;
  static constexpr float ONE = 65536;
  struct Sheet { float west, north, scale; int width, height; const uint8_t* cells; };
  struct Place {
    float lon, lat;
    Place on(const Place& step, int k) const { return {lon + step.lon * k, lat + step.lat * k}; }
  };
  const Fine& fine;
  Sheet sheet[MAX] = {};
  std::unique_ptr<uint8_t[]> cells;
  uint8_t shade[256] = {};   // of the lands that can be picked: flat
  Place net[POINTS][POINTS];

  Closer(const Fine& its, const Look& look) : fine(its) {
    int size = 0;
    for (int i = 0; i < fine.n; ++i) size += tiled(fine.windows[i].width, fine.windows[i].height);
    cells.reset(new (std::nothrow) uint8_t[size]());
    if (!cells) return;
    uint8_t* to = cells.get();
    for (int i = 0; i < fine.n; ++i) {
      const Window& w = fine.windows[i];
      sheet[i] = {float(w.west), float(w.north), float(w.scale), w.width, w.height, to};
      unpack(w, to);
      to += tiled(w.width, w.height);
    }
    for (int i = 1; i <= fine.named; ++i) shade[i] = look.land(uint8_t(i), 0, 0);
  }
  static int across(int width) { return (width + 7) / 8 * 32; }   // tiles of 8x4, as the world's
  static int tiled(int width, int height) { return (height + 3) / 4 * across(width); }
  static int at(int col, int row, int width) { return (row >> 2) * across(width) + (row & 3) * 8 + columnCell(col); }
  void unpack(const Window& w, uint8_t* to) const {
    int col = 0, row = 0;
    const uint8_t* run = fine.runs + w.first;
    for (const uint8_t* end = run + w.bytes; run < end; run += 2)
      for (int n = run[0]; n; --n) {
        to[at(col, row, w.width)] = run[1];
        if (++col == w.width) { col = 0; ++row; }
      }
  }

  void turn(float lon, float sine, float cosine, float radius) {
    for (int j = 0; j < POINTS; ++j) for (int i = 0; i < POINTS; ++i) {
      const float dx = i * STEP - 119.5f, dy = 119.5f - j * STEP, dz = sqrtf(radius * radius - dx * dx - dy * dy);
      net[j][i] = {lon + atan2f(dx, cosine * dz - sine * dy) / RAD, asinf((sine * dz + cosine * dy) / radius) / RAD};
    }
  }
  void places(int y, Place* out) const {   // along a row
    const Place *above = net[y / STEP], *below = net[y / STEP + 1];
    const float k = float(y % STEP) / STEP;
    for (int i = 0; i < POINTS; ++i)
      out[i] = {above[i].lon + (below[i].lon - above[i].lon) * k, above[i].lat + (below[i].lat - above[i].lat) * k};
  }
  // The sheet a place is on, -1: the world's own map.
  int on(Place p) const {
    for (int i = 0; i < fine.n; ++i) {
      const float x = (p.lon - sheet[i].west) * sheet[i].scale, y = (sheet[i].north - p.lat) * sheet[i].scale;
      if (x >= 0 && y >= 0 && x < sheet[i].width && y < sheet[i].height) return i;
    }
    return -1;
  }
  static Place wrapped(Place p) {   // -190 to 170: the sheets of the far west run on past 180
    return {p.lon < -190 ? p.lon + 360 : p.lon >= 170 ? p.lon - 360 : p.lon, p.lat};
  }
};

struct Earth::Map {
  const pt_services* svc;
  const Look& look;
  std::unique_ptr<Closer> closer;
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
  alignas(4) uint8_t paint[SIDE][SIDE];
  alignas(4) uint8_t glass[2][SIDE][SIDE];   // what each of the panel's buffers shows (ground.h)
  alignas(4) uint8_t sea[SIDE][SIDE];              // a cell with no land near: it never changes with the turn
  alignas(32) uint8_t country[WIDTH * HEIGHT];
  uint8_t soil[WIDTH * HEIGHT];   // the land's shade, once a turn has asked for it
  float depth[SIDE / 2][SIDE / 2];
  float radius = 0;   // of the globe, in cells
  float angle[4097];

  Map(const pt_services* services, const Look& its, const Fine* fine) : svc(services), look(its) {
    if (!turn || !open) return;
    if (fine) closer.reset(new (std::nothrow) Closer(*fine, look));
    both::run(svc, [](void* map, int part) {
      if (part) static_cast<Map*>(map)->unpackWorld(); else static_cast<Map*>(map)->tabulate();
    }, this);
    memset(glass, NONE, sizeof glass);
  }

  void tabulate() {
    // No transcendental functions per cell on the board's hot path.
    for (int i = 0; i <= 4096; ++i) angle[i] = atan2f(i, 4096 - i) * (3 / RAD);
    for (int i = 0; i <= 4096; i += 16) turn->coarse[i / 16] = angle[i];
    turn->row.fill(8193, [](int i) { return std::min(HEIGHT - 1, int(acosf((4096 - i) / 4096.f) * (3 / RAD))); });
    scale(1);
    for (int y = 0; y < SIDE; ++y) for (int x = 0; x < SIDE; ++x)
      sea[y][x] = square(2 * x - 239) + square(2 * y - 239) >= EDGE * EDGE ||
                  look.keep(x, y) ? uint8_t(NONE) : look.water(x, y);
  }

  void scale(float zoom) {
    radius = SIDE / 2 * zoom;
    if (closer) return;   // closeRow works its depth out itself
    const float r2 = radius * radius;
    for (int y = 0; y < SIDE / 2; ++y) for (int x = 0; x < SIDE / 2; ++x) {
      const float dx = x + .5f, dy = y + .5f, z2 = r2 - dx * dx - dy * dy;
      depth[y][x] = z2 > 0 ? sqrtf(z2) : z2 > r2 - EDGE * EDGE / 4 ? 1e-6f : 0;   // 0: off the globe
    }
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

  uint8_t color(int x, int y) const {
    if (sea[y][x] == NONE) return NONE;
    const uint8_t* p = ids + offset(x, y);
    if (!*p) {
      if (p[-1] || p[1] || p[-STRIDE] || p[STRIDE]) return SURF;
      if (p[-2] || p[2] || p[-2 * STRIDE] || p[2 * STRIDE]) return SHELF;
      return sea[y][x];
    }
    return coast(p, paint[y][x]);
  }
  uint8_t coast(const uint8_t* p, uint8_t inland) const {
    if (!p[-1] || !p[-STRIDE]) return *p == look.bright ? SHINE : SURF;
    if (!p[1] || !p[STRIDE]) return RIM;
    if ((p[1] != *p || p[STRIDE] != *p) && named(*p)) return BORDER;
    return inland;
  }
  bool named(uint8_t id) const { return closer ? id && id <= closer->fine.named : !!NAMES[id]; }

  void land(int x, int y, int at, int col, int row) {
    const uint8_t id = country[at];
    if (!id) return;
    ids[offset(x, y)] = id;
    if (!soil[at]) soil[at] = look.land(id, col, row);
    paint[y][x] = soil[at];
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
    const float along = t.c * dy, away = t.s * dy, sines = 4096 / radius;
    int row = HEIGHT / 2;
    float inverse = 0;
    for (int x = 120; x < SIDE && z[x - 120] > 0; ++x) {
      const float dx = x - 119.5f, deep = z[x - 120], forward = t.c * deep - away;
      const int lat = t.row.at(row, 8192 - std::clamp(int((t.s * deep + along) * sines + 4096.5f), 0, 8192));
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

  void put(int x, int y, uint8_t id, const Closer::Place& p) {
    if (!id) return;
    ids[offset(x, y)] = id;
    paint[y][x] = id <= closer->fine.named ? closer->shade[id] : look.land(id, int((p.lon + 190) * 10), int((90 - p.lat) * 10));
  }
  uint8_t find(const Closer::Place& p) const {
    const int s = closer->on(p);
    if (s < 0) {
      const int at = columnCell(wrap(int((p.lon + 540) * 3))) + rowCell(std::min(HEIGHT - 1, int((90 - p.lat) * 3)));
      return closer->fine.around[country[at]];
    }
    const Closer::Sheet& to = closer->sheet[s];
    return to.cells[Closer::at(int((p.lon - to.west) * to.scale), int((to.north - p.lat) * to.scale), to.width)];
  }
  void closeRow(int y) {
    constexpr int STEP = Closer::STEP;
    Closer::Place place[Closer::POINTS];
    memset(ids + offset(0, y), 0, SIDE);
    closer->places(y, place);
    for (int i = 0; i + 1 < Closer::POINTS; ++i) {
      const Closer::Place &a = place[i], &b = place[i + 1];
      const Closer::Place step = {(b.lon - a.lon) / STEP, (b.lat - a.lat) / STEP};
      const int s = closer->on(Closer::wrapped(a));
      if (s >= 0 && s == closer->on(Closer::wrapped(b))) alongSheet(i * STEP, y, closer->sheet[s], Closer::wrapped(a), step);
      else for (int k = 0; k < STEP; ++k) {
        const Closer::Place p = Closer::wrapped(a.on(step, k));
        put(i * STEP + k, y, find(p), p);
      }
    }
  }
  void alongSheet(int x, int y, const Closer::Sheet& s, const Closer::Place& from, const Closer::Place& step) {
    int col = int((from.lon - s.west) * s.scale * Closer::ONE), row = int((s.north - from.lat) * s.scale * Closer::ONE);
    const int right = int(step.lon * s.scale * Closer::ONE), down = int(-step.lat * s.scale * Closer::ONE);
    for (int k = 0; k < Closer::STEP; ++k, col += right, row += down)
      put(x + k, y, s.cells[Closer::at(col >> 16, row >> 16, s.width)], from.on(step, k));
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
    if (closer) {
      closer->turn(lon, sinLat, cosLat, radius);
      eachRow([this](int y) { closeRow(y); });
    } else eachRow([this](int y) { projectRow(y); });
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
    return named(id) ? id : 0;
  }

  int near(int x, int y, int px, Near* out, int max) const {
    int n = 0;
    const int reach = px / 2;   // in cells
    for (int dy = -reach; dy <= reach; ++dy) for (int dx = -reach; dx <= reach; ++dx) {
      const int cx = x / 2 + dx, cy = y / 2 + dy, d2 = 4 * (dx * dx + dy * dy);
      if (d2 > px * px || cx < 0 || cy < 0 || cx >= SIDE || cy >= SIDE || paint[cy][cx] == NONE) continue;
      const uint8_t id = ids[offset(cx, cy)], off = uint8_t(sqrtf(d2));
      if (!id || !named(id)) continue;
      Near* found = std::find_if(out, out + n, [id](const Near& o) { return o.country == id; });
      if (found < out + n) found->px = std::min(found->px, off);
      else if (n < max) out[n++] = {id, off};
    }
    return n;
  }

  uint8_t shadeOf(int x, int y, const uint8_t* lit, uint8_t edge) const {
    const uint8_t own = paint[y][x];
    if (!lit || own == NONE) return own;
    const uint8_t* p = ids + offset(x, y);
    if (!*p || !lit[*p]) return own;
    const bool rim = p[-1] != *p || p[1] != *p || p[-STRIDE] != *p || p[STRIDE] != *p;
    return edge && rim ? edge : lit[*p];
  }

  bool litIn(int x, int y, const uint8_t* lit) const {   // any of four cells
    const uint8_t* p = ids + offset(x, y);
    return lit && (lit[p[0]] | lit[p[1]] | lit[p[2]] | lit[p[3]]);
  }

  // Only the cells that differ from this buffer's, and those in a tile this frame has already touched.
  void drawRow(int y, const uint8_t* lit, uint8_t edge) {
    const uint32_t touched = ground::touched(y * 2 / ground::TILE);
    uint8_t* was = glass[ground::buffer()][y];
    Word* dst = reinterpret_cast<Word*>(gfx565::fb + y * 2 * gfx565::W);
    for (int x = 0; x < SIDE; x += 4) {
      const bool all = touched >> (x * 2 / ground::TILE) & 1;
      if (!all && !litIn(x, y, lit) && *reinterpret_cast<const Word*>(&paint[y][x]) == *reinterpret_cast<const Word*>(was + x)) continue;
      for (int i = x; i < x + 4; ++i) {
        const uint8_t shade = shadeOf(i, y, lit, edge);
        if (shade == NONE || (!all && shade == was[i])) continue;
        was[i] = shade;
        dst[i] = dst[i + gfx565::W / 2] = look.colors[shade] * 0x10001u;
      }
    }
  }
  void draw(const uint8_t* lit, uint8_t edge) {
    ground::keep();
    eachRow([this, lit, edge](int y) { drawRow(y, lit, edge); });
  }
};

Earth::Earth() = default;
Earth::~Earth() = default;

bool Earth::open(const pt_services* svc, const Look& look, const Fine* fine) {
  map_.reset(new (std::nothrow) Map(svc, look, fine));
  zoom_ = 1;
  if (map_ && (!map_->turn || !map_->open || (fine && !(map_->closer && map_->closer->cells)))) map_.reset();
  return isOpen();
}
void Earth::close() { map_.reset(); }

void Earth::turn(float lon, float lat, float zoom) {
  lon_ = lon < -180 ? lon + 360 : lon > 180 ? lon - 360 : lon;
  float most = 90;
  if (map_->closer) {
    zoom = std::max(zoom, FINE_ZOOM);
    most = 84 - asinf(1 / zoom) / RAD;
  }
  lat_ = std::clamp(lat, -most, most);
  if (zoom != zoom_) map_->scale(zoom_ = zoom);
  map_->project(lon_, sinf(lat_ * RAD), cosf(lat_ * RAD));
}

Earth::Spot Earth::spot(const Geo& middle, float zoom, const Geo& place) {
  const float s = sinf(middle.lat * RAD), c = cosf(middle.lat * RAD), r = SIDE * zoom;
  const float dx = (place.lon - middle.lon) * RAD, cl = cosf(place.lat * RAD), sl = sinf(place.lat * RAD);
  return {int(240.5f + r * cl * sinf(dx)), int(240.5f - r * (c * sl - s * cl * cosf(dx))),
          s * sl + c * cl * cosf(dx) > 0};
}

Earth::Geo Earth::at(int x, int y) const {
  const float s = sinf(lat_ * RAD), c = cosf(lat_ * RAD);
  float dx = (x - 239.5f) / (SIDE * zoom_), dy = (239.5f - y) / (SIDE * zoom_);
  const float off = std::max(1.f, hypotf(dx, dy));
  dx /= off; dy /= off;
  const float z = sqrtf(std::max(0.f, 1 - dx * dx - dy * dy));
  const float lon = lon_ + atan2f(dx, z * c - dy * s) / RAD;
  return {lon < -180 ? lon + 360 : lon > 180 ? lon - 360 : lon, asinf(std::clamp(z * s + dy * c, -1.f, 1.f)) / RAD};
}

uint8_t Earth::pick(int x, int y) const { return map_->pick(x / 2, y / 2); }
int Earth::near(int x, int y, int px, Near* out, int max) const { return map_->near(x, y, px, out, max); }
void Earth::draw(const uint8_t* lit, uint8_t edge) const { map_->draw(lit, edge); }

namespace {
constexpr float FASTEST = 60, FAST = 30, SLOWING = 40;   // degrees a second; a second, every second
constexpr float TAU = 0.25f;                             // seconds
}  // namespace

bool Glide::fast() const { return hypotf(lon_, lat_) > FAST; }

void Glide::follow(int dx, int dy, uint32_t ms) {
  const float dt = std::clamp<uint32_t>(ms, 10, 100) * 0.001f;
  const float fresh = std::min(1.f, dt / 0.05f);   // the last 50 ms count: held still before it is let go, there is no flick
  lon_ += (-dx * PULL / dt - lon_) * fresh;
  lat_ += (dy * PULL / dt - lat_) * fresh;
  const float slower = std::min(1.f, FASTEST / std::max(1.f, hypotf(lon_, lat_)));
  lon_ *= slower; lat_ *= slower;
}

// v' = -v / TAU - SLOWING, solved, so it goes as far at any frame rate.
Earth::Geo Glide::step(uint32_t ms) {
  if (!moving()) return {0, 0};
  constexpr float DRAG = SLOWING * TAU;
  const float v = hypotf(lon_, lat_), dt = std::min<uint32_t>(ms, 100) * 0.001f;
  const float stands = TAU * logf(1 + v / DRAG), t = std::min(dt, stands);
  const float left = dt < stands ? (v + DRAG) * expf(-t / TAU) - DRAG : 0;
  const float way = ((v - left) * TAU - DRAG * t) / v;
  const Earth::Geo by = {lon_ * way, lat_ * way};
  lon_ *= left / v; lat_ *= left / v;
  return by;
}
}  // namespace earth
