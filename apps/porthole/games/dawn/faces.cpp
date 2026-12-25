#include "faces.h"
#include "art.h"
#include "bun_art.h"
#include "gfx.h"
#include "mine.h"
#include "river.h"
#include "trial.h"

// Whoever needs the pair, small enough for the star and the list of quests.
namespace dawn {
namespace {
using namespace gfx;
using namespace art;

constexpr Tile<15, 13> LOAF(
  "....#######...."
  "..##PPPPPPP##.."
  ".#PWWPPPPPPPp#."
  "#PWPPcPPcPPppp#"
  "#PPPcPPcPPPppo#"
  "#PPPPPPPPPPppo#"
  "#pPP##PP##Pppo#"
  "#pPP##PP##Pppo#"
  "#ppNNPPPPNNpoo#"
  "#oppP####Pppoo#"
  ".#oppPnnPppoo#."
  "..##oooooooo#.."
  "....########...");

constexpr Tile<19, 15> ELK(
  ".PP.P.........P.PP."
  ".PPPPP.......PPPPP."
  "..PPPPP.###.PPPPP.."
  "....PPP#ccc#PPP...."
  ".....##ccccc##....."
  "..##hhcccccccbb##.."
  "...##c##ccc##c##..."
  "....#c##ccc##c#...."
  "....#ccccccccb#...."
  "....#cPPPPPPPb#...."
  "...#PPPPPPPPPPp#..."
  "...#PP#PPPPP#Pp#..."
  "...#PPPPPPPPPPp#..."
  "....#ppPrrPppp#...."
  ".....#########.....");
}  // namespace

void portrait(int who, int x, int y, int beat) {
  switch (who) {
    case BUN: blit(LOAF.sprite(), x - 7, y - 6); break;
    case BEAVER: kit(x, y); break;
    case HARE: token(10, x, y); break;
    case BADGER: badger(x, y + 6, false); break;
    case GHOST: ghost(0, x, y, beat); break;
    case MOOSE: blit(ELK.sprite(), x - 9, y - 7); break;
    case KITS: baby(x, y + 8, beat); break;
    default: deer(x, y, false);
  }
}

void neighbor(int who, int x, int y, int beat) {
  if (who == BADGER) return badger(x, y + 9, true);
  if (who == KITS) beaverHome(x, y + 8, beat);
  portrait(who, x, y, beat);
}

// Five short rays and a round window. It has to read as a star with somebody in it.
void faceStar(const Target& t, int x, int y, int beat) {
  constexpr Cell ray[] = {{0, -10}, {10, -3}, {6, 8}, {-6, 8}, {-10, -3}};
  for (int grow : {2, 0}) {
    for (Cell r : ray) circle(x + r.x * 6 / 5, y + r.y * 6 / 5, 3 + grow, grow ? INK : SUN);
    circle(x, y, 11 + grow, grow ? INK : SUN);
  }
  circle(x, y, 10, LEAF);
  if (t.spot == BEAVERS) return portrait(KITS, x, y, beat);
  if (t.zone == HOLLOW && t.spot == 1) return portrait(STAG, x, y, beat);
  if (t.spot == 1 && bellIndex(t.zone) >= 0) return portrait(bellIndex(t.zone), x, y, beat);
  token(kind(t.zone, t.spot), x, y);
}
}  // namespace dawn
