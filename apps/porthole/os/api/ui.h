// Shared widgets: the look every Porthole screen shares (shell and games). Stateless: each call draws and/or
// hit-tests against the Input it is given, so the UI audit sees every region through Input::hit/tapIn.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "gfx.h"
#include "input.h"

namespace ui {
struct Box { int x, y, w, h; };
struct Button { Box box; const char* label; const gfx::Sprite* icon; uint8_t col; };

uint8_t inkOn(uint8_t fill);   // readable text color for a fill: dark on bright, white on dark
void panel(const Box& b, uint8_t fill, uint8_t border);
// The platform's "new" mark (Kid news, AGENTS.md): a red dot in a white ring on b's top-right corner. The same on every
// game, like the Home button, so a kid learns it once.
void newDot(const Box& b);
void newDot565(const Box& b);   // the same on an RGB565 screen (gfx565::fb), b in logical px
void drawButton(const Button& b, bool pressed);
bool button(const Input& in, const Button& b);   // draws it (sunk while a press that began on it is on it); true on a tap
// Round button of radius 11 with a one-color icon mask drawn in white; the hit circle is 4 px wider.
bool iconButton(const Input& in, int cx, int cy, const gfx::Sprite& icon, uint8_t col);
void toast(const char* text);   // a one-line note in a white panel across the middle of the glass
// The gold-rimmed button at the top of the glass: every screen's way back. It shows a back arrow (drawBack/back) when it goes
// to an earlier screen and a house (drawHome/home) only when it leaves for the launcher, so a kid can tell the two
// apart. The glyphs are masks, for a game that draws the same button on another surface.
extern const gfx::Sprite HOME_GLYPH, BACK_GLYPH;
void drawBack();
bool back(const Input& in);
void drawHome();
bool home(const Input& in);
// The same sign on an RGB565 game (one way home, every game): the shell's navy circle at 12 o'clock, the same size
// everywhere, a house when it leaves for the launcher, an arrow when it goes back one screen (never both on one screen).
// Sunk while `down`; `hold` 0..1 fills a light ring round it (during play it takes a ui::Hold, on menus a tap).
// Painted with os/api/canvas.h, so a game repainting a clip box gets it right. SIGN_* are logical px, like ui::back's.
constexpr int SIGN_CX = 80, SIGN_CY = 12, SIGN_HIT_R = 16;
void sign565(bool back, bool down, float hold = 0);
inline bool onSign(const Input& in) { return in.tapInCircle(SIGN_CX, SIGN_CY, SIGN_HIT_R); }   // a tap on it
bool pressingSign(const Input& in);   // a press that began on it is on it: what sinks it, and what a Hold counts

// Name keyboard: a field on top, then pages of letters as a 4x4 grid of 24x22 keys with the page switch, backspace and
// OK on the last row, and an EN/UA key under it: English (A-M, N-Z) or the Ukrainian alphabet (three pages). `page` is
// the caller's (0..4; reset it to 0 with the name). Names are up to 8 letters, first one capital, UTF-8 in `buf`, whose
// `cap` bytes (with the terminator) are the save's: a Ukrainian letter takes 2, so a name may stop short of 8. `len` is
// in bytes.
constexpr int NAME_LEN = 8;
bool keyboard(const Input& in, char* buf, int& len, uint8_t& page, size_t cap);   // true on OK with at least one letter
void drawKeyboard(const Input& in, const char* buf, uint8_t page, const char* hint, size_t cap);   // hint while empty

// A press on a logical circle: the finger went down in it and is still in it.
bool pressing(const Input& in, int cx, int cy, int r);
bool pressing(const Input& in, const Box& b);   // the same for a box; logs b for the UI audit every frame
// The release counterpart: the finger went down in b and came up in it this frame, however long it was held, and
// however far it wandered inside b (Input::tap stops at an 8 px slide). Logs b for the UI audit.
bool clicked(const Input& in, const Box& b);
bool clicked(const Input& in, int cx, int cy, int r);   // the same for a circle (ui::back's, the paging arrows)
// During play a hand holding the case may brush the glass, so a game's way out there takes a hold, not a tap: HOLD_MS
// with the finger on the sign. The time counts from when the finger is on it (step's `on`: pressing, every frame), so
// one that drifts off and back starts over, and it runs on across page changes that do not hide the finger.
constexpr uint32_t HOLD_MS = 600;
// A hold let go too soon leaves its ring for FADE_MS, fading from where it got to (at least FADE_MIN, so a quick tap
// shows the ring starting): a kid who taps the sign sees it wants a hold.
constexpr uint32_t FADE_MS = 900;
constexpr float FADE_MIN = 0.5f;
class Hold {
 public:
  void step(bool on, uint32_t ms) {
    if (on && !on_) fromMs_ = ms;
    if (!on && on_) { offMs_ = ms; fading_ = true; }
    on_ = on; ms_ = ms;
    if (on) UiAudit::hold(ms - fromMs_);
  }
  bool on() const { return on_; }   // a finger on it now
  float progress(uint32_t holdMs = HOLD_MS) const {   // 0..1 over holdMs while held, else 0: a weighty choice may ask longer
    if (!on_) return 0;
    return ms_ - fromMs_ >= holdMs ? 1 : (float)(ms_ - fromMs_) / holdMs;
  }
  float ring() const {   // the home sign's ring to draw: progress(), or after an early let-go the fade
    if (on_) return progress();
    const uint32_t gone = ms_ - offMs_, held = offMs_ - fromMs_;
    if (!fading_ || gone >= FADE_MS || held >= HOLD_MS) return 0;
    const float at = (float)held / HOLD_MS;
    return (at > FADE_MIN ? at : FADE_MIN) * (FADE_MS - gone) / FADE_MS;
  }

 private:
  bool on_ = false, fading_ = false;
  uint32_t fromMs_ = 0, offMs_ = 0, ms_ = 0;
};

// A fresh screen ignores every touch until a press begins FRESH_MS after it appeared: the finger that changed it
// (still down after a long press) and the second tap of a kid's slow double tap (300-400 ms apart) would otherwise
// act on whatever now sits under them. Call shown() on every screen change and filter() on every frame's input.
// shownAt() is for a keypad, where a quick first key must count: only a press near (x, y), the tap that opened it,
// waits out FRESH_MS; one anywhere else (SPOT_R away) is a new tap and opens the gate at once.
struct FreshGate {
  static constexpr uint32_t FRESH_MS = 450;
  static constexpr int SPOT_R = 16;
  static constexpr uint32_t ALONE_MS = 1000;
  uint32_t shownMs = 0; bool closed = false, spot = false; int spotX = 0, spotY = 0;
  Box under = {}; uint32_t restMs = 0, aloneMs = ALONE_MS; bool passing = false;   // shownAlone's
  void shown(uint32_t now) { shownMs = now; closed = true; spot = false; under = {}; }
  // The page came up by itself, maybe under a finger tapping on the last one, and `b` sits where that one's button was:
  // a press on b counts once no finger was down for `alone` ms; anywhere else (the way out) FRESH_MS is enough.
  void shownAlone(uint32_t now, const Box& b, uint32_t alone = ALONE_MS) { shown(now); under = b; restMs = now; aloneMs = alone; passing = false; }
  void shownAt(uint32_t now, int x, int y) { shown(now); spot = true; spotX = x; spotY = y; }
  void filter(Input& in, uint32_t now);

 private:
  bool passes(const Input& in, uint32_t now);
  bool passesAlone(const Input& in, uint32_t now);
};
}  // namespace ui
