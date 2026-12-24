// The how-to card: how a game teaches itself in about five seconds, on the page that already waits for a steady grip.
// One component every tilt game calls (design: "Meetup feedback: every game teaches itself in five seconds").
//
// State 1, hold: a picture of hands and the board in the game's pose (a wheel held upright, a tray held flat, or a
// finger tapping), "Hold it like this" / "Hold it flat", and a ring round the picture that fills only while the board is
// still. A wobble pauses the ring (it never starts over); after WOBBLE_MS of wobble the line asks to rest the elbows.
// State 2, ring full: the game's two lines (at most five words each) and "Turn to start" / "Tip to start" / "Tap to
// start"; doing the move starts the game (a tap on the card does too: the start line looks like a button), and the
// picture rocks to show the move. No word "calibrate". Hands that cannot hold still fill the ring on their average grip.
// A game that is not teaching (AppEnter::teach, os/api/app.h, says it was learned) skips state 2: a full ring starts it.
// The neutral the ring settled on is the game's calibrated grip. Header for the logic, howto.cpp for the drawing,
// which takes the game's own colors and text so the card looks like the game. host/test_howto.cpp checks it.
#pragma once
#include <math.h>
#include <stdint.h>
#include "canvas.h"
#include "input.h"
#include "steer.h"
#include "tilt.h"

namespace howto {
enum Pose : uint8_t { WHEEL, TRAY, TAP };   // held upright like a wheel, flat like a tray, or a finger on the glass
enum Phase : uint8_t { HOLD, SHOW, GO };    // the ring filling, the two lines, the move made: play

struct Lines { const char* first; const char* second; Pose pose; };   // the page's table, per game

class Card {
 public:
  static constexpr uint32_t RING_MS = 1200;     // still this long (in all) fills the ring
  static constexpr uint32_t WOBBLE_MS = 4000;   // wobbling this long (in all) asks to rest the elbows
  static constexpr uint32_t CALM_MS = 200;      // a still reading this long before the ring moves
  static constexpr uint32_t MOVE_MS = 150;      // the start move held this long: a spike is not a move
  static constexpr float TURN_DEG = 15, TIP_DEG = 12;
  static constexpr float ROCK_DEG = 14;          // the picture's swing in state 2
  static constexpr uint32_t ROCK_MS = 1600;      // one swing there and back
  static constexpr uint32_t ROCK_STEP_MS = 60;   // the swing moves in steps this long: a repaint keys on them
  static constexpr int RING_DOTS_KEY = 72;       // howto::RING_DOTS (declared below)

