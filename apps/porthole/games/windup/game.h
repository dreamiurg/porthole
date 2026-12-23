// Windup: a kid programs a wind-up robot with tiles on the rim, winds it up, and a clock hand runs the tiles round.
// Brief: games/windup/AGENTS.md. Design: docs/specs/2026-12-23-windup/design.md.
#pragma once
#include "app.h"
#include "render.h"
#include "rules.h"
#include "save.h"

namespace windup {
constexpr uint32_t TICK_MS = 900, LOOP_TICK_MS = 500;   // a tile's turn; a loop's or its end's, where the robot waits
constexpr uint32_t HAND_MS = 250, REST_MS = 150;        // of it, the hand's way to the tile, which lights as it gets there; the robot goes, then rests
constexpr uint32_t BACK_MS = 300, BACK_HOLD_MS = 300;   // a loop's round done: the hand sweeps back to its tile, and the count ticks
constexpr int LONG_RUN = 12;                            // tiles into a run, the fast-forward mark comes up on a first one too
constexpr uint32_t DOUBLE_TAP_MS = 600;                 // a second tap this soon on the place just emptied is the same tap
constexpr uint32_t CROSS_MS = 3000;                     // a loop tile's cross stays this long after a tap on the tile
constexpr uint32_t IDLE_HINT_MS = 6000;                 // no tile and no finger this long: the tray glows on and off
constexpr uint32_t BUMP_MS = 1000, LOOK_MS = 900, ROLL_MS = 500, NUDGE_MS = 900;
class Game final : public App {
 public:
  const char* name() const override { return "Windup"; }
  const gfx::Sprite& icon() const override;
  const char* store() const override { return STORE; }
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t ms) override;   // one chime when a level is solved
  bool takeSave(const void** data, size_t* len, bool allowed) override;
  bool wantsHome() override { const bool h = home_; home_ = false; return h; }
  void leave() override { left(); chime_ = chiming_ = false; }
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char* cmd) override;   // "level N": open it, "par": its par program on the rim
  const Program& program() const { return prog_; }

 private:
  enum class Phase : uint8_t { Tick, Back, Bump, Look, Roll };   // Run: a tile's turn, a loop's way back, then how it stopped, then back
  paint::Page page_ = paint::Page::Map;
  paint::Card card_ = paint::Card::None;
  Phase phase_ = Phase::Tick;
  Input in_;
  ui::FreshGate gate_;
  canvas::Frames<paint::MOVERS> frames_;
  uint32_t ms_ = 0, t_ = 0 /* into the phase */, winAt_ = 0, chimeAt_ = 0, levelAt_ = 0, nudgeAt_ = 0, touchAt_ = 0, gapAt_ = 0, lockedAt_ = 0, stopAt_ = 0, pressAt_ = 0, crossAt_ = 0;
  Save save_{};
  Teach* teach_ = nullptr;
  bool dirty_ = false, home_ = false, fast_ = false, nudge_ = false, bumped_ = false, chime_ = false /* asked for */, chiming_ = false;
  int world_ = 0, level_ = 0, runs_ = 0, ticks_ = 0;   // runs_: of this level since it was opened; ticks_: tiles so far in this run
  Board board_{0};
  Program prog_;
  Run run_{board_, prog_};
  uint16_t gaps_ = 0;           // the slots tiles were taken out of: open until WIND UP
  int next_ = 0;                // the slot the next tray tile drops into: an open one, or the one after the last tile
  struct Draft { Program prog; uint16_t gaps = 0; int next = 0; } drafts_[N_LEVELS];   // each level's rim as the kid left it, until it is solved or the game closes
  int locked_ = -1;             // Map: the locked level just tapped
  int tapped_ = -1;             // the last slot emptied, at gapAt_
  int cross_ = -1;              // Build: the slot of the loop tile just tapped, at crossAt_: its cross is up
  int loop_ = -1, round_ = 0;   // Run: the slot of the loop at work, -1 for none, and which of its rounds this is, from 1
  int lit_ = -1, glow_ = -1;
  Step step_ = Step::DONE;      // what the lit tile did
  Robot was_;                   // where the robot was when it lit
  float handFrom_ = 0;
  uint64_t trail_ = 0;          // stays after a run that did not win, until the program changes
  struct { int8_t x, y; } path_[GRID * GRID];   // the squares from the start, loops cut out: the way back
  int pathN_ = 0;
  bool open_ = false;           // a level is open and not solved this time: "left" when the kid goes
  void map(int world);
  void ending();
  void keep();
  void hintsOver();
  void open(int level);
  Program startRow(int level) const { return Program::from(hasBit(save_.solved, level) ? "" : LEVELS[level].laid); }   // on the rim before the kid lays any
  void build();
  void tapSlot(int i);
  void takeOut(int i);
  void changed() { glow_ = -1; trail_ = 0; }   // the last run is no longer this program's
  void drop(uint8_t tile);
  void close();
  bool asking() const;
  uint32_t winMs() const { return page_ == paint::Page::Win ? ms_ - winAt_ : 0; }
  bool dancing() const { return page_ == paint::Page::Win && winMs() < paint::DANCE_MS; }
  bool mark() const { return page_ == paint::Page::Run && (runs_ > 1 || ticks_ > LONG_RUN); }   // the fast-forward mark is up
  uint32_t handMs() const { return phase_ == Phase::Back ? BACK_MS : phase_ <= Phase::Bump ? HAND_MS : 0; }   // the hand's way, this phase
  int pointed() const;
  void wind();
  void light();
  void back();
  void count(int loop);
  void walked();
  void ticked();
  void run(uint32_t dt);
  void phase(Phase p) { phase_ = p; t_ = 0; }
  void won();
  void left();
  void report(const char* result);
  void mapTaps();
  void buildTaps();
  void runTaps(uint32_t dt);
  void winTaps();
  float ease(uint32_t from, uint32_t to) const;
  float handDeg() const;
  paint::Pose pose() const;
};
}  // namespace windup
