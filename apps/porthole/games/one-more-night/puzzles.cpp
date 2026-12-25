#include "puzzles.h"
#include <algorithm>
#include <cstring>
#include <cstdlib>
#include "gfx565.h"
#include "ground.h"
#include "palette.h"
#include "ui.h"
#include "uk_fonts.h"

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")  // Native tiles and the sunrise palette run over whole panels.
#endif

namespace island {
namespace {
constexpr int PANEL = gfx565::W;
constexpr uint16_t INK = rgb888_to_565(0x112340), CREAM = rgb888_to_565(0xfff5d8);
constexpr uint16_t GOLD = rgb888_to_565(0xffca71), MINT = rgb888_to_565(0x8fdfd0);
constexpr Progress INITIAL{};

int tileAt(const Input& in) {
  if (!in.hit(36, 51, 88, 88)) return -1;
  return (in.x >= 80) + 2 * (in.y >= 95);
}

int cellAt(const Input& in) {
  if (!in.hit(35, 91, 91, 37)) return -1;
  return (in.x >= 66) + (in.x >= 96) + 3 * ((in.y >= 103) + (in.y >= 116));
}

void dab(Progress& p, int cell, TripStats& stats) {
  if (p.paint & (1 << cell)) return;
  p.paint |= 1 << cell;
  stats.note(Action::Paint);
}

void brush(Progress& p, int previous, int cell, TripStats& stats) {
  if (cell < 0) return;
  // A fast swipe can cross the whole wall between two touch samples.
  if (previous >= 0) {
    const int x = cell % 3, y = cell / 3, px = previous % 3, py = previous / 3;
    if (std::max(std::abs(x - px), std::abs(y - py)) == 2)
      dab(p, (x + px) / 2 + 3 * ((y + py) / 2), stats);
  }
  dab(p, cell, stats);
}

// The sunrise slider rests on three stops: dark, first light and sunrise.
constexpr int STOP = 174, STOPS = 66;

int tailAt(const Input& in) {
  int hit = -1;
  for (int i = 0; i < 3; i++)
    if (in.hit(9 + 48 * i, i == 1 ? 85 : 68, 46, 28)) hit = i;
  return hit;
}
}  // namespace

bool Progress::valid() const {
  unsigned seen = 0;
  for (int i = 0; i < 4; i++) {
    if (order[i] >= 4 || tiles[i] >= 4) return false;
    seen |= 1u << order[i];
  }
  return seen == 15 && paint <= 511;
}

bool Progress::aligned() const {
  for (int i = 0; i < 4; i++)
    if (order[i] != i || tiles[i]) return false;
  return true;
}

void Puzzles::reset(Kind kind) {
  *this = {};
  kind_ = kind;
  if (kind == BALCONY) { focus_ = 0; slide_ = STOP; }
}

Puzzles::Result Puzzles::tiles(const Input& in, Progress& p, TripStats& stats) {
  target_ = tileAt(in);
  if (in.pressed) {
    source_ = target_;
    dragging_ = false;
  }
  if (source_ < 0) {
    if (in.tap) stats.note(Action::Miss);
    return IDLE;
  }
  dx_ = 3 * (in.x - in.downX);
  dy_ = 3 * (in.y - in.downY);
  constexpr int slop = 3 * InputTracker::TAP_PX;
  if (dx_ * dx_ + dy_ * dy_ > slop * slop) dragging_ = true;
  if (!in.released) return IDLE;
  const int from = source_;
  source_ = -1;
  const bool moved = dragging_;
  dragging_ = false;
  if (from == target_ && !moved) {
    p.tiles[from] = (p.tiles[from] + 1) % 4;
    stats.note(Action::Turn);
  } else if (target_ >= 0 && target_ != from && moved) {
    std::swap(p.order[from], p.order[target_]);
    std::swap(p.tiles[from], p.tiles[target_]);
    stats.note(Action::Swap);
  } else {
    stats.note(Action::Cancel);
    return IDLE;
  }
  return p.aligned() ? SOLVED : CHANGED;
}

Puzzles::Result Puzzles::paint(const Input& in, Progress& p, TripStats& stats) {
  const bool button = in.hit(50, 23, 60, 22);
  const int cell = cellAt(in);
  if (in.pressed) {
    before_ = p.paint;
    dragging_ = !button;
    lastCell_ = -1;
  }
  const auto was = p.paint;
  if ((button && in.released && !dragging_) || in.tapIn(63, 128, 50, 15)) {
    for (int i = 0; i < 9; i++)
      if (!(p.paint & (1 << i))) { dab(p, i, stats); break; }
  }
  if (dragging_ && in.down) {
    brush(p, lastCell_, cell, stats);
    lastCell_ = cell;
  }
  if (in.released) {
    if (dragging_ && before_ == p.paint) stats.note(Action::Miss);
    dragging_ = false;
  }
  if (was == p.paint) return IDLE;
  return p.paint == 511 ? SOLVED : CHANGED;
}

Puzzles::Result Puzzles::camera(const Input& in, TripStats& stats) {
  const bool shutter = in.tapInCircle(80, 137, 13);
  pressed_ = ui::pressing(in, 80, 137, 13);
  if (kind_ == BALCONY) {
    const bool track = in.hit(50, 16, 60, 24);
    if (in.pressed) dragging_ = track;
    if (dragging_) {
      slide_ = std::clamp(3 * in.x + 1, STOP, STOP + 2 * STOPS);
      focus_ = (slide_ - STOP + STOPS / 2) / STOPS;
      hint_ = false;
      if (in.released) { dragging_ = false; slide_ = STOP + STOPS * focus_; }
      return IDLE;
    }
  } else {
    const int tail = tailAt(in);
    if (in.tap && tail >= 0) {
      focus_ = tail;
      hint_ = false;
      return IDLE;
    }
  }
  if (shutter) {
    if (focus_ == (kind_ == BOAT ? 0 : 2)) return SOLVED;
    hint_ = true;
    stats.note(Action::Retry);
  } else if (in.tap) stats.note(Action::Miss);
  return IDLE;
}

Puzzles::Result Puzzles::compare(const Input& in, TripStats& stats) {
  const bool track = in.hit(0, 52, 160, 66);
  if (in.pressed) {
    dragging_ = track;
    if (track) stats.note(Action::Inspect);
  }
  if (dragging_) grip_ = std::clamp(3 * in.x + 1, 40, 440);
  else if (in.tap) stats.note(Action::Miss);
  if (in.released) dragging_ = false;
  return IDLE;
}

Puzzles::Result Puzzles::update(const Input& in, Progress& p, TripStats& stats) {
  switch (kind_) {
    case TILES: return tiles(in, p, stats);
    case PAINT: return paint(in, p, stats);
    case COMPARE: return compare(in, stats);
    default: return camera(in, stats);
  }
}

namespace {
constexpr int PIECE = 131, STRIDE = 133;
int tileX(int index) { return 108 + (index % 2) * STRIDE; }
int tileY(int index) { return 154 + (index / 2) * STRIDE; }

// The four original textures are already on the board in the chapter art.
struct Lift { int dx, dy; };
void tile(const uint16_t* base, const Progress& p, int slot, const Lift* lift = nullptr) {
  const int source = std::find(INITIAL.order, INITIAL.order + 4, p.order[slot]) - INITIAL.order;
  const int turn = (4 + p.tiles[slot] - INITIAL.tiles[source]) % 4;
  if (source == slot && !turn && !lift) return;
  const int size = lift ? 105 : PIECE, inset = (PIECE - size) / 2;
  const int x = tileX(slot) + inset + (lift ? lift->dx : 0), y = tileY(slot) + inset + (lift ? lift->dy : 0);
  ground::mark(x - 4, y - 4, size + 8, size + 8);
  constexpr int stepX[] = {1, -PANEL, -1, PANEL}, stepY[] = {PANEL, 1, -PANEL, -1};
  const int right = PIECE - 1, bottom = right * PANEL;
  const int corner[] = {0, bottom, bottom + right, right};
  const uint16_t* start = base + tileY(source) * PANEL + tileX(source) + corner[turn];
  if (!lift) {
    for (int row = 0; row < PIECE; row++) {
      const auto* line = start + stepY[turn] * row;
      auto* dest = gfx565::fb + (y + row) * PANEL + x;
      for (int col = 0; col < PIECE; col++) dest[col] = line[stepX[turn] * col];
    }
    return;
  }
  gfx565::rect(x - 4, y - 4, size + 8, size + 8, CREAM);
  for (int row = 0; row < size; row++) {
    const auto* line = start + stepY[turn] * (row * PIECE / size);
    for (int col = 0; col < size; col++)
      gfx565::pixel(x + col, y + row, line[stepX[turn] * (col * PIECE / size)]);
  }
}

void emptyTile(int index) {
  int x = tileX(index), y = tileY(index);
  ground::mark(x, y, PIECE, PIECE);
  gfx565::rect(x, y, PIECE, PIECE, rgb888_to_565(0x60341c));
  for (int k = 0; k + 7 <= PIECE; k += 12) {
    gfx565::rect(x, y + k, 4, 7, CREAM);
    gfx565::rect(x + PIECE - 4, y + k, 4, 7, CREAM);
    gfx565::rect(x + k, y, 7, 4, CREAM);
    gfx565::rect(x + k, y + PIECE - 4, 7, 4, CREAM);
  }
}

// Give the landing square the teal glaze from the workshop, keeping the pattern visible.
void landingTile(int index) {
  const int x = tileX(index), y = tileY(index);
  ground::mark(x, y, PIECE, PIECE);
  constexpr uint16_t half = 0xf7de;  // Mask the low bit of each RGB565 channel before halving.
  constexpr uint16_t glaze = (rgb888_to_565(0x125248) & half) >> 1;
  for (int row = 6; row < PIECE - 6; row++) {
    auto* line = gfx565::fb + (y + row) * PANEL + x;
    for (int col = 6; col < PIECE - 6; col++) line[col] = ((line[col] & half) >> 1) + glaze;
  }
  for (int k = 0; k < 6; k++) gfx565::frame(x + k, y + k, PIECE - 2 * k, PIECE - 2 * k, MINT);
}

void label(const char* text, int top, uint16_t color) {
  const auto& f = ukfont::FONT24;
  font::text(f, text, 240 - font::textWidth(f, text) / 2, top, color);
}

void wall(unsigned paint, const uint16_t* art) {
  constexpr int X[] = {106, 197, 288, 379}, Y[] = {274, 310, 347, 384};
  int n = 0;
  for (int i = 0; i < 9; i++) {
    if (!(paint & (1 << i))) continue;
    const int x = X[i % 3], w = X[i % 3 + 1] - x;
    ground::mark(x, Y[i / 3], w, Y[i / 3 + 1] - Y[i / 3]);
    for (int y = Y[i / 3]; y < Y[i / 3 + 1]; y++)
      std::memcpy(gfx565::fb + y * PANEL + x, art + (y - 273) * 276 + x - 105, w * sizeof(uint16_t));
    n++;
  }
  if (!n) return;
  char count[] = "Paint 0 / 9";
  count[6] += n;
  ground::mark(159, 80, 162, 42);
  gfx565::rect(159, 80, 162, 42, rgb888_to_565(0xffcc51));
  label(count, 87, INK);
}

void comparison(int grip, const uint16_t* photo) {
  int edge = grip < 72 ? (grip - 40) * 9 / 4 : grip > 408 ? PANEL - (440 - grip) * 9 / 4 : grip;
  ground::mark(edge, 0, PANEL - edge, PANEL);
  for (int y = 0; y < PANEL; y++) {
    const int offset = y * PANEL + edge;
    if (edge < PANEL) std::memcpy(gfx565::fb + offset, photo + offset, (PANEL - edge) * sizeof(uint16_t));
    if (y >= 359 && y < 431 && edge > 114 && edge < 366) continue;
    if (y >= 73 && y <= 152 && (std::abs(edge - 108) < 40 || std::abs(edge - 372) < 40)) continue;
    gfx565::hline(edge, y, 3, GOLD);
  }
  grip = std::clamp(edge, 24, PANEL - 24);   // Stay on the line, with an edge on the glass at both ends.
  ground::mark(grip - 31, 281, 63, 63);
  gfx565::circle(grip, 312, 31, INK);
  gfx565::circle(grip, 312, 29, GOLD);
  gfx565::rect(grip - 12, 310, 24, 5, INK);
  for (int i = -7; i <= 7; i++) {
    int x = 13 - std::abs(i);
    gfx565::rect(grip - x - 1, 311 + i, 4, 3, INK);
    gfx565::rect(grip + x - 2, 311 + i, 4, 3, INK);
  }
}
}  // namespace

void Puzzles::drawTiles(const Progress& p, const uint16_t* base) const {
  for (int i = 0; i < 4; i++) tile(base, p, i);
  if (!dragging_) return;
  emptyTile(source_);
  if (target_ >= 0 && target_ != source_) landingTile(target_);
  const Lift lift{dx_, dy_};
  tile(base, p, source_, &lift);
}

namespace {
// Same 80 x 48 fluke art and four poses as camera.js.
constexpr const char* HALF[] = {
  "                       +++++++++++",
  "                 ++++++oobbdddddbb+++",
  "             ++++ooobbbbbddddddddddbo+",
  "          +++ooobbdddbbbbbbdddddbbbbd+",
  "        ++oobbbbbdddddddbbbbbbbbbbdd+",
  "      ++obbbbdddbbbbbddddbbbbbbbddd+",
  "     +obbbdddbbbboobbbbbbbbbbbdddd+",
  "   ++bbbddbbbbbbbbbbbbbbbbbbbdddd+",
  "  +obbbddbbbbbbbbbbbbbbbbbddddd++",
  " +obbbdbbbbbbbbbbbbbbbbbbddddd++",
  "+obbbdbbbbbbbbbbbbbbbbbbddddd++",
  "dbbbdbbbbbbbbbbbbbbbbbbddddd++",
  "dbbbdbbbbbbbbbbbbbbbbbbddddd++",
  "dbbbdbbbbbbbbbbbbbbbbbddddd++",
  "dbbbdbbbbbbbbbbbbbbbbddddd++",
  "dbbbdbbbbbbbbbbbbbbbbbddddd++",
  "dbbbdbbbbbbbbbbbbbbbddddd++",
  "dbbdbbbbbbbbbbbbbddddd+++",
  "dbbdbbbbbbbddddd+++",
  "dbdbbbbbbddddd++",
  "dbdbbbbbddd+++",
  "ddbbbbbdd++",
  "ddbbbbdd+",
  "dbbbbdd+",
  "dbbbdd+",
  "dbbbdd+",
  "dbbdd+",
  "dbbdd+",
  "dbbbdd+",
  "dbbbdd+",
  "dbbbbdd+",
  "dbbbbbdd+",
};
constexpr const char* MARKS[3][11] = {
  {"      #", "      #", "     ###", "     ###", "#############", "  #########", "   #######", "   #######", "   ### ###", "  ###   ###", "  #       #"},
  {"      ###", "     #####", "    #######", "    #######", "     #####", "      ###", "  ###", " #####", " #####", "  ###"},
  {"    #####", "  #####", " ####", " ####", "####", "####", "####", " ####      #", "  #########", "   #######", "     ###"},
};

uint16_t ink(char c) {
  switch (c) {
    case 'd': return rgb888_to_565(0x0b1236);
    case 'b': return rgb888_to_565(0x1b2a59);
    case 'o': return rgb888_to_565(0x42588a);
    case '+': return rgb888_to_565(0xffddad);
    default: return rgb888_to_565(0xfff8d8);
  }
}

// Expand one sprite grid into the camera's thumbnail or full finder.
struct Whale {
  int x, y, size;
  int px(int n) const { return (n * size + 40) / 80; }
  void dot(int left, int top, uint16_t color, int w = 1, int h = 1) const {
    const int l = px(left), t = px(top);
    gfx565::rect(x + l, y + t, px(left + w) - l, px(top + h) - t, color);
  }
  void line(const char* row, int left, int top, int side) const {
    if (row)
      for (int i = 0; row[i]; i++)
        if (row[i] != ' ') dot(left + side * i, top, ink(row[i]));
  }
  void foam(int frame) const {
    constexpr uint16_t foam[] = {rgb888_to_565(0x76befb), rgb888_to_565(0xbdf6ff),
                                 rgb888_to_565(0xffede0), rgb888_to_565(0xfffad9)};
    dot(9, 39, rgb888_to_565(0x174f94), 62, 4);
    dot(11, 39, rgb888_to_565(0x6aa7dd), 57, 2);
    dot(22 + frame, 44, rgb888_to_565(0x6aa7dd), 32);
    for (int i = 0; i < 52; i++) {
      int u = (i * 17 + 5) % 61, ripple = (i * 7 + frame) % 9;
      uint16_t c = foam[(i + frame) % 4];
      dot(7 + u, 37 + ripple % 6, c, 2 + i % 5);
      int sign = i % 2 ? -1 : 1;
      dot(39 + sign * (10 + u % 23), 25 + (i * 11 + frame * 5) % 13, c, 1, 1 + i % 3);
      dot(39 + sign * (5 + u % 26), 34 + ripple % 5, c, 1, 2);
    }
  }
  void draw(int mark, int frame) const {
    ground::mark(x, y, size + 1, px(48) + 1);
    constexpr int LIFT[] = {0, 2, 3, 2};
    const int rise = LIFT[frame];
    for (int i = 0; i < 32; i++) {
      line(HALF[i], 39, 8 + i - rise, -1);
      line(HALF[i], 40, 7 + i - rise, 1);
    }
    for (int i = 0; i < 11; i++) line(MARKS[mark][i], mark ? 53 : 51, 11 + i - rise, 1);
    foam(frame);
  }
  void finder() const {
    ground::mark(x, y, size + 1, px(48) + 1);
    const int w = px(10), h = px(11);
    for (int i = 0; i < 4; i++) {
      int left = (i & 1) ? size : 0, top = (i & 2) ? px(48) : 0;
      gfx565::rect(x + (left ? left - w : 0), y + (top ? top - 4 : 0), w, 4, CREAM);
      gfx565::rect(x + (left ? left - 4 : 0), y + (top ? top - h : 0), 4, h, CREAM);
    }
  }
};

// Two fixed palettes for predawn and first light. Keep the controls full brightness.
struct Sky {
  uint16_t red[32]{}, green[64]{}, blue[32]{};
  constexpr explicit Sky(int shade) {
    for (int i = 0; i < 32; i++) {
      red[i] = ((i * (100 - shade) + 2 * shade + 50) / 100) << 11;
      blue[i] = (i * (100 - shade) + 10 * shade + 50) / 100;
    }
    for (int i = 0; i < 64; i++) green[i] = ((i * (100 - shade) + 10 * shade + 50) / 100) << 5;
  }
  uint16_t tint(uint16_t c) const { return red[c >> 11] | green[(c >> 5) & 63] | blue[c & 31]; }
};
constexpr Sky SKIES[] = {Sky(70), Sky(32)};
bool inside(int x, int y, int radius) { return x * x + y * y < radius * radius; }

void dawn(const Sky& sky) {
  ground::mark(0, 0, PANEL, PANEL);
  for (int y = 0; y < PANEL; y++) {
    auto* row = gfx565::fb + y * PANEL;
    for (int x = 0; x < PANEL; x++) {
      if (y < 155 && inside(std::abs(x - 240) - 132, y - 112, 37)) continue;
      if (y < 112 && inside(x - std::clamp(x, 173, 307), y - 84, 25)) continue;
      if (y > 371 && inside(x - 240, y - 413, 39)) continue;
      row[x] = sky.tint(row[x]);
    }
  }
}

// The baked shutter dims while a finger is on it.
void press() {
  ground::mark(201, 374, 79, 80);
  for (int y = 374; y < 454; y++)
    for (int x = 201; x < 280; x++)
      if (inside(x - 240, y - 413, 39)) {
        auto& c = gfx565::fb[y * PANEL + x];
        c -= (c >> 2) & 0x39e7;   // A quarter off each RGB565 channel.
      }
}

void hint(const char* text) {
  const int x = 228 - font::textWidth(ukfont::FONT24, text) / 2;
  ground::mark(x - 6, 146, PANEL - 2 * x + 12, 52);
  gfx565::roundRect({x - 6, 146, PANEL - 2 * x + 12, 52}, 15, INK);
  gfx565::roundRect({x - 3, 149, PANEL - 2 * x + 6, 46}, 12, GOLD);
  gfx565::roundRect({x, 152, PANEL - 2 * x, 40}, 9, INK);
  label(text, 157, CREAM);
}
}  // namespace

void Puzzles::drawCamera(uint32_t ms) const {
  if (kind_ == BOAT) {
    for (int i = 0; i < 3; i++) {
      Whale whale{26 + i * 144, i == 1 ? 256 : 203, 139};
      whale.draw(i, (ms + i * 450) / 350 % 4);
      if (focus_ == i) whale.finder();
    }
    if (hint_) hint(focus_ == 1 ? "Two spots! Find the star." : "A moon! Find the star.");
  } else {
    Whale whale{134, 203, 211};
    if (focus_ < 2) dawn(SKIES[focus_]);
    else whale.draw(0, ms / 350 % 4);
    whale.finder();
    const int x = slide_;
    constexpr uint16_t SUN[] = {rgb888_to_565(0xffe068), rgb888_to_565(0xffc047), rgb888_to_565(0xff8e38)};
    ground::mark(x - 28, 56, 57, 57);
    gfx565::circle(x, 84, 28, INK);
    gfx565::circle(x, 84, 24, CREAM);
    gfx565::circle(x, 84, 19, SUN[focus_]);
    if (hint_) hint("Slide right for sunrise.");
  }
  if (pressed_) press();
}

void Puzzles::draw(const Progress& p, const uint16_t* base, uint32_t ms, const uint16_t* extra) const {
  switch (kind_) {
    case TILES: if (base && p.valid()) drawTiles(p, base); break;
    case PAINT: if (extra) wall(p.paint, extra); break;
    case COMPARE: if (extra) comparison(grip_, extra); break;
    default: drawCamera(ms);
  }
}
}  // namespace island
