#pragma once
#include "app.h"
#include "cards.h"
#include "globe.h"
#include "puzzles.h"
#include <save.h>
#include "album.h"
#include "explore.h"
#include "north_trip.h"

namespace island {
inline constexpr const char* STORE = "island";
constexpr uint32_t MAGIC = 0x49534c31;
struct Position {
  Scene scene = Scene::Arrival, place = Scene::Lisbon;
  uint8_t page = 0;
  bool valid() const;
};
struct Trip {
  static constexpr int LIMIT = 40;
  Position at{}, trail[LIMIT]{};
  uint8_t depth = 0, visited = 0;
  enum Clue : uint16_t { LETTER=1, PRINT=2, TILE=4, FLAG=8, WHALE=16, SUN=32, WALL=64, GIFT=128 };
  uint16_t clues = 0;
  Progress progress;
  Scene shot = Scene::Boat;
  uint8_t detail = 0;

  bool has(Clue c) const { return clues & c; }
  bool valid() const;
  unsigned marks() const;
  unsigned goal() const;
  Card card(bool replay=false) const;
  void next();
  void go(Scene scene);
  void travel(Scene town);
  void resume();
  void back();
  void oneMadalena();   // its second page is gone until the tile
  void solved();
  bool contains(Scene scene) const;
 private:
  void push();
  void returnToLisbon();
  bool midLetter() const;
  Card detour(Card early) const;
  bool revisit(Scene scene);
  Card street() const;
  Card town() const;
  Card menu(bool replay) const;
  Card album(bool replay) const;
  Card reward() const;
  Card photos() const;
  Card opening(bool replay) const;
  unsigned introduction() const;
};
constexpr size_t SAVE_V1_SIZE = 152;
constexpr size_t SAVE_V2_SIZE = 208;
struct Save {
  os::save::Head head{};
  Trip trip;
  NorthSave north;
  Passport passport;
  uint32_t crc = 0;
};
static_assert(offsetof(Save, north) == SAVE_V1_SIZE - 4);
static_assert(offsetof(Save, passport) == SAVE_V2_SIZE - 4);
inline void seal(Save& s) { os::save::seal(&s, sizeof s, MAGIC, 3); }

class Game final : public App {
 public:
  const char* name() const override { return "Island"; }
  const char* store() const override { return STORE; }
  const gfx::Sprite& icon() const override;
  Surface surface() const override { return failed_ ? SURFACE_INDEXED : SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  void enter(const AppEnter& e) override;
  void update(uint32_t, uint32_t ms, const Input& in) override;
  void render() override;
  bool takeSave(const void** data, size_t* len, bool allowed) override;
  bool saveUrgent() const override { return urgent_; }
  bool wantsHome() override;
  void leave() override;
  void leaveAt(uint32_t ms, const char* why) override;
  void suspend() override { album_.suspend(); }
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char*) override {}
 private:
  const pt_services* svc_ = nullptr;
  Album album_;
  PackStatus media_;
  Globe globe_;
  Explore free_;
  NewSpots* news_ = nullptr;
  bool entryDown_ = false;
  bool exploreTap(const Input&);
  void excursion(const Input&);
  void drawEntry() const;
  void drawPortugal() const;
  void portugalInput(const Input&, const Input&);
  void loadExplore();
  Puzzles puzzles_;
  TripStats stats_;
  Save save_;
  Trip replayTrip_;
  Teach* teach_ = nullptr;
  Card card_ = Card::Cover, overlay_ = Card::Count;
  bool full_ = false, retrying_ = false, albumFromEnd_ = false;
  uint32_t messageAt_ = 0;
  const north::Hint* message_ = nullptr;
  void loadNorth(bool forward);
  Card northPrediction() const;
  Card northOpens(Command) const;
  void showNorth(Card overlay, const char* via);
  // How long a second tap in the same place is ignored. Photo is longest: its Continue replaces the shutter.
  static constexpr uint32_t SAME_PAGE = 260, NEW_PAGE = 450, PHOTO = 600, CALM = 800;
  bool repeated(const Input&, Command);
  bool beside(const Input&) const;
  void remember(const Input&, Command, uint32_t wait = SAME_PAGE);
  void northTap(Command);
  void northPress(const Input&, Command);
  void northNavigate(Command);
  void performTrip(Command);
  void drawNorthHints() const;
  void northChoice(unsigned index);
  void northInput(const Input&);
  void northPlay(const Input&);
  bool northMap(const Input&);
  bool duckShow(const Input&);
  bool diveShow(const Input&, Command);
  void turnPage(const Input&);
  void drawNorthPlay(uint32_t elapsed) const;
  void drawNorth() const;
  Command pressed_ = Command::None, lastKey_ = Command::None, aim_ = Command::None;
  bool replay_ = false, home_ = false, dirty_ = false, urgent_ = false;
  bool failed_ = true, preview_ = false, block_ = false, active_ = false;
  bool forward_ = false, echoed_ = false, dragged_ = false;
  bool skips_ = false;       // this touch only hurried the ducks
  uint32_t arrives_ = 0;     // end of the duck swim or the shortened whale dive
  uint32_t swimLeft() const { return os::before(ms_, arrives_) ? arrives_ - ms_ : 0; }
  uint32_t asked_ = 0;   // when the page that is still on its way was asked for
  uint32_t ms_ = 0, opened_ = 0, hint_ = 0, lastTap_ = 0, guard_ = 0;
  int tapX_ = -100, tapY_ = -100, endX_ = -100, endY_ = -100;   // where the last tap began, for one that slid, and ended
  char labels_[2][24]{};
  int label_ = 0;
  const char* mode_ = "new";
  Trip& t() { return replay_ ? replayTrip_ : save_.trip; }
  const Trip& t() const { return replay_ ? replayTrip_ : save_.trip; }
  void load(bool forward);
  bool fill();
  bool blank() const { return album_.late() && ms_ - asked_ < 350; }
  void anticipate();
  Card opens(Command) const;
  void aim(const Input&);
  void light(const Input&, Command);
  Input lift(Input, Command lit) const;
  void transition(const char* via);
  void perform(Command cmd);
  void controls(const Input&);
  void switchTrip(Command cmd);
  void miss();
  void play(const Input&);
  void globeSpun(const Input&);
  void spin(const Input&);
  void retry(const Input&);
  void pollPack(const Input&);
  void hold(const Input& in);
  void drawCard() const;
  View view() const;
};
}  // namespace island