  // A fresh card. teach false: the ring alone, and a full ring is GO. A TAP pose has no ring: it shows the lines and
  // a tap starts it (taught or not: a tap game has no grip to wait for). upright: only a board held up (`steer::upright`) fills the
  // ring, and one lying flat is asked to "Hold it up" (a game that cannot be played flat, such as Star Fighter).
  void begin(Pose pose, bool teach, bool upright = false) {
    pose_ = pose; teach_ = teach; upright_ = upright; down_ = false; steady_ = {}; stillMs_ = wobbleMs_ = moveMs_ = calmMs_ = 0; lastMs_ = shownMs_ = 0;
    started_ = false; avg_ = {0, 0, 0}; avgN_ = 0;
    phase_ = pose == TAP ? SHOW : HOLD;
  }
  // Every frame: the board's gravity (Input::gx/gy/gz) and a tap anywhere on the glass that the game did not take.
  void step(tilt::Grav g, uint32_t ms, bool tapped) {
    const uint32_t dt = started_ ? ms - lastMs_ : 0;
    lastMs_ = ms; started_ = true;
    down_ = upright_ && !steer::upright(g);
    if (down_) return;   // held flat: nothing counts, toward the ring (not even as a wobble) or as the start move
    steady_.add(g.x, g.y, g.z, ms);
    if (steer::plausible(g)) average(g);
    if (phase_ == HOLD) hold(g, ms, dt);
    else if (phase_ == SHOW) { shownMs_ += dt; show(g, dt, tapped); }
  }
  Pose pose() const { return pose_; }
  Phase phase() const { return phase_; }
  bool go() const { return phase_ == GO; }
  float ring() const { return phase_ == HOLD ? (float)stillMs_ / RING_MS : 1; }
  bool elbows() const { return wobbleMs_ >= WOBBLE_MS; }   // the second line says "Rest your elbows"
  bool flat() const { return phase_ != GO && down_; }       // an upright card held flat: the second line, or the pill, says "Hold it up"
  // Held up: the screen's bottom toward the floor, within about 50 degrees of standing.
  // The picture's rock while the lines show (degrees, a slow swing that shows the start move), 0 while holding.
  float rock() const { return phase_ == SHOW && pose_ != TAP ? ROCK_DEG * sinf((float)(shownMs_ / ROCK_STEP_MS * ROCK_STEP_MS) * 6.2832f / ROCK_MS) : 0; }   // in steps, as key()
  // What a game repainting only what moved keys the card's box by: the ring's dots while holding, the rock's frame after.
  int key() const { return phase_ == HOLD ? (int)(ring() * RING_DOTS_KEY) : 1000 + (int)(shownMs_ / ROCK_STEP_MS % 1000); }
  tilt::Grav neutral() const { return neutral_; }          // the grip the ring settled on (TAP: lying flat)
  const char* holdLine() const { return pose_ == TRAY ? "Hold it flat" : "Hold it like this"; }
  const char* stillLine() const { return flat() ? "Hold it up" : elbows() ? "Rest your elbows" : "Keep still"; }
  const char* startLine() const { return flat() ? "Hold it up" : pose_ == WHEEL ? "Turn to start" : pose_ == TRAY ? "Tip to start" : "Tap to start"; }

