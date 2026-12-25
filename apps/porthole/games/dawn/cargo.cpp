#include "river.h"
#include "art.h"
#include "bun_art.h"
#include <algorithm>

namespace dawn {
namespace {
using namespace art;
using namespace gfx;

enum Load { FAMILY, ROPE, WHEEL, FLOUR, CHIMNEY };
struct Deck {
  Load load;
  int across;  // The other player steers along the river.
  const char* tiles;
};
constexpr int UNDO = 15, PREVIOUS = 16, BLOCKED = 31;  // Each half holds one 5 × 3 deck and a flag.

// x = load, O = socket, * = both. A post lets one load wait while its companions catch up.
Deck deck(const River& r) {
  switch (r.stage) {
    case 4: return {FAMILY, 0, ".#..#" "O.#xO" "...x."};
    case 6: return {ROPE, 1, "#x.#." ".xOO." "#...."};
    case 9: return {WHEEL, 0, "...##" "....O" "..#x*"};
    case 13:
      if (r.route == FERRY) return {FAMILY, 1, ".xx#." ".##.O" "O.Ox."};
      return {FLOUR, 0, "..O.x" ".#.#O" "..#*x"};
    default: return {CHIMNEY, 1, "..#O." ".xO#." "x#.*."};
  }
}

bool loaded(char c) { return c == 'x' || c == '*'; }
bool socket(char c) { return c == 'O' || c == '*'; }

bool slides(Load kind, bool across) {
  return kind == WHEEL || kind == CHIMNEY || (across ? kind == FLOUR : kind == ROPE);
}

bool freeStep(const River& r, Deck d, int at, int step) {
  const int to = at + step;
  if (to < 0 || to >= 15 || (step == 1 && at % 5 == 4) || (step == -1 && at % 5 == 0)) return false;
  return !r.data[to] && d.tiles[to] != '#';
}

bool shift(River& r, Deck d, int step) {
  const bool roll = slides(d.load, step == 1 || step == -1);
  bool changed = false;
  // Move the leading load first. Followers can use the space it just left.
  for (int i = 0; i < 15; ++i) {
    const int from = step < 0 ? i : 14 - i;
    if (!r.data[from]) continue;
    int at = from;
    while (freeStep(r, d, at, step)) {
      at += step;
      if (!roll) break;
    }
    if (from == at) continue;
    r.data[from] = 0;
    r.data[at] = 1;
    changed = true;
  }
  return changed;
}

constexpr Tile<12, 13> apple(
  ".....t..ff.."
  ".....tflmf.."
  ".....tmff..."
  "..tttttttt.."
  ".tnnrrrrrrt."
  "tnWWrrrrrrRt"
  "trWrrrrrrrRt"
  "trrrrrrrrRRt"
  "trrrrrrrRRRt"
  ".trrrrrRRRt."
  ".tRrrrRRRRt."
  "..tRRttRRt.."
  "...tt..tt...");

constexpr Tile<14, 15> sack(
  "...ttt..ttt..."
  "...tPhttPht..."
  "....thPPht...."
  "....tbbbbt...."
  "...thPPPPht..."
  "..tPWWPPPpht.."
  ".tPWWPPcPPpht."
  ".tPWPPccPPpht."
  "tPWPPcPcPcPpht"
  "tPWPPcPccPPpht"
  "tPPPPPccPPppht"
  "thPPPPcPPpphct"
  ".thpppppphhct."
  "..tcccccccct.."
  "...tttttttt...");

void wheel(int x, int y) {
  circle(x, y, 8, INK);
  circle(x, y, 7, PATH);
  circle(x, y, 5, WOOD);
  for (int d : {-1, 1}) line(x - 4, y - d * 4, x + 4, y + d * 4, PATH);
  rect(x - 1, y - 6, 3, 13, OAK);
  rect(x - 6, y - 1, 13, 3, OAK);
  circle(x, y, 3, BARK);
  circle(x, y, 2, GOLD);
  pixel(x - 1, y - 1, MILK);
}

void chimney(int x, int y) {
  rect(x - 6, y - 6, 13, 14, INK);
  for (int i = -4; i <= 4; i += 4) {
    rect(x - 5, y + i, 11, 3, EMBER);
    rect(x - 5, y + i, 8, 3, ORANGE);
    rect(x + i / 2, y + i, 1, 3, BARK);
  }
  roundRect(x - 8, y - 8, 17, 5, INK);
  rect(x - 7, y - 7, 15, 3, FOX);
  hline(x - 6, y - 7, 12, MILK);
  hline(x - 4, y - 3, 3, PATH);
  hline(x - 4, y + 1, 2, PATH);
}

void cargo(Load load, int x, int y, int beat) {
  switch (load) {
    case FAMILY: kit(x, y - (beat / 480 + x / 24) % 2); break;
    case WHEEL: case ROPE: wheel(x, y); break;
    case FLOUR: blit(sack.sprite(), x - 7, y - 7); break;
    case CHIMNEY: chimney(x, y); break;
  }
}

void plank(int x, int y, Load load) {
  const bool roof = load == FAMILY;
  for (int j = -10; j <= 4; j += 7) {
    roundRect(x - 11, y + j, 23, 6, roof ? FOX : WOOD);
    hline(x - 10, y + j, 21, roof ? EMBER : RUSSET);
    hline(x + j / 2, y + j + 2, 6, BARK);
  }
  if (load == ROPE) {
    rect(x - 1, y - 11, 3, 22, WOOD);
    for (int j = -10; j <= 9; j += 4) line(x - 1, y + j + 1, x + 1, y + j, PATH);
  }
}

void pad(int x, int y, bool full, int beat) {
  circle(x, y, 10, full ? LIME : SUN);
  circle(x, y, 8, full ? IVY : INK);
  if (!full) {
    ring(x, y, 6, OAK);
    const int glow = 1 + (beat / 300) % 2;
    rect(x - 6, y - 7 - glow, 1, 2 * glow + 1, MILK);
    hline(x - 6 - glow, y - 7, 2 * glow + 1, MILK);
  }
}

void table(const River& r, Deck d, int beat) {
  roundRect(18, 35, 125, 70, INK);
  roundRect(19, 36, 123, 67, BARK);
  for (int i = 0; i < 15; ++i) {
    const int x = 32 + 24 * (i % 5), y = 47 + 22 * (i / 5);
    plank(x, y, d.load);
    if (d.tiles[i] == '#') {
      roundRect(x - 10, y - 9, 21, 19, SHADE);
      roundRect(x - 9, y - 9, 19, 15, SLATE);
      rect(x - 8, y - 8, 17, 3, ASH);
      rect(x - 7, y - 8, 8, 2, QUARTZ);
      line(x - 4, y + 2, x + 1, y - 3, INDIGO);
    }
    if (socket(d.tiles[i])) pad(x, y, r.data[i], beat);
    else if (r.data[i]) roundRect(x - 8, y + 4, 17, 6, INK);
    if (r.data[i]) cargo(d.load, x, y, beat);
  }
}

void arrow(int x, int y, bool across, int sign, int ink) {
  for (int i = -6; i <= 6; ++i) {
    const int off = sign * (3 - (i < 0 ? -i : i));
    if (across) hline(x + off - 2, y + i, 5, ink);
    else rect(x + i, y + off - 2, 1, 5, ink);
  }
}

bool button(const River& r, Deck d, int me, int sign) {
  const bool across = me == d.across;
  const int x = 80 + 40 * sign;
  River after = r;
  const bool active = shift(after, d, across ? sign : sign * 5);
  roundRect(x - 18, 106, 37, 23, INK);
  roundRect(x - 16, 108, 33, 18, active ? (me ? MOLE : FOX) : INDIGO);
  hline(x - 15, 108, 31, active ? (me ? FOAM : PEACH) : SLATE);
  const int ink = active ? MILK : ASH;
  if (d.load == FAMILY) {
    circle(x - sign * 7, 117, 7, active ? MILK : ASH);
    blit(apple.sprite(), x - 6 - sign * 7, 110);
    arrow(x + sign * 7, 117, across, sign, ink);
  } else if (slides(d.load, across)) {
    for (int offset : {-4, 4})
      arrow(x + (across ? offset : 0), 117 + (across ? 0 : offset), across, sign, ink);
  } else arrow(x, 117, across, sign, ink);
  return active;
}

void undoButton() {
  roundRect(62, 106, 37, 23, INK);
  roundRect(64, 108, 33, 19, INDIGO);
  rect(76, 111, 10, 2, SUN);
  rect(85, 112, 2, 4, SUN);
  for (int i = 0; i < 4; ++i) rect(74 + i, 112 - i, 1, 1 + i * 2, SUN);
  textCentered(80, 117, "Undo", MILK);
}

// Show where the next slide would end without committing either child to it.
void preview(River r, Deck d, int me, int sign) {
  const River before = r;
  shift(r, d, me == d.across ? sign : sign * 5);
  frame(80 + sign * 40 - 17, 107, 35, 21, SUN);
  for (int i = 0; i < 15; ++i) {
    if (r.data[i] && !before.data[i])
      frame(22 + i % 5 * 24, 37 + i / 5 * 22, 21, 21, SUN);
  }
}

bool validDeck(Deck d, const uint8_t* cells) {
  int missing = 0;
  for (int i = 0; i < 15; ++i) {
    if (cells[i] > 1 || (cells[i] && d.tiles[i] == '#')) return false;
    missing += loaded(d.tiles[i]) - cells[i];
  }
  return !missing;
}
}  // namespace

void loadCargo(River& r) {
  const Deck d = deck(r);
  for (int i = 0; i < 15; ++i) r.data[i] = loaded(d.tiles[i]);
  r.data[UNDO] = r.data[BLOCKED] = 0;
}

bool validCargo(const River& r) {
  const Deck d = deck(r);
  return validDeck(d, r.data) && r.data[BLOCKED] <= 2 && r.data[UNDO] <= 1 &&
         (!r.data[UNDO] || validDeck(d, r.data + PREVIOUS));
}

bool moveCargo(River& r, Touch tap) {
  if (tap.y < 106 || tap.y > 128) return false;
  if (r.data[UNDO] && tap.x >= 62 && tap.x <= 98) {
    std::copy_n(r.data + PREVIOUS, 15, r.data);
    r.data[UNDO] = r.data[BLOCKED] = 0;
    return false;
  }
  const int sign = tap.x < 80 ? -1 : 1;
  const int dx = tap.x - (80 + sign * 40);
  if (dx < -18 || dx > 18) return false;
  const Deck d = deck(r);
  const River before = r;
  if (!shift(r, d, tap.seat == d.across ? sign : sign * 5)) {
    if (r.data[BLOCKED] < 2) ++r.data[BLOCKED];
    return false;
  }
  r.data[BLOCKED] = 0;
  std::copy_n(before.data, 15, r.data + PREVIOUS);
  r.data[UNDO] = 1;
  for (int i = 0; i < 15; ++i)
    if (r.data[i] && !socket(d.tiles[i])) return false;
  return true;
}

const char* drawCargo(const River& r, int me, int beat) {
  const Deck d = deck(r);
  stream(beat / 240);
  table(r, d, beat);
  const bool first = button(r, d, me, -1);
  const bool second = button(r, d, me, 1);
  if (r.data[UNDO]) undoButton();
  else {
    if (d.load == CHIMNEY) token(7, 91, 117 + beat / 340 % 2);
    hero(me, d.load == CHIMNEY ? 70 : 80, 116, false);
  }
  if (!first && !second) return me ? "Fox can move!" : "Mole can move!";
  if (r.data[BLOCKED] == 2 && beat / 600 % 2) preview(r, d, me, first ? -1 : 1);
  if (d.load == FAMILY) return "Lure to rings";
  if (d.load == CHIMNEY) return "Lift for bell";
  if (d.load == ROPE) return "Pull to rings";
  return d.load == FLOUR ? "Fill the lift" : "Roll to rings";
}
}  // namespace dawn
