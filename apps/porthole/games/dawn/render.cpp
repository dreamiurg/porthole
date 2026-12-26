#include "game.h"
#include <bitset>
#include <stdio.h>
#include "art.h"
#include "bun_art.h"
#include "faces.h"
#include "gfx565.h"

namespace dawn {
namespace {
using namespace art;
using namespace gfx;

void label(int y, const char* text, uint8_t ink = MILK) {
  const int w = textWidth(text);
  roundRect(80 - w / 2 - 4, y - 3, w + 8, 14, INK);
  textCentered(80, y, text, ink);
}

void button(ui::Box box, const char* title) {
  const auto [x, y, w, h] = box;
  roundRect(x, y, w, h, INK);
  roundRect(x + 2, y + 2, w - 4, h - 5, SUN);
  textCentered(x + w / 2, y + (h - 8) / 2, title, INK);
}

void mark(int seat, int stage, int offset, bool lit, bool pulse) {
  const Point p = goal(seat, stage);
  const int x = p.x, y = p.y - offset;
  if (pulse && !lit) ring(x, y, 16, INK);
  circle(x, y, 14, INK);
  circle(x, y, 13, lit ? SUN : MILK);
  circle(x, y, 11, lit ? GOLD : seat ? MOLE : FOX);
  // Two ears or a lamp: keep the match recognizable without color.
  if (!seat) {
    for (int i : {-4, 4}) rect(x + i - 1, y - 5, 3, 5, MILK);
    for (int j = 0; j <= 5; j++) hline(x - 5 + j, y + j, 11 - j * 2, MILK);
  } else {
    circle(x, y, 5, MILK);
    rect(x - 7, y + 2, 15, 3, MILK);
    circle(x, y - 1, 3, INK);
    circle(x, y - 1, 2, SUN);
  }
}

void firefly(int x, int y) {
  circle(x, y, 5, INK);
  for (int wing : {-4, 4}) {
    circle(x + wing, y - 2, 3, INK);
    circle(x + wing, y - 2, 2, MILK);
  }
  circle(x, y + 1, 3, GOLD);
  circle(x, y + 1, 2, SUN);
  pixel(x, y, MILK);
}

void cord(Point a, Point b, uint8_t flies = 0) {
  a.y += 4;
  b.y += 4;
  line(a.x, a.y + 1, b.x, b.y + 1, INK);
  line(a.x, a.y - 1, b.x, b.y - 1, GOLD);
  line(a.x, a.y, b.x, b.y, SUN);
  for (int i = 0; i < 3; i++) {
    if (!(flies & (1 << i))) continue;
    const float t = (i + 1) * 0.25f;
    const int x = a.x + (b.x - a.x) * t, y = a.y + (b.y - a.y) * t;
    circle(x, y, 3, GOLD);
    circle(x, y, 2, SUN);
    pixel(x, y, MILK);
  }
}

// Keep the shell's sign on the same 3x pixel grid as the grove.
void sign(bool home, bool down, float progress) {
  const gfx::Sprite& glyph = home ? ui::HOME_GLYPH : ui::BACK_GLYPH;
  const int y = down ? 12 : 11;
  circle(80, 12, 11, INK);
  circle(80, y, 10, PATH);
  circle(80, y, 9, INK);
  blitTint(glyph, 80 - glyph.w / 2, y - glyph.h / 2, MILK);
  for (int i = 0; i < progress * 40; i++) {
    const float angle = i * 6.2832f / 40;
    circle(80 + lroundf(11 * sinf(angle)), 12 - lroundf(11 * cosf(angle)), 1, MILK);
  }
}
}  // namespace

void Game::drawPick() const {
  const bool caught = has(save_.book, BAKERY, 2);
  label(33, lost_ ? "Pair again" : "Dawn", SUN);
  cord({46, 62}, {114, 62});
  if (caught) deer(80, 62, false);
  else bun(80, 62, ms_, 0);
  hero(0, 46, 62, false);
  hero(1, 114, 62, false);
  if (!radio_) { label(87, "Use two boards"); return; }
  label(82, !caught ? "Catch the bun!" : save_.book.awake ? "Explore together" : "Wake the stag");
  button(TAP, "Tap");
  button(TILT, "Tilt");
  label(134, "2 players");
}

void Game::drawPair() const {
  if (party_.locked()) return drawOpening();
  label(35, tilted_ ? "Tilt to run" : "Tap to run", SUN);
  hero(0, 52, 65, false);
  hero(1, 108, 65, false);
  if (party_.state() == lan::S_NO_WIFI) { label(87, "Radio busy"); return; }
  if (!grip_.go()) {
    label(84, "Hold still");
    roundRect(48, 102, 64, 8, INK);
    rect(50, 104, (int)(60 * grip_.ring()), 4, SUN);
    return;
  }
  if (tilted_) label(84, "Tap to set level");
  label(104, party_.gathering() ? "Found a friend!" : "Need a friend", SUN);
}

// Why the pair walks at all. It stays until both have tapped it.
void Game::drawOpening() const {
  Book b = state_.book;
  combine(b, peer_.book);
  const Target t = target(b, MORNING, state_.marks.rims | peer_.marks.rims);
  hero(0, 38, 62, false);
  hero(1, 122, 62, false);
  if (t.spot < 0) {
    token(7, 80, 56 + ms_ / 300 % 2);
    label(84, "All done!", SUN);
    label(101, "Play any again.");
  } else {
    faceStar(t, 80, 56 + ms_ / 300 % 2, ms_);
    label(84, "Someone needs you.", SUN);
    label(101, "Follow the star.");
  }
  label(124, !grip_.go() ? "Hold still" : read_ ? "Pal is reading" : "Tap to go");
}

void Game::drawGrove() const {
  const int seat = party_.selfIndex();
  const int stage = std::min(state_.hero[0].done, state_.hero[1].done);
  const int top = camera().y;
  grove(top);
  if (top < 100 && stage < STAGES) {
    for (int i : {0, 1}) mark(i, stage, top, state_.hero[i].done > stage, i == seat && (ms_ / 440) % 2);
    deer(80, 83 - top, false);
  }
  if (top == 0) {
    for (int i = 0; i < STAGES; i++) {
      circle(70 + i * 10, 31, 4, INK);
      circle(70 + i * 10, 31, 2, i < stage ? SUN : MILK);
    }
  } else {
    for (int i = 0; i < 3; i++) {
      const Point p = FLIES[i];
      if (!(state_.flies & (1 << i))) firefly(p.x, p.y - top + (ms_ / 170) % 2);
    }
  }
}

static bool overlapping(Point a, Point b) { return distance(a, b) < 18; }

void Game::drawHeroes(Point view) const {
  const int seat = party_.selfIndex();
  Point mine = state_.hero[seat].point(), other = state_.hero[1 - seat].point();
  mine.x -= view.x; mine.y -= view.y;
  other.x -= view.x; other.y -= view.y;
  // A tap on the same spot must leave both friends visible.
  if (overlapping(mine, other)) {
    const float mid = (mine.x + other.x) / 2;
    mine.x = mid + (seat ? 9 : -9);
    other.x = mid + (seat ? -9 : 9);
  }
  if (!following() && input_.motion == AIM && distance(state_.hero[seat].point(), {(float)input_.x, (float)input_.y}) > 4)
    ring(input_.x - view.x, input_.y - view.y, 4, INK);
  if (seat) cord(other, mine, state_.flies);
  else cord(mine, other, state_.flies);
  hero(1 - seat, lroundf(other.x), lroundf(other.y), false);
  hero(seat, lroundf(mine.x), lroundf(mine.y), (ms_ / 210) % 2);
  const int x = lroundf(mine.x), y = lroundf(mine.y);
  // Mirror the two field buttons to test both sides of the shared camera.
  const int dx = abs(x - 80) - (MAP_X - 80);
  const int dir = y < 40 || (state_.phase == FIELD && hypotf(dx, y - 15 - MAP_Y) < 19) ? -1 : 1;
  for (int i = 0; i < 5; i++) hline(x - 4 + i, y - (15 - i) * dir, 9 - i * 2, INK);
  hline(x - 2, y - 14 * dir, 5, SUN);
  hline(x - 1, y - 13 * dir, 3, SUN);
}

namespace {
Cell guide(const Book& b, const Target& t) {
  const World& w = world(b.zone);
  if (t.zone == b.zone) return t.spot < 0 ? Cell{-1, -1} : w.place(t.spot);
  return w.door((Zone)nextHop(b.zone, t.zone));
}

void star(int x, int y) {
  for (int i = -5; i <= 5; ++i) {
    const int half = 5 / (1 + abs(i));
    hline(x - half - 1, y + i, 2 * half + 3, INK);
    hline(x - half, y + i, 2 * half + 1, SUN);
  }
}

void musicNote(int x, int y, int pulse) {
  ring(x, y, 9 + pulse, FOAM);
  circle(x - 2, y + 3, 4, INK);
  rect(x - 1, y - 7, 4, 11, INK);
  rect(x + 2, y - 7, 5, 5, INK);
  circle(x - 2, y + 3, 3, FOAM);
  rect(x, y - 6, 2, 10, FOAM);
  rect(x + 2, y - 6, 4, 3, FOAM);
  pixel(x - 3, y + 2, MILK);
}

void checkMark(int x, int y) {
  circle(x, y, 6, INK);
  for (int i : {0, 1}) {
    line(x - 4, y + i, x - 1, y + 3 + i, LIME);
    line(x - 1, y + 3 + i, x + 4, y - 3 + i, LIME);
  }
}

void glints(int x, int y, int pulse) {
  for (int side : {-1, 1}) for (int h : {-1, 1}) {
    const int cx = x + side * (13 + pulse), cy = y + h * (9 + pulse);
    hline(cx - 3, cy, 7, SUN);
    rect(cx, cy - 3, 1, 7, SUN);
    circle(cx, cy, 1, MILK);
  }
}

void badge(int x, int y, uint8_t color) {
  circle(x, y, 3, INK);
  circle(x, y, 2, color);
}
}  // namespace

void Game::drawItem(int i, int x, int y) const {
  const Book& b = state_.book;
  const Zone z = b.zone;
  const int beat = state_.beat;
  if (needs(i)) {
    if (z != BAKERY) return neighbor(who(z, i), x, y, beat);
    // Hop out from under Back. Keep the landing within the 17 px encounter radius.
    if (abs(x - 80) >= 26) bun(x, y, beat, 0);
    else if (y >= 26) bun(x, std::max(y, 39), beat, 0);
    return;
  }
  if (i == 1 && z == HOLLOW) deer(x, y, b.awake);
  else if (note(z, i)) musicNote(x, y, beat / 140 % 4);
  else token(kind(z, i), x, y + (beat / 310 + i) % 2);
  if (i == 15 && !has(b, z, COINS)) { ring(x, y - 10, 3, INK); rect(x - 4, y - 10, 9, 5, GOLD); }
}

void Game::drawSpot(int i, int x, int y) const {
  const Book& b = state_.book;
  const bool got = i < SPOTS && has(b, b.zone, 1 << i);
  if (got && state_.notice == i + 1 && (i == 1 || i == 15)) glints(x, y, state_.beat / 120 % 5);
  if (i > 1 && got) return;
  drawItem(i, x, y);
  if (got && !needs(i)) checkMark(x, y - 18);
  if (!i && got) {
    for (int a : {-1, 1}) token(kind(b.zone, i), x + a * 15, y + 7);
  }
}

void Game::drawField() const {
  const Point view = camera();
  const Book& b = state_.book;
  landscape(world(b.zone), view.x, view.y, has(b, BAKERY, 2));
  for (int i = 0; i <= BEAVERS; ++i) {
    if (i == BEAVERS && !needs(i)) continue;
    const Point p = item(i);
    const int x = p.x - view.x, y = p.y - view.y;
    if ((unsigned)(x + 12) <= 184 && (unsigned)(y + 12) <= 184) drawSpot(i, x, y);
  }
}

// One reverse flood per new goal, shared by both dots on the map. No per-frame path search.
void Game::route() {
  const Book& b = state_.book;
  const World& w = world(b.zone);
  const Cell aim = guide(b, goal());
  const bool same = aim.x >= 0 && path_[aim.y * w.width + aim.x] == aim.y * w.width + aim.x;
  std::fill_n(path_, MAX_CELLS, MAX_CELLS);
  if (aim.x < 0 || w.width * w.height > MAX_CELLS) return;
  const int goal = aim.y * w.width + aim.x;
  if (!same) follow_ = 0;  // somebody else is waiting now
  path_[goal] = queue_[0] = goal;
  int end = 1;
  for (int i = 0; i < end; ++i) {
    const int at = queue_[i];
    for (int to : {at - 1, at + 1, at - w.width, at + w.width}) {
      const char tile = w.at(to % w.width, to / w.width);
      if (solid(tile) || path_[to] != MAX_CELLS) continue;
      path_[to] = at;
      if (exitTo(tile) < 0) queue_[end++] = to;  // a way out of every door, and none through one
    }
  }
}

constexpr int SLACK = 60;
static Cell cellAt(Point p) { return {(int)p.x / TILE, (int)p.y / TILE}; }
static int tileOf(const World& w, Point p) { return cellAt(p).y * w.width + cellAt(p).x; }

// Check a short on-screen segment, including room for the walker's feet and any door it would brush on the way.
static bool openLine(const World& w, Point a, Point b) {
  const int steps = 1 + (int)(distance(a, b) / 4);
  for (int i = 1; i <= steps; ++i) {
    const float k = (float)i / steps;
    const Point p = {a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k};
    // The place of a hero is rounded here.
    if (!clear(w, {p.x - 0.5f, p.y - 0.5f}) || !clear(w, {p.x + 0.5f, p.y + 0.5f})) return false;
    const int at = tileOf(w, p);
    if (exitTo(w.at(at % w.width, at / w.width)) >= 0 && at != tileOf(w, a) && at != tileOf(w, b)) return false;
  }
  return true;
}

// Follow the same path as the map from here. Look past bends only when we can cut across, and as far as we can: the
// farther it looks, the less the star swings and the fewer taps a walk takes.
Cell Game::waypoint(Point from) const {
  const World& w = world(state_.book.zone);
  int at = tileOf(w, from);
  if (path_[at] == MAX_CELLS) {
    at = tileOf(w, state_.hero[0].point());
    if (path_[at] == MAX_CELLS) return guide(state_.book, goal());
  }
  Cell aim = {at % w.width, at / w.width};
  for (int i = 0; i < 6 && path_[at] != at; ++i) {
    at = path_[at];
    const Cell next = {at % w.width, at / w.width};
    if (i && !openLine(w, from, center(next))) break;
    aim = next;
  }
  return aim;
}

// The next tile of the shortest way to a friend behind a wall.
Cell Game::stepTo(Point from, Point pal) {
  const World& w = world(state_.book.zone);
  const int me = tileOf(w, from);
  std::bitset<MAX_CELLS> seen;
  queue_[0] = tileOf(w, pal);
  for (int i = 0, end = 1; i < end; ++i) {
    const int at = queue_[i];
    for (int to : {at - 1, at + 1, at - w.width, at + w.width}) {
      if (to == me) return {at % w.width, at / w.width};
      const char tile = w.at(to % w.width, to / w.width);
      if (solid(tile) || exitTo(tile) >= 0 || seen[to]) continue;
      seen[to] = true;
      queue_[end++] = to;
    }
  }
  return {-1, -1};
}

// One tap on the star walks the whole way to the next door or to whoever waits. Any other tap takes over.
void Game::follow() {
  if (!following() || state_.phase != FIELD) return;
  const World& w = world(state_.book.zone);
  const int seat = party_.selfIndex();
  const Point here = state_.hero[seat].point(), pal = state_.hero[1 - seat].point();
  const float apart = distance(here, pal);
  // Two ways around a wall would pull the rope tight. So the one behind keeps to the way of the one in front, who waits
  // while there is still rope for a corner. Side by side, seat one follows: both boards have to name the same leader.
  const bool behind = stepsLeft(here) - stepsLeft(pal) > (seat ? -2 : 1);
  const float near = !stepsLeft(pal) ? 0 : behind ? 40 : SLACK;  // a friend who has arrived is where to go
  const bool toPal = apart > (behind ? 52 : REACH - 4);  // on a tight rope the one in front gives some back
  input_.motion = STOP;
  if (!toPal && near && apart > near) return;  // near enough, or far enough: standing still never shakes
  Point to = pal;
  if (!toPal || !openLine(w, here, pal)) {
    const Cell aim = toPal ? stepTo(here, pal) : waypoint(here);
    if (aim.x < 0) return;
    // Beside a corner, step to the middle of the path first.
    to = center(openLine(w, here, center(aim)) ? aim : cellAt(here));
  }
  input_.x = to.x;
  input_.y = to.y;
  input_.motion = AIM;
}

bool Game::onButton(float x, float y, int room) {
  return hypotf(x - MAP_X, y - MAP_Y) < room || hypotf(x - (160 - MAP_X), y - MAP_Y) < room;
}

// Where the star hangs, from the middle of the screen toward (x, y). It comes closer to stay clear of Back, the words
// below, the buttons and the travelers, and turns aside only when that is not enough: a star that points the wrong way is
// worse than one that touches a hero. The heroes are where they stand on the screen.
Cell Game::hang(float x, float y, Point fox, Point mole) {
  const float way = atan2f(y, x), far = std::clamp(hypotf(x, y), 40.f, 58.f);
  for (int i = 0; i < 14; ++i) for (float out : {far, 58.f, 44.f, 34.f}) {
    const int turn = i % 7, room = i < 7 ? 22 : 16;
    const float a = way + (turn % 2 ? 0.2f : -0.2f) * ((turn + 1) / 2), up = sinf(a);
    out = std::min(out, (up < 0 ? 40 : 34) / std::max(0.1f, fabsf(up)));
    const Point p = {80 + out * cosf(a), 80 + out * up};
    if (onButton(p.x, p.y, 28)) continue;
    if (distance(p, fox) >= room && distance(p, mole) >= room) return {(int)lroundf(p.x), (int)lroundf(p.y)};
  }
  return {80 + (int)lroundf(far * cosf(way)), std::clamp(80 + (int)lroundf(far * sinf(way)), 40, 114)};
}

// Over whoever is waiting it is only a small star.
Game::Star Game::beacon() const {
  const Book& b = state_.book;
  const Point view = camera();
  const Target t = goal();
  if (b.zone == BAKERY && t.zone == BAKERY && t.spot == 1 && distance(item(1), {view.x + 80, view.y + 80}) < 53)
    return {};  // the bun hops about in plain sight
  // A tap on it finds the way around walls, so it can hold still over the goal. Whoever tilts has to be shown each bend.
  const Cell end = guide(b, t), aim = tilted_ ? waypoint({view.x + 80, view.y + 80}) : end;
  if (aim.x < 0) return {};
  const float x = aim.cx() - view.x - 80, y = aim.cy() - view.y - 80;
  const bool there = t.zone == b.zone && aim.x == end.x && aim.y == end.y;
  if (there && hypotf(x, y) < 52 && y > -32 && !onButton(80 + x, 60 + y, 20))
    return {aim, 80 + (int)lroundf(x), 60 + (int)lroundf(y), true};
  const Point fox = state_.hero[0].point(), mole = state_.hero[1].point();
  const Cell at = hang(x, y, {fox.x - view.x, fox.y - view.y}, {mole.x - view.x, mole.y - view.y});
  return {aim, at.x, at.y, false};
}

// A single tap can put the heroes on the same spot. Match their order on the field.
static int mapGap(Point fox, Point mole) {
  return fox.x <= mole.x || overlapping(fox, mole) ? 3 : -3;
}

void Game::drawMap() const {
  const Book& b = state_.book;
  const World& w = world(b.zone);
  const Target t = goal();
  const Cell aim = guide(b, t);
  const int k = w.height > 17 ? 2 : 4;
  const int ox = 80 - k * w.width / 2, oy = 70 - k * w.height / 2;
  gfx::clear(INK);
  char text[32];
  const int found = count(b.found[b.zone]);
  snprintf(text, sizeof text, "%s %d/16", w.name, found);
  label(27, found ? text : w.name, SUN);
  for (int y = 0; y < w.height; y++) for (int x = 0; x < w.width; x++) {
    const char c = w.at(x, y);
    if (!solid(c)) rect(ox + x*k, oy + y*k, k, k, exitTo(c) >= 0 ? SUN : c == ':' ? GOLD : GRASS);
    else if (c == '~') rect(ox + x*k, oy + y*k, k, k, MOLE);
  }
  for (const auto& p : state_.hero) {
    int at = p.y / TILE * w.width + p.x / TILE;
    while (at < MAX_CELLS && path_[at] < MAX_CELLS && path_[at] != at) {
      pixel(ox + at % w.width * k, oy + at / w.width * k, INK);
      at = path_[at];
    }
  }
  if (aim.x >= 0) star(ox + k*aim.x, oy + k*aim.y);
  int ax = ox + state_.hero[0].x*k/TILE, ay = oy + state_.hero[0].y*k/TILE;
  int bx = ox + state_.hero[1].x*k/TILE, by = oy + state_.hero[1].y*k/TILE;
  if (hypotf(bx - ax, by - ay) < 6) {
    const int mid = (ax + bx) / 2, gap = mapGap(state_.hero[0].point(), state_.hero[1].point());
    ax = mid - gap;
    bx = mid + gap;
  }
  badge(ax, ay, FOX);
  badge(bx, by, WATER);
  questLine();
}

void Game::questLine() const {
  const Book& b = state_.book;
  char text[32];
  const char* const quests[] = {"Bells", "Family", "Lights", "Gold", "Mail"};
  if (b.quest == MORNING) snprintf(text, sizeof text, "Bells %d/6", bells(b));
  else {
    constexpr unsigned masks[] = {0, 1, FIREFLIES, COINS | 0x8000, 0};
    const unsigned mask = masks[b.quest];
    const int got = mask ? total(b, mask) : count(b.letters);
    snprintf(text, sizeof text, "%s %d/%d", quests[b.quest], got, ZONES * (mask ? count(mask) : 1));
  }
  label(106, text);
  button(NEXT, quests[(b.quest + 1) % QUESTS]);
  button(TALE, tale_ ? "Map" : "Tale");
}

void Game::drawTale() const {
  static constexpr const char* lines[ZONES][3] = {
    {"Our sun slept in.", "Six bells can wake", "the great stag."},
    {"Our house grew", "feet. It needs", "two drivers!"},
    {"Fish in the sky?", "Look again. You", "are on a bridge!"},
    {"A bunny is stuck", "in a shadow.", "Bend the light!"},
    {"The clouds are", "so low I can put", "one in my tea."},
    {"A badger needs", "to sneeze. Hold", "up the roof!"},
    {"Four knots on", "two big antlers.", "Give a tug!"},
    {"My steps came", "back as a ghost!", "Did yours?"},
    {"A bun ran off", "with our bell!", "It likes honey."},
    {"I found a quill", "in my bed. It", "was still on me!"},
    {"My soup is warm.", "The red caps in", "it are hats."},
    {"You brought day", "all this way on", "a bit of string."}
  };
  const Book& b = state_.book;
  gfx::clear(SHADE);
  label(29, world(b.zone).name, SUN);
  if (b.zone == HOLLOW) deer(80, 54, b.awake);
  else token(kind(b.zone, 0), 80, 51);
  constexpr const char* saved[] = {"The bun had ears!", "Our little guest", "likes honey too."};
  const auto* story = b.zone == BAKERY && has(b, BAKERY, 2) ? saved : lines[b.zone];
  for (int i = 0; i < 3; ++i) textCentered(80, 65 + i * 12, story[i], MILK);
  questLine();
}

static const char* picked(const Book& b, int spot, char* text, int len) {
  if (spot == SPOTS + 1) return "Mail sent!";
  if (spot == 1) return story(b.zone);
  if (spot == 0) return "Family home!";
  const int mask = spot < 5 ? FOOD : spot < 8 ? FAMILY : spot < 12 ? FIREFLIES : COINS;
  if (spot == 15) return "Treasure!";
  static constexpr const char* goods[] = {"", "Honey", "Nuts", "Gems", "Hats", "Quills", "Fish"};
  const char* name = spot < 8 ? "Babies" : spot < 12 ? "Lights" : "Chests";
  if (spot < 5) name = note(b.zone, spot) ? "Notes" : goods[kind(b.zone, spot)];
  snprintf(text, len, "%s %d/%d", name, count(b.found[b.zone] & mask), count(mask));
  return text;
}

const char* Game::hint(char* text, int len) const {
  if (back_.ring() > 0) return "Hold to exit";
  if (!grip_.go()) return "Hold still";
  if (state_.phase == FREE && state_.bun.ms >= 1700) {
    snprintf(text, len, "Bells %d/6", bells(state_.book));
    return text;
  }
  if (chasing()) return chaseHint();
  const int seat = party_.selfIndex();
  const Pose& me = state_.hero[seat];
  const Pose& other = state_.hero[1 - seat];
  if (me.done > other.done) return "Got it!";
  if (tilted_ && me.leveling) return "Tap to level";
  if (state_.phase == GROVE) {
    if (camera().y <= 48) return seat ? "Blue mark" : "Red mark";
    if (other.y - me.y >= LEAD - 1) return "Wait for me!";
    return tilted_ ? "Tilt up" : "Tap ahead";
  }
  return direction(text, len);
}

const char* Game::waiting(Point p) const {
  const Book& b = state_.book;
  for (int spot : {1, BEAVERS})
    if (needs(spot) && distance(p, item(spot)) < 24) return clue(b, spot);
  if (b.zone != HOLLOW || b.quest != MORNING || b.awake || distance(p, item(1)) >= 20) return nullptr;
  const Target t = goal();
  return bells(b) < 6 ? "Need 6 bells" : t.zone == HOLLOW ? clue(b, t.spot) : nullptr;
}

const char* Game::nearby() const {
  const Book& b = state_.book;
  for (auto p : state_.hero) {
    if (const char* who = waiting(p.point())) return who;
    if (b.quest == TREASURE && !has(b, b.zone, 0x8000) && distance(p.point(), item(15)) < 20)
      return has(b, b.zone, COINS) ? "Both at chest" : "Find 3 boxes";
  }
  return nullptr;
}

static const char* arrival(const Book& b, int seat) {
  if (b.zone == VILLAGE && b.quest == MORNING && !b.awake) {
    if (!bells(b)) return seat ? "You are Mole" : "You are Fox";
    return "Follow the star";
  }
  if (b.zone == BAKERY && !has(b, BAKERY, 2)) return "Bun took bell!";
  return world(b.zone).name;
}

int Game::stepsLeft(Point from) const {
  int at = tileOf(world(state_.book.zone), from), n = 0;
  for (; path_[at] != MAX_CELLS && path_[at] != at; ++n) at = path_[at];
  return n;
}

const char* Game::astray() const {
  const Point fox = state_.hero[0].point(), mole = state_.hero[1].point();
  const World& w = world(state_.book.zone);
  if (const float d = distance(fox, mole); d >= REACH - 2 || (following() && d > SLACK)) {
    const int lead = stepsLeft(fox) - stepsLeft(mole);  // under zero when the fox is in front
    if (!lead) return openLine(w, fox, mole) ? "Come closer" : "Go around";
    return (lead < 0) == !!party_.selfIndex() ? "Catch up!" : "Wait for pal";
  }
  if (input_.motion == AIM && !clear(w, {(float)input_.x, (float)input_.y})) return goal().spot < 0 ? "Tap a path" : "Tap the star";
  return nullptr;
}

const char* Game::direction(char* text, int len) const {
  if (friendVote()) return "Tap the bell!";
  const Book& b = state_.book;
  const int to = nearDoor();
  const int spot = state_.notice - 1;
  if (spot == SPOTS) return arrival(b, party_.selfIndex());
  if (to >= 0) { snprintf(text, len, "Both: %s", world((Zone)to).name); return text; }
  if (spot >= 0) return picked(b, spot, text, len);
  const Target t = goal();
  if (const char* here = nearby()) return here;
  if (const char* back = astray()) return back;
  if (b.quest == POST && t.spot == 0 && !has(b, b.zone, FAMILY) && t.zone == b.zone) return "Bring mail";
  if (t.zone == b.zone) return t.spot < 0 && state_.beat / 1600 % 2 ? "Play any again" : clue(b, t.spot);
  // The same goal through every door, or each new room feels like starting over.
  static const char* const names[] = {"bun", "beaver", "bunny", "badger", "ghost", "moose", "beavers", "stag"};
  const int w = who(t.zone, t.spot);
  if (w >= 0) snprintf(text, len, "To the %s", names[w]);
  else snprintf(text, len, "To %s", world((Zone)nextHop(b.zone, t.zone)).name);
  return text;
}

void Game::showTrial() const {
  const char* line = state_.phase == MINING ? drawMine() : state_.phase == VOYAGE ? drawVoyage() : drawTrial();
  label(134, back_.ring() > 0 ? "Hold to exit" : !grip_.go() ? "Hold still" : line);
}

void Game::drawPlay() const {
  if (trips_) return drawTrips();
  if (map_) { tale_ ? drawTale() : drawMap(); return; }
  if (state_.phase >= TRIAL && state_.phase <= MINING) return showTrial();
  const Point view = camera();
  if (state_.phase == FIELD) drawField();
  else if (chasing()) drawChase();
  else drawGrove();
  if (!chasing()) drawHeroes(view);
  if (state_.phase == FIELD) {
    const Star at = beacon();  // over the rope
    if (at.over) star(at.x, at.y);
    else if (at.aim.x >= 0) faceStar(goal(), at.x, at.y, state_.beat);
    circle(MAP_X, MAP_Y, MAP_R, INK);
    textCentered(MAP_X, MAP_Y - 4, "Map", SUN);
    circle(160 - MAP_X, MAP_Y, MAP_R, INK);
    token(7, 160 - MAP_X, MAP_Y + state_.beat / 180 % 2);
    if (friendVote()) targetRing(160 - MAP_X, MAP_Y, state_.beat);
  }
  char text[32];
  label(134, hint(text, sizeof text));
}

void Game::render() {
  if (page_ != PLAY) grove();
  if (page_ == PICK) drawPick();
  else if (page_ == PAIR) drawPair();
  else if (page_ == PLAY) drawPlay();
  else {
    label(41, "Wide awake!", SUN);
    hero(0, 49, 78, false);
    hero(1, 111, 78, false);
    deer(80, 73 - (ms_ / 300) % 2, true);
    for (int i = 0; i < 3; i++)
      if (state_.flies & (1 << i)) firefly(63 + 17 * i, 92 - (ms_ / 200 + i) % 2);
    button(AGAIN, "Done");
  }
  sign(page_ == PICK, down_, page_ == PLAY ? back_.ring() : 0);
  gfx565::expandIndexed3(gfx::fb, palette);
  // The host audit otherwise interprets the indices as the launcher's colors.
  for (int i = 0; gfx::textLogEnabled && i < gfx::textLogCount; i++) {
    auto& t = gfx::textLog[i];
    if (t.rgb) continue;
    t.color = gfx565::rgb888(palette[t.color]);
    t.bg = gfx565::rgb888(palette[t.bg]);
    t.rgb = true;
  }
}
}  // namespace dawn
