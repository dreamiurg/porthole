#include <algorithm>
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>
#include "art.h"
#include "river.h"
#include "trial.h"

// The river from the side, like a cut through the ground: sand hides or shows and a roof fits or does not, in plain sight.
namespace dawn {
namespace {
using namespace gfx;
using namespace art;

constexpr Tile<21, 19> HOUSE(
  "..............###...."
  "..............#V#...."
  "....###########v#...."
  "...#OOOOOOOoooooo#..."
  "..#ooGGooGGooGGooo#.."
  "..#OOOOOOOOOOOOOoo#.."
  ".#GGooGGooGGooGGooo#."
  ".###################."
  "...#PPPPPPPPPPPPb#..."
  "...#P###PPttPP###t..."
  "...#P#W#PthhtP#W#t..."
  "...#P#I#PthhtP#I#t..."
  "...#P###PthGtP###t..."
  "...#bbbbbthhtbbbbt..."
  "..#################.."
  ".#PPPPPPPPPPPPPPPPP#."
  ".#bcccccccccccccchh#."
  "..#################.."
  "...wwwwIIIIIwwwww....");

constexpr Tile<21, 23> PARENT(
  "....ttt.......ttt...."
  "...thhht.....thhht..."
  "...thbhtttttttthbht.."
  "...tthhhhhhhhhhhtt..."
  "...thhhhhhhhhhhhct..."
  "..thhhhhhhhhhhhhcct.."
  "..thh##hhhhhh##hcct.."
  "..thh##hhhhhh##hcct.."
  "..thhhhPP##PPhhhcct.."
  "..thhPPPP##PPPPhcct.."
  "..tchPPPPPPPPPPhcct.."
  "...tcPPPtWWtPPPcct..."
  "....tthhtWWthhctt...."
  "...tchhhhtthhhhcct..."
  "..tchhPPPPPPPPhhcct.."
  "..tchPPPPPPPPPPhcct.."
  "..tcttPPPPPPPPttcct.."
  "..tcctPPPPPPPPtccbt.."
  "...tthPPPPPPPPhctt..."
  "....tchPPPPPPhcct...."
  "....tcchhhhhhccbt...."
  "...tbbbttttttbbbt...."
  "....ttt......ttt.....");

constexpr Tile<13, 16> BABY(
  "..tt.....tt.."
  ".thht...thht."
  ".thhttttthht."
  "..thhhhhhht.."
  ".thh#hhh#hht."
  ".thhhhhhhhht."
  ".thPP###PPht."
  ".tchPPPPPhct."
  "..tchWWPhct.."
  "...tthhhtt..."
  "..thhPPPhht.."
  ".thhPPPPPhht."
  ".tttPPPPPttt."
  "..tchPPPhct.."
  "..tbbtttbbt.."
  "..ttt...ttt..");

// Standing at (x, foot), waving at the house.
void baby(int x, int foot, int beat) {
  const int up = beat / 220 % 2;
  roundRect(x - 9, foot - 6, 6, 4, BARK);  // a flat tail
  blit(BABY.sprite(), x - 6, foot - 16);
  for (int i = 0; i < 4; ++i) {
    rect(x + 4 + i, foot - 7 - i - up * i / 2, 3, 3, BARK);
    rect(x + 4 + i, foot - 6 - i - up * i / 2, 2, 2, RUSSET);
  }
}

void ripples(int x, int y, int beat) {
  const int grow = beat / 130 % 6;
  for (int d : {-1, 1}) {
    hline(x + d * (4 + grow) - 2, y + 2, 5, SUN);
    if (grow > 1) hline(x + d * grow - 1, y + 5, 4, FOAM);
  }
  hline(x - 2, y - 1, 5, SUN);
}

void face(int x, int y, bool here = true) {
  const int line = here ? BARK : WOOD;
  for (int d : {-3, 1}) rect(x + d, y - 4, 3, 3, line);
  roundRect(x - 4, y - 3, 9, 8, line);
  rect(x - 3, y - 2, 7, 6, here ? RUSSET : OAK);
  if (!here) return;
  rect(x - 2, y + 1, 5, 2, PATH);
  for (int d : {-2, 2}) pixel(x + d, y - 1, INK);
  hline(x, y + 1, 1, INK);
}

// Three places, one for each baby. The empty ones wait.
void count(int kits) {
  for (int i = 0; i < 3; ++i) face(68 + i * 12, 152, i < kits);
}

void boat(int x, int water, int kits, int beat) {
  const int y = water - 16 + beat / 600 % 2;
  blit(HOUSE.sprite(), x - 10, y);
  constexpr int seat[] = {-6, 6, 0};
  for (int i = 0; i < kits; ++i) face(x + seat[i], y + 10);
}

// A hump on the river bed. Under high water it is only a dark shape; low water leaves it standing in the way.
void sand(int x, int bed, int water) {
  const bool under = water <= bed - 12;
  for (int j = 0; j < 12; ++j) {
    const int half = 4 + j * 5 / 11, y = bed - 12 + j;
    hline(x - half, y, half * 2 + 1, under ? MOLE : y < water ? PATH : OAK);
    if (y >= water) for (int i = x - half + 1 + (y % 2) * 2; i < x + half; i += 4) pixel(i, y, under ? WATER : EARTH);
  }
  if (under) return;
  hline(x - 3, bed - 12, 7, SUN);
  for (int d : {-2, 1, 3}) pixel(x + d, bed - 9 + abs(d) % 2, EARTH);
}

constexpr int DECK = 27;  // its underside above the bed
void bridgeBack(int x, int bed) {
  // Planks lead from the far bank to the near edge, so the beam reads as a way across.
  for (int j = 0; j < 9; ++j) hline(x - 6 + (8 - j) / 2, bed - DECK - 13 + j, 17, j % 3 ? OAK : WOOD);
  for (int d : {-7, 6}) rect(x + d, bed - DECK, 3, DECK, SHADE);
}
void bridgeFront(int x, int bed) {
  roundRect(x - 11, bed - DECK - 5, 23, 6, BARK);
  rect(x - 10, bed - DECK - 4, 21, 3, OAK);
  hline(x - 10, bed - DECK - 4, 21, PATH);
  for (int d : {-9, 7}) {
    rect(x + d, bed - DECK + 1, 4, DECK - 1, BARK);
    rect(x + d + 1, bed - DECK + 1, 2, DECK - 2, WOOD);
  }
  for (int d : {-10, 0, 9}) rect(x + d, bed - DECK - 9, 2, 5, BARK);
  hline(x - 10, bed - DECK - 9, 21, RUSSET);
}

void tuft(int x, int y) {
  rect(x, y - 3, 1, 4, LEAF);
  rect(x + 2, y - 5, 1, 6, LIME);
  rect(x + 4, y - 2, 1, 3, LEAF);
}

// One stretch of river: the far bank's wall, the water in front of it and the bed.
void channel(int l, int r, int bed, int water) {
  rect(l, bed - 30, r - l, 30, WOOD);
  for (int y = bed - 27; y < bed; y += 6)
    for (int x = l + (y * 5 % 11); x < r - 3; x += 13) hline(x, y, 4, RUSSET);
  rect(l, bed - 32, r - l, 3, IVY);
  for (int x = l; x < r; x += 5) rect(x, bed - 30, 3, 1 + x % 3, IVY);
  // The wall is wet as high as the water can reach.
  rect(l, bed - 17, r - l, 17, BARK);
  rect(l, water, r - l, bed - water, WATER);
  hline(l, water, r - l, MILK);
  hline(l, water + 1, r - l, FOAM);
  rect(l, bed - 2, r - l, 2, MOLE);
}

void current(int l, int r, int water, int bed, int beat) {
  for (int i = 0; i < 4; ++i) {
    const int x = l + (beat / 45 + i * 41) % (r - l);
    const int y = water + 4 + i * 5 % 9;
    if (y < bed - 3 && x < r - 7) hline(x, y, 6, FOAM);
  }
}

void hills(int foot) {
  gfx::clear(FOAM);
  for (int i = 0; i < 6; ++i) circle(8 + i * 30, foot + 6 - i * 13 % 9, 23, i % 2 ? LIME : LIGHT);
  rect(0, foot, W, H - foot, GRASS);
}

void ground(int bed) {
  rect(0, bed, W, H - bed, EARTH);
  hline(0, bed, W, OAK);
  for (int y = bed + 5; y < H; y += 9) for (int x = y * 7 % 19; x < W; x += 23) roundRect(x, y, 6, 3, OAK);
}

void fall(int x, int top, int foot, int beat) {
  rect(x, top, 24, foot - top, WATER);
  for (int i = 0; i < 6; ++i)
    for (int y = top + (beat / 40 + i * 7) % 14; y < foot - 6; y += 14) rect(x + 1 + i * 4, y, 1, 6, FOAM);
  for (int i = 0; i < 4; ++i) circle(x + 4 + i * 5, top, 1 + (beat / 170 + i) % 2, MILK);
  for (int i = 0; i < 5; ++i) circle(x + 2 + i * 5, foot, 2 + (beat / 150 + i) % 2, MILK);
}

void scenery(const River& r, int beat) {
  if (r.board != 3) {
    const int bed = reach(r).pools[1].bed, water = waterline(r, bed);
    hills(46);
    for (int x : {8, 47, 88, 141}) tuft(x, bed - 34);
    channel(0, W, bed, water);
    current(0, W, water, bed, beat);
    ground(bed);
    return;
  }
  // The river splits: straight on along the top, or down a fall to the lower channel. Both end in the same place.
  const int high = reach(r).pools[1].bed, low = reach(r).pools[4].bed;
  const int top = waterline(r, high), foot = waterline(r, low);
  hills(high - 30);
  channel(0, W, high, top);
  current(0, W, top, high, beat);
  rect(0, high, W, low - 32 - high, GRASS);
  channel(0, W, low, foot);
  current(0, W, foot, low, beat);
  for (int x : {60, 124}) tuft(x, low - 33);
  for (int x : {19, 131}) fall(x, top + 1, foot + 2, beat);
  ground(low);
}

// A board that holds the river back: slide it up and the water behind it rises. (x, y) is the corner of a 47x21 view.
void sluice(int x, int y, int lift, bool lit = true) {
  rect(x, y, 47, 21, lit ? FOAM : ASH);
  rect(x, y + 16 - lift, 24, 5 + lift, WATER);
  hline(x, y + 16 - lift, 24, MILK);
  rect(x + 24, y + 18, 23, 3, WATER);
  for (int d : {20, 31}) { rect(x + d, y - 1, 3, 22, BARK); rect(x + d + 1, y, 1, 20, OAK); }
  rect(x + 23, y + 11 - lift, 8, 10 + lift, WOOD);
  for (int j = y + 12 - lift; j < y + 20; j += 4) hline(x + 23, j, 8, OAK);
  hline(x + 23, y + 11 - lift, 8, PATH);
  roundRect(x + 17, y - 3, 20, 3, BARK);
}

// The handle, and which way it goes from here.
void handle(int x, int y, bool down) {
  const int way = down ? 1 : -1;
  rect(x + 38, y + 5, 3, 8, INK);
  for (int i = 0; i < 5; ++i) hline(x + 35 + i, y + 9 + way * (3 + i), 9 - i * 2, INK);
}

void gate(const River& r, bool mine, int beat) {
  const bool glow = mine && r.board == 1 && !r.high && !r.tries && r.at == r.to;
  if (glow) roundRect(52 - beat / 260 % 2, 103 - beat / 260 % 2, 57 + 2 * (beat / 260 % 2), 30, SUN);
  roundRect(54, 105, 53, 27, INK);
  if (mine) roundRect(56, 107, 49, 23, MILK);
  sluice(57, 108, r.tide / 10, mine);
  if (mine) handle(57, 108, r.high);
}

void crew(const River& r, int me, int beat) {
  for (int seat : {0, 1}) {
    const int x = r.job[seat] == STEER ? 38 : 122;
    hero(seat, x, 119, seat == me && beat / 210 % 2);
    if (seat != me) continue;
    for (int i = 0; i < 5; ++i) hline(x - 4 + i, 104 + i, 9 - i * 2, INK);
    hline(x - 2, 105, 5, SUN);
    hline(x - 1, 106, 3, SUN);
  }
}

// The new home's landing stage, beside the ring and just above the water.
void jetty(int x, int bed, int water) {
  for (int d : {19, 38}) rect(x + d, water - 4, 3, bed - water + 2, BARK);
  roundRect(x + 16, water - 6, 29, 5, BARK);
  rect(x + 17, water - 5, 27, 3, OAK);
  hline(x + 17, water - 5, 27, PATH);
  for (int step = 0; step < 4; ++step) rect(x + 34 + step * 2, water - 9 - step * 4, 8, 2, OAK);
}

void waiting(const River& r, int beat) {
  if (r.board == BOARDS) {
    const auto p = reach(r).pools[2];
    const int y = waterline(r, p.bed);
    for (int x : {121, 137}) blit(PARENT.sprite(), x - 10, p.bed - 54 - (beat / 420 + x / 16) % 2, x > 130);
    if (r.arrived()) {
      jetty(p.x, p.bed, y);
      for (int i = 0; i < 3; ++i) baby(66 + 16 * i, p.bed - 31 - (beat / 260 + i) % 3, beat + i * 90);
      token(7, 82, 34 + beat / 240 % 2);
      return;
    }
    jetty(p.x, p.bed, y);
    const int grow = beat / 300 % 2;
    for (int d : {-1, 1}) {
      rect(p.x + d * (15 + grow) - 1, y - 4, 3, 9, POPPY);
      rect(p.x + d * (15 + grow) - 1, y - 1, 3, 3, MILK);
    }
    hline(p.x - 14, y + 5, 29, POPPY);
    for (int i = -12; i < 13; i += 8) hline(p.x + i, y + 5, 4, MILK);
    return;
  }
  if (r.kits() == r.board || hop(r) > 0) return;
  const Pool p = reach(r).pools[reach(r).baby];
  baby(p.x + 8, p.bed - 31, beat);
}

const char* bumped(const River& r) {
  if (r.shut == BOTH && r.at == 2) return "No way through!";
  return r.bump == SAND ? "Stuck on sand!" : "Roof too high!";
}

// What the house meets next: nothing once the water is right for it.
Block next(const River& r) {
  for (const Link& k : reach(r).links)
    if (k.a == r.at && k.b > k.a) return k.block == (r.high ? SAND : BRIDGE) ? OPEN : k.block;
  return OPEN;
}

const char* steerWords(const River& r) {
  if (r.shut == BOTH && r.at < 3) return r.at == 1 ? "Another way?" : "No way through!";
  if (r.board == BOARDS) return "Park the house!";
  if (r.board == 3 && r.at == 1) return "Which way?";
  return r.bump && next(r) ? "Watch the water" : "Tap the river";
}

// Name what is in the way, never what to do about it.
const char* waterWords(const River& r) {
  if (r.board == BOARDS) return "Nearly home!";
  if (r.board == 1 && !r.high) return "Tap the gate";
  if (r.board == 3 && r.at == 1) return "Pal picks a way";
  constexpr const char* what[] = {"All clear!", "Sand ahead!", "Bridge ahead!", "Sand + bridge!"};
  return what[next(r)];
}

const char* words(const River& r, bool steering, int beat) {
  constexpr const char* got[] = {"1 baby beaver!", "2 baby beavers!", "3 baby beavers!", "Home at last!"};
  if (r.home() && beat / 1200 % 2) return "Tap to go back";
  if (r.arrived()) return got[r.board - 1];
  if (r.at != r.to) return r.bump ? bumped(r) : "Here we go!";
  if (r.at == reach(r).baby && r.ms < 2000) return got[r.board - 1];
  return steering ? steerWords(r) : waterWords(r);
}

struct Card { int x; Job job; };
constexpr int CARD_Y = 47, CARD_W = 54, CARD_H = 58;
Card offer(int i, Job last) {
  const Job first = last == STEER ? SLUICE : STEER;
  return {i ? 82 : 24, i ? (Job)(STEER + SLUICE - first) : first};
}

void jobPicture(int x, Job job, int beat) {
  const int lift = abs(beat / 110 % 20 - 10), water = CARD_Y + 32;
  rect(x + 3, CARD_Y + 3, CARD_W - 6, 41, FOAM);
  if (job == STEER) rect(x + 3, water, CARD_W - 6, CARD_Y + 44 - water, WATER);
  if (job == STEER) {
    hline(x + 3, water, CARD_W - 6, MILK);
    boat(x + 17 + beat / 70 % 20, water, 0, beat);
    return;
  }
  sluice(x + 3, CARD_Y + 14, lift);
  handle(x + 3, CARD_Y + 14, beat / 1100 % 2);
}

const char* drawPick(const River& r, int me, Job last, int beat) {
  const Job mine = r.job[me], pal = r.job[1 - me];
  textCentered(80, 32, "Who does what?", SUN);
  for (int i : {0, 1}) {
    const auto [x, job] = offer(i, last);
    roundRect(x - 2, CARD_Y - 2, CARD_W + 4, CARD_H + 4, mine == job ? SUN : INK);
    roundRect(x, CARD_Y, CARD_W, CARD_H, MILK);
    jobPicture(x, job, beat);
    textCentered(x + CARD_W / 2, CARD_Y + 47, job == STEER ? "Steer" : "Water", INK);
    if (mine == job) hero(me, x + (pal == job ? 15 : 27), 116, false);
    if (pal == job) hero(1 - me, x + (mine == job ? 39 : 27), 116, false);
  }
  if (!mine) return "Pick a job";
  return pal == mine ? "One job each" : "Pal is picking";
}
}  // namespace

Job jobAt(int x, int y, Job last) {
  if (y < CARD_Y - 4 || y > CARD_Y + CARD_H + 20) return NO_JOB;
  for (int i : {0, 1}) {
    const Card c = offer(i, last);
    if (x >= c.x && x < c.x + CARD_W) return c.job;
  }
  return NO_JOB;
}

const char* riverStory(const River& r, int me, Job last, int beat) {
  gfx::clear(SHADE);
  if (r.read & (1 << me)) return drawPick(r, me, last, beat);
  // The broken dam, the family left behind, and the house going away from them.
  hills(48);
  channel(0, W, 90, 74);
  current(0, W, 74, 90, beat);
  for (Cell p : {Cell{22, 70}, {31, 76}, {24, 82}, {42, 84}}) {
    roundRect(p.x - 13, p.y - 2, 24, 6, BARK);
    rect(p.x - 12, p.y - 1, 21, 3, WOOD);
    hline(p.x - 12, p.y - 1, 21, RUSSET);
    circle(p.x + 9, p.y, 2, PATH);
  }
  for (int x : {18, 34}) blit(PARENT.sprite(), x, 36 - (beat / 420 + x / 16) % 2, x > 20);
  for (int x : {76, 107, 140}) baby(x, 59, beat + x * 9);
  boat(116 + beat / 300 % 4, 74, 0, beat);
  for (int i = 0; i < 3; ++i) hline(88 + (i * 7 + beat / 40) % 14, 77 + i * 3, 7, MILK);
  rect(0, 90, W, H - 90, SHADE);
  constexpr const char* story[] = {"The beavers' house", "is floating away!", "Pick up the 3 babies."};
  for (int i = 0; i < 3; ++i) textCentered(80, 95 + 11 * i, story[i], MILK);
  return "Tap to go";
}

static void obstaclesBehind(const River& r, int beat) {
  const auto& map = reach(r);
  for (const Link& k : map.links) if (k.block & BRIDGE) bridgeBack(k.x, map.pools[k.a].bed);
  waiting(r, beat);
  for (const Link& k : map.links) {
    const int bed = map.pools[k.a].bed;
    if (k.block & SAND) sand(k.x, bed, waterline(r, bed));
  }
}

static void ways(const River& r, int beat) {
  if (r.at != r.to || r.arrived()) return;
  const auto& map = reach(r);
  for (int i = 1; i <= map.last; ++i)
    if (ahead(r, i)) ripples(map.pools[i].x, waterline(r, map.pools[i].bed), beat);
}

static void bits(const River& r, Pool h) {
  const bool grit = r.bump == SAND;
  for (int i = 0; i < 4; ++i)
    circle(h.x + 11 + i % 2 * 5, (grit ? h.bed + 2 : h.bed - 15) - i * 3 + r.ms / 60, 1 + i % 2, grit ? PATH : ORANGE);
}

const char* riverView(const River& r, int me, int beat) {
  const bool steering = r.job[me] == STEER;
  scenery(r, beat);
  obstaclesBehind(r, beat);
  if (steering) ways(r, beat);
  const Pool h = house(r);
  const bool knock = r.bump && r.at != r.to && r.ms < 300;
  boat(h.x + (knock ? r.ms / 50 % 2 : 0), h.bed, r.board == BOARDS && r.arrived() ? 0 : r.kits(), beat);
  if (const float t = hop(r); t > 0) {
    const Pool from = reach(r).pools[reach(r).baby];
    const float x = from.x + 8, foot = from.bed - 31;
    blit(BABY.sprite(), lroundf(x + (h.x - x) * t) - 6, lroundf(foot + (h.bed - 8 - foot) * t - 40 * t * (1 - t)) - 16);
  }
  for (const Link& k : reach(r).links) if (k.block & BRIDGE) bridgeFront(k.x, reach(r).pools[k.a].bed);
  if (knock) bits(r, h);
  if (!r.arrived() || r.board < BOARDS) {
    count(r.kits());
    gate(r, !steering, beat);
  }
  crew(r, me, beat);
  return words(r, steering, beat);
}
}  // namespace dawn
