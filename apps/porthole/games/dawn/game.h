#pragma once
#include "app.h"
#include "chapter.h"
#include "mine.h"
#include "howto.h"
#include "party.h"
#include "svc.h"
#include "ui.h"
#include "trial.h"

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
  bool tale_ = false, trips_ = false;
  bool read_ = false;  // has tapped the opening card
  uint16_t request_ = 0;
  static constexpr int MAX_CELLS = 33 * 31;
  uint16_t path_[MAX_CELLS]{}, queue_[MAX_CELLS]{};
  void route();
  bool following() const { return follow_ && follow_ == state_.epoch; }
  void follow();
  Cell stepTo(Point from, Point pal);
  Target goal() const { return target(state_.book, state_.book.quest, state_.marks.rims); }
  bool needs(int spot) const { return dawn::needs(state_.book, state_.marks.rims, spot); }
  Cell waypoint(Point from) const;
  struct Star { Cell aim{-1, -1}; int x = 0, y = 0; bool over = false; };
  Star beacon() const;
  static bool onButton(float x, float y, int room);
  static Cell hang(float x, float y, Point fox, Point mole);
  Teach* teach_ = nullptr;
  Walker player_[2] = {Walker(0), Walker(1)};
  enum Phase : uint8_t { FIELD, HONEY, CHASE, NET, RIVER, PULL, FREE, TRIAL, REWARD, VOYAGE, MINING, GROVE, DAWN };
  bool chasing() const { return state_.phase >= HONEY && state_.phase <= FREE; }
  enum Motion : uint8_t { STOP, AIM, TIP, WAIT, VOTE };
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
    struct {
      uint16_t ms;
      uint8_t x, y, lure, gate;
    } bun;
    Trial trial;
    Logbook log;
    Marks marks;
    River river;
    Mine mine;
    bool validRiver() const;
    bool validBun() const;
    bool validTrial() const;
    bool validPoses() const;
  };
  static_assert(sizeof(Frame) == 112 && sizeof(Frame) <= party::PAYLOAD);
  Frame state_{}, peer_{};
  Point roll_{};
  Command input_{};
  bool pressed_ = false;  // this press has already chosen between the star and the ground
  uint16_t follow_ = 0;  // the scene in which this player tapped the star and walks along the path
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
    int trips = 0;
    int finds = 0, bells = 0, mail = 0, first = -1, changes = 0, visits = 1;
    Point anchor{};
    uint32_t still = 0, aimMs = 0;
  } walk_;
  // The board or pile being played, for dawn_step.
  struct Step {
    const char* quest;
    const char* job;
    int number = 0, tries = 0;
    uint32_t ms = 0;
  } step_{};
  // Only the simulation host sees both accepted commands. Never sent to the peer or saved.
  struct RiverStats {
    int start = 0;  // first board, zero outside a recorded trip
    bool replay = false, conflict = false;
    Job first[2]{};
    uint32_t began = 0, vote = 0;
    enum Way { NONE, UPPER, LOWER } way = NONE;
    struct Stage {
      uint32_t began = 0, link = 0, last = 0, gap = 0;
      int furthest = 0, steer = 0, water = 0, misses = 0;
    } stage;
  } voyage_;
  Point camera() const;
  static bool valid(const void* payload, uint16_t len);
  void show(Page page);
  void join(bool tilted);
  void disconnect(uint32_t dt);
  void meet();
  void pair(const Input& in, uint32_t dt);
  void together(const Input& in, uint32_t dt, const party::Member& other);
  void step(const Input& in, uint32_t dt, uint16_t epoch, uint32_t age);
  void receive(const party::Member& other);
  void calibrate(const Input& in);
  void start();
  bool atlas(const Input& in);
  void trips(const Input& in);
  void drawTrips() const;
  int friendVote() const;
  bool agreed() const;
  void beginBell(Zone z);
  void embark();
  void paddle(uint32_t dt);
  bool tapped(int seat);
  void obeyCrew();
  void creditBoard();
  bool ownTaps() const { return state_.phase == VOYAGE || state_.phase == MINING; }  // the quests played by tapping things
  void questTouch(const Input& in);
  const char* drawVoyage() const;
  void descend();
  void dig(uint32_t dt);
  const char* drawMine() const;
  void advanceTrial(uint32_t dt);
  const char* drawTrial() const;
  void showTrial() const;
  const char* tripName() const;
  bool buttonTouch(const Input& in) const;
  void head(const Input& in);
  void control(const Input& in, uint32_t dt);
  bool quest(uint32_t dt);
  void simulate(uint32_t dt);
  void motion(int seat, Command cmd, uint32_t dt);
  void beginBun();
  void moveRunner(int seat, Command cmd, uint32_t dt);
  void chase(uint32_t dt);
  void lure(uint32_t dt);
  void snare();
  void carry(uint32_t dt);
  void drawRiver() const;
  void drawChase() const;
  bool leftEnd() const;
  const char* chaseHint() const;
  const char* riverHint() const;
  void field(uint32_t dt);
  void discover();
  void arrive(Zone z, int from);
  void change(Phase phase);
  void settle(Phase next);
  void publish();
  void progress(const Book& before, uint32_t dt);
  void keepMarks();
  const char* stopReason() const;
  bool recording() const;
  void pairing(bool ready);
  void aimStats(bool tap);
  void sample(uint32_t dt);
  bool stalled(uint32_t dt);
  void gains(const Book& before);
  void controls(int area);
  void report();
  Step stepNow() const;
  void stepStats(uint32_t dt);
  void stepDone();
  void startRiverStats();
  void riverAction(int seat, const River& before);
  void riverChannel();
  void riverJobs(bool agreed);
  void riverLaunch(int board);
  void riverProgress();
  void riverStage(const char* result);
  void riverEnd(const char* result);
  void finish(const char* result);
  void flash(int spot);
  int nearDoor() const;
  const char* hint(char* text, int len) const;
  void send();
  void drawPick() const;
  void drawPair() const;
  void drawOpening() const;
  void drawPlay() const;
  void drawMap() const;
  void drawTale() const;
  void questLine() const;
  Point item(int i) const;
  const char* direction(char* text, int len) const;
  void drawItem(int i, int x, int y) const;
  void drawSpot(int i, int x, int y) const;
  void drawField() const;
  void drawGrove() const;
  void drawHeroes(Point view) const;
  const char* waiting(Point p) const;
  const char* nearby() const;
  int stepsLeft(Point from) const;
  const char* astray() const;
};
}  // namespace dawn
