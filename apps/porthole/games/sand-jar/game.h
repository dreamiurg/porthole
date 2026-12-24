// Sand Jar: a tilt toy. Hold the round board and tilt it: sand, water or stars move inside like a jar. A touch is a
// fingertip in the jar (Orbits: a heavy star everything orbits). One screen, four modes, a tap on the bottom button
// cycles them; nothing to win and nothing saved. The physics is physics.h; this is the App plumbing, the motion
// sensor, the touch, and the renderer (cell resolution, only the cells that changed reach the panel).
#pragma once
#include <stdint.h>
#include "app.h"
#include "howto.h"
#include "physics.h"
#include "ui.h"

namespace sandjar {
// ---- tuning knobs
constexpr uint32_t STEP_MS = 16;     // physics ticks at the prototype's ~60 Hz...
constexpr int MAX_STEPS = 2;         // ...at most this many a frame: a slow frame slows the jar down, never piles up
constexpr uint32_t LATE_MS = 45;     // a frame longer than this (two vsyncs are 34 ms, three 51) ran late...
constexpr uint32_t SLOW_MS = 500;    // ...so for this long the jar takes one step a frame: a brief slow motion
constexpr float TILT_EASE = 0.6f;    // share of the way to a new sensor reading the tilt moves each frame (noise)
constexpr float FLAT_G = 0.05f;      // in-plane gravity under this is the jar lying flat: 0 g, nothing avalanches
constexpr int SHAKE_MG = 600;        // a reading this far off 1 g (milli-g) is a shake...
constexpr int JOLT_MG = 900;         // ...and so is a jump this big from one frame's reading to the next
constexpr float TRAIL_MID = 1.5f, TRAIL_SIDE = 0.25f;   // Orbits: light a body leaves in its cell and the four around
constexpr float CORE = 0.4f;         // Orbits: a body's own cell, as a share of the prototype's one-pixel core
constexpr uint32_t CARD_MS = 2000;   // the how-to card's time up before the toy, unless a tip starts it sooner

class Game final : public App {
 public:
  Game() = default;
  Game(const Game&) = delete;
  Game& operator=(const Game&) = delete;
  ~Game() { delete jar_; delete t_; for (Seen& s : seen_) delete[] s.cells; }   // what the first enter() took
  const char* name() const override { return "Sand Jar"; }
  const gfx::Sprite& icon() const override;
  const char* store() const override { return "sandjar"; }   // nothing is saved, but the namespace is taken
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }   // a toy: no buzzer
  bool takeSave(const void**, size_t*, bool) override { return false; }
  bool wantsHome() override { bool w = wantsHome_; wantsHome_ = false; return w; }
  void leave() override;
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char* cmd) override;   // "sand" "rainbow" "beach" "orbits": that mode, freshly poured
  uint32_t steps() const { return jar_->frame; }   // physics steps since the last pour (a pour resets it)
  bool fast() const { return fast_; }               // the grid is in internal RAM (AppEnter::svc, mem_take)
  const Jar& jar() const { return *jar_; }           // for host/test_sand_jar.cpp, after enter()
  bool carding() const { return carding_; }         // the how-to card is up

 private:
  // What one of the panel's buffers holds, per cell: render() writes a cell's 3x3 block only when it changed since it
  // last drew into that buffer (which holds the frame from two renders ago). Kept out of the internal RAM the jar
  // needs: allocated once, and only ever scanned in order.
  struct Seen { const uint16_t* target; uint16_t* cells; bool valid; int buttons; };   // buttons: the state they were drawn in
  static constexpr int BG_N = 802;   // background rings: (2dx)^2 + (2dy)^2 >> 5 from the middle, the last one black
  struct Shine { uint16_t cell; uint8_t add; };

  // Renderer tables, rebuilt when the mode changes.
  struct Tables {
    uint16_t bg[4][BG_N];         // the mode's background per ring, in four dither levels
    float vignette[BG_N];         // grains darken toward the rim (0..1)
    uint8_t noise[256];           // dither level of each cell in a 16x16 tile
    Shine shine[640]; int shines; // the glass's reflection, in cell order
    uint8_t span[G][2];           // each row's cells inside the glass: [first, last + 1)
    float sin[256];               // the prototype's 256-step sine
  };
  // Both allocated on the first enter() (the Jar is ~153 KB): static internal RAM is capped (platformio.ini), so on
  // the board they land in PSRAM, which is slower for random access than internal RAM.
  Jar* jar_ = nullptr;
  Tables* t_ = nullptr;
  int16_t* fast_ = nullptr;       // while open and lit: the Jar's grid in internal RAM, if the device lends it (null: in the Jar)
  bool ready() const { return jar_ && t_ && seen_[0].cells && seen_[1].cells; }
  Seen seen_[2] = {};
  int nextSeen_ = 0;
  bool started_ = false, wantsHome_ = false;
  // The how-to card (os/api/howto.h) while this kid is being taught: its line over the jar for CARD_MS, or until a tip.
  howto::Card card_;
  const pt_services* svc_ = nullptr;   // AppEnter::svc
  Teach* teach_ = nullptr;
  bool carding_ = false, primed_ = false;
  uint32_t cardAt_ = 0;
  bool buttonTouch_ = false;      // this touch began on a button: it is not a finger in the jar
  bool sensed_ = false;           // lastG_ holds a reading
  int16_t lastG_[3] = {};
  float tiltX_ = 0, tiltY_ = 1;   // the eased sensor reading
  float moveX_ = 0, moveY_ = 0;   // the finger's travel (cells) since the last physics step
  uint32_t ms_ = 0, lastMs_ = 0, acc_ = 0, pours_ = 0;
  uint32_t slowUntil_ = 0;        // one physics step a frame until then (ms): the last frame ran late
  Input in_{};
  ui::FreshGate gate_;
  int upStep_ = 0;                // cell offset of "up" this frame
  bool under_ = false;            // this render changed a cell under a button

  void borrow();                  // the grid into internal RAM, if the device lends it
  void giveBack();                // the grid home to the Jar
  void pour(Mode m);
  void tables();
  void sense(const Input& in);
  void touch();
  void cardStep();
  void tick();
  void glowStep();
  Seen& seenFor(const uint16_t* target);
  // Per cell, so inlined into drawCells: the board's compiler kept them as calls, which cost as much as a plain cell.
  [[gnu::always_inline]] inline uint16_t grain(int i, int c, int ring) const;
  [[gnu::always_inline]] inline uint16_t water(int i, int c, int ring) const;
  [[gnu::always_inline]] inline uint16_t sky(int c, uint16_t bg) const;
  void drawCells(Seen& s);
  void drawCores(Seen& s);
  void drawButtons(Seen& s);
  void drawCard() const;
  void drawHome(bool down) const;
  void drawModes(bool down) const;
};
}  // namespace sandjar
