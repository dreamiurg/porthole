#include "trial.h"
#include "art.h"

namespace dawn {
namespace {
using namespace art;
constexpr int GEM_Y = 49, TILES_Y = 80, HOME_Y = 110;
constexpr int lane(int seat) { return seat ? 112 : 48; }
constexpr int tileX(int seat, bool star) { return lane(seat) + (star ? 16 : -16); }

bool on(Point p, int x, int y) {
  return fabsf(p.x - x) <= 12 && fabsf(p.y - y) <= 12;
}

void move(Run& r, int seat) {
  r.p[seat].x = r.slide(seat, false, lane(seat) - 20, lane(seat) + 20);
  r.p[seat].y = r.slide(seat, true, GEM_Y, HOME_Y);
}

// The first footprint fixes the whole route. The second twin walks it backwards.
void record(Run& r, int seat) {
  auto& t = r.t;
  const int other = 1 - seat;
  r.p[other].x = r.slide(other, false, tileX(other, false), tileX(other, true));
  move(r, seat);
  Point& p = r.p[seat];
  if (!t.step) {
    for (int star : {0, 1}) if (on(p, tileX(seat, star), TILES_Y)) {
      t.choice = star;
      t.step = 1;
    }
  } else if (t.step == 1) {
    if (on(p, tileX(seat, !t.choice), TILES_Y)) t.step = 2;
  } else if (on(p, lane(seat), GEM_Y)) {
    p = {(float)lane(seat), GEM_Y};
    ++t.stage;
  }
}

constexpr int LEG = 400, REST = 100;

void pin(Run& r, int seat) {
  auto& t = r.t;
  const int other = 1 - seat;
  Point& p = r.p[other];
  const bool star = t.choice != seat;
  const int x = tileX(other, star);
  if (fabsf(p.x - x) > 12)
    p.x = r.slide(other, false, tileX(other, false), tileX(other, true));
  t.hold = (t.hold + r.dt) % (6 * LEG);
  if (fabsf(p.x - x) > 12) return;
  p.x = x;
  // Park the catcher, then let the ghost finish its trip and hop back onto the mark.
  if (t.hold < 5 * LEG || t.hold > 5 * LEG + REST) return;
  if (star) t.flags |= 1 << seat;
  ++t.stage;
  t.step = 0;
}

bool home(Run& r, int seat) {
  Point& p = r.p[seat];
  if (!on(p, lane(seat), HOME_Y)) move(r, seat);
  if (!on(p, lane(seat), HOME_Y)) return false;
  p = {(float)lane(seat), HOME_Y};
  return true;
}

constexpr Tile<13, 13> starTile(
  "......Y......"
  ".....WYY....."
  ".....WYY....."
  "....WYYYY...."
  "WWWWYYYYYYYYG"
  ".WYYYYYYYYYG."
  "..YYYYYYYYG.."
  "...YYYYYYG..."
  "...YYYYYYG..."
  "..YYYGGYYYG.."
  "..YYG..GYYG.."
  "..YG.....YG.."
  "..G.......G..");

constexpr Tile<13, 13> leafTile(
  "..........LLL"
  "......LLLLLag"
  "....LLLLaamla"
  "...LLLaaamlla"
  "..LLLaaamllla"
  ".LLLaaamllllm"
  ".Laaaamlllllm"
  ".Laaamlllllm."
  ".Laamlllllm.."
  ".aamllllmm..."
  "..mllllm....."
  ".mm.........."
  "mm...........");

constexpr Tile<15, 13> wisp(
  "....wwwwwww...."
  "...wWWWWWWww..."
  "..wWWWWWWWWwI.."
  "..wWW##WW##wI.."
  "..wWW##WW##wI.."
  "..wNNWWWWWWNI.."
  ".wwWWW####WwII."
  "wWWWwwwrrwwwIwI"
  "wwIwwwwrnwwIII."
  "...IwwwwwwII..."
  "...IwwIwwIwwI.."
  "..IwwI.II.IwwI."
  "..II.......II..");

}  // namespace

void ghost(int seat, int x, int y, int beat) {
  y -= (beat / 260 + seat) % 2;
  gfx::blit(wisp.sprite(), x - 7, y - 5);
  if (seat) {
    gfx::roundRect(x - 6, y - 9, 12, 5, WATER);
    gfx::hline(x - 8, y - 5, 15, FOAM);
    gfx::rect(x - 4, y - 9, 4, 4, SUN);
  } else {
    for (int dx : {-5, 5}) for (int i = 0; i < 5; ++i)
      gfx::hline(x + dx - i / 2, y - 9 + i, i + 1, i < 2 ? PEACH : FOAM);
  }
}

namespace {
void footprints(const Trial& t, int seat) {
  if (!t.step) return;
  const int x = lane(seat), dx = t.choice ? 1 : -1;
  for (int i = 0; i < 4; ++i) {
    int offset = dx * (3 * i + 4 * (i % 2));
    gfx::roundRect(x + offset - 2, 108 - i * 5, 4, 3, WATER);
    if (t.step == 2) gfx::roundRect(x - offset - 2, 51 + i * 5, 4, 3, WATER);
  }
  if (t.step == 2) {
    gfx::roundRect(x - 4, 76, 4, 3, WATER);
    gfx::roundRect(x + 1, 81, 4, 3, WATER);
  }
}

void replay(const View& v, int seat) {
  const int x = lane(seat);
  const bool star = v.t.choice != seat;
  const int xs[] = {x, tileX(seat, star), tileX(seat, !star), x};
  const int ys[] = {seat ? GEM_Y : HOME_Y, TILES_Y, TILES_Y, seat ? HOME_Y : GEM_Y};
  const int t = 3 * LEG - abs(v.t.hold % (6 * LEG) - 3 * LEG);
  const int i = std::min(t / LEG, 2);
  const int dt = std::min(t - i * LEG, LEG - REST);
  ghost(seat ^ v.t.reversed, xs[i] + (xs[i + 1] - xs[i]) * dt / (LEG - REST),
        ys[i] + (ys[i + 1] - ys[i]) * dt / (LEG - REST), v.beat);
}

void cave() {
  gfx::clear(INK);
  for (int x : {48, 112}) {
    for (int y : {59, 100}) {
      gfx::circle(x, y, 31, INDIGO);
      gfx::circle(x, y, 28, SLATE);
      gfx::circle(x, y + 3, 27, INDIGO);
    }
    gfx::roundRect(x - 30, 53, 61, 59, INDIGO);
    gfx::roundRect(x - 23, 42, 47, 79, INDIGO);
    for (int y : {56, 69, 94, 106}) {
      gfx::hline(x - 24, y, 5, SLATE);
      gfx::hline(x + 19, y + 2, 4, SLATE);
    }
  }
  for (int x : {11, 22, 138, 149}) {
    const int y = x % 2 ? 83 : 45;
    for (int i = 0; i < 6; ++i) {
      gfx::rect(x - i, y - 10 + i * 2, i + 1, 21 - 4 * i, SHADE);
      gfx::rect(x, y - 10 + i * 2, i + 1, 21 - 4 * i, SLATE);
    }
    gfx::rect(x - 2, y - 4, 2, 5, WATER);
    gfx::hline(x - 2, y - 5, 3, FOAM);
  }
  for (int x : {13, 25, 40, 63, 96, 117, 133, 147}) {
    for (int i = 0; i < 9; ++i) {
      const int y = 18 + x % 13 - i * 2;
      gfx::rect(x - i, y, i + 1, 2, SLATE);
      gfx::rect(x + 1, y, i, 2, INDIGO);
      gfx::rect(x - i, 164 - y, i + 1, 2, INDIGO);
    }
  }
}

void plate(int x, int y, bool lit) {
  gfx::circle(x, y + 2, 11, INK);
  gfx::circle(x, y, 11, lit ? SUN : ASH);
  gfx::circle(x, y, 9, lit ? FIR : INK);
}

void symbol(int x, int y, bool star) {
  gfx::blit(star ? starTile.sprite() : leafTile.sprite(), x - 6, y - 6);
}

const char* trail(const View& v, int seat) {
  const auto& t = v.t;
  for (int star : {0, 1}) {
    const int x = tileX(seat, star);
    const bool hit = t.step == 2 || (t.step && t.choice == star);
    plate(x, TILES_Y, hit);
    symbol(x, TILES_Y, star);
    if (!hit && v.me == seat) targetRing(x, TILES_Y, v.beat);
    const int tx = tileX(1 - seat, star), y = seat ? GEM_Y : HOME_Y;
    plate(tx, y, false);
    symbol(tx, y, star);
    if (v.me != seat) targetRing(tx, y, v.beat);
  }
  const int x = lane(seat);
  plate(x, GEM_Y, t.step == 2);
  art::token(3, x, GEM_Y);
  if (v.me != seat) return seat ? "Pick last tile" : "Pick 1st tile";
  if (t.step < 2) return t.step ? "Other tile" : "Walk both tiles";
  targetRing(x, GEM_Y, v.beat);
  return "To the gem";
}

const char* catchHint(const View& v, int seat) {
  const bool star = v.t.choice != seat;
  const int other = 1 - seat, y = seat ? GEM_Y : HOME_Y;
  const int x = tileX(other, star);
  for (int i : {0, 1}) {
    const int tx = tileX(other, i);
    plate(tx, y, false);
    symbol(tx, y, i);
    if (v.me == other) targetRing(tx, y, v.beat);
    plate(tileX(seat, i), TILES_Y, false);
    symbol(tileX(seat, i), TILES_Y, i);
  }
  replay(v, seat);
  if (on(v.p[other], x, y)) return "Here it comes!";
  if (v.me != seat) {
    return (seat ^ v.t.reversed) ? "Ask Mole which" : "Ask Fox which";
  }
  const int bubble = seat ? 88 : 72;
  gfx::roundRect(bubble - 10, 39, 21, 21, MILK);
  gfx::circle(bubble, 49, 9, INK);
  gfx::circle(seat ? 101 : 59, 53, 2, MILK);
  symbol(bubble, 49, star);
  return star ? "Say star!" : "Say leaf!";
}

const char* fourPlates(const View& v) {
  bool both = true;
  for (int i : {0, 1}) {
    const int x = lane(i);
    const bool there = on(v.p[i], x, HOME_Y);
    plate(x, HOME_Y, there);
    if (!there && i == v.me) targetRing(x, HOME_Y, v.beat);
    if (!there) both = false;
  }
  if (both) return "Four of us!";
  return on(v.p[v.me], lane(v.me), HOME_Y) ? "On my spot!" : "Stand on yours";
}
}  // namespace

bool twins(Run& r) {
  auto& t = r.t;
  if (!t.stage) {
    for (int i : {0, 1}) r.p[i] = {(float)lane(i), HOME_Y};
    t.stage = 1;
  } else if (t.stage == 5) {
    const bool fox = home(r, 0);
    return home(r, 1) && fox;
  } else if (t.stage % 2) {
    record(r, t.stage == 3);
  } else {
    pin(r, t.stage == 4);
  }
  return false;
}

const char* drawTwins(const View& v) {
  cave();
  const int stage = v.t.stage;
  const int seat = stage >= 3;
  const int caught = stage >= 5 ? 2 : seat;
  for (int i = 0; i < caught; ++i) {
    const int x = tileX(i, v.t.flags & (1 << i));
    plate(x, TILES_Y, true);
    ghost(i ^ v.t.reversed, x, TILES_Y, v.beat);
  }
  const char* hint;
  if (stage < 5) footprints(v.t, seat);
  if (stage >= 5) hint = fourPlates(v);
  else if (stage == 2 || stage == 4) hint = catchHint(v, seat);
  else hint = trail(v, seat);
  traveler(v, 0);
  traveler(v, 1);
  steps(caught, 2);
  return hint;
}
}  // namespace dawn
