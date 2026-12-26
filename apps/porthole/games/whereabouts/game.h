// Whereabouts: find the place on a globe that fills the glass, get one true fact and a stamp.
// Brief: games/whereabouts/AGENTS.md. Design: docs/specs/2026-12-25-whereabouts/design.md at the repo root.
#pragma once
#include <new>
#include <optional>
#include "app.h"
#include "canvas.h"
#include "globe.h"
#include "rules.h"
#include "save.h"
#include "ui.h"
#include "view.h"

namespace whereabouts {
enum class Screen : uint8_t { MENU, HOWTO, HUNT, CLUES, FOUND, FACT, DONE, COVER, PAGE, PLACE, MORE };

class Game final : public App {
 public:
  const char* name() const override { return "Whereabouts"; }
  const gfx::Sprite& icon() const override;
  const char* store() const override { return STORE; }
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  bool takeSave(const void** data, size_t* len, bool allowed) override;
  bool wantsHome() override { const bool h = home_; home_ = false; return h; }
  void leave() override;
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char* cmd) override;   // "show": the globe turns to the place asked

  const Round* round() const { return round_ ? &*round_ : nullptr; }   // for the tests
  const Globe& globe() const { return globe_; }

 private:
  void show(Screen s);
  void spin(uint32_t ms);
  void goBack();
  bool onCard() const;               // of a fact, or the page behind it
  bool inRound() const { return screen_ == Screen::HUNT || screen_ == Screen::CLUES || screen_ == Screen::FOUND || screen_ == Screen::FACT; }   // a step back from here leaves it
  bool holds(bool on, uint32_t ms);
  void tellHow(uint32_t at);
  const char* words() const;         // at the foot of the glass
  bool back(uint32_t ms, const Input& raw);   // the sign at the top: true when it takes a step back
  void begin(Mode mode);
  void ask();                        // the next question comes up
  void say(const char* text);
  void hunt();
  void blink();                      // the glow, a frame only when it changes
  void help();                       // what comes without a tap: the glow, the arrow, how to turn
  void hush();
  bool keyed();
  void alone();
  bool led() const;
  void pickOnGlobe();
  struct Step { int x, y; };
  void closer(int country);
  bool along() const;
  void brake(float off);
  Step inward() const;               // along the pull arrow
  bool stands() const;
  void passing(const view::Spot& s);
  void pull(Compass to);             // the place is off the middle that way
  void guide();                      // after a first miss, while the globe is turned
  bool onButton() const;
  bool pulling() const { return in_.down && !onButton() && globe_.dragged(); }   // a finger turns the globe right now
  bool besideKey() const;
  bool hurried() const;
  bool meant() const;
  bool onWords() const;
  void again();                      // a stamp in the passport, its place on the globe; and the page behind a fact
  void missed(Verdict v, int country, const earth::Earth::Geo& at);
  bool wrongWay(const Place& p) const;
  void face();
  void comeBack();                   // a flag question turned out of sight
  Stamp kept(int stop) const;
  void pickFlag();
  void clues();
  void found();
  void fact();
  void more(const Stamp& s);         // the page behind its fact
  void done();
  void tour();                       // a finished trip, once more from stop to stop
  void howTo();
  void menu();
  void turnPage();
  void openStamp();

  void draw();
  void drawGlobe();
  void drawPlay();
  void drawHunt();
  void drawBook();
  int two(const canvas::Box& a, const canvas::Box& b) const;
  void drawTrip();
  void drawArrow();
  void point(int place);
  const char* title();               // of the end of a round
  int light(uint8_t* lit) const;     // the shades of the countries that stand out; how many

  Globe globe_;
  std::optional<Round> round_;
  Save save_ = {};
  Input in_;
  ui::FreshGate gate_;
  ui::Hold hold_;                    // of the sign, while a question waits for a pick
  Stamp stamps_[STOPS] = {};
  view::Flags flags_;
  const pt_services* svc_ = nullptr;
  Teach* teach_ = nullptr;
  Screen screen_ = Screen::MENU, card_ = Screen::FACT;   // card_: the fact a page was opened from
  Mode mode_ = Mode::FIND;
  uint64_t last_ = 0;                // the places of the round before
  uint32_t touched_ = 0, pressedAt_ = 0, missedAt_ = 0, slideAt_ = 0, saidAt_ = 0, keyAt_ = 0, turnedAt_ = 0, leaveAt_ = 0;
  uint32_t ms_ = 0, seed_ = 0, day_ = 0, since_ = 0, startedAt_ = 0, epoch_ = 0;
  float farOff_ = 0, nearest_ = 0;   // from the middle to the place, when the finger came down and a frame ago
  int soon_ = 0;                     // of this round's places, found with the first or second tap
  int page_ = 0, place_ = 0, stop_ = 0, named_ = 0, clue_ = 1;
  uint8_t fact_ = 0;
  canvas::Box asked_ = {}, told_ = {};   // the words on the globe: a tap on them is no pick
  enum class Lead : uint8_t { NONE, PULL, RING };
  Lead lead_ = Lead::NONE;           // after a first miss: the pull arrow, or the ring round the middle once the place is in it
  Compass to_ = Compass::NORTH;
  uint8_t stale_ = 0;                // the panel's buffers that do not show the latest yet
  bool dirty_ = false, home_ = false, turned_ = false, settled_ = false, fetches_ = false, bright_ = false, signTouch_ = false;
  char said_[96] = "";
};
}  // namespace whereabouts
