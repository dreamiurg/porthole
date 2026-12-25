#include <algorithm>
#include <initializer_list>
#include <stdlib.h>
#include <string.h>
#include "art.h"
#include "mine.h"
#include "trial.h"

// The hill cut open: grass on top, the tunnel below. Each player gets light only where their own animal stands.
namespace dawn {
namespace {
using namespace gfx;
using namespace art;

constexpr int GRASS_Y = 56, ROOF = 71, FLOOR = 115;
constexpr Tile<25, 19> BADGER(
  "....###...........###...."
  "...#uvu###########uvu#..."
  "...#uu#WuuuWWWuuuW#uu#..."
  "....##WWuuuWWWuuuWW##...."
  "....#WWWuuuWWWuuuWWW#...."
  "....#WWuuuuWWWuuuuWW#...."
  "....#WWu##uWWWu##uWW#...."
  "....#WWu#WuWWWu#WuWW#...."
  "....#WWu##uWWWu##uWW#...."
  "....#WWWuuWWWWWuuWWW#...."
  ".....#WWWuWWWWWuWWW#....."
  ".....#WWWWW###WWWWW#....."
  "......#WWWWW#WWWWW#......"
  "....###vWWWWWWWWWv###...."
  "...#uuu##vvvvvvv##uuu#..."
  "..#uuuuuu#######uuuuuu#.."
  "..#uuuuuuuuuuuuuuuuuuu#.."
  "..#WvuuuuuuuuuuuuuuuvW#.."
  "...###################...");
}  // namespace

// The head alone, or all of him.
void badger(int x, int foot, bool whole) {
  const auto all = BADGER.sprite();
  blit({all.w, uint8_t(whole ? all.h : 13), all.px}, x - 12, foot - (whole ? all.h : 13));
}

namespace {
void hillside(bool lit) {
  gfx::clear(lit ? FOAM : SHADE);
  for (int i = 0; i < 9; ++i) {
    const int y = 47 - i * 11 % 21;
    circle(i * 20, y + 9, 19, lit ? LEAF : FIR);
    if (lit) circle(i * 20 - 4, y + 6, 15, LIME);
  }
  rect(0, GRASS_Y, W, H - GRASS_Y, BARK);
  rect(0, GRASS_Y, W, 8, IVY);
  rect(0, GRASS_Y, W, 4, lit ? GRASS : FIR);
  if (lit) for (int x = 2; x < W; x += 7) rect(x, GRASS_Y - 2 + x % 3, 3, 4, LIGHT);
  for (int x = 4; x < W; x += 13) hline(x, FLOOR + 6 + x % 5, 5, WOOD);
}

void tunnel(bool lit) {
  rect(0, ROOF, W, FLOOR - ROOF, lit ? INDIGO : INK);
  hline(0, FLOOR, W, lit ? OAK : WOOD);
  if (!lit) return;
  for (int x = 3; x < W; x += 11) roundRect(x, ROOF - 2, 8, 4 + x % 4, BARK);
  for (int x : {14, 78, 138}) { rect(x, FLOOR - 9, 1, 3, MOLE); hline(x + 4, FLOOR - 5, 4, MOLE); }
}

void rocks(int x, int size) {
  if (size <= 0) return;
  struct Rock { int8_t x, y, r; };
  constexpr Rock pile[] = {{0, 32, 7}, {-5, 22, 8}, {6, 20, 8}, {-7, 8, 8}, {7, 8, 9}, {0, 9, 8}};
  for (int i = size > 1 ? 0 : 3; i < 6; ++i) {
    const auto& p = pile[i];
    circle(x + p.x, FLOOR - p.y, p.r + 1, INK);
    circle(x + p.x, FLOOR - p.y, p.r, SLATE);
    circle(x + p.x - 1, FLOOR - p.y - 2, p.r - 3, ASH);
    hline(x + p.x - 3, FLOOR - p.y - 4, 3, QUARTZ);
  }
}

// A stack of blocks, as high as the rungs in the gap, so both players can count.
void post(int x, int foot, int size, bool ready = true) {
  for (int y = foot - size; y < foot; y += BLOCK) {
    roundRect(x - 6, y, 13, BLOCK, BARK);
    rect(x - 5, y + 1, 11, BLOCK - 2, ready ? OAK : WOOD);
    hline(x - 5, y + 1, 11, ready ? PATH : RUSSET);
    for (int d : {-3, 3}) rect(x + d, y + 4, 1, BLOCK - 7, RUSSET);
  }
}

int gap(const Mine& m) { return needed(m) * BLOCK; }

// The gap under a sagging roof, marked off in blocks: that many are missing. They light up one by one, from the floor, in white: yellow here means "tap me".
void rungs(const Mine& m, int beat) {
  const int x = SPAN[m.pile].hole, lit = beat / 450 % (needed(m) + 2);
  for (int i = 0; i < needed(m); ++i) {
    const int y = FLOOR - (i + 1) * BLOCK;
    rect(x - 9, y, 19, BLOCK, i < lit ? MILK : ASH);
    rect(x - 7, y + 2, 15, BLOCK - 3, INK);
  }
}

// Earth hanging down to where a post of the right length would hold it.
void sag(int x, int bottom) {
  const int depth = bottom - ROOF;
  for (int j = 0; j < depth; ++j) {
    const int half = 19 - j * j * 9 / std::max(1, depth * depth);
    hline(x - half, ROOF + j, half * 2 + 1, BARK);
    if (j % 5 == 2) for (int i = x - half + 4 + j % 7; i < x + half - 4; i += 11) hline(i, ROOF + j, 4, WOOD);
  }
  hline(x - 10, bottom - 1, 21, OAK);
  if (depth > 10) for (int d : {-7, 6}) line(x + d, ROOF, x + d / 2, bottom - 4, INK);
}

void dust(int x, int bottom, int beat) {
  for (int i = 0; i < 7; ++i) {
    const int y = bottom + (beat / 22 + i * 13) % std::max(1, FLOOR - bottom);
    rect(x + (i % 2 ? 11 : -13) + i % 3, y, 2, 2, i % 2 ? OAK : PATH);  // beside the gap, never over it
  }
}

// How low the roof hangs just now, or the flat roof.
int roofline(const Mine& m) {
  if (m.act == Mine::DIG) return ROOF;
  const int low = FLOOR - gap(m);
  if (m.act != Mine::SAGGING) return low;
  return m.ms < SAG_MS ? ROOF : ROOF + (low - ROOF) * std::min<int>(500, m.ms - SAG_MS) / 500;
}

// Where the foot of a dropped post is: on the floor, or stuck in the hole when it is too long for the gap.
int foot(const Mine& m) {
  const int size = m.post * BLOCK, from = GRASS_Y + 2;
  const int to = m.post > needed(m) ? GRASS_Y - 12 + size : FLOOR;
  if (m.ms < FALL_MS) return from + (to - from) * int(m.ms) / FALL_MS;
  const int back = int(m.ms) - 1900;  // a wrong one goes back up
  return m.post == needed(m) || back < 0 ? to : to - (to - from) * std::min(back, 500) / 500;
}

bool falling(const Mine& m) { return m.act == Mine::DROP || m.act == Mine::HELD; }

void held(int x, Post p) { sag(x, FLOOR - p * BLOCK); post(x, FLOOR, p * BLOCK); }

// The posts that hold the roof behind the digger.
void behind(const Mine& m, int piles) {
  for (int p = 1; p <= piles; ++p) held(SPAN[p].hole, needed(m, p));
}

// What is left of the pile being dug: 2 whole, 1 half, 0 gone.
int left(const Mine& m) {
  if (m.act == Mine::DIG) return 2;
  if (m.act == Mine::SAGGING) return m.ms > SAG_MS / 2 ? 1 : 2;
  return m.act == Mine::HELD && m.ms > 1100 ? 0 : 1;
}

bool holding(const Mine& m) {
  return m.act == Mine::HELD || (m.act == Mine::DROP && m.post == needed(m) && m.ms > FALL_MS);
}

void weakSpot(const Mine& m, int beat) {
  const int low = roofline(m), x = SPAN[m.pile].hole;
  if (low == ROOF) return;
  sag(x, low);
  if (falling(m)) post(x, m.act == Mine::HELD ? FLOOR : foot(m), m.post * BLOCK);
  if (!holding(m)) dust(x, low, beat);
}

void digging(const Mine& m, int beat) {
  behind(m, m.pile - 1);
  for (int p = m.pile + 1; p <= PILES; ++p) rocks(SPAN[p].rocks, 2);
  if (m.act == Mine::HOLE || m.act == Mine::DROP) rungs(m, beat);
  const int size = left(m);
  rocks(SPAN[m.pile].rocks + (size < 2 ? 6 : 0), size);
  blit(BADGER.sprite(), 123, FLOOR - 19 - beat / 500 % 2);
  weakSpot(m, beat);
}

void hole(int x) {
  roundRect(x - 11, GRASS_Y - 3, 23, 5, OAK);
  roundRect(x - 8, GRASS_Y - 1, 17, 17, INK);
  for (int d : {-10, 9}) circle(x + d, GRASS_Y - 1, 3, EARTH);
}

void stack(const Mine& m, int beat) {
  const bool offered = m.act == Mine::HOLE && !m.post, taken = m.carried || falling(m);
  for (Post p : {SHORT, MIDDLE, TALL}) {
    const int at = lying(m, p), size = p * BLOCK;
    if (!at || (taken && p == m.post)) continue;
    if (offered) roundRect(at - 8, GRASS_Y - 2 - size - beat / 260 % 2, 17, size + 6, SUN);
    post(at, GRASS_Y + 1, size, m.act == Mine::HOLE || falling(m));  // dull until there is a hole for them
  }
}

bool opened(const Mine& m) {
  return m.act == Mine::HOLE || m.act == Mine::DROP || (m.act == Mine::SAGGING && m.ms > SAG_MS + 300);
}

void meadow(const Mine& m, int beat) {
  const int x = SPAN[m.pile].hole;
  if (holding(m)) held(x, m.post);  // whoever dropped it sees where it went
  if (opened(m)) hole(x);
  for (int p = 1; p < m.pile + (m.act == Mine::HELD); ++p) roundRect(SPAN[p].hole - 9, GRASS_Y - 2, 19, 4, EARTH);
  stack(m, beat);
  if (m.act != Mine::DROP) return;
  // Only what is still above the ground can be seen from up here.
  const int size = m.post * BLOCK, low = foot(m), shown = GRASS_Y + 8 - (low - size);
  if (shown > 0) post(x, std::min(low, GRASS_Y + 8), std::min(size, shown));
}

void actors(const Mine& m, int me, int beat) {
  const int below = m.digger(), above = 1 - below;
  const int up = m.x[0] / 10, down = m.x[1] / 10;
  const bool walking = beat / 180 % 2;
  if (me == above && m.carried) post(up + (brink(m) < SPAN[m.pile].hole ? 11 : -11), GRASS_Y - 4, m.post * BLOCK);
  hero(above, up, GRASS_Y - 9, me == above && walking);
  hero(below, down, FLOOR - 9, me == below && walking);
  if (me == above) marker(up, GRASS_Y - 27);
  else marker(down, FLOOR - 26);
}

void chips(const Mine& m, int beat) {
  if (m.act != Mine::SAGGING || m.ms > SAG_MS) return;
  for (int i = 0; i < 5; ++i) rect(SPAN[m.pile].rocks - 12 - (beat / 20 + i * 5) % 14, 92 + i * 4 - (beat / 30) % 6, 3, 3, i % 2 ? QUARTZ : SUN);
}

void rumble(const Mine& m) {
  if (m.act != Mine::SAGGING || m.ms < SAG_MS || m.ms > SAG_MS + 700) return;
  const int s = m.ms / 60 % 2 ? 1 : 2;
  for (int y = 0; y < H; ++y) memmove(fb + y * W, fb + y * W + s, W - s);
}

const char* result(const Mine& m) {
  if (m.ms < FALL_MS) return "Drop!";
  return m.post == needed(m) ? "It holds!" : m.post < needed(m) ? "Too short!" : "Too tall!";
}

const char* digWords(const Mine& m, int beat) {
  if (m.act == Mine::DIG) return "Tap the rocks";
  if (m.act != Mine::HOLE) return "Dig, dig!";
  return beat / 2500 % 2 ? "Pal has boxes" : "How big a gap?";  // nothing to tap here: the other one can help
}

const char* postWords(const Mine& m) {
  if (m.act != Mine::HOLE) return "Pal is digging";
  if (m.carried) return "Tap the hole";
  if (m.post) return "Got it!";
  return m.pile == 1 ? "Take the box" : "Which box fits?";
}

const char* words(const Mine& m, bool digs, int beat) {
  if (m.act == Mine::HELD) return "It holds!";
  if (m.act == Mine::DROP) return result(m);
  if (m.act == Mine::SAGGING && m.ms > SAG_MS) return digs ? "Uh-oh, the roof!" : "Rumble!";
  return digs ? digWords(m, beat) : postWords(m);
}

const char* party(const Mine& m, int me, int beat) {
  hillside(true);
  tunnel(true);
  behind(m, PILES);
  // Out he comes, and waves.
  const int out = 123 - std::min<int>(m.ms, 1200) / 80, hop = m.ms < 1200 ? m.ms / 150 % 2 * 2 : 0, wave = beat / 160 % 2 * 3;
  blit(BADGER.sprite(), out, FLOOR - 19 - hop);
  if (m.ms >= 1200) {
    roundRect(out + 19 + wave / 3, FLOOR - 19 - wave, 6, 15 + wave, INK);
    rect(out + 20 + wave / 3, FLOOR - 18 - wave, 4, 13 + wave, SLATE);
    rect(out + 20 + wave / 3, FLOOR - 18 - wave, 4, 3, MILK);
  }
  hero(1, m.x[0] / 10, GRASS_Y - 9, beat / 200 % 2);
  hero(0, 82, FLOOR - 9, beat / 220 % 2);
  token(7, 56, 34 + beat / 240 % 2);
  if (m.read & 1 << me) return "Pal is looking";
  return m.ms >= FREE_MS && beat / 1200 % 2 ? "Tap to go back" : "Badger is free!";
}

const char* lift(int me, int beat) {
  gfx::clear(SHADE);
  const int t = std::min(1000, beat / 2 % 2000), y = 56 + 46 * t / 1000;
  rect(20, 40, 120, 26, GRASS);
  rect(20, 66, 120, 50, BARK);
  rect(26, 84, 108, 32, INDIGO);
  for (int x : {56, 104}) { rect(x - 13, 34, 27, 82, INK); rect(x, 34, 1, 82, OAK); }
  for (int d : {0, 1}) {
    const int x = d ? 104 : 56, at = d ? 158 - y : y;
    roundRect(x - 12, at + 9, 25, 4, OAK);
    hero(d, x, at, beat / 210 % 2);
    if (d == me) marker(x, at - 17);
  }
  textCentered(80, 24, "Trade places!", SUN);
  textCentered(80, 121, me ? "Now you have boxes" : "Now you dig", MILK);
  return "Tap to go";
}
}  // namespace

const char* mineView(const Mine& m, int me, int beat) {
  if (m.act == Mine::FREE) return party(m, me, beat);
  const bool digs = me == m.digger();
  hillside(!digs);
  tunnel(digs);
  if (digs) digging(m, beat);
  else {
    // The digger's lamp is all that shows down there. It does not reach the roof.
    behind(m, m.pile - 1);
    circle(m.x[1] / 10, FLOOR - 10, 12, INDIGO);
    rect(0, FLOOR, W, 3, WOOD);
    meadow(m, beat);
  }
  actors(m, me, beat);
  if (digs) chips(m, beat);
  if (digs && m.pile == 1 && m.act == Mine::DIG) {
    ring(SPAN[1].rocks, FLOOR - 18, 22 + beat / 240 % 3, SUN);
  }
  rumble(m);
  return words(m, digs, beat);
}

const char* mineCard(const Mine& m, int me, int beat) {
  const bool ready = m.read & 1 << me;
  if (m.act == Mine::LIFT) return ready ? (lift(me, 2400), "Pal is looking") : lift(me, beat);  // stays where it took them
  hillside(true);
  rect(0, 90, W, H - 90, SHADE);
  // The tunnel sits higher here, to leave room for the words.
  rect(0, 40, W, 50, BARK);
  rect(0, 40, W, 5, GRASS);
  rect(0, 50, W, 38, INDIGO);
  hline(0, 88, W, OAK);
  const int up = FLOOR - 88;
  blit(BADGER.sprite(), 115, 69 - beat / 400 % 2);
  for (int i = 0; i < 4; ++i) {
    circle(94 + i % 2 * 9, 80 - i * 7, 8, INK);
    circle(94 + i % 2 * 9, 80 - i * 7, 7, i % 2 ? SLATE : ASH);
  }
  hero(1, 66, FLOOR - 9 - up, beat / 210 % 2);
  post(38, 88, 3 * BLOCK);
  hero(0, 38, 31, beat / 260 % 2);
  constexpr const char* story[] = {"Badger is stuck!", "Dig him out.", "Keep the roof up."};
  for (int i = 0; i < 3; ++i) textCentered(80, 95 + 11 * i, story[i], MILK);
  return ready ? "Pal is reading" : "Tap to go";
}
}  // namespace dawn
