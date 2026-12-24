#pragma once
#include "app.h"
#include "chapter.h"
#include "howto.h"
#include "party.h"
#include "svc.h"
#include "ui.h"
#include "walk.h"

namespace dawn {
constexpr uint8_t ID = 20;

class Game final : public App {
 public:
  const char* name() const override { return "Dawn"; }
  const gfx::Sprite& icon() const override;
  const char* store() const override { return STORE; }
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  bool takeSave(const void**, size_t*, bool) override;
  bool saveUrgent() const override { return urgent_; }
  bool wantsHome() override { bool out = home_; home_ = false; return out; }
  void leave() override;
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char*) override {}

 private:
  const pt_services* svc_ = nullptr;   // AppEnter::svc
  static constexpr ui::Box TAP = {25, 99, 51, 27}, TILT = {84, 99, 51, 27};
  static constexpr ui::Box AGAIN = {46, 102, 68, 26};
  enum Page { PICK, PAIR, PLAY, WON };
  Page page_ = PICK;
  svc::Radio air_;
  lan::Radio* radio_ = nullptr;   // air_, or nullptr with no radio
  party::Party party_;
  uint32_t ms_ = 0, session_ = 0;
  bool home_ = false, tilted_ = false, lost_ = false, down_ = false;
  ui::FreshGate fresh_;
  ui::Hold back_;
  howto::Card grip_;
  steer::Filter filter_;
  static constexpr int MAP_X = 124, MAP_Y = 35, MAP_R = 13;
  static constexpr ui::Box NEXT = {32, 118, 54, 24}, TALE = {91, 118, 37, 24};
  Save save_{};
  bool dirty_ = false, urgent_ = false, map_ = false;
  bool tale_ = false;
  uint16_t request_ = 0;
  static constexpr int MAX_CELLS = 33 * 31;
  uint16_t path_[MAX_CELLS]{}, queue_[MAX_CELLS]{};
  void route();
  Cell waypoint() const;
  Teach* teach_ = nullptr;
  Walker player_[2] = {Walker(0), Walker(1)};
  enum Phase : uint8_t { FIELD, GROVE, DAWN };
  enum Motion : uint8_t { STOP, AIM, TIP, WAIT };
  struct Command {
    int16_t x, y;
    Motion motion;
    uint8_t tap;
  };
  struct Pose {
    int16_t x, y;
    uint8_t done, leveling;
    Point point() const { return {(float)x, (float)y}; }
  };
  struct Frame {
    Book book;
    Pose hero[2];
    Command cmd;
    uint16_t seq, epoch;
    uint8_t version;
    Phase phase;
    uint8_t flies, notice;
    uint16_t beat, request;
  };
  static_assert(sizeof(Frame) == 62 && sizeof(Frame) <= party::PAYLOAD);
  Frame state_{}, peer_{};
  Command input_{};
  uint8_t used_[2]{};
  int door_ = -1;
  uint32_t doorMs_ = 0, noticeMs_ = 0, started_ = 0, visit_ = 0, stretched_ = 0;
  int maps_ = 0, resets_ = 0;
  uint32_t statsPeriod_ = 0;
  struct Controls {
    uint32_t play = 0, apart = 0, door = 0, stuck = 0, link = 0;
    int taps = 0, misses = 0, gains = 0;
  };
  struct Walk {
    Controls area[ZONES + 1]{};  // the final crossing has different controls from Hollow
    int finds = 0, bells = 0, mail = 0, first = -1, changes = 0, visits = 1;
    Point anchor{};
    uint32_t still = 0, aimMs = 0;
  } walk_;
  Point camera() const;
  static bool valid(const void* payload, uint16_t len);
  void show(Page page);
  void join(bool tilted);
  void disconnect();
  void pair(const Input& in, uint32_t dt);
  void step(const Input& in, uint32_t dt, uint16_t epoch, uint32_t age);
  void receive(const party::Member& other);
  void calibrate(const Input& in);
  void start();
  bool atlas(const Input& in);
  bool buttonTouch(const Input& in) const;
  void control(const Input& in, uint32_t dt);
  void simulate(uint32_t dt);
  void motion(int seat, Command cmd, uint32_t dt);
  void field(uint32_t dt);
  void discover();
  void arrive(Zone z, int from);
  void change(Phase phase);
  void publish();
  void progress(const Book& before, uint32_t dt);
  const char* stopReason() const;
  bool recording() const;
  void pairing(bool ready);
  void aimStats(bool tap);
  void sample(uint32_t dt);
  bool stalled(uint32_t dt);
  void gains(const Book& before);
  void controls(int area);
  void report();
  void finish(const char* result);
  void flash(int spot);
  int nearDoor() const;
  const char* hint(char* text, int len) const;
  void send();
  void drawPick() const;
  void drawPair() const;
  void drawPlay() const;
  void drawMap() const;
  void drawTale() const;
  void questLine() const;
  Point item(int i) const;
  const char* direction(char* text, int len) const;
  void drawField() const;
  void drawGrove() const;
  void drawHeroes(Point view) const;
  const char* nearby(Zone goal) const;
};
}  // namespace dawn
