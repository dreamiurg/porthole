// Fifty: find the US states on a globe that is close and dragged by a finger, or drive from state to state.
// Brief: games/fifty/AGENTS.md. Design: docs/specs/2026-12-25-fifty/design.md at the repo root.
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

namespace fifty {
enum class Screen : uint8_t { MENU, HOWTO, HUNT, CLUES, FOUND, FACT, DONE, ROAD, WALL, PLATE };

class Game final : public App {
 public:
  const char* name() const override { return "Fifty"; }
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
  void debugCmd(const char* cmd) override;   // "show": the map goes to the state asked

  const Round* round() const { return round_ ? &*round_ : nullptr; }   // for the tests
  const Trip* trip() const { return trip_ ? &*trip_ : nullptr; }
  const earth::Spin& globe() const { return globe_; }

 private:
  void show(Screen s);
  void spin(uint32_t ms);
  bool mapped() const;               // the globe shows
  bool turns() const;
  void cheer();
  void goBack();
  bool inRound() const { return screen_ == Screen::HUNT || screen_ == Screen::CLUES || screen_ == Screen::FOUND || screen_ == Screen::FACT || screen_ == Screen::ROAD; }   // or on a trip: a step back from here leaves it
  bool back(uint32_t ms, const Input& raw);   // the sign at the top: true when it takes a step back
  bool holds(bool on, uint32_t ms);
  void tellHow(uint32_t at);
  void go(const earth::View& to);    // a long way by a look at the whole country
  void begin(Mode mode);
  void open();                       // on the whole country, for a moment
  void toStart();
  bool opening();
  void ask();                        // the next question comes up
  void face();                       // what a shape question is about comes into view
  void comeBack();                   // and again, dragged out of sight
  void say(const char* text);
  void hunt();
  void blink();                      // the glow, a frame only when it changes
  void help();                       // what comes without a tap: the glow, the arrow, how to turn
  void guide();
  void shorten();
  void alone();
  void backAndForth();
  void bringIt();
  bool led() const;
  bool onButton() const;
  bool hurried() const;
  bool meant() const;
  bool onWords() const;
  int nearTap(Near* near) const;
  void pickOnMap();
  const char* advice(Verdict v) const;
  const char* look(int x, int y) const;   // which way from there the state asked is, on the glass already
  bool pulls() const;                // the arrow shows once the map rests: not for a state in plain view
  void missed(Verdict v, int land);
  bool away() const;                 // the state asked lies in another part: a key leads there, no pull
  int keyTo() const;
  bool flies();                      // a key was pressed
  void drawKeys() const;
  bool zoomsOut(bool close) const;    // the button, there while no hint is
  void zoomOut();
  void pickShape();
  void clues();
  const char* praise(const Plate& p, bool golden) const;
  void found();
  void fact();
  void done();
  void startTrip();
  void drive();
  void waitForDriver();
  bool onCar(int land) const;
  void steer(int state);
  void menu();
  void turnPage();
  void again();                      // a plate from the wall, its state on the map
  bool onTrip() const { return trip_.has_value(); }
  int asked() const { return round_->now().state; }

  void draw();
  void drawMap();
  void drawScreen();
  void drawHunt();
  void drawShapes();
  void drawLow(bool close);          // the hint, or the way out of the closer look
  void drawRoad();
  void drawWay();
  bool all() const;
  void drawDone();
  void drawArrow();
  void drawCapital();                // Washington, D.C.
  void light(uint8_t* lit) const;
  void lightQuestion(uint8_t* lit) const;
  int two(const canvas::Box& a, const canvas::Box& b, bool (*test)(const Input&, const canvas::Box&)) const;
  Plate kept(Plate p) const;
  view::Spot spot(int state) const { return globe_.earth().spot(LANDS[state].lon, LANDS[state].lat); }

  Paint paint_;                      // before globe_, which reads it
  earth::Spin globe_{80};
  earth::Lead lead_;
  bool brought_ = false;             // the map went to the state asked by itself: the words stay, and lead back to it
  uint8_t pulled_ = 0;               // the ways the arrow has pointed since the miss, a bit each
  std::optional<Round> round_;       // one of the two, or neither
  std::optional<Trip> trip_;
  Save save_ = {};
  Input in_;
  ui::FreshGate gate_;
  ui::Hold hold_;                    // of the sign, in a round or on a trip
  Plate plates_[STOPS] = {};
  view::Bench bench_;
  view::Pictures pictures_;
  uint8_t way_[64] = {};             // the last states driven through, the car's at the end
  int driven_ = 0;
  const pt_services* svc_ = nullptr;
  Teach* teach_ = nullptr;
  Screen screen_ = Screen::MENU;
  Mode mode_ = Mode::FIND;
  uint64_t last_ = 0;                // the states of the round before
  uint32_t touched_ = 0, pressedAt_ = 0, judgedAt_ = 0, saidAt_ = 0, leaveAt_ = 0, turnedAt_ = 0;
  uint32_t ms_ = 0, seed_ = 0, day_ = 0, since_ = 0, startedAt_ = 0, epoch_ = 0;
  int soon_ = 0;                     // of this round's states, found with the first or second tap
  int page_ = 0, state_ = 0, missing_ = -1, clue_ = 1;
  uint8_t fact_ = 0;
  canvas::Box asked_ = {}, told_ = {}, arrow_ = {}, how_ = {};   // what lies on the map: a tap on it is no pick
  uint8_t stale_ = 0;                // the panel's buffers that do not show the latest yet
  bool dirty_ = false, home_ = false, opening_ = false, bright_ = false, signTouch_ = false;
  char said_[96] = "";
};
}  // namespace fifty
