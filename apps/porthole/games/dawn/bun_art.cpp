#include "bun_art.h"
#include "art.h"
#include <initializer_list>

namespace dawn::art {
namespace {
using namespace gfx;

// The same ears and bell peek out of the loaf before the rescue.
constexpr Tile<29, 24> loaf(
  "....tttt.............tttt...."
  "....tPPhtt.........tthPPt...."
  "....tcNNPtttttttttttPNNct...."
  ".....tbttcPPPPPPPPhcttbt....."
  "......tPPWPPchPPchPPhct......"
  ".....tPWWPhcWPhcWPhcWPhb....."
  "....tPWPPhcWPhcWPhcWPhhhb...."
  "...tPPPGGPhPGGPhPGGPhGGhct..."
  "..tPPGGGGGGGGGGGGGGGGGGOOct.."
  "..tPGGGPGGGGGGGGGGGGGPGGOOb.."
  ".tPGGGG##GGGGGGGGGGG##GGGOot."
  ".tPGGGG#WGGGGGGGGGGG#WGGGOot."
  ".tPGGGG##GGGGGGGGGGG##GGGOot."
  ".thGGnNNNGG##GGG##GGNNNGooot."
  ".tOGGGGGGGGG#####GGGGGOOOoct."
  "..tOGGGGGGGGGGGGGGGGOOOoocb.."
  "..tcOOOGGGGGGGGGGGOOOooccct.."
  "...tbcoOOOOOOOOOOOooccbbbt..."
  "....ttbccooooo#oooccbbttt...."
  "......ttbbcc##Y##bbbttt......"
  "........ttt#YWWYG#ttt........"
  "...........#YYGGG#..........."
  "..........#WYYYYGG#.........."
  "...........###G###...........");

constexpr Tile<13, 15> crust(
  "......ttt...."
  "....ttPPPt..."
  "...tPWWPht..."
  "..tPWPPhcPt.."
  ".tPPPGGGhPt.."
  ".tPGGGGGGht.."
  "tPGGGGGPhPPt."
  "tPGGGGGhPWPt."
  "thGGGGGOhPPt."
  "tOGGGGGGOhPt."
  ".tOGGGGGhPPt."
  ".tcOOOGGOht.."
  "..tbcoooct..."
  "...ttbcct...."
  ".....ttt.....");

constexpr Tile<21, 18> stump(
  "......ttttttttt......"
  "....ttPPPWWPPPPtt...."
  "..ttPPpcccccccpPPtt.."
  ".tPPpcPPPPPPPPPcpPht."
  ".tPpcPPPPPPPPPPPcpct."
  "tWPcPPPPPPPPPPPPPchbt"
  "tPPcPPPPPPPPPPPPPchbt"
  "thPpcPPPPPPPPPPPcphbt"
  "tchPpcPPPPPPPPPcpPhbt"
  "tbchPPpcccccccpPPhcbt"
  "ttbcchPPPPPPPPPhccbbt"
  ".thctbbcccccccbbctbt."
  ".tcbhctbbhbbchcbctbt."
  ".thbhctchhcbchcbtbbt."
  ".tcbhbtchbcbcbcbtcbt."
  "tbhccbtbhbbbbbcbbcbtt"
  "tbbtbctbbbbtbbbttbbbt"
  ".tt.ttttttttttt.tttt.");

constexpr Tile<23, 28> pine(
  "...........l..........."
  "..........lmf.........."
  ".........llmfd........."
  ".........lmffd........."
  "........lmmfffd........"
  ".......llmmffffd......."
  "......lmmmffddffd......"
  ".....lmffdffdddddd....."
  ".......ffdddddff......."
  "......llmmffffdfd......"
  ".....llmmmfffdfffd....."
  "....llmmmfffdfffffd...."
  "...lmmmfmmfffddffffd..."
  "..mmffffddffdddddfffd.."
  ".....ffddddddddddd....."
  "....llmmmffffffdffd...."
  "...llmmmffmfffdffffd..."
  "..llmmmfmmfffdfffdffd.."
  ".llmmffmmffffdffffdffd."
  "mmmfffdfffffdddffffdffd"
  "..ffddddfffdddddfffdd.."
  "....ddd..ddbbb..ddd...."
  ".........tcbtb........."
  ".........tbbtt........."
  ".........tbbtt........."
  "........ttbbttt........"
  ".......tcbttbbbt......."
  "......tttt..ttttt......");

constexpr Tile<15, 15> boulder(
  ".....wwWWww...."
  "...wwjjjjjjw..."
  "..wjVPPPVvvjw.."
  ".wjVPVVVVvvujw."
  ".jVVVVVvvvuuuj."
  "jVVVVvvujjuuuuj"
  "jvvvvvujvuuujjj"
  "jvvvuuujjuujjjj"
  "juuuuuujjujjjdj"
  "wjjjjjjjjjjjjjw"
  ".wWWWwwjjwWWww."
  "..ww.wwWWwww.w."
  "...w.W.ww.w...."
  ".....w....W...."
  "..........w....");

constexpr Tile<9, 13> reeds(
  ".....bc.."
  ".....bc.."
  "..bc.bc.."
  "..bc.b..."
  "..bc.m..g"
  "...m.m.ll"
  "g..fmm.lf"
  "ll.fmmmf."
  ".lmgmmmf."
  "..mmgmff."
  "..ffgmf.."
  ".wwfffww."
  "....ww...");

void spark(int x, int y, bool bright) {
  hline(x - 1, y, 3, SUN);
  rect(x, y - 1 - bright, 1, bright ? 5 : 3, SUN);
  pixel(x, y, MILK);
}

void shop(int x, int y, bool bakery) {
  roundRect(x - 15, y + 25, 34, 4, SHADOW);
  roundRect(x - 15, y + 8, 32, 19, WOOD);
  rect(x - 13, y + 14, 28, 11, PATH);
  for (int k = 0; k < 4; ++k) {
    const int l = x - 11 + k * 7;
    rect(l, y + 16, 6, 8, BARK);
    rect(l + 1, y + 18, 4, 4, GOLD);
    hline(l + 1, y + 18, 4, SUN);
  }
  for (int j = 0; j < 4; ++j) {
    const int a = x - 11 - 2 * j, b = y + 3 * j;
    roundRect(a, b, 23 + 4 * j, 5, bakery ? RUSSET : MOLE);
    hline(a + 1, b, 21 + 4 * j, bakery ? ORANGE : WATER);
    for (int t = a + 4; t < x + 10 + 2 * j; t += 6) hline(t, b + 1, 3, bakery ? GOLD : FOAM);
  }
  if (!bakery) return;
  for (int i = -3; i <= 3; ++i) roundRect(x + 5 * i - 2, y + 12, 5, 5, i % 2 ? MILK : POPPY);
  roundRect(x - 9, y + 4, 19, 7, BARK);
  roundRect(x - 7, y + 5, 15, 5, PATH);
  for (int i : {-4, 0, 4}) line(x + i + 1, y + 6, x + i - 1, y + 8, OAK);
}

void meadow(bool woods) {
  clear(woods ? SHADE : FIR);
  circle(80, 80, 76, woods ? FIR : LEAF);
  circle(80, 80, 69, woods ? IVY : LIME);
  circle(80, 80, 62, woods ? LEAF : GRASS);
  constexpr int fork[] = {26, 26, 25, 20, 14, 8, 0};
  const int path = woods ? LIME : PATH;
  for (int side : {-1, 1}) {
    int y = 28;
    for (int dx : fork) {
      roundRect(68 + dx * side, y, 25, 13, path);
      y += 7;
    }
  }
  constexpr int tail[] = {60, 58, 58, 61, 64, 65, 62, 58};
  for (int j = 0; j < 8; ++j) {
    const int x = tail[j], y = 74 + j * 12;
    roundRect(x, y, 38, 16, path);
    if (j % 3) roundRect(x + 3 + j * 13 % 26, y + 5, 6, 3, woods ? LEAF : EARTH);
  }
  for (Cell p : {Cell{36, 57}, {23, 88}, {53, 102}, {117, 51}, {104, 97}, {132, 91}}) {
    line(p.x - 2, p.y - 1, p.x, p.y + 1, woods ? IVY : LIME);
    line(p.x, p.y + 1, p.x + 2, p.y - 2, woods ? IVY : LIME);
  }
}

void daisy(int x, int y) {
  roundRect(x - 4, y + 1, 9, 5, FIR);
  roundRect(x - 4, y, 7, 4, IVY);
  circle(x, y, 2, x % 2 ? ROSE : MILK);
  pixel(x, y, GOLD);
}

void bank(int side, int top) {
  constexpr int edge[] = {0, 1, 2, 1, -1, -2, -2, -1};
  for (int j = 0; j < 8; ++j) {
    const int y = top + 16 * j;
    const int x = 80 + side * (43 + edge[j]);
    roundRect(x - 12, y, 25, 20, MOLE);
    roundRect(x - 10, y, 21, 19, EARTH);
    roundRect(x - 9 + side * 2, y, 19, 19, GRASS);
    hline(x + side - 2, y + 6, 4, LIME);
    if (j % 3 == 1) blit(reeds.sprite(), x - side * 10 - 4, y - 1, side > 0);
  }
  const int x = 80 + side * 58;
  for (int y : {0, 23, 56, 93}) {
    blit(pine.sprite(), x - 11 + 13 * side, top + y);
    blit(pine.sprite(), x - 12, top + y + 9);
  }
  for (int y : {10, 41, 83, 113}) daisy(x - 4 * side + y % 2, top + y);
}
}  // namespace

void lane(bool woods, int beat) {
  meadow(woods);
  for (Cell p : {Cell{14, 47}, {5, 66}, {7, 107}, {23, 132}, {51, 149}, {106, 153},
                 {140, 132}, {152, 111}, {157, 83}, {151, 63}, {138, 39}}) {
    blit(pine.sprite(), p.x - 11, p.y - 26);
  }
  if (woods) {
    for (Cell p : {Cell{32, 41}, {48, 25}, {64, 33}, {86, 26}, {111, 28}, {123, 39}})
      blit(pine.sprite(), p.x - 11, p.y - 26);
  } else {
    shop(39, 10, true);
    shop(121, 10, false);
  }
  for (Cell p : {Cell{24, 48}, {15, 78}, {18, 109}, {38, 124}, {118, 126}, {137, 106}, {142, 65}, {128, 45}}) {
    daisy(p.x, p.y);
    if (woods) spark(p.x + 3, p.y - 7, ((beat >> 8) + p.y) % 4 == 0);
  }
}

void stream(int scroll) {
  clear(IVY);
  rect(44, 0, 73, H, WATER);
  for (int side : {-1, 1}) {
    const int offset = (scroll + (side > 0 ? 38 : 0)) % 128;
    for (int y = offset - 128; y < H; y += 128) bank(side, y);
  }
  // The current runs past the banks at twice their speed.
  for (int y = (scroll % 32) * 2 - 64; y < H; y += 64) {
    for (Cell p : {Cell{55, 6}, {84, 17}, {70, 35}, {105, 40}}) {
      const int d = p.x == 55 || p.x == 84 ? 1 : -1;
      rect(p.x, y + p.y - 4, 2, 6, FOAM);
      roundRect(p.x - 1, y + p.y + 1, 4, 5, FOAM);
      hline(p.x - 1, y + p.y + 5, 4, MILK);
      rect(p.x + 4 * d, y + p.y + 7, 2, 2, FOAM);
      rect(p.x + 8 * d, y + p.y + 14, 1, 6, FOAM);
      rect(p.x + 8 * d, y + p.y + 22, 1, 2, FOAM);
    }
  }
}

void shoal(int y, bool gapLeft) {
  const int x = gapLeft ? 76 : 45;
  roundRect(x, y - 6, 40, 14, MOLE);
  blit(boulder.sprite(), x, y - 7);
  blit(boulder.sprite(), x + 25, y - 8);
  blit(boulder.sprite(), x + 13, y - 5);
}

void honey(int x, int y) {
  roundRect(x - 6, y + 5, 14, 4, SHADOW);
  token(1, x, y);
  spark(x - 7, y - 6, true);
}

void post(int x, int y, bool lit) {
  roundRect(x - 9, y + 6, 21, 5, SHADOW);
  blit(stump.sprite(), x - 10, y - 8);
  const int ink = lit ? MILK : BARK;
  if (lit) {
    roundRect(x - 7, y - 6, 15, 8, FIR);
    roundRect(x - 6, y - 7, 13, 10, IVY);
    hline(x - 5, y - 7, 11, LIGHT);
  }
  roundRect(x - 3, y - 3, 7, 4, ink);
  for (int d : {-4, 4}) rect(x + d - 1, y - 5, 2, 2, ink);
  rect(x - 1, y - 6, 2, 2, ink);
}

void bun(int x, int y, int beat, int crack) {
  const int step = (static_cast<unsigned>(beat) / 96) % 4;
  roundRect(x - 10, y + 8, 22, 5, SHADOW);
  if (crack == 2) {
    blit(crust.sprite(), x - 24, y - 4);
    blit(crust.sprite(), x + 12, y - 4, true);
    deer(x, y, true);
    spark(x - 20, y - 8, step < 2);
    spark(x + 20, y - 10, step >= 2);
    return;
  }
  constexpr int hop[] = {0, 1, 2, 1};
  for (int d : {-1, 1}) {
    const int foot = x + d * (step % 2 ? 7 : 10), h = y + 7 - (step == 1 + d ? 2 : 0);
    roundRect(foot - 3, h, 7, 5, INK);
    hline(foot - 2, h + 1, 5, OAK);
  }
  const int top = y - 12 - hop[step];
  blit(loaf.sprite(), x - 14, top);
  if (crack == 1) {
    constexpr int seam[] = {0, 0, -1, -2, -1, 0, 1, 2, 1, 0, -1, -2, -1, 0, 1, 2, 1, 0};
    for (int j = 0; j < 18; j++) {
      if (j >= 9 && j <= 12) continue;
      hline(x + seam[j] - 1, top + j + 2, 3, BARK);
      pixel(x + seam[j], top + j + 2, MILK);
    }
    spark(x - 14, y - 1, step < 2);
    spark(x + 14, y + 1, step >= 2);
  }
}
}  // namespace dawn::art
