#include "art.h"
#include <initializer_list>

namespace dawn::art {
namespace {
using namespace gfx;
constexpr Tile<30, 25> tree(
  "...........tctttttcbbctcttbbct"
  "...........bcbbbbcchctbthbbcbt"
  "..........tbcctbtchctbctchcbtt"
  "..........tbhcttchctbcbtchcbtt"
  "..........tchctchcbbccbtcctttt"
  ".........tbhccchcbbccbtcbttuvv"
  "........tbchcchctbchbtcbttuvVV"
  ".......tbhhcchcbtchctbbtuVVVPP"
  ".....ttchcbbccbcchcbttuvVPWWPP"
  "...ttchhctbbcchhcbttuvVPVVVVuv"
  "..tbchcbbcbchhcbttuvVPVVuuttut"
  ".tchcbtbchhhcbtttuvVPPVutttttt"
  "tccbtbchhccbtcttuvVPVvutt#ttt#"
  "cbbtbhccbbccchttuvVVvut##tt###"
  "tttbccbbtbcchctuvVVvutt#######"
  "..tbcbbtbchhcttuvVVvutt#######"
  ".tbcbtttchcbtttuuuuuuut#######"
  "tccbt.tbchbttttuvVVvutt#######"
  "bbbtt.bchcttcctuvVPvut########"
  "ttt..tchcttchctuvVPvut########"
  "....tchcbtbcbttuvVVvut########"
  "...tchcbt.bct.tuvVVvut########"
  "..tccbt..tcbt.uvVVVVvuuuuuuuuu"
  ".tbtt...tcbt..uvvvvvvvVVVVVVVV"
  "tt.....ttt.....uuuuuuuuuuuuuuu");

constexpr Tile<24, 16> hedge(
  "..........aaaaa........."
  ".........aLLLLLa..aaa..."
  "....aaa.aLLLLaal.aLLLa.."
  "...aLLLaLLLaaalllaLLLaa."
  "..aLLLlaaalalllaaalllaal"
  ".aLLaallllmaaallllalllll"
  ".aaaallmmlmmlllmllmmlmmm"
  "...llmm.mmmmllmmmmlmmlmf"
  "..mmmmlaammmlmmamaaamllf"
  ".mmmlaaaallmmmaaaalllmff"
  ".fffallaallmmmalllmlmmff"
  ".ffmllmlmmmmmllllmmlmfff"
  "..fmmlmmmfffmmmlmmmffdd."
  "..ffmmfffdffffmmmfffdd.."
  "...fffffdddddffffffdd..."
  "....ddd.....ddffddd.....");

constexpr Tile<8, 8> flower(
  "...WW..."
  "..WWWW.."
  ".WWYYWW."
  ".WWGGWW."
  "..WWWW.."
  "ll.ff.ll"
  ".fmffmf."
  "..ffff..");

constexpr Tile<14, 11> stone(
  ".....VVVVV...."
  "...VPPPPPVVv.."
  "..VVVVVVVVvvu."
  "..vvaaaaalvvu."
  ".aaLLLLallvvu."
  "lLLLaallaavuu."
  ".lllavvlluvuu."
  ".lvvVVvvuuvuu."
  "..vvVvvvuuuuf."
  "..uvvvvuuuuf.."
  "...uuuuufff...");

constexpr Tile<22, 20> stump(
  ".....bbbbbbbbbb......."
  "...bchPPPPPPPPccbb...."
  "..chPPccccccccPPPhb..."
  ".bhPPcppppppppcPPPhb.."
  ".bWPcpcccccccpccPPhpbt"
  ".bWPcpchppphcppcpPhbbt"
  "tcWPcpccccccccccpPhcbt"
  "thhPPccppppppppcPPhcbt"
  "tchhPPPccccccPPPPcccbt"
  "tcchhhPPPPPPPPhhhccbbt"
  "tbhcchhhhhhhhhccbcctbt"
  ".thtccchhcbcbbctbcbtb."
  ".tbcccthcbcbtbcctbttt."
  ".tbhcbtcctbctbcctbtt.."
  ".tchcbtchttctbbcttbt.."
  ".bhcctbchbtctbtctbbbt."
  "tbccctccbtbcttbcctbcbt"
  "tbbbtchbtbbbtbtchctbbt"
  ".ttbccttbbbtttttccttt."
  "..tbttttttt.....tttt..");


bool cave(Zone z) { return z == MINE || z == LAKE || z == ECHO; }
bool room(Zone z) { return z == BAKERY || z == LOFT || z == LODGE; }

void tuft(int x, int y, int color = LIME) {
  line(x - 2, y - 1, x, y + 1, color);
  line(x + 2, y - 2, x + 1, y + 1, color);
  hline(x + 3, y + 1, 3, LIGHT);
}

void flowers(int x, int y, int n) {
  blit(flower.sprite(), x + 1 + n % 6, y + 4 + n % 9);
  blit(flower.sprite(), x + 13 + n % 11, y + n % 6);
  blit(flower.sprite(), x + 13 + n % 8, y + 16 + n % 8);
  const int a = x + 2 + n % 9;
  roundRect(a + 1, y + 23, 5, 5, LEAF);
  roundRect(a, y + 21, 5, 4, ROSE);
  hline(a + 1, y + 22, 2, MILK);
}

void crystals(int x, int y, Zone z) {
  const int base = z == MINE ? RUSSET : z == ECHO ? MAUVE : MOLE;
  const int face = z == MINE ? GOLD : z == ECHO ? ROSE : WATER;
  roundRect(x, y + 9, 14, 5, INDIGO);
  for (Cell c : {Cell{1, 5}, Cell{5, 0}, Cell{9, 7}}) {
    roundRect(x + c.x, y + c.y, 5, 12 - c.y, base);
    rect(x + c.x, y + c.y + 1, 3, 10 - c.y, face);
    line(x + c.x, y + c.y + 2, x + c.x + 2, y + c.y, MILK);
  }
}

void mushrooms(int x, int y) {
  for (Cell c : {Cell{0, 4}, Cell{6, 0}}) {
    rect(x + c.x + 2, y + c.y + 3, 3, 4, QUARTZ);
    roundRect(x + c.x, y + c.y, 7, 5, MAUVE);
    roundRect(x + c.x, y + c.y, 6, 4, ROSE);
    hline(x + c.x + 1, y + c.y + 1, 2, MILK);
  }
}

struct Square {
  const World& world;
  int tx, ty, x, y;
  char at(int dx, int dy) const { return world.at(tx + dx, ty + dy); }
  int seed() const { return (tx * 71 + ty * 19 + tx * ty * 23) & 255; }
};

bool trail(char c) { return c == ':' || c == '+' || exitTo(c) >= 0; }

void path(const Square& s) {
  const int x = s.x, y = s.y, n = s.seed();
  const Zone z = s.world.zone;
  int color = PATH, gravel = EARTH;
  if (room(z)) {
    color = z == LOFT ? MOLE : z == LODGE ? IVY : FOX;
    gravel = OAK;
  } else if (cave(z)) {
    color = ASH;
    gravel = SLATE;
  } else if (z == RUINS || z == HEIGHTS) {
    color = QUARTZ;
    gravel = ASH;
  }
  const int r = 9 + n % 3;
  roundRect(x + 16 - r, y + 16 - r, r * 2, r * 2, color);
  if (trail(s.at(0, -1))) rect(x + 7, y, 18, 16, color);
  if (trail(s.at(0, 1))) rect(x + 7, y + 16, 18, 16, color);
  if (trail(s.at(-1, 0))) rect(x, y + 7, 16, 18, color);
  if (trail(s.at(1, 0))) rect(x + 16, y + 7, 16, 18, color);
  if (room(z)) {
    line(x + 16, y + 11, x + 21, y + 16, PATH);
    line(x + 16, y + 11, x + 11, y + 16, PATH);
    line(x + 16, y + 21, x + 21, y + 16, PATH);
    line(x + 16, y + 21, x + 11, y + 16, PATH);
  } else {
    roundRect(x + 8 + n % 8, y + 10, 7, 3, gravel);
    hline(x + 12 + n % 9, y + 20, 4, gravel);
  }
}

void ground(const Square& s, char c) {
  const int x = s.x, y = s.y, n = s.seed();
  const Zone z = s.world.zone;
  if (room(z)) {
    rect(x, y, TILE, TILE, EARTH);
    for (int i = 0; i < TILE; i += 8) {
      hline(x, y + i, TILE, OAK);
      rect(x + (i * 2 + s.ty * 11 + 8) % 32, y + i, 1, 8, OAK);
      hline(x + (n + i) % 20, y + i + 3, 6, PATH);
    }
  } else if (cave(z)) {
    rect(x, y, TILE, TILE, SLATE);
    roundRect(x + 2 + n % 12, y + n % 7 + 3, 7, 3, INDIGO);
    hline(x + n % 17 + 6, y + 22, 5, ASH);
  } else {
    const bool forest = z == WOODS || z == HOLLOW;
    rect(x, y, TILE, TILE, forest ? LIME : GRASS);
    tuft(x + 5 + n % 16, y + 4 + n % 9, forest ? LEAF : LIME);
    tuft(x + 6 + n % 19, y + 21 + n % 8, forest ? LEAF : LIME);
  }
  if (trail(c)) path(s);
  if (c == ',') {
    if (cave(z)) mushrooms(x + 4, y + 17);
    else flowers(x, y, n);
  }
  if (c == '^') {
    if (cave(z)) crystals(x + 17, y + 2, z);
    else if (room(z)) {
      for (int i : {4, 25}) {
        roundRect(x + i - 1, y + 4, 4, 4, PATH);
        roundRect(x + i, y + 22, 4, 4, PATH);
      }
    }
    else blit(flower.sprite(), x + 3, y + 21);
  }
}

void water(const Square& s) {
  const int x = s.x, y = s.y, n = s.seed();
  const bool deep = cave(s.world.zone);
  rect(x, y, TILE, TILE, deep ? MOLE : WATER);
  if (s.at(0, -1) != '~') rect(x, y, TILE, 4, deep ? SHADE : MOLE);
  if (s.at(0, 1) != '~') rect(x, y + 29, TILE, 3, FOAM);
  if (s.at(-1, 0) != '~') rect(x, y, 3, TILE, deep ? SHADE : MOLE);
  if (s.at(1, 0) != '~') rect(x + 29, y, 3, TILE, FOAM);
  for (int i = 0; i < 3; ++i) {
    const int u = x + 3 + (n + i * 13) % 15, v = y + 6 + i * 8 + n % 4;
    hline(u, v, 6, FOAM);
    hline(u + 6, v - 1, 3, MILK);
    hline(u + 8, v + 2, 4, deep ? WATER : MOLE);
  }
}

void bridge(const Square& s) {
  const int x = s.x, y = s.y, n = s.seed();
  rect(x, y, TILE, TILE, WOOD);
  for (int i = 0; i < TILE; i += 8) {
    roundRect(x, y + i, TILE, 7, EARTH);
    hline(x + 1, y + i, TILE - 2, PATH);
    hline(x + 3 + (n + i) % 15, y + i + 3, 9, OAK);
    for (int j : {2, 28}) rect(x + j, y + i + 2, 2, 2, WOOD);
  }
  for (int d : {-1, 1}) {
    const int k = d == -1 ? 0 : 27;
    if (solid(s.at(d, 0))) {
      rect(x + k, y, 5, TILE, BARK);
      rect(x + k + 1, y, 2, TILE, OAK);
      roundRect(x + k, y + 13, 5, 5, PATH);
    }
    if (solid(s.at(0, d))) {
      rect(x, y + k, TILE, 5, BARK);
      rect(x, y + k + 1, TILE, 2, OAK);
      roundRect(x + 13, y + k, 5, 5, PATH);
    }
  }
}

constexpr auto deepLeaves() {
  auto canopy = hedge;
  for (uint8_t& c : canopy.px)
    if (c > SHADE && c <= LIGHT) --c;
  return canopy;
}
constexpr auto shade = deepLeaves();

void trees(int x, int y, int n, bool woods) {
  rect(x, y, TILE, TILE, FIR);
  blit(shade.sprite(), x, y, true);
  blit(shade.sprite(), x + 8, y + 14);
  blit(hedge.sprite(), x + n % 9, y + n % 7, n & 1);
  blit(woods ? shade.sprite() : hedge.sprite(), x + 8 - n % 9, y + 16, !(n & 1));
  if (n % 4 == 0) {
    roundRect(x + 10, y + 10, 3, 3, POPPY);
    roundRect(x + 14, y + 12, 3, 3, ORANGE);
  }
}

void oak(int x, int y, Zone z, int n) {
  roundRect(x + 2, y + 23, 28, 8, SHADOW);
  blit(stump.sprite(), x + 5, y + 10);
  if (z == HEIGHTS) {
    for (int i = 0; i < 12; ++i) {
      hline(x + 14 - i, y + 12 + i, 5 + 2 * i, FIR);
      hline(x + 15 - i, y + 6 + i, 3 + 2 * i, IVY);
      hline(x + 16 - i, y + i, 1 + 2 * i, FOAM);
    }
  } else {
    blit(shade.sprite(), x, y + 5);
    blit(shade.sprite(), x + 8, y + 6, true);
    blit(hedge.sprite(), x + n % 9, y + n % 4, n & 1);
    if (n % 3 == 0) {
      roundRect(x + 7, y + 13, 4, 4, POPPY);
      roundRect(x + 23, y + 10, 4, 4, ORANGE);
    }
  }
}

void rock(int x, int y, int n, Zone z) {
  const bool dark = cave(z);
  roundRect(x + 2, y + 8, 28, 22, dark ? INK : INDIGO);
  roundRect(x + 3, y + 5, 25, 21, dark ? INDIGO : SLATE);
  roundRect(x + 6, y + 2, 19, 19, dark ? SLATE : ASH);
  roundRect(x + 7, y + 3, 15, 6, dark ? ASH : QUARTZ);
  line(x + 18, y + 9, x + 15, y + 13, INDIGO);
  line(x + 15, y + 14, x + 17, y + 19, INDIGO);
  if (dark) crystals(x + n % 17, y + 14, z);
  else blit(stone.sprite(), x + n % 16, y + 20, n & 1);
}

void bricks(int x, int y, int n, Zone z) {
  const bool dark = cave(z);
  rect(x, y, TILE, TILE, dark ? INK : INDIGO);
  for (int i = 0; i < 4; ++i) {
    const int a = x + 16 * (i % 2), b = y + 16 * (i / 2);
    roundRect(a + 1, b, 15, 14, dark ? INDIGO : SLATE);
    roundRect(a + 1, b, 14, 6 + (n + i) % 4, dark ? SLATE : ASH);
    hline(a + 3, b + 1, 8, dark ? ASH : QUARTZ);
  }
  if (dark && n % 3 == 0) crystals(x + n % 18, y + 14, z);
  if (z == RUINS && n % 2) blit(shade.sprite(), x + 4, y);
  if (z == HEIGHTS) roundRect(x + 1, y, 30, 4, FOAM);
}

void timber(int x, int y, int n, Zone z) {
  rect(x, y, TILE, TILE, BARK);
  for (int i = 0; i < TILE; i += 8) {
    roundRect(x + i, y, 7, TILE, WOOD);
    rect(x + i + 1, y + (n + i) % 11, 1, 17, RUSSET);
  }
  if (z == HOLLOW) blit(shade.sprite(), x + 3, y + (n % 16));
  else {
    rect(x, y + 2, 32, 4, RUSSET);
    hline(x, y + 2, 32, OAK);
    if (n % 3 == 0) {
      roundRect(x + 7, y + 8, 18, 19, BARK);
      for (int i : {9, 17}) for (int j : {10, 18}) rect(x + i, y + j, 6, 6, FOAM);
      rect(x + 6, y + 25, 20, 2, OAK);
    }
  }
}

void wall(const Square& s) {
  const Zone z = s.world.zone;
  if (room(z) || z == HOLLOW) timber(s.x, s.y, s.seed(), z);
  else if (cave(z) || z == RUINS || z == HEIGHTS) bricks(s.x, s.y, s.seed(), z);
  else trees(s.x, s.y, s.seed(), z == WOODS);
}

void cabinet(int x, int y, Zone z) {
  constexpr uint8_t books[] = {POPPY, LEAF, WATER, ASH, PEACH};
  roundRect(x + 1, y + 1, 30, 30, BARK);
  roundRect(x + 2, y + 1, 28, 28, WOOD);
  for (int j : {3, 16}) {
    rect(x + 4, y + j, 24, 10, BARK);
    hline(x + 3, y + j + 10, 26, OAK);
    if (z == BAKERY) {
      for (int i : {6, 17}) {
        roundRect(x + i, y + j + 4, 9, 6, EARTH);
        hline(x + i + 1, y + j + 5, 5, PATH);
      }
    } else {
      for (int i = 0; i < 5; ++i) {
        const int h = 5 + (i + j) % 5;
        rect(x + 6 + 4 * i, y + j + 10 - h, 3, h, books[(i + j) % 5]);
        hline(x + 6 + 4 * i, y + j + 8, 3, PATH);
      }
    }
  }
}

void barrier(const Square& s) {
  const int x = s.x, y = s.y;
  const Zone z = s.world.zone;
  if (room(z) || z == HOLLOW) cabinet(x, y, z);
  else if (z == RUINS || z == HEIGHTS || cave(z)) {
    roundRect(x + 5, y + 22, 22, 8, SLATE);
    roundRect(x + 8, y + 5, 16, 21, ASH);
    rect(x + 10, y + 5, 4, 20, QUARTZ);
    roundRect(x + 4, y + 2, 24, 6, SLATE);
    roundRect(x + 4, y, 24, 5, QUARTZ);
    if (cave(z)) crystals(x + 1, y + 15, z);
    else blit(stone.sprite(), x + 15, y + 20);
  } else if (z == VILLAGE) {
    for (int j : {10, 21}) {
      rect(x, y + j, 32, 5, WOOD);
      rect(x, y + j, 32, 3, OAK);
    }
    for (int i : {5, 20}) {
      roundRect(x + i, y + 4, 7, 25, WOOD);
      roundRect(x + i, y + 4, 5, 23, OAK);
      roundRect(x + i, y + 4, 7, 4, PATH);
    }
  } else {
    blit(stump.sprite(), x + 4, y + 6);
    mushrooms(x + 16, y + 19);
  }
}

void terrain(const Square& s) {
  const char c = s.at(0, 0);
  if (c == '#') wall(s);
  else if (c == '~') water(s);
  else if (c == '+') bridge(s);
  else {
    ground(s, c);
    if (c == 'X') rock(s.x, s.y, s.seed(), s.world.zone);
    if (c == 'T') oak(s.x, s.y, s.world.zone, s.seed());
    if (c == 'F') barrier(s);
  }
}

void window(int x, int y, bool lit) {
  roundRect(x - 2, y - 2, 18, 16, BARK);
  for (int i : {0, 8}) {
    rect(x + i, y, 6, 5, lit ? SUN : FOAM);
    rect(x + i, y + 7, 6, 5, lit ? GOLD : WATER);
    line(x + i + 2, y + 3, x + i + 4, y + 1, MILK);
  }
  roundRect(x - 3, y + 13, 20, 4, WOOD);
  hline(x - 2, y + 13, 18, OAK);
}

void roof(int x, int y, int to) {
  const int base = to == BAKERY ? EMBER : to == LOFT ? MOLE : FIR;
  const int tile = to == BAKERY ? ORANGE : to == LOFT ? WATER : IVY;
  const int edge = to == BAKERY ? GOLD : to == LOFT ? FOAM : LIME;
  const int chimney = x + (to == BAKERY ? 14 : 66);
  rect(chimney, y + 2, 12, 14, SLATE);
  rect(chimney + 1, y + 2, 8, 11, ASH);
  roundRect(chimney - 1, y, 14, 4, QUARTZ);
  for (int j = 0; j < 6; ++j) {
    const int a = x + 12 - 2 * j, b = y + 6 + 5 * j;
    roundRect(a - 2, b, 76 + 4 * j, 9, BARK);
    roundRect(a, b, 72 + 4 * j, 7, base);
    roundRect(a, b, 71 + 4 * j, 4, tile);
    for (int i = 0; i < 7; ++i) {
      const int u = a + i * 10 + j * 2;
      hline(u + 1, b + 1, 4, edge);
      rect(u + 7, b + 2, 2, 3, base);
    }
  }
  roundRect(x + 11, y + 5, 74, 3, edge);
}

void house(int x, int y, int to, bool lit) {
  const bool lodge = to == LODGE;
  roundRect(x + 4, y + 20, 88, 42, BARK);
  rect(x + 6, y + 30, 84, 26, lodge ? OAK : PATH);
  for (int i : {7, 33, 59, 85}) rect(x + i, y + 32, 4, 25, WOOD);
  for (int i = 0; i < 7; ++i) roundRect(x + 6 + 12 * i, y + 57, 12, 4, ASH);
  roof(x, y, to);
  window(x + 15, y + 40, lit);
  window(x + 67, y + 40, lit);
  if (to == BAKERY) {
    for (int i = 0; i < 9; ++i)
      roundRect(x + 3 + i * 10, y + 33, 10, 6, i % 2 ? POPPY : MILK);
    roundRect(x + 37, y + 16, 22, 12, WOOD);
    roundRect(x + 39, y + 17, 18, 8, PATH);
    for (int i : {43, 48, 53}) line(x + i, y + 19, x + i - 2, y + 22, OAK);
  } else if (to == LOFT) {
    roundRect(x + 36, y + 13, 24, 19, WOOD);
    window(x + 41, y + 16, lit);
    for (int i = 0; i <= 12; ++i) hline(x + 48 - i, y + 2 + i, i * 2 + 1, MILK);
  } else {
    blit(hedge.sprite(), x + 2, y + 25);
    blit(hedge.sprite(), x + 69, y + 24, true);
    circle(x + 48, y + 20, 9, BARK);
    circle(x + 48, y + 20, 7, PATH);
    line(x + 48, y + 20, x + 48, y + 14, BARK);
    line(x + 48, y + 20, x + 52, y + 22, BARK);
  }
  blit(flower.sprite(), x + 6, y + 55);
  blit(flower.sprite(), x + 77, y + 53);
}

void threshold(int x, int y) {
  circle(x, y - 4, 10, BARK);
  rect(x - 10, y - 4, 21, 16, BARK);
  circle(x, y - 4, 8, INK);
  rect(x - 8, y - 4, 17, 14, INK);
  for (int i = -5; i <= 5; ++i) {
    const int r = 5 - (i < 0 ? -i : i);
    hline(x - r, y + i - 1, r * 2 + 1, GOLD);
  }
  rect(x, y - 4, 1, 7, MILK);
  hline(x - 1, y - 1, 3, MILK);
  roundRect(x - 10, y + 9, 21, 3, EARTH);
  roundRect(x - 12, y + 12, 25, 3, PATH);
}

void entrance(int x, int y, int to, bool lit) {
  if (to == HOLLOW) {
    blit(tree.sprite(), x - 30, y - 14);
    blit(tree.sprite(), x, y - 14, true);
    blit(hedge.sprite(), x - 20, y - 24);
    blit(hedge.sprite(), x, y - 25, true);
  } else if (to >= BAKERY) {
    house(x - 48, y - 48, to, lit);
  } else if (to >= MINE) {
    for (int i : {-15, 10}) {
      rect(x + i, y - 16, 6, 29, BARK);
      rect(x + i + 1, y - 15, 3, 26, OAK);
    }
    roundRect(x - 17, y - 21, 35, 8, BARK);
    rect(x - 16, y - 20, 33, 5, EARTH);
    crystals(x - 7, y - 30, Zone(to));
  } else {
    circle(x, y - 2, 14, SLATE);
    circle(x, y - 3, 12, QUARTZ);
    for (int i : {-14, 10}) {
      rect(x + i, y - 3, 5, 16, ASH);
      hline(x + i, y, 5, QUARTZ);
      hline(x + i, y + 7, 5, QUARTZ);
    }
  }
  threshold(x, y);
}

int firstTile(int p) { return p / TILE - (p % TILE < 0); }
}  // namespace

void landscape(const World& world, int left, int top, bool lit) {
  const int u = firstTile(left), v = firstTile(top);
  for (int j = v; j * TILE - top < gfx::H; ++j)
    for (int i = u; i * TILE - left < gfx::W; ++i)
      terrain({world, i, j, i * TILE - left, j * TILE - top});

  // A roof can still be visible when its door sits just outside the frame.
  for (int j = v; j * TILE - top < gfx::H + TILE; ++j)
    for (int i = u - 1; i * TILE - left < gfx::W + TILE; ++i) {
      const int to = exitTo(world.at(i, j));
      if (to >= 0) entrance(i * TILE - left + 16, j * TILE - top + 16, to, lit);
    }
}


constexpr Tile<38, 37> cottage(
  "........bbbbbb........................"
  ".......tVPPPVut......................."
  ".......tuuuuuut......................."
  "........tVVvut........................"
  "........tVvVut........................"
  "......bbbbbbbbbbbbbbbbbbbbbbbbb......."
  "......bGYYGGGYYGGGYYGGGYGGGYGOb......."
  ".....bGOOOOOOOOOOOOOOOOOOOOOOOOb......"
  ".....bGOoOOoOOOOoOOOOoOOOoOOOOob......"
  "....bGOoooooooOOoooooooOOoooOoOob....."
  "....bGGOOOOOOOOOOOOOOOOOOOOOOOOob....."
  "...bGOOOOoOOOoOOOOoOOOOoOOOOoOOoob...."
  "...bGOoooooooooOooooooooOoooooOoob...."
  "..bGGOOOOOOOOOOOOOOOOOOOOOOOOOOOoob..."
  "..bGOOOoOOOOoOOOOoOOOOOoOOOOoOOOoob..."
  ".bGOoooooooooooOooooooooOooooooOOoob.."
  ".bGGOOOOOOOOOOOOOOOOOOOOOOOOOOOOOoob.."
  "bGOOOoOOOOoOOOOoOOOOoOOOOoOOOOoOOOoob."
  "bOoooooooooOooooooooOooooooooOoooooob."
  "tbbbttbbbttbbbttbbbttbbbttbbbttbbbttt."
  ".ttttttttttttttttttttttttttttttttttt.."
  "...tbppppppppppppppppppppppppppPbt...."
  "...tcPPPPPPPPPPPPPPPPPbbbbbbPPPPbt...."
  "...tcPWbbbbbbbbbbWWWWbttttttbWWPbt...."
  "...tcPWtWWIbbIIWtWWWbttccccctbWPbt...."
  "...tcPWtWIwbbIwwtWWWbtchcchhctbWbt...."
  "...tcPWtbbbbbbbbtWWWbtchcchhctbWbt...."
  "...tcPWtIIwbbIIwtWWWbtchcchhctbWbt...."
  "...tcPWtIIwbbIIBtWWWbtchcchhGtbWbt...."
  "...tcPbchhhhhhhcbWWWbtchcchhYtbWbt...."
  "...tcPbbbbbbbbbbbWWWbtchcchhctbWbt...."
  "...tcPPPPPPPPPPPPPPPbtchcchhctbPbt...."
  "...tbbbbbbbbbbbbbbbbbtccccccctbbbt...."
  "...tVVvvvVVvvvvVVvVuuuVVVVVVVuuuut...."
  "...tuuuuuuuuuuuuuuuuvvuuuuuuuvvuuuu..."
  "...................uVVVVVVVVVVVu......"
  "...................uuuuuuuuuuuuu......");

constexpr Tile<12, 15> signpost(
  ".....bb....."
  ".ttbbbbbbtt."
  "tbPPPPPPPPbt"
  "tchhhWWhhhbt"
  "tchhWWWWhhbt"
  "tchWWWWWWcbt"
  "tchchWWchcbt"
  "tcbchWWchcct"
  ".tbbbbbbbbt."
  "..tttbbttt.."
  ".....tct...."
  ".....tht...."
  ".....tht...."
  ".....tct...."
  "....ssts....");

constexpr Cell bushes[] = {
  {38, 14}, {52, 7}, {72, 1}, {93, 3}, {109, 9}, {125, 15},
  {33, 26}, {18, 30}, {15, 43}, {4, 51}, {10, 65}, {4, 79}, {11, 94},
  {127, 25}, {143, 33}, {141, 48}, {153, 60}, {149, 71}, {158, 84}, {149, 94},
  {8, 108}, {151, 106}, {136, 113}
};
constexpr Cell daisies[] = {
  {32, 44}, {24, 46}, {132, 56}, {139, 62}, {21, 99},
  {29, 124}, {36, 128}, {133, 104}, {125, 124}, {130, 130},
  {34, 153}, {41, 160}, {37, 179}, {23, 200}, {36, 199}, {45, 203},
  {123, 172}, {130, 177}, {121, 183}, {116, 208}, {124, 211}, {121, 217},
  {41, 225}, {35, 308}, {27, 312}, {38, 317}, {128, 338}, {116, 345},
  {16, 374}, {8, 378}, {38, 385}, {33, 392}, {128, 401}, {137, 398}
};

static void grovePath(int top) {
  constexpr uint8_t center[] = {
    80, 79, 77, 78, 77, 74, 69, 66, 66, 68, 72, 76, 80, 80, 80, 80,
    80, 80, 80, 80, 80, 80, 82, 85, 88, 91, 92, 89, 85, 82, 79, 76,
    75, 76, 79, 82, 84, 85, 83, 81
  };
  gfx::roundRect(78, top + 116, 6, 3, EARTH);
  gfx::roundRect(71, top + 122, 5, 3, EARTH);
  gfx::roundRect(73, top + 127, 15, 8, PATH);
  gfx::roundRect(31, top + 189, 39, 11, PATH);
  gfx::roundRect(38, top + 187, 18, 15, PATH);
  gfx::roundRect(24, top + 371, 57, 12, PATH);
  gfx::roundRect(74, top + 391, 65, 11, PATH);
  gfx::roundRect(46, top + 369, 11, 15, PATH);
  gfx::roundRect(108, top + 389, 18, 15, PATH);
  int y = top + 132;
  for (int x : center) {
    if (y >= gfx::H) break;
    const int row = y - top;
    const int w = 12 + row % 5;
    gfx::roundRect(x - w, y, 2 * w, 10, PATH);
    if (row % 3) gfx::roundRect(x - 10 + row % 17, y + 2, 4 + x % 5, 2 + row % 3, EARTH);
    y += 8;
  }
  gfx::blit(cottage.sprite(), 3, top + 337);
  gfx::blit(cottage.sprite(), 120, top + 357, true);
  gfx::blit(stump.sprite(), 17, top + 178);
  gfx::blit(signpost.sprite(), 122, top + 144);
  gfx::blit(signpost.sprite(), 28, top + 211);
  gfx::blit(signpost.sprite(), 122, top + 313);
}

static void river(int y) {
  using namespace gfx;
  rect(0, y - 24, W, 48, MOLE);
  rect(0, y - 21, W, 42, WATER);
  for (int x = -3; x < W; x += 9) {
    const int dy = (x + 3) % 5;
    roundRect(x, y - 27, 10, 6 + dy, EARTH);
    roundRect(x, y - 28, 10, 5 + dy, LEAF);
    hline(x, y - 21 + dy, 6, FOAM);
    roundRect(x, y + 21 - dy, 10, 6 + dy, LEAF);
    hline(x, y + 20 - dy, 6, FOAM);
  }
  constexpr uint8_t ripples[] = {MILK, FOAM, MOLE, FOAM};
  for (int i = 0; i < 13; ++i) {
    const int x = (i * 17) % 39;
    hline(x, y - 16 + i * 3, 3 + i % 6, ripples[i % 4]);
    hline(x + 119, y + 16 - i * 3, 4 + i % 7, ripples[(i + 2) % 4]);
  }
  blit(stone.sprite(), 6, y - 29);
  blit(stone.sprite(), 141, y + 16, true);
  rect(30, y - 17, 100, 34, MOLE);
  rect(34, y - 31, 92, 64, BARK);
  for (int i = 0; i < 9; ++i) {
    const int row = y - 31 + 7 * i;
    roundRect(37, row, 86, 6, i % 3 ? EARTH : OAK);
    hline(39, row, 82, PATH);
    hline(43 + (i * 37) % 56, row + 3, 9 + i % 9, OAK);
    hline(47 + (i * 11) % 61, row + 2, 6, PATH);
    for (int x : {40, 118}) rect(x, row + 2, 2, 2, BARK);
  }
  for (int x : {34, 126}) {
    rect(x - 2, y - 31, 5, 62, WOOD);
    rect(x - 1, y - 31, 2, 62, PATH);
    for (int dy : {-31, 0, 31}) {
      roundRect(x - 4, y + dy - 5, 9, 13, BARK);
      rect(x - 2, y + dy, 4, 6, WOOD);
      roundRect(x - 4, y + dy - 5, 9, 6, OAK);
      roundRect(x - 3, y + dy - 4, 7, 4, PATH);
    }
  }
}

void grove(int scroll) {
  const int top = -scroll;
  gfx::clear(SHADE);
  gfx::circle(80, top + 83, 73, LEAF);
  gfx::rect(12, top + 101, 136, 347, LEAF);
  gfx::circle(80, top + 83, 65, LIME);
  gfx::rect(26, top + 101, 108, 347, LIME);
  gfx::circle(80, top + 83, 59, GRASS);
  gfx::rect(35, top + 101, 90, 347, GRASS);
  gfx::roundRect(68, top + 27, 23, 6, PATH);
  gfx::roundRect(74, top + 31, 17, 4, PATH);
  gfx::blit(tree.sprite(), 50, top + 6);
  gfx::blit(tree.sprite(), 80, top + 6, true);
  for (Cell p : bushes) gfx::blit(hedge.sprite(), p.x - 12, p.y + top - 8, p.x % 2);
  for (int y = 108; y + top < gfx::H; y += 12) {
    if (y + top < -22) continue;
    gfx::blit(hedge.sprite(), -3, y + top);
    gfx::blit(hedge.sprite(), 11 + y % 7, y + top + 6, true);
    gfx::blit(hedge.sprite(), 141, y + top, true);
    gfx::blit(hedge.sprite(), 120 + y % 7, y + top + 3);
  }
  gfx::blit(stone.sprite(), 28, top + 28);
  gfx::blit(stone.sprite(), 13, top + 79, true);
  gfx::blit(stone.sprite(), 26, top + 130);
  gfx::blit(stone.sprite(), 117, top + 25, true);
  gfx::blit(stone.sprite(), 134, top + 88);
  gfx::blit(stone.sprite(), 121, top + 126, true);
  gfx::blit(stone.sprite(), 125, top + 195);
  gfx::blit(stone.sprite(), 21, top + 322, true);
  constexpr Cell tufts[] = {
    {43, 45}, {98, 39}, {114, 52}, {66, 55}, {25, 72}, {130, 83},
    {45, 87}, {113, 107}, {24, 108}, {64, 120}, {94, 128}, {56, 134}
  };
  for (int offset : {0, 112, 249, 339}) {
    for (Cell p : tufts) {
      const int y = top + p.y + offset;
      tuft(p.x, y);
    }
  }
  grovePath(top);
  for (Cell p : daisies) gfx::blit(flower.sprite(), p.x - 4, top + p.y - 4);
  if (top + 270 - 36 < gfx::H) river(top + 270);
}

}  // namespace dawn::art