 private:
  // Still: the steady grip (tilt::Steady), and this reading and every one for CALM_MS on it. Steady alone forgives a
  // board rocking between two places (half its window agrees); a ring must not fill for that.
  void hold(tilt::Grav g, uint32_t ms, uint32_t dt) {
    tilt::Grav n;
    bool on = steady_.get(ms, &n) && near(g, n, tilt::Steady::AGREE_MG);
    calmMs_ = on ? calmMs_ + dt : 0;
    // Hands that cannot hold still (asked to rest their elbows already) fill it near their average grip instead: a
    // shaky kid still gets to play, on the grip they hold on average.
    const bool shaky = !on && elbows() && avgN_ && steer::plausible(g) && near(g, avg(), 3 * tilt::Steady::AGREE_MG);
    if (shaky) n = avg();
    if (calmMs_ < CALM_MS && !shaky) { wobbleMs_ += dt; return; }   // paused, never back to zero
    stillMs_ += dt;
    if (stillMs_ < RING_MS) return;
    neutral_ = n;
    phase_ = teach_ ? SHOW : GO;
  }
  void show(tilt::Grav g, uint32_t dt, bool tapped) {
    if (tapped) { phase_ = GO; return; }   // the start pill looks like a button: a tap starts it too (kid playtest)
    if (pose_ == TAP) return;
    const bool moved = steer::plausible(g) && (pose_ == WHEEL ? fabsf(steer::roll(g, neutral_)) >= TURN_DEG : tipped(g));
    moveMs_ = moved ? moveMs_ + dt : 0;
    if (moveMs_ >= MOVE_MS) phase_ = GO;
  }
  void average(tilt::Grav g) {   // a slow running average of the grip (about the last second)
    const float k = avgN_ < 30 ? 1.0f / (float)++avgN_ : 1.0f / 30;
    avg_.x += (g.x - avg_.x) * k; avg_.y += (g.y - avg_.y) * k; avg_.z += (g.z - avg_.z) * k;
  }
  tilt::Grav avg() const { return {(int)lroundf(avg_.x), (int)lroundf(avg_.y), (int)lroundf(avg_.z)}; }
  static bool near(tilt::Grav g, tilt::Grav n, int64_t a) {
    const int64_t dx = g.x - n.x, dy = g.y - n.y, dz = g.z - n.z;
    return dx * dx + dy * dy + dz * dz <= a * a;
  }
  bool tipped(tilt::Grav g) const {
    const steer::Tip t = steer::hand(g, neutral_);
    return t.x * t.x + t.y * t.y >= TIP_DEG * TIP_DEG;
  }
  tilt::Steady steady_;
  tilt::Grav neutral_ = {0, 0, -1000};
  uint32_t stillMs_ = 0, wobbleMs_ = 0, calmMs_ = 0, moveMs_ = 0, lastMs_ = 0, shownMs_ = 0;
  struct { float x, y, z; } avg_ = {0, 0, 0};
  int avgN_ = 0;
  Pose pose_ = TRAY;
  Phase phase_ = HOLD;
  bool teach_ = true, started_ = false, upright_ = false, down_ = false;
};

// The card's look, in the game's own colors (RGB565) and its own text: `text` draws one line centred on cx with its top
// at y, big (the hold line) or not (the rest). A game's not-big font fits a five-word line in 430 px and the start
// line in 220. Everything is drawn with os/api/canvas.h, so a game repainting a clip box gets it right.
struct Look {
  uint16_t ink;      // the lines
  uint16_t accent;   // the ring as it fills, the start pill
  uint16_t track;    // the ring still to fill
  uint16_t board;    // the board in the picture
  uint16_t glass;    // its screen
  uint16_t skin;     // the hands
  uint16_t pillInk;  // the start line on the pill
  void (*text)(const char* s, int cx, int y, uint16_t color, bool big);
};
// Darkens the game's page under the card (the clip box only), then draws the card for its phase. Draw it over the
// page every frame the card is up; the shell's home sign goes on top after it (ui::sign565).
void draw(const Card& card, const Lines& lines, const Look& look);
// Where the ring and the picture are: the box a game repainting only what moved gives the card's ring as a mover
// (keyed by its dots filled, (int)(ring() * RING_DOTS)); the lines change with phase() and elbows(), for its look.
constexpr int RING_X = 240, RING_Y = 178, RING_R = 104, RING_DOT = 8, RING_DOTS = Card::RING_DOTS_KEY;
constexpr canvas::Box RING_BOX = {RING_X - RING_R - RING_DOT - 1, RING_Y - RING_R - RING_DOT - 1, RING_X + RING_R + RING_DOT + 2,
                                  RING_Y + RING_R + RING_DOT + 2};
void shade();   // the darkening alone (halves every channel in the clip box)

// Teach a button when it can first be used: a ring that pulses round the real button and one short line (at most five
// words) in a bubble beside it, over the game as it plays, until the kid uses the button or SHOW_MS pass. Once a visit,
// and only while the game teaches (Teach::due(), os/api/app.h): a kid who learned the game never sees it again.
class Callout {
 public:
  static constexpr uint32_t SHOW_MS = 4000;
  void arm(bool teach) { state_ = teach ? READY : DONE; }   // on entering the game: AppEnter::teach
  void usable(uint32_t ms) {   // the button can be used now (call every frame it can): shows the callout, once
    if (state_ == READY) { state_ = SHOWING; since_ = ms; }
  }
  void used() { state_ = DONE; }   // the kid used it: nothing left to teach
  bool showing(uint32_t ms) {      // every frame, before drawing
    if (state_ == SHOWING && ms - since_ >= SHOW_MS) state_ = DONE;
    return state_ == SHOWING;
  }
  uint32_t since() const { return since_; }

 private:
  enum State : uint8_t { READY, SHOWING, DONE };
  State state_ = DONE;
  uint32_t since_ = 0;
};
// The callout over the game's frame: `button` is the button's box (physical px), `line` the words, in the game's Look
// (accent the ring and the bubble, pillInk its words, text not big). The bubble sits toward the screen's centre.
void callout(const Callout& c, canvas::Box button, const char* line, const Look& l, uint32_t ms);
void ring(canvas::Box button, uint16_t c, uint32_t ms);   // the callout's pulsing ring alone, for a pointer that needs no words
canvas::Box ringBox(canvas::Box button);      // everything ring() may touch
canvas::Box calloutBox(canvas::Box button);   // everything callout() may touch, for a game's movers
}  // namespace howto
