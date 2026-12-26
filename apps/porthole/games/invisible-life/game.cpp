#include "game.h"
#include <math.h>
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "font.h"
#include "gfx565.h"
#include "launcher_icon.h"
#include "packed_image.h"
#include "palette.h"
#include "telemetry.h"
#include "ticks.h"
#include "uk_fonts.h"

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; this draws every frame
#endif

namespace invisible {
namespace {
using PackedImage = packed565::Image;
struct Eyes { int x, y, spread, r; };   // an item's eyes, sprite px: the middle between them, half the gap, radius
struct Eye { int x, y, r; };
struct BinFace { Eye eye[2]; uint16_t body; };
#include "generated/art_data.inc"

constexpr uint16_t rgb(uint32_t c) { return (uint16_t)(((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F)); }
constexpr uint16_t INK = rgb(0x2e2634), CREAM = rgb(0xf6f0d6), GLOW = rgb(0xfffadc), MUTED = rgb(0x786e78);
constexpr uint16_t GOOD = rgb(0x3caa50), MISS = rgb(0xd25a46), GOLD = rgb(0xffc83c), WHITE = rgb(0xffffff);
constexpr uint16_t SPARK_COLORS[4] = {GOLD, GLOW, rgb(0x9be6a0), rgb(0xffa0c8)};
constexpr uint16_t KEY = 0xF81F;   // tools/invisible_art.py KEY: a clear pixel of an item
// Logical px (physical / 3). The home button sits where every game has it.
constexpr int HOME_CX = ui::SIGN_CX, HOME_CY = ui::SIGN_CY, HOME_HIT_R = ui::SIGN_HIT_R;   // the shared sign (os/api/ui.h)
constexpr ui::Box CITY_BTN[CITY_COUNT] = {{23, 62, 54, 22}, {83, 62, 54, 22}, {23, 87, 54, 22}, {83, 87, 54, 22}};
// Physical px from here on. The bins of the film frame as tools/invisible_art.py places them (BINS), standing on
// y = 372, labels under.
struct Span { int x0, x1; };
constexpr Span BIN_X[BIN_COUNT] = {{74, 152}, {207, 285}, {339, 416}};
constexpr int BIN_TOP = 272, BIN_FLOOR = 372, BIN_BOX_TOP = 244;
constexpr int binX(int b) { return (BIN_X[b].x0 + BIN_X[b].x1) / 2; }
constexpr canvas::Box binBox(int b) { return {BIN_X[b].x0 - 14, BIN_BOX_TOP, BIN_X[b].x1 + 14, BIN_FLOOR}; }   // with room to hop
constexpr int SPAWN_Y = 142;                 // the item's middle as it appears, under the home button
constexpr int INSIDE_Y = BIN_TOP + 26;       // where an item is when it has gone in
constexpr const char* HINT = "Tilt or tap a bin!";
constexpr int HOVER_PX = 34;                 // how far over the bins an item nobody touched waits
constexpr int POP_Y = BIN_TOP - 64;          // how high a wrong item bounces back out
// Timing, ms.
constexpr uint32_t SINK_MS = 220, POP_MS = 320, HOP_MS = 480, GAP_RIGHT_MS = 260, GAP_WRONG_MS = 160;
constexpr uint32_t WIGGLE_MS = 450, JOY_MS = 420, SHAKE_MS = 420, BLINK_MS = 140, SPARK_MS = 650, MAX_FRAME_MS = 50;
constexpr int FALL_FIRST_MS = 3800, FALL_STEP_MS = 220, FALL_LAST_MS = 1900;   // each item falls a bit faster
constexpr int DROP_PX_S = 620, DRAG_PX_S = 1100, STEER_PX_S = 330;
constexpr int DEAD_MG = 60, FULL_MG = 440, REARM_MG = 150;
constexpr int ACT_MG = 120, ACT_PX = 40;
constexpr int POUR_MG = 250;          // a tip toward the bins this far, held POUR_MS, pours the item into the bin under it
constexpr uint32_t POUR_MS = 500;
constexpr uint32_t REARM_MS = 1000;   // a tilt held from the last item steers the next one after this   // a tilt past about 7 degrees that moves the item this far decides   // a tilt this far from how the round began steers at full speed
constexpr int TEXT_LINE = 29;                // FONT24's line height
constexpr int STRIP_Y = 402, DOTS_Y = 452, DOT_GAP = 22;

bool onHome(const Input& in) { return in.tapInCircle(HOME_CX, HOME_CY, HOME_HIT_R); }
bool homeStarted(const Input& in) {
  const int dx = in.downX - HOME_CX, dy = in.downY - HOME_CY;
  return dx * dx + dy * dy <= HOME_HIT_R * HOME_HIT_R;
}
int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
// A box cut to the clip box in force (empty when they do not meet).
canvas::Box cut(const canvas::Box& b) {
  const canvas::Box& c = canvas::clipBox();
  canvas::Box r = {b.x0 > c.x0 ? b.x0 : c.x0, b.y0 > c.y0 ? b.y0 : c.y0, b.x1 < c.x1 ? b.x1 : c.x1, b.y1 < c.y1 ? b.y1 : c.y1};
  if (r.x1 < r.x0) r.x1 = r.x0;
  if (r.y1 < r.y0) r.y1 = r.y0;
  return r;
}
int nearestBin(int x) {
  int best = 0;
  for (int b = 1; b < BIN_COUNT; b++) if (abs(binX(b) - x) < abs(binX(best) - x)) best = b;
  return best;
}
// The bin a lifted finger chose: at the end of a drag the one under it; a tap counts only on a bin (or just over it).
int binUnder(const Input& in) {
  if (!in.tap) return nearestBin(in.x * 3);
  const int x = in.x * 3, y = in.y * 3;
  for (int b = 0; b < BIN_COUNT; b++)
    if (y >= BIN_BOX_TOP - 30 && x >= BIN_X[b].x0 - 12 && x <= BIN_X[b].x1 + 12) return b;
  return -1;
}
int lerp(int a, int b, uint32_t t, uint32_t of) { return a + (int)((int64_t)(b - a) * (int64_t)(t > of ? of : t) / (int64_t)of); }
float ease(uint32_t t, uint32_t of) { const float k = t >= of ? 1 : (float)t / of; return 1 - (1 - k) * (1 - k); }

// Text with a dark edge, readable over the film's busy frame.
void outlined(const font::Font& f, const char* s, int x, int y, uint16_t c) {
  for (int d = 0; d < 4; d++) font::text(f, s, x + (d == 0 ? -2 : d == 1 ? 2 : 0), y + (d == 2 ? -2 : d == 3 ? 2 : 0), INK);
  font::text(f, s, x, y, c);
}
void centered(const font::Font& f, const char* s, int y, uint16_t c) { font::text(f, s, (gfx565::W - font::textWidth(f, s)) / 2, y, c); }
void pill(const ui::Box& b, const char* label) {
  const canvas::Box r = {b.x * 3, b.y * 3, (b.x + b.w) * 3, (b.y + b.h) * 3};
  canvas::roundBox(r, 24, INK);
  canvas::roundBox({r.x0 + 4, r.y0 + 4, r.x1 - 4, r.y1 - 4}, 20, CREAM);
  font::text(ukfont::FONT24, label, r.x0 + (r.x1 - r.x0 - font::textWidth(ukfont::FONT24, label)) / 2, r.y0 + (r.y1 - r.y0 - 29) / 2, INK);
}
// A thick line of discs, for the drawn faces' ^ and x.
void stroke(Pt a, Pt b, int r, uint16_t c) {
  const int n = (abs(b.x - a.x) > abs(b.y - a.y) ? abs(b.x - a.x) : abs(b.y - a.y)) + 1;
  for (int i = 0; i <= n; i += 2) canvas::disc(a.x + (b.x - a.x) * i / n, a.y + (b.y - a.y) * i / n, r, c);
}
// An eye: open (pupil pushed px, py toward where it looks), shut, glad (^) or dizzy (x). An item's eyes get a dark rim;
// a bin's sit in its painted ones, which drawBin covers first.
enum Look : uint8_t { OPEN, SHUT, GLAD, DIZZY };
struct EyePaint { int x, y, r; Look look; int px, py; bool rim; };
void eye(const EyePaint& e) {
  const int x = e.x, y = e.y, r = e.r, w = r < 3 ? 1 : r / 3;
  switch (e.look) {
    case OPEN:
      if (e.rim) canvas::disc(x, y, r + 2, INK);
      canvas::disc(x, y, r, WHITE);
      canvas::disc(x + e.px, y + e.py, r / 2 > 1 ? r / 2 : 1, INK);
      break;
    case SHUT: stroke({x - r, y}, {x + r, y}, w, INK); break;
    case GLAD:
      stroke({x - r, y + r / 2}, {x, y - r / 2}, w, INK);
      stroke({x, y - r / 2}, {x + r, y + r / 2}, w, INK);
      break;
    case DIZZY:
      stroke({x - r, y - r}, {x + r, y + r}, w, INK);
      stroke({x - r, y + r}, {x + r, y - r}, w, INK);
      break;
  }
}
void star(int cx, int cy, int R, uint16_t c) {   // five points around a pentagon, each a convex triangle
  int in[10], p[6];
  for (int i = 0; i < 5; i++) {
    const float a = -1.5708f + i * 1.25664f + 0.62832f;
    in[2 * i] = cx + (int)lroundf(cosf(a) * R * 0.45f); in[2 * i + 1] = cy + (int)lroundf(sinf(a) * R * 0.45f);
  }
  canvas::poly(in, 5, c);
  for (int i = 0; i < 5; i++) {
    const float a = -1.5708f + i * 1.25664f;
    p[0] = cx + (int)lroundf(cosf(a) * R); p[1] = cy + (int)lroundf(sinf(a) * R);
    p[2] = in[2 * i]; p[3] = in[2 * i + 1];
    p[4] = in[2 * ((i + 4) % 5)]; p[5] = in[2 * ((i + 4) % 5) + 1];
    canvas::poly(p, 3, c);
  }
}
const char* const CHEERS[] = {"Yes!", "Great!", "Nice!", "Good one!"};

// The how-to card in the film's colors: cream words, gold ring and pill, an ink board with a sky glass.
constexpr howto::Lines LINES = {"Tilt the item to its bin.", "", howto::TRAY};
void cardText(const char* s, int cx, int top, uint16_t c, bool big) {
  const font::Font& f = big ? ukfont::FONT36 : ukfont::FONT24;
  font::text(f, s, cx - font::textWidth(f, s) / 2, top, c);
}
constexpr howto::Look LOOK = {CREAM, GOLD, MUTED, INK, rgb(0x8cc8e6), rgb(0xf0c8a0), INK, cardText};
}  // namespace

const gfx::Sprite& Game::icon() const { return LAUNCHER_ICON; }

void Game::enter(const AppEnter& e) {
  svc_ = e.svc;
  ms_ = e.ms;
  seed_ ^= e.ms * 2654435761u + e.nowSec + 1;
  demo_ = e.demo; teach_ = e.teach;
  const bool teach = demo_ || !teach_ || teach_->due();
  screen_ = teach ? SC_CARD : SC_CITY;
  askCity_ = teach && !demo_;
  card_.begin(howto::TRAY, true);
  wantsHome_ = homeDown_ = false;
  hold_ = ui::Hold{};
  gate_.shown(ms_);
  steady_ = tilt::Steady{};
  frames_.reset();
  if (!loadBackdrop()) wantsHome_ = true;   // no room for the play screen: back to the launcher, nothing lost
}

void Game::leave() {
  delete[] back_;   // 450 KB of PSRAM: unpacked again on the next visit
  back_ = nullptr;
}

bool Game::loadBackdrop() {
  if (!back_) back_ = new (std::nothrow) uint16_t[gfx565::W * gfx565::H];
  return back_ && packed565::decode(PLAY, back_);
}

uint32_t Game::rand() {   // xorshift32
  seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5;
  return seed_;
}

// A round: ten different items this city's bins take, shuffled, with at least two of those the cities sort differently
// (the point of the city choice).
void Game::deal() {
  uint8_t pool[64];
  int n = 0;
  for (int i = 0; i < ITEM_COUNT && n < 64; i++)
    if (sortedIn(ITEMS[i], city_)) pool[n++] = (uint8_t)i;
  for (int i = n - 1; i > 0; i--) { const int j = (int)(rand() % (uint32_t)(i + 1)); const uint8_t t = pool[i]; pool[i] = pool[j]; pool[j] = t; }
  int differ = 0;
  for (int i = 0; i < ROUND; i++) differ += citiesDiffer(ITEMS[pool[i]], city_);
  for (int i = ROUND; i < n && differ < 2; i++)   // swap a differing item in for an ordinary one
    if (citiesDiffer(ITEMS[pool[i]], city_))
      for (int k = 0; k < ROUND; k++)
        if (!citiesDiffer(ITEMS[pool[k]], city_)) { const uint8_t t = pool[k]; pool[k] = pool[i]; pool[i] = t; differ++; break; }
  memcpy(deck_, pool, ROUND);
}

// The tilt is read from how the board is held as a round starts.
void Game::start(City c) {
  city_ = c;
  deal();
  memset(result_, 0, sizeof result_);
  turn_ = right_ = streak_ = 0;
  startMs_ = ms_;
  if (screen_ == SC_CARD) neutral_ = card_.neutral();
  else if (!steady_.get(ms_, &neutral_)) neutral_ = {gx_, gy_, gz_};
  for (int b = 0; b < BIN_COUNT; b++) { joyOn_[b] = shakeOn_[b] = false; binBlinkAt_[b] = ms_ + 900 + rand() % 2600; }
  sparking_ = false;
  screen_ = SC_PLAY;
  gate_.shown(ms_);
  spawn();
  popup(gfx565::CX, HINT, CREAM, 1800);
  hintUntil_ = ms_ + 1800;
}

void Game::spawn() {
  const PackedImage& art = *ITEM_ART[current().art];
  spriteW_ = art.width; spriteH_ = art.height;
  if (art.width > SPRITE || art.height > SPRITE || !packed565::decode(art, sprite_)) spriteW_ = spriteH_ = 0;   // a broken picture: the eyes still fall
  x_ = gfx565::CX << 8; y_ = SPAWN_Y << 8;
  scale_ = 256; look_ = 0;
  dropping_ = acted_ = touched_ = false; waitAt_ = 0; tiltTravel_ = 0; pourAt_ = ms_; wiggleAt_ = ms_ - WIGGLE_MS;
  // A tilt still held from the last item steers this one only once it is let go or pushed further.
  spawnTiltX_ = (int)tilt::from({gx_, gy_, gz_}, neutral_).x;
  tiltArmed_ = abs(spawnTiltX_) <= DEAD_MG;
  phase_ = FALL; phaseMs_ = ms_;
  blinkAt_ = ms_ + 1200 + rand() % 1800;
}

// An item nobody has touched waits over the bins, and now and then the hint says how to play.
void Game::nudge() {
  if (!waitAt_) waitAt_ = ms_;
  if (since(waitAt_) > 4000 && !popFor_) { popup(gfx565::CX, HINT, CREAM, 1600); waitAt_ = ms_; }
}

// Where the falling item goes in: the bin nearest its middle, so one between two bins still lands somewhere.
void Game::land() {
  landed_ = (Bin)nearestBin(x_ >> 8);
  fromX_ = x_; fromY_ = y_;
  phase_ = SINK; phaseMs_ = ms_;
}

void Game::judge(Bin b) {
  const Bin want = wanted();
  if (b == want) {
    right_++; streak_++;
    result_[turn_] = 1;
    joyOn_[b] = true; joyAt_[b] = ms_;
    sparkle(b);
    char line[24];
    if (streak_ >= 3) snprintf(line, sizeof line, "%d in a row!", streak_);
    else snprintf(line, sizeof line, "%s", CHEERS[rand() % 4]);
    popup(binX(b), line, GOLD, 900);
    phase_ = GAP; phaseMs_ = ms_;
    return;
  }
  streak_ = 0;
  result_[turn_] = -1;
  shakeOn_[b] = true; shakeAt_[b] = ms_;
  popup(binX(b), "Oops!", MISS, 600);
  phase_ = POP; phaseMs_ = ms_;
}

const font::Font& Game::popFont() const { return strlen(popText_) > 12 ? ukfont::FONT24 : ukfont::FONT36; }
bool Game::blinked(uint32_t at) const { return !os::before(ms_, at + BLINK_MS + 1); }

void Game::popup(int x, const char* text, uint16_t color, uint32_t forMs) {
  snprintf(popText_, sizeof popText_, "%s", text);
  popColor_ = color; popAt_ = ms_; popFor_ = forMs;
  const int half = font::textWidth(popFont(), popText_) / 2;
  popX_ = clampi(x, half + 40, gfx565::W - half - 40);
}

void Game::sparkle(Bin b) {
  sparking_ = true; sparkAt_ = ms_;
  for (int i = 0; i < SPARKS; i++)
    sparks_[i] = {(int16_t)binX(b), (int16_t)BIN_TOP, (int16_t)((int)(rand() % 320) - 160), (int16_t)(-200 - (int)(rand() % 200)), (uint8_t)(i % 4)};
}

void Game::next() {
  if (++turn_ < ROUND) { spawn(); return; }
  screen_ = SC_DONE;
  gate_.shown(ms_);
  if (teach_) teach_->done();   // a round played to its end: the card is learned
  telemetry::roundFinished(svc_, {name(), city_, "done", (long)((ms_ - startMs_) / 1000), right_});   // level: the city
}

// The falling item: tilt steers it, a finger drags it, a tap sends it down fast over the bin nearest the tap. Left
// alone it drifts to the bin under it, so a small tilt lands somewhere clean.
int Game::steer(uint32_t dt, const Input& in) const {
  const int x = x_ >> 8, most = DRAG_PX_S * (int)dt * 256 / 1000;
  if (dropping_) return clampi((dropX_ - x) << 8, -most, most);
  if (in.down && !homeStarted(in)) return clampi(((in.x * 3) << 8) - x_, -most, most);
  const tilt::Vec t = tilt::from({gx_, gy_, gz_}, neutral_);
  const float k = !tiltArmed_ || fabsf(t.x) <= DEAD_MG ? 0 : fminf(1, (fabsf(t.x) - DEAD_MG) / (FULL_MG - DEAD_MG));
  if (k > 0) return (int)((t.x > 0 ? k : -k) * STEER_PX_S * 256 * dt / 1000);
  return (int)(((int64_t)(binX(nearestBin(x)) << 8) - x_) * (int64_t)dt * 3 / 1000);
}

// A tip toward the bins, held, pours the item into the bin under it: the middle bin too, which no sideways tilt can
// choose, since a sideways tilt moves the item off it.
void Game::pouring(const Input& in, float ty) {
  if (in.down || ty < POUR_MG) pourAt_ = ms_;
}

// Has the kid chosen a bin for this item? Until then it never lands: it waits over the bins. A drag or a tap on a bin
// chooses for good; a tilt chooses only while it is held, after it has moved the item a little, so a bump, a grip
// shift or a board set down a little crooked chooses nothing.
void Game::watchKid(const Input& in, int move) {
  const tilt::Vec t = tilt::from({gx_, gy_, gz_}, neutral_);
  const int tx = (int)t.x;
  pouring(in, t.y);
  if (!tiltArmed_ && (abs(tx) <= DEAD_MG || abs(tx - spawnTiltX_) > REARM_MG || since(phaseMs_) > REARM_MS)) tiltArmed_ = true;
  tiltTravel_ = tiltArmed_ && !in.down && abs(tx) > ACT_MG ? tiltTravel_ + abs(move) : 0;
  if ((in.down && !homeStarted(in) && abs(in.x - in.downX) > 4) || dropping_) touched_ = true;   // a still finger: no
  acted_ = touched_ || tiltTravel_ > ACT_PX << 8 || since(pourAt_) >= POUR_MS;
}

// 1/256 px a ms: fast when dropped, still while the round's first hint shows, else a bit faster each item.
int Game::fallSpeed(int landY) const {
  if (dropping_) return DROP_PX_S * 256 / 1000;
  if (turn_ == 0 && os::before(ms_, hintUntil_)) return 0;
  const int fallMs = FALL_FIRST_MS - FALL_STEP_MS * turn_ > FALL_LAST_MS ? FALL_FIRST_MS - FALL_STEP_MS * turn_ : FALL_LAST_MS;
  return (landY - SPAWN_Y) * 256 / fallMs;
}

void Game::fall(uint32_t dt, const Input& in) {
  const int move = steer(dt, in);   // px this frame, x 256
  watchKid(in, move);
  look_ = move > 40 ? 1 : move < -40 ? -1 : 0;
  x_ = clampi(x_ + move, binX(0) << 8, binX(BIN_COUNT - 1) << 8);
  // A finger lifted (a tap on a bin, or the end of a drag) sends it down into the bin under the finger.
  if (in.released && !homeStarted(in)) {
    const int b = binUnder(in);
    if (b >= 0) { dropping_ = true; dropX_ = binX(b); }
    else {   // a tap on the item, or between bins: it giggles, nothing is decided, and the hint says what is
      wiggleAt_ = ms_;
      if (!popFor_) popup(gfx565::CX, HINT, CREAM, 1600);
    }
  }
  const int landY = BIN_TOP + 10 - spriteH_ / 2;
  y_ += fallSpeed(landY) * (int)dt;
  if (!acted_ && y_ >= (landY - HOVER_PX) << 8) { y_ = (landY - HOVER_PX) << 8; nudge(); return; }
  if (y_ >= landY << 8 && (!dropping_ || abs((x_ >> 8) - dropX_) < 4)) land();
  else if (y_ > landY << 8) y_ = landY << 8;   // waits over the bin a tap chose until it is there
}

// Going into a bin: the one it landed on (then judged) or, after a wrong one, the right one (then its name pops up).
void Game::sink(uint32_t t) {
  const Bin want = wanted();
  const int to = binX(phase_ == SINK ? landed_ : want);
  x_ = lerp(fromX_, to << 8, t, SINK_MS); y_ = lerp(fromY_, INSIDE_Y << 8, t, SINK_MS);
  scale_ = lerp(phase_ == SINK ? 256 : 200, 80, t, SINK_MS);
  if (t < SINK_MS) return;
  if (phase_ == SINK) { judge(landed_); return; }
  char line[40];
  if (citiesDiffer(current(), city_)) snprintf(line, sizeof line, "In %s: %s!", CITY_NAMES[city_], BIN_NAMES[want]);
  else snprintf(line, sizeof line, "%s!", BIN_NAMES[want]);
  popup(binX(want), line, CREAM, 1200);
  phase_ = GAP; phaseMs_ = ms_;
}

void Game::play(uint32_t dt, const Input& in) {
  const uint32_t t = since(phaseMs_);
  const Bin want = wanted();
  switch (phase_) {
    case FALL: fall(dt, in); break;
    case SINK:
    case SINK_RIGHT: sink(t); break;
    case POP:   // a wrong bin spits it back out, dizzy
      y_ = (INSIDE_Y << 8) + (int)((POP_Y - INSIDE_Y) * 256 * ease(t, POP_MS));
      scale_ = lerp(80, 200, t, POP_MS);
      if (t >= POP_MS) { fromX_ = x_; fromY_ = y_; phase_ = HOP; phaseMs_ = ms_; }
      break;
    case HOP: {   // and it hops over to the right one
      x_ = lerp(fromX_, binX(want) << 8, t, HOP_MS);
      const float k = t >= HOP_MS ? 1 : (float)t / HOP_MS;
      y_ = lerp(fromY_, (BIN_TOP - 40) << 8, t, HOP_MS) - (int)(sinf(k * 3.14159f) * 50 * 256);
      if (t >= HOP_MS) { fromX_ = x_; fromY_ = y_; phase_ = SINK_RIGHT; phaseMs_ = ms_; }
      break;
    }
    case GAP:   // a wrong item's right bin, and the round's last word, are read before the next item comes
      if (t >= (result_[turn_] > 0 ? GAP_RIGHT_MS : GAP_WRONG_MS) && (!popFor_ || (result_[turn_] > 0 && turn_ < ROUND - 1))) next();
      break;
  }
}

// The bins blink on their own, and every animation ends by itself.
void Game::tick() {
  for (int b = 0; b < BIN_COUNT; b++) {
    if (blinked(binBlinkAt_[b])) binBlinkAt_[b] = ms_ + 1800 + rand() % 3200;
    if (joyOn_[b] && since(joyAt_[b]) > JOY_MS) joyOn_[b] = false;
    if (shakeOn_[b] && since(shakeAt_[b]) > SHAKE_MS) shakeOn_[b] = false;
  }
  if (blinked(blinkAt_)) blinkAt_ = ms_ + 1600 + rand() % 2600;
  if (sparking_ && since(sparkAt_) > SPARK_MS) sparking_ = false;
  if (popFor_ && since(popAt_) > popFor_) popFor_ = 0;
}

// In play a hand holding the board may brush the home button, so there it takes a hold (a tap says so); elsewhere a tap.
bool Game::home(const Input& in) {
  homeDown_ = in.down && ui::pressing(in, HOME_CX, HOME_CY, HOME_HIT_R);
  hold_.step(screen_ == SC_PLAY && homeDown_, ms_);
  if (screen_ != SC_PLAY) return onHome(in);
  if (onHome(in) && (!popFor_ || !strcmp(popText_, HINT))) popup(gfx565::CX, "Hold to go home", CREAM, 1800);
  return hold_.progress() >= 1;
}

void Game::update(uint32_t, uint32_t ms, const Input& raw) {
  const uint32_t dt = ms - ms_ > MAX_FRAME_MS ? MAX_FRAME_MS : ms - ms_;
  ms_ = ms;
  Input in = raw;
  gate_.filter(in, ms_);
  gx_ = raw.gx; gy_ = raw.gy; gz_ = raw.gz;
  steady_.add(raw.gx, raw.gy, raw.gz, ms_);
  if (home(in)) { wantsHome_ = true; return; }
  tick();
  switch (screen_) {
    case SC_CARD: card(in.tap && !onHome(in)); break;
    case SC_CITY:
      for (int c = 0; c < CITY_COUNT; c++)
        if (in.tapIn(CITY_BTN[c].x, CITY_BTN[c].y, CITY_BTN[c].w, CITY_BTN[c].h)) start((City)c);
      break;
    case SC_PLAY: play(dt, in); break;
    case SC_DONE:
      if (!in.tap) break;
      if (askCity_) { askCity_ = false; screen_ = SC_CITY; gate_.shown(ms_); }   // the round the card taught: now the city
      else start(city_);
      break;
    default: break;
  }
}

// The card: held flat and still the ring fills, then its line, and a tip starts Seattle's round from that grip.
void Game::card(bool tapped) {
  card_.step({gx_, gy_, gz_}, ms_, tapped);   // a tap on the line starts it too
  if (card_.go()) start(SEATTLE);
}

// --- Drawing. The play screen repaints only what moved (canvas::Frames): every draw below keeps to the clip box. ---

canvas::Box Game::itemBox() const {
  if (phase_ == GAP) return canvas::NONE;
  const int w = spriteW_ * scale_ * 280 / 65536 + 8, h = spriteH_ * scale_ * 280 / 65536 + 8;   // room for the wobble
  const int x = x_ >> 8, y = y_ >> 8;
  return {x - w / 2, y - h / 2, x + w / 2 + 1, y + h / 2 + 1};
}

canvas::Box Game::popupBox() const {
  if (!popFor_) return canvas::NONE;
  const font::Font& f = popFont();
  const int w = font::textWidth(f, popText_), y = 226 - (int)(since(popAt_) * 16 / popFor_);
  return {popX_ - w / 2 - 4, y - 4, popX_ + w / 2 + 5, y + f.lineHeight + 4};
}

canvas::Box Game::sparkBox() const {
  if (!sparking_) return canvas::NONE;
  canvas::Box b = canvas::NONE;
  const float t = since(sparkAt_) / 1000.0f;
  for (const Spark& s : sparks_) {
    const int x = s.x + (int)(s.vx * t), y = s.y + (int)(s.vy * t + 450 * t * t);
    b = canvas::unite(b, {x - 11, y - 11, x + 12, y + 12});   // a spark's arms reach r + 3, r up to 7
  }
  return b;
}

void Game::render() {
  const uint32_t look = (uint32_t)screen_ | (uint32_t)city_ << 4;
  const int hx = HOME_CX * 3 + 1, hy = HOME_CY * 3;
  const canvas::Mover sign = {{hx - 39, 0, hx + 40, hy + 40}, (int)((uint32_t)homeDown_ | (uint32_t)(hold_.ring() * 40) << 1)};
  if (screen_ == SC_CARD) {   // the ring as it fills; its words change with the look
    const canvas::Mover m[2] = {{howto::RING_BOX, card_.key()}, sign};
    frames_.render(m, 2, look | (uint32_t)card_.phase() << 8 | (uint32_t)card_.elbows() << 10, [&] { draw(); });
    return;
  }
  if (screen_ != SC_PLAY) { frames_.render(nullptr, 0, look | (uint32_t)homeDown_ << 8 | (uint32_t)right_ << 12, [&] { draw(); }); return; }
  canvas::Mover m[8];
  // Keys: anything that changes what a box shows.
  const uint32_t blink = ms_ - blinkAt_ < BLINK_MS;
  m[0] = {itemBox(), (int)((uint32_t)phase_ | (uint32_t)scale_ << 3 | blink << 12 | (uint32_t)(look_ + 1) << 13 |
                           (uint32_t)(wobble() & 0xff) << 16 | (uint32_t)turn_ << 24)};
  for (int b = 0; b < BIN_COUNT; b++) {
    const Pt l = pupil(b, 0), r = pupil(b, 1);   // pupils move at most 7 px either way
    m[1 + b] = {binBox(b), (int)(binMotion(b) | (uint32_t)(l.x + 8) << 15 | (uint32_t)(l.y + 8) << 19 | (uint32_t)(r.x + 8) << 23 |
                                 (uint32_t)(r.y + 8) << 27 | (uint32_t)(ms_ - binBlinkAt_[b] < BLINK_MS) << 31)};
  }
  m[4] = {popupBox(), (int)(popAt_ | 1)};   // its box moves as it rises
  m[5] = {sparkBox(), (int)(sparking_ ? since(sparkAt_) / 16 + 1 : 0)};
  m[6] = {{120, STRIP_Y - 4, 360, DOTS_Y + 12}, (int)((uint32_t)turn_ | (uint32_t)(result_[turn_ < ROUND ? turn_ : 0] + 1) << 8)};
  m[7] = sign;
  frames_.render(m, 8, look, [&] { draw(); });
}

int Game::wobble() const {
  if (phase_ != FALL) return 0;
  return (int)(sinf(ms_ * (since(wiggleAt_) < WIGGLE_MS ? 0.05f : 0.011f)) * (since(wiggleAt_) < WIGGLE_MS ? 22 : 9));
}

// A bin's hop (it stretches up from its floor) and shake (side to side), packed for the frame key.
// Where a bin's eye i looks: toward the item, except between items.
Pt Game::pupil(int b, int i) const {
  const uint32_t mo = binMotion(b);
  const int stretch = (int8_t)(mo & 0xff), dx = (int)((mo >> 8) & 0x1f) - 8;
  const Eye& e = BIN_FACES[b].eye[i];
  const int ex = e.x + dx, ey = BIN_FLOOR - (BIN_FLOOR - e.y) * (256 + stretch) / 256, reach = e.r - e.r / 2 - 1;
  if (phase_ == GAP) return {0, 0};
  return {clampi(((x_ >> 8) - ex) / 28, -reach, reach), clampi(((y_ >> 8) - ey) / 28, -reach, reach)};
}

uint32_t Game::binMotion(int b) const {
  const int stretch = joyOn_[b] ? (int)(sinf(since(joyAt_[b]) * 3.14159f / JOY_MS) * 34) : 0;
  const int shake = shakeOn_[b] ? (int)(sinf(since(shakeAt_[b]) * 0.045f) * 6 * (SHAKE_MS - since(shakeAt_[b])) / SHAKE_MS) : 0;
  return (uint32_t)(stretch & 0xff) | (uint32_t)(shake + 8) << 8 | (uint32_t)joyOn_[b] << 13 | (uint32_t)shakeOn_[b] << 14;
}

void Game::draw() {
  switch (screen_) {
    case SC_CITY: drawCity(); break;
    case SC_PLAY: drawPlay(); break;
    case SC_CARD: drawCard(); break;
    default: drawDone(); break;
  }
  drawHome();
}

void Game::drawCity() {
  packed565::draw(TITLE, 0, 0, 1);
  centered(ukfont::FONT24, "Where do you live?", 160, INK);
  for (int c = 0; c < CITY_COUNT; c++) pill(CITY_BTN[c], CITY_NAMES[c]);
}

void Game::drawCard() {   // over the bins it is about
  backdrop();
  howto::draw(card_, LINES, LOOK);
}

void Game::backdrop() const {
  const canvas::Box& c = canvas::clipBox();
  for (int y = c.y0; y < c.y1; y++) memcpy(gfx565::fb + y * gfx565::W + c.x0, back_ + y * gfx565::W + c.x0, (size_t)(c.x1 - c.x0) * 2);
}

void Game::drawPlay() {
  backdrop();
  for (int b = 0; b < BIN_COUNT; b++) drawBin(b);
  drawItem();
  if (sparking_) {
    const float t = since(sparkAt_) / 1000.0f;
    const int r = (int)(6 * (1 - t * 1000 / SPARK_MS)) + 1;
    for (const Spark& s : sparks_) {
      const int x = s.x + (int)(s.vx * t), y = s.y + (int)(s.vy * t + 450 * t * t);
      canvas::disc(x, y, r, SPARK_COLORS[s.color]);
      canvas::span(y, x - r - 3, x + r + 4, SPARK_COLORS[s.color]);
      for (int k = -r - 3; k <= r + 3; k++) canvas::span(y + k, x, x + 1, SPARK_COLORS[s.color]);
    }
  }
  if (popFor_) {
    const canvas::Box b = popupBox();
    outlined(popFont(), popText_, b.x0 + 4, b.y0 + 4, popColor_);
  }
  drawStrip();
}

// A bin: its own picture from the backdrop, stretched up while it hops and slid while it shakes, and its eyes, which
// follow the falling item, blink, squint when shaken and smile when fed right.
void Game::drawBin(int b) {
  const uint32_t mo = binMotion(b);
  const int stretch = (int8_t)(mo & 0xff), dx = (int)((mo >> 8) & 0x1f) - 8;
  if (stretch || dx) {
    const canvas::Box box = binBox(b), in = cut(box);
    for (int y = in.y0; y < in.y1; y++) {
      const uint16_t* src = back_ + (BIN_FLOOR - (BIN_FLOOR - y) * 256 / (256 + stretch)) * gfx565::W;
      uint16_t* row = gfx565::fb + y * gfx565::W;
      for (int x = in.x0; x < in.x1; x++) row[x] = src[clampi(x - dx, box.x0, box.x1 - 1)];
    }
  }
  const BinFace& face = BIN_FACES[b];
  const bool blink = ms_ - binBlinkAt_[b] < BLINK_MS;
  const Look look = joyOn_[b] ? GLAD : shakeOn_[b] || blink ? SHUT : OPEN;
  for (int i = 0; i < 2; i++) {
    const Eye& e = face.eye[i];
    const int ex = e.x + dx, ey = BIN_FLOOR - (BIN_FLOOR - e.y) * (256 + stretch) / 256;
    const Pt p = pupil(b, i);
    canvas::disc(ex, ey, look == OPEN ? e.r : e.r + 3, look == OPEN ? WHITE : face.body);   // over the painted eye
    eye({ex, ey, e.r, look, p.x, p.y, false});
  }
}

// The item's eyes: dizzy while a wrong bin spits it out, glad going into the right one, now and then a blink.
int Game::itemLook() const {
  if (phase_ == POP || phase_ == HOP) return DIZZY;
  if (phase_ == SINK_RIGHT || (phase_ == SINK && landed_ == wanted())) return GLAD;
  return ms_ - blinkAt_ < BLINK_MS ? SHUT : OPEN;
}

// The item: its picture, squashed a little as it falls, shrunk as it goes in, with googly eyes on top.
void Game::drawItem() {
  if (phase_ == GAP) return;
  const int sx = scale_ * (256 + wobble()) / 256, sy = scale_ * (256 - wobble()) / 256;
  const int w = spriteW_ * sx / 256, h = spriteH_ * sy / 256;
  const int left = (x_ >> 8) - w / 2, top = (y_ >> 8) - h / 2;
  const canvas::Box in = w > 0 && h > 0 ? cut({left, top, left + w, top + h}) : canvas::NONE;
  for (int y = in.y0; y < in.y1; y++) {
    const uint16_t* src = sprite_ + (y - top) * spriteH_ / h * spriteW_;
    uint16_t* row = gfx565::fb + y * gfx565::W;
    for (int x = in.x0; x < in.x1; x++) {
      const uint16_t p = src[(x - left) * spriteW_ / w];
      if (p != KEY) row[x] = p;
    }
  }
  const Eyes& e = ITEM_EYES[current().art];
  const int r = e.r * scale_ / 256 > 2 ? e.r * scale_ / 256 : 2, reach = r - r / 2 - 1;
  for (int side = -1; side <= 1; side += 2)
    eye({left + (e.x + side * e.spread) * sx / 256, top + e.y * sy / 256, r, (Look)itemLook(), look_ * reach,
         phase_ == FALL ? reach : 0, true});
}

// Under the bins: the item's name, and a dot for each item of the round (green right, red missed).
void Game::drawStrip() {
  const int x = (gfx565::W - font::textWidth(ukfont::FONT24, current().name)) / 2;
  canvas::roundBox({x - 9, STRIP_Y - 3, gfx565::W - x + 9, STRIP_Y + 32}, 10, INK);
  centered(ukfont::FONT24, current().name, STRIP_Y, CREAM);
  const int x0 = gfx565::CX - (ROUND - 1) * DOT_GAP / 2;
  for (int i = 0; i < ROUND; i++) {
    const int x = x0 + i * DOT_GAP;
    if (i == turn_ && !result_[i]) { canvas::disc(x, DOTS_Y, 8, INK); canvas::disc(x, DOTS_Y, 6, CREAM); continue; }
    canvas::disc(x, DOTS_Y, 7, INK);
    canvas::disc(x, DOTS_Y, 5, result_[i] > 0 ? GOOD : result_[i] < 0 ? MISS : MUTED);
  }
}

// The item the end card explains: a missed one the cities sort differently, else any missed one, else (with none
// missed) one the cities sort differently; -1 for none.
int Game::tipItem() const {
  int best = -1, bestScore = 0;
  for (int i = 0; i < ROUND; i++) {
    const int score = 2 * (result_[i] < 0) + citiesDiffer(ITEMS[deck_[i]], city_);
    if (score > bestScore) { best = deck_[i]; bestScore = score; }
  }
  return best;
}

// The end of a round: stars, the score, and one thing worth remembering.
void Game::drawDone() {
  packed565::draw(TITLE, 0, 0, 1);
  const canvas::Box card = {54, 148, 426, 404};
  canvas::roundBox(card, 28, INK);
  canvas::roundBox({card.x0 + 5, card.y0 + 5, card.x1 - 5, card.y1 - 5}, 24, CREAM);
  centered(ukfont::FONT36, right_ >= ROUND - 1 ? "Super sorter!" : right_ >= 6 ? "Great sorting!" : "Nice try!", 156, GOOD);
  const int stars = right_ >= ROUND - 1 ? 3 : right_ >= 6 ? 2 : right_ >= 3 ? 1 : 0;
  for (int i = 0; i < 3; i++) star(gfx565::CX + (i - 1) * 56, 220, 22, i < stars ? GOLD : rgb(0xd8d0b8));
  char line[40];
  snprintf(line, sizeof line, "%d of %d sorted right", right_, ROUND);
  centered(ukfont::FONT24, line, 246, INK);
  const int tip = tipItem();
  if (tip >= 0) {
    centered(ukfont::FONT24, ITEMS[tip].name, 280, MISS);
    font::textBox({&ukfont::FONT24, 340, 3 * TEXT_LINE, 0, font::Align::CENTER}, ITEMS[tip].fact[city_], 70, 307, MUTED);
  }
  outlined(ukfont::FONT24, "Tap to play again", (gfx565::W - font::textWidth(ukfont::FONT24, "Tap to play again")) / 2, 414, CREAM);
}

// The shared sign; in play a light ring fills while it is held.
void Game::drawHome() const { ui::sign565(false, homeDown_, screen_ == SC_PLAY ? hold_.ring() : 0); }

const char* Game::screenName() const {
  static const char* const N[SC_COUNT] = {"invisible_city", "invisible_play", "invisible_done", "invisible_card"};
  return N[screen_ < SC_COUNT ? screen_ : 0];
}
void Game::debugPrint() {
  printf("[invisible screen=%s city=%s turn=%d right=%d phase=%d x=%d y=%d item=%s]\n", screenName(), CITY_NAMES[city_],
         turn_, right_, (int)phase_, itemX(), (int)(y_ >> 8), screen_ == SC_PLAY ? current().name : "-");
  printf("screen=%s\n", screenName());
}
void Game::debugCmd(const char* cmd) {
  if (!strcmp(cmd, "cities")) { screen_ = SC_CITY; askCity_ = false; return; }
  for (int c = 0; c < CITY_COUNT; c++)
    if (!strcasecmp(cmd, CITY_NAMES[c])) return start((City)c);
  if (!strncmp(cmd, "bin ", 4) && screen_ == SC_PLAY && phase_ == FALL && cmd[4] >= '0' && cmd[4] < '0' + BIN_COUNT) {
    dropping_ = true;
    dropX_ = binX(cmd[4] - '0');
  }
}
}  // namespace invisible
