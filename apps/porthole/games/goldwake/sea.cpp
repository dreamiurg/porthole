#include "sea.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include "art.h"
#include "fastmath.h"
#include "gfx565.h"
#include "palette.h"
#include "ui.h"

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // Scrolling water fills the panel every frame.
#endif

namespace goldwake {
namespace {
// Sea coordinates are panel pixels, north is up. Only the starting bay is magnified on the chart.
struct Point { int x, y; };
constexpr Point HOME[PlaceCount] = {
  {-122,-91}, {1600,-1280}, {1808,2144}, {2640,-608}, {2896,1584}, {-672,2272}, {-1872,-1200},
  {127,96}, {-2176,384}, {3200,432}, {89,-101}, {-882,269}, {-882,-91}, {-952,-1200},
  {-672,1232}, {2640,784}, {708,2144}, {-952,-800}, {-252,1232}, {2160,784}
};
constexpr Point REEFS[] = {
  {-1360,260}, {-960,770}, {-270,-640}, {450,-440}, {1030,-820}, {2040,-410}, {1740,450}, {1360,640},
  {560,150}, {0,880}, {260,1740}, {2270,1650}, {-1510,1340}, {3150,310}, {1460,2630}
};
constexpr int LANES[] = {272, 1280};
int current(int row) { return row == LANES[0] ? 1 : -1; }
int margin(int y) { return std::max({0, -256 - y, y - 1616}) * 58 / 100; }
int dist2(int x, int y) { return x*x + y*y; }
int dist2(const Voyage& v, Point p) { return dist2(p.x - int(v.x), p.y - int(v.y)); }
bool rival(int p) { return p >= Plum && p <= Shadow; }

int wave(int phase) {
  constexpr int8_t SINE[] = {0,3,6,9,12,15,18,20,23,25,27,28,30,31,31,32,32,32,31,31,30,28,27,25,23,20,18,15,12,9,6,3};
  return phase & 32 ? -SINE[phase & 31] : SINE[phase & 31];
}
Point position(int p, const uint32_t* patrol) {
  Point a = HOME[p];
  if (rival(p)) {
    int t = int(patrol[p - Plum] / 160) + 10 * (p - Plum + 2);
    a.x += wave(t)*5/3;
    a.y += wave(t*3/2 + 16)/2;
  }
  return a;
}
template <class Action>
void reefs(Action action) {
  int slope = -76;
  for (auto r : REEFS) {
    for (int k : {-1,0,1}) action(Point{r.x + k*106, r.y + k*slope});
    slope = -slope;
  }
}

// A marked harbor opens on approach. Unmarked ports and ships wait for a tap.
int encounter(const Voyage& v, int course, const uint32_t* patrol, float dx, float dy) {
  for (int p = Bay; p < PlaceCount; ++p) {
    if (!v.visible(p)) continue;
    bool newSite = p >= Wreck && p <= Temple && !(v.discoveries & (1 << (p - Wreck)));
    if (p != course && p < Shell1 && !(course == Nothing && (newSite || p == Bottle || p == Chest))) continue;
    Point a = position(p, patrol);
    int r = p == Bottle ? 44 : p >= Shell1 ? 64 : 102;
    if (dist2(v, a) < r*r && (a.x - v.x)*dx + (a.y - v.y)*dy >= 0) return p;
  }
  return Nothing;
}

float speed(const Voyage& v, bool reef, float vx) {
  float rate = reef ? 52 : v.sails ? 265 : 190;
  for (int y : LANES) if (std::abs(v.y - y) < 208 && current(y)*vx > .35f) rate *= 1.7f;
  return v.pearls == 7 ? rate * 1.25f : rate;
}
}  // namespace

void Sea::stop() {
  moving_ = steering_ = false;
  target_ = Nothing;
  last_ = 0;
}

bool Sea::nearby(const Voyage& v, int place) const {
  return dist2(v, HOME[place]) <= 210*210;
}

bool Sea::onReef(const Voyage& v) const {
  bool slow = false;
  reefs([&](Point p) { if (dist2(v, p) < 90*90) slow = true; });
  return slow;
}

int Sea::miles(const Voyage& v) const {
  if (course == Nothing) return -1;
  return int(std::ceil(fastmath::root(dist2(v, position(course, patrol_))) / 140));
}

void Sea::aim(const Voyage& v, const Input& in) {
  destX_ = v.x + 3*(in.x - 80);
  destY_ = v.y + 3*(in.y - 80);
  target_ = Nothing;
  moving_ = true;
  if (steering_) return;
  int best = 70*70;
  for (int p = Bay; p < PlaceCount; ++p) {
    if (!v.visible(p)) continue;
    Point a = position(p, patrol_);
    int d = dist2(a.x - int(destX_), a.y - int(destY_));
    int r = p >= Shell1 || p == Bottle ? 40 : rival(p) ? 52 : 70;
    if (d < best && d < r*r) { best = d; target_ = p; }
  }
}

int Sea::move(Voyage& v, float dt) {
  float x = destX_ - v.x, y = destY_ - v.y;
  int stopAt = 0;
  if (target_ != Nothing) {
    Point a = position(target_, patrol_);
    x = a.x - v.x; y = a.y - v.y;
    stopAt = target_ == Bottle || target_ >= Shell1 ? 44 : rival(target_) ? 100 : 118;
  } else {
    int place = encounter(v, course, patrol_, x, y);
    if (place != Nothing) return place;
  }
  float d = fastmath::root(x*x + y*y);
  if (d <= stopAt + 2) { moving_ = false; return target_; }
  float vx = x/d;
  if (std::abs(vx) > .1f) flip_ = vx < 0;
  float step = std::min(d - stopAt, speed(v, onReef(v), vx) * dt);
  float oldX = v.x, oldY = v.y;
  v.y = std::clamp(v.y + step*y/d, -1760.f, 2912.f);
  int coast = margin(int(v.y));
  v.x = std::clamp(v.x + step*vx, -2480.f + coast, 3600.f - coast);
  if (v.x == oldX && v.y == oldY && dt) moving_ = false;
  return Nothing;
}

void Sea::steer(const Voyage& v, const Input& in) {
  bool control = dist2(in.downX - ui::SIGN_CX, in.downY - ui::SIGN_CY) <= ui::SIGN_HIT_R*ui::SIGN_HIT_R ||
                 (in.downX >= 48 && in.downX < 112 && in.downY >= 122 && in.downY < 144);
  if (!control && in.down && (steering_ || in.heldMs > 240 || dist2(in.x - in.downX, in.y - in.downY) > 16)) {
    steering_ = true;
    aim(v, in);
  }
  if (in.released && steering_) stop();
  else if (in.tap && !control) aim(v, in);
}

int Sea::update(Voyage& v, const Input& in, uint32_t ms) {
  uint32_t dt = std::min<uint32_t>(ms - last_, 80);
  last_ = ms;
  for (int p = Plum; p <= Shadow; ++p)
    if (dist2(v, position(p, patrol_)) > 100*100) patrol_[p - Plum] += dt;
  if (in.pressed) { moving_ = false; target_ = Nothing; }
  steer(v, in);
  if (!moving_) return Nothing;
  v.started = 1;
  int place = move(v, dt * .001f);
  if (place != Nothing) { stop(); course = Nothing; }
  return place;
}

namespace {
// The water, weather and ships share the artwork's 240 x 240 grid.
constexpr auto rgb = rgb888_to_565;
constexpr auto INK = rgb(0x10112c), GOLD = rgb(0xffcd39), CREAM = rgb(0xfff5d3);
constexpr auto FOAM = rgb(0x94efe4), MINT = rgb(0x52dcce), RED = rgb(0xff6250);
constexpr auto BLUE = rgb(0x055887), CYAN = rgb(0x0ebac3);
void rect(int x, int y, int w, int h, uint16_t c) { gfx565::rect(2*x, 2*y, 2*w, 2*h, c); }
void oval(int x, int y, int w, int h, uint16_t c) {
  for (int i = -h; i <= h; ++i) {
    int r = int(fastmath::root(w*w*(h*h - i*i)) / h + .5f);
    rect(x-r, y+i, r*2+1, 1, c);
  }
}
void dot(int x, int y, int r, uint16_t c) { oval(x, y, r, r, c); }
void sparkle(int x, int y, int r) {
  rect(x-r, y, 2*r+1, 1, CREAM);
  rect(x, y-r, 1, 2*r+1, CREAM);
  rect(x-1, y-1, 3, 3, GOLD);
  rect(x, y, 1, 1, CREAM);
}
void chevron(int x, int y, int dir, int r) {
  for (int i = -r; i <= r; ++i) rect(x - dir*std::abs(i), y+i, 2, 1, FOAM);
}
Point screen(Point origin, Point p) { return {120 + p.x/2 - origin.x, 120 + p.y/2 - origin.y}; }

void water(Point origin) {
  constexpr uint16_t blues[] = {rgb(0x084877), BLUE, rgb(0x036897), rgb(0x0679a4),
                                rgb(0x0789b2), rgb(0x079ebc), rgb(0x11b3c4)};
  // Cache the horizontal ripples, composing each pair of rows before writing to PSRAM.
  int8_t ripples[240];
  for (int x = 0; x < 240; ++x) ripples[x] = wave(x + origin.x) / 4;
  uint16_t row[gfx565::W];
  for (int y = 0; y < 240; ++y) {
    int v = y + origin.y, shift = wave(v)/2;
    for (int x = 0; x < 240; ++x) {
      int a = wave((x + origin.x + shift)/2) + wave(v + ripples[x]) + wave(4*v + ripples[x])/2;
      row[2*x] = row[2*x+1] = blues[(80+a)/25];
    }
    auto* out = gfx565::fb + y*2*gfx565::W;
    std::memcpy(out, row, sizeof row);
    std::memcpy(out + gfx565::W, row, sizeof row);
  }
}
void shore(Point origin) {
  if (origin.x > -650 && origin.x < 1270 && origin.y > -752 && origin.y < 1328) return;
  constexpr uint16_t bank[] = {CYAN, MINT, CREAM, rgb(0xf5c76d), rgb(0x2b7258), rgb(0x5fa742), rgb(0x9cbd48)};
  for (int y = 0; y < 240; y += 2) {
    int v = y + origin.y - 120, inset = margin(2*v)/2;
    int edge = std::max(-880 - v, v - 1456);
    for (int x = 0; x < 240; x += 2) {
      int u = x + origin.x - 120;
      int d = std::max({edge, inset - 1240 - u, u - 1800 + inset});
      if (d < -6) continue;
      d += wave(2*u + v)/8 + wave(4*v)/16;
      if (d >= 0) rect(x,y,2,2,bank[std::min(d / 7, 6)]);
    }
  }
}
void waves(Point origin, int t) {
  for (int i = 0; i < 300; ++i) {
    int x = (i*137 - origin.x + wave(i+t)/16) & 255, y = (i*i*13 + i*31 - origin.y) & 255;
    int f = wave(i*7 + t);
    rect(x, y, 4 + f/10, 1, f > 30 ? FOAM : rgb(0x179ec1));
    if (f > 28) rect(x+3, y-1, 3, 1, CREAM);
  }
  for (int lane : LANES) {
    int y = 120 + lane/2 - origin.y, dir = current(lane);
    if (y < -40 || y > 280) continue;
    for (int i = 0; i < 8; ++i)
      for (int j : {-1,0,1}) {
        int x = ((i*32 - origin.x + t*dir + j*6 + 8) & 255) - 8;
        int b = y + j*30 + wave(i*7 + t/3)/8;
        chevron(x, b, dir, 4);
        chevron(x+dir*6, b, dir, 4);
      }
  }
}
void markers(Point origin, int t) {
  reefs([&](Point p) {
    auto [x, y] = screen(origin, p);
    if (dist2(x-120, y-120) > 155*155) return;
    oval(x, y+8, 40, 24, CYAN);
    oval(x, y+8, 35, 19, MINT);
    art::sprite(21, 2*x, 2*y, 108);
  });
  constexpr int starts[] = {Bay, Falls, Dock, Mill, Skull};
  for (int p = Wreck; p <= Temple; ++p) {
    Point start = HOME[starts[p - Wreck]];
    int dx = HOME[p].x - start.x, dy = HOME[p].y - start.y;
    int n = (std::abs(dx) + std::abs(dy) + 75)/150;
    for (int i = 1; i < n; ++i) {
      auto [x, y] = screen(origin, {start.x + dx*i/n, start.y + dy*i/n});
      if (dist2(x-120, y-120) > 134*134) continue;
      y += wave(t + i*10)/16;
      oval(x, y+5, 10, 3, FOAM);
      dot(x, y, 7, INK);
      dot(x, y, 5, GOLD);
      rect(x-5, y-1, 11, 2, RED);
      sparkle(x, y-6, 3);
    }
  }
}

void object(int p, int x, int y, int t) {
  if (rival(p)) {
    oval(x, y+18, 23, 3, MINT);
    art::sprite(5, x*2, (y+wave(t)/24)*2, 96);
  } else if (p == Bottle) {
    art::sprite(6, x*2, (y+wave(t)/16)*2, 60);
    sparkle(x+12, y-12, 4+wave(2*t)/16);
  } else if (p >= Shell1) {
    dot(x, y, 13, INK);
    dot(x, y, 12, GOLD);
    dot(x, y, 11, rgb(0xc593e2));
    dot(x-1, y-1, 10, rgb(0xffe6ff));
    sparkle(x+7, y-8, 4+wave(2*t)/16);
  } else if (p >= Wreck) {
    art::sprite(PICS[p], x*2, y*2, 168);
  } else {
    oval(x, y+14, 45, 21, rgb(0x078bb2));
    oval(x, y+15, 41, 18, CYAN);
    oval(x, y+15, 36, 16, MINT);
    for (int i = 0; i < 32; ++i) {
      int a = i*2 + t/18;
      rect(x + 41*wave(a)/32, y + 15 + 18*wave(a+16)/32, 2, 1, i%4 ? MINT : CREAM);
    }
    art::sprite(PICS[p], x*2, y*2, 144);
  }
}
void wake(const Voyage& v, float x, float y, int t) {
  float inv = fastmath::invSqrt(x*x + y*y);
  float dx = x*inv, dy = y*inv;
  for (int s : {-1,1}) {
    for (int i = 0; i < 12; ++i) {
      int r = i*6 + t%6, gap = s*(9+r/6);
      int u = 119 - int(dx*r + dy*gap), w = 136 - int(dy*r - dx*gap);
      rect(u, w, 5-i/4, 2, v.pearls == 7 ? GOLD : i < 5 ? CREAM : MINT);
      rect(u + wave(r)/8, w+3, 2, 1, FOAM);
    }
  }
}
void flagship(const Voyage& v, bool flip, int t) {
  int bob = wave(t)/16, stern = flip ? 150 : 90;
  oval(120, 139+bob, 24, 4, BLUE);
  oval(120, 138+bob, 22, 2, FOAM);
  for (int i = 0; i < 18; ++i) rect(96 + i*8/3, 138+bob + wave(10*i + 2*t)/16, 3, 1, CREAM);
  if (v.turtle) art::sprite(12, stern*2, 214-2*bob, 58, flip);
  if (v.spark) art::sprite(13, stern*2, 268-2*bob, 54, flip);
  art::sprite(v.sails ? 4 : 3, 240, 240+2*bob, v.sails ? 120 : 104, flip);
  if (v.discoveries == 31) {
    rect(130, 97+bob, 12, 6, INK);
    rect(131, 98+bob, 10, 4, GOLD);
    for (int x : {131,135,139}) rect(x, 95+bob, 2, 4, GOLD);
  }
  if (v.club) sparkle(118, 94+bob, 6);
}
unsigned objectives(const Voyage& v) {
  Job jobs[6];
  int n = v.jobs(jobs);
  unsigned mask = 0;
  for (int i = 0; i < n; ++i)
    if (jobs[i].to != Nothing) mask |= 1u << jobs[i].to;
  return mask;
}
}  // namespace

void Sea::draw(const Voyage& v, uint32_t ms) const {
  int t = int((ms / 34) % 65536);
  Point origin{int(v.x)/2, int(v.y)/2};
  water(origin);
  waves(origin, t);
  shore(origin);
  markers(origin, t);
  if (moving_) {
    float dx = destX_ - v.x, dy = destY_ - v.y;
    wake(v, dx, dy, t);
    if (target_ == Nothing && !steering_) sparkle(120 + int(dx/2), 120 + int(dy/2), 4);
  }
  unsigned goals = objectives(v);
  for (int p = Bay; p < PlaceCount; ++p) {
    if (!v.visible(p)) continue;
    auto [x,y] = screen(origin, position(p, patrol_));
    if (dist2(x-120,y-120) > 165*165) continue;
    object(p, x, y, t);
    bool fresh = p >= Wreck && p <= Temple && !(v.discoveries & (1 << (p - Wreck)));
    if (fresh || p == target_ || p == course || (goals & (1u << p))) sparkle(x, y-33+wave(t)/16, 6);
  }
  flagship(v, flip_, t);
  compass(v);
}

namespace {
// Keep badges off both buttons. When two courses overlap only the badges move, never the arrows.
constexpr Point SLOTS[] = {{-54,-78},{-81,-48},{-94,-9},{-89,31},{-68,65},
                           {54,-78},{81,-48},{94,-9},{89,31},{68,65}};
Point slot(unsigned& occupied, int dx, int dy) {
  int best = -1, score = 0;
  for (int i = 0; i < 10; ++i) {
    if (occupied & (1u << i)) continue;
    int value = dx*SLOTS[i].x + dy*SLOTS[i].y;
    if (best < 0 || value > score) { best = i; score = value; }
  }
  occupied |= 1u << best;
  return {120 + SLOTS[best].x, 120 + SLOTS[best].y};
}
void bearing(Point pos, Point dir, int p, bool marked, bool reef) {
  auto [x, y] = pos;
  dot(x, y, 18, INK);
  dot(x, y, 16, marked ? GOLD : RED);
  dot(x, y, 14, BLUE);
  art::sprite(PICS[p], x*2, y*2, 54);
  float inv = fastmath::invSqrt(dist2(dir.x, dir.y));
  float u = dir.x*inv, v = dir.y*inv;
  for (int pass = 0; pass < 2; ++pass)
    for (int a = -6; a <= 6; ++a) {
      int r = 21 - std::abs(a), h = 2 - pass;
      rect(x + int(u*r-v*a) - h, y + int(v*r+u*a) - h, 2*h+1, 2*h+1, pass ? CREAM : INK);
    }
  if (!marked || reef) return;
  sparkle(x-11, y-12, 4);
  for (int r : {38,45,52}) {
    dot(120+int(u*r), 120+int(v*r), 3, INK);
    dot(120+int(u*r), 120+int(v*r), 2, GOLD);
  }
}

// Logical tap centres, slightly spread to leave a full finger's width for each island.
constexpr Point PINS[] = {
  {58,53}, {97,42}, {102,108}, {123,52}, {128,102}, {54,108}, {32,45}, {86,79}, {23,78}, {135,78}
};
Point project(int x, int y) {
  float r = fastmath::root(dist2(x,y));
  float scale = r <= 168 ? 2.4f : r >= 1760 ? 16 : r / (70 + (r-168)/39.8f);
  return {int(205 + x/scale)/2, std::min(178, int(196 + y/scale)/2)};
}
void coast(int pad, uint16_t color) {
  auto island = [&](int x, int y, int r) {
    if (r + pad > 0) dot(x, y, r+pad, color);
  };
  for (int y = 60; y < 205; y += 6)
    island(std::max(10, y - 130) + wave(y)/6, y, 15 + wave(y/2)/10);
  for (int x = 70; x < 240; x += 8) island(x, 212 + wave(x)/5, 23 + wave(x/2)/8);
  for (int x = 58; x < 126; x += 3) island(x, 63 + wave(x-7)/4 + (x-90)/6, 5+wave(x+4)/11);
  for (int x = 132; x < 188; x += 4) island(x, 73 + wave(x)/10, 5+wave(x/2)/10);
  for (int j = 0; j < 9; ++j) island(194 + wave(j*4)*3/5, 85 + 9*j, 3);
  island(97, 87, 3);
  island(103, 87, 3);
}
void basin() {
  gfx565::clear(rgb(0x107b96));
  for (int i = 0; i < 240; i += 18) {
    rect(i, 0, 1, 240, rgb(0x188aa0));
    rect(0, i, 240, 1, rgb(0x188aa0));
  }
  for (int i = 0; i < 170; ++i) {
    int x = (i*71)%240, y = (i*i*23)%239;
    rect(x, y, 5, 1, rgb(0x3eafba));
    rect(x+5, y-1, 2, 1, rgb(0x3eafba));
  }
  coast(3, CYAN);
  coast(1, rgb(0xffe39b));
  coast(0, rgb(0x326d4d));
  coast(-2, rgb(0x5fa742));
  coast(-4, rgb(0x9abe42));
}
void chartFeatures(const Voyage& v) {
  for (int lane : LANES)
    for (int i = 0; i < 10; ++i) {
      auto [x, y] = project(-2032 + i*576, lane);
      chevron(x, y, current(lane), 2);
    }
  reefs([](Point p) {
    auto [x, y] = project(p.x, p.y);
    dot(x,y,2,INK);
    dot(x,y,1,RED);
  });
  for (int p = Wreck; p <= Temple; ++p) {
    if (!(v.discoveries & (1 << (p-Wreck)))) continue;
    auto [x, y] = project(HOME[p].x, HOME[p].y);
    art::sprite(PICS[p], x*2, y*2, 40);
  }
}
}  // namespace

void Sea::compass(const Voyage& v) const {
  unsigned occupied = 0, goals = objectives(v);
  auto show = [&](int p) {
    Point a = position(p, patrol_);
    int x = a.x - int(v.x), y = a.y - int(v.y);
    if (!x && !y) return;
    bearing(slot(occupied, x, y), {x,y}, p, p == course, onReef(v));
  };
  if (course != Nothing) show(course);
  for (int p = Bay; p <= Shadow; ++p)
    if (p != course && (goals & (1u << p))) show(p);
}

bool Sea::mapTap(const Voyage& v, const Input& in) {
  for (int p = Bay; p <= Shadow; ++p) {
    auto [x,y] = PINS[p];
    if (v.visible(p) && ui::clicked(in, {x-12,y-11,24,22})) {
      stop();
      course = p;
      return true;
    }
  }
  return false;
}

void Sea::drawMap(const Voyage& v) const {
  basin();
  chartFeatures(v);
  unsigned goals = objectives(v);
  for (int p = Bay; p <= Shadow; ++p) {
    if (!v.visible(p)) continue;
    int x = PINS[p].x*3/2, y = PINS[p].y*3/2;
    art::sprite(PICS[p], x*2, y*2, rival(p) ? 56 : 70);
    if (goals & (1u << p))
      for (int k : {0,1}) for (int i = -5; i <= 5; ++i) for (int s : {-1,1})
        rect(x-10+i+k, y-7+s*i+k, 4-2*k, 4-2*k, k ? RED : INK);
  }
  auto [x,y] = project(int(v.x), int(v.y));
  dot(x, y, 6, INK);
  dot(x, y, 5, CREAM);
  dot(x, y, 3, rgb(0xf83337));
}
}  // namespace goldwake
