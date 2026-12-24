// Kaleidoscope: a tilt and touch toy. The whole round glass is a rosette of mirrored, glowing glass: tilting or dragging
// carries the pieces, a finger going round turns it, a shake scatters them, a tap pours the next of five sets, a held finger keeps the picture still. Nothing to win, nothing
// saved, no sound, no words but the how-to card's. The glass and its picture are glass.h; this is the App plumbing, the
// motion sensor, the touch and the home sign.
#pragma once
#include <stdint.h>
#include "app.h"
#include "glass.h"
#include "howto.h"
#include "ui.h"

namespace kaleido {
// ---- tuning knobs
constexpr float TILT_TAU = 0.12f;       // seconds a tilt reading is smoothed over: a hand's tremor never reaches the glass
constexpr float SETTLE_TAU = 3;         // a lean held on settles over about this long (s)...
constexpr float SETTLE = 0.6f;          // ...by this share, so a board simply held at an angle flows gently, not in a rush
constexpr float FLAT_G = 0.05f;         // a current under this is a board lying still
constexpr float IDLE_AFTER = 4;         // seconds still before the glass wanders by itself...
constexpr float IDLE_G = 0.1f;          // ...this hard: slow enough to keep looking at one picture
constexpr int SHAKE_MG = 600, JOLT_MG = 900;   // a reading this far off 1 g, or this far from the last one, is a shake
constexpr uint32_t SHAKE_EVERY_MS = 250;       // one scatter at most this often
constexpr uint32_t FADE_MS = 400;       // a new set comes in over this long
constexpr uint32_t SIGN_MS = 4000, SIGN_FADE_MS = 1200;   // the home sign is full this long after a touch, then fades...
constexpr int SIGN_REST = 10, SIGN_REST_LIGHT = 20;       // ...to this share of 32; on the light set less is lost on the cream
constexpr uint32_t CARD_MS = 6000;      // the how-to card's time before the glass, unless a tap starts it...
constexpr uint32_t CARD_READ_MS = 2000; // ...or a tip, once there was time to read it: a board in a kid's hands never lies still
constexpr uint32_t LOOK_MS = 2000;      // a finger down this long only looks; under it is a tap (small kids press for 0.6 to 2 s)

constexpr int DRAG = InputTracker::TAP_PX;   // logical px: a finger further than this from where it went down drags, up to there it taps
constexpr float FINGER_TAU = 0.05f;     // the glass catches up with the finger over about this (s): touches come in steps of 3 panel px
constexpr float FLICK_TAU = 0.35f;      // let go in motion, it slows over this: gone in about a second
constexpr float FLICK_MAX = 1200;       // px/s

class Game final : public App {
 public:
  Game() = default;
  Game(const Game&) = delete;
  Game& operator=(const Game&) = delete;
  ~Game() { delete r_; }
  const char* name() const override { return "Kaleidoscope"; }
  const gfx::Sprite& icon() const override;
  const char* store() const override { return "kaleido"; }   // nothing is saved, but the namespace is taken
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  bool takeSave(const void**, size_t*, bool) override { return false; }
  bool wantsHome() override { const bool w = wantsHome_; wantsHome_ = false; return w; }
  void leave() override;
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char* cmd) override;   // a set's name: that set, freshly poured
  const Chamber& glass() const { return glass_; }
  bool carding() const { return carding_; }
  bool frozen() const { return in_.down && !signTouch_ && !carding_; }
  int signShare() const;                     // how strongly the home sign is drawn, of 32
  bool fading() const { return ms_ - pouredAt_ < FADE_MS; }

 private:
  // The renderer's tables and the two wedges, taken on the first enter() (the board puts them in PSRAM). The wedge being
  // drawn and read all over borrows internal RAM while the game is open (AppEnter::svc, mem_take).
  struct Render {
    Paint paint;
    Cuts cuts;
    Wedge now, before;                       // before: the last set's picture, fading out
    uint16_t home[TEXELS], old[TEXELS];
    uint16_t under[72 * 78];                 // the picture under the faded home sign
  };
  Render* r_ = nullptr;
  uint16_t* fast_ = nullptr;
  Chamber glass_;
  howto::Card card_;
  const pt_services* svc_ = nullptr;   // AppEnter::svc
  Teach* teach_ = nullptr;
  bool carding_ = false, wantsHome_ = false, signTouch_ = false, sensed_ = false;
  bool cardTouch_ = false, next_ = false;                 // this press began on the card; a tap's new set is due
  int16_t lastG_[3] = {};
  float tiltX_ = 0, tiltY_ = 0, restX_ = 0, restY_ = 0;   // the smoothed lean, and the part of it held on
  float gx_ = 0, gy_ = 0, stillFor_ = 0, wander_ = 0;     // the current; seconds without one; the wandering's own clock
  uint32_t ms_ = 0, shookAt_ = 0, pouredAt_ = 0, touchedAt_ = 0, pressedAt_ = 0, cardAt_ = 0;
  float handX_ = 0, handY_ = 0, handVx_ = 0, handVy_ = 0;   // how far the glass has caught up with the finger (px from the middle), and how fast
  bool dragged_ = false;                                 // this press is a drag
  Flow flick_{};                                          // a second's worth of what a lifted finger left behind
  Input in_{};
  ui::FreshGate gate_;

  void pour(int set, bool fade);
  void moveTo(uint16_t* tex);
  void borrow();
  void giveBack();
  void sense(const Input& in, float dt);
  void current(float dt);
  void cardStep();
  void touch();
  void finger(float dt);
  void coast(float dt);
  void drawSign();
};
}  // namespace kaleido
