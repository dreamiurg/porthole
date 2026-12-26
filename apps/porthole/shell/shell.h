// The Porthole shell: "Who's playing?", new profiles, PIN gate, the launcher, the rest screen, and hosting the
// active game. Platform-agnostic: the firmware and the host sim both run it with their own Store and app array.
#pragma once
#include <stdint.h>
#include "app.h"
#include "canvas.h"
#include "demo.h"
#include "facedown.h"
#include "game_telemetry.h"
#include "launcher.h"
#include "news.h"
#include "teach.h"
#include "pinlock.h"
#include "profiles.h"
#include "system.h"
#include "ticks.h"
#include "ui.h"

constexpr int MAX_APPS = 24;
constexpr int MAX_STORES = MAX_APPS * 2;   // every game's save namespace and its side store (App::sideStore)

namespace shell {
// The system menu's text entry (a wifi password): any printable ASCII, up to TEXT_MAX bytes. Keys 0..TK_CHARS-1 type
// the page's characters (letters, a-z or A-Z with the shift lock; digits and symbols; more symbols), then shift, the
// page switch, space, backspace and OK.
constexpr int TEXT_MAX = 64;
enum TextKey { TK_CHARS = 26, TK_SHIFT = TK_CHARS, TK_PAGE, TK_SPACE, TK_DEL, TK_OK, TK_COUNT };
struct TextEntry { char buf[TEXT_MAX + 1] = {0}; int len = 0; uint8_t page = 0; bool upper = false; };
char textChar(const TextEntry& t, int key);   // what key types right now; 0 for none (an empty slot, a control)
bool textKey(TextEntry& t, int key);           // applies one key; true for OK with at least one character typed

// The kids' brightness, picked on the log's sun button: one per device, one byte in "sys"/"lite" (missing or
// unknown: Auto). Auto is the light of the clock: evening and night tints, the games' night scenes, a full backlight.
// The others are always daylight at their backlight %. Only the active level: the firmware still dims to 30% after a
// minute idle and goes dark after five (a game asleep(): 40%, then dark), which the wireless updater relies on.
// The values are what "sys"/"lite" holds: append only, a new level goes right before LIGHT_COUNT.
enum Light : uint8_t { LIGHT_AUTO, LIGHT_BRIGHT, LIGHT_MEDIUM, LIGHT_SOFT, LIGHT_COUNT };
constexpr uint8_t LIGHT_BACKLIGHT[LIGHT_COUNT] = {100, 100, 65, 40};   // Soft stays above the idle 30%: dimming still shows

// The backlight % the firmware sets: `active` (Shell::backlight()) in use, 30 after IDLE_MS without activity, dark
// after 5 min; a game asleep(): 40, dark after 20 s. Dark at every level: the wireless updater writes flash only then.
constexpr uint32_t DARK_MS = 300000, ASLEEP_DARK_MS = 20000;
inline uint8_t backlightFor(bool asleep, uint32_t idleMs, uint8_t active) {
  if (asleep) return idleMs > ASLEEP_DARK_MS ? 0 : 40;
  return idleMs > DARK_MS ? 0 : idleMs > IDLE_MS ? 30 : active;
}
// True once the dark has lasted SLEEP_AFTER_DARK_MS more: the firmware light-sleeps until a tap (a move no longer wakes it).
constexpr uint32_t SLEEP_AFTER_DARK_MS = 10000;
inline bool sleepFor(bool asleep, uint32_t idleMs) { return idleMs > (asleep ? ASLEEP_DARK_MS : DARK_MS) + SLEEP_AFTER_DARK_MS; }
// The clock moved by `by` seconds against millis in one frame, either way past a second of rounding (a new board's date
// put right, wifi correcting a slow or fast clock), which Shell::clockMoved must hear of.
inline bool clockJumped(int32_t by) { return by > 1 || by < -1; }
// The picker's Settings gear under the crew, a kids' size button inside the glass.
constexpr ui::Box GEAR = {68, 134, 24, 22};
constexpr uint32_t SYS_HOLD_MS = 5000;
}

class Shell {
 public:
  int debugStores(const char** out) const { return appStores(out); }   // every app's save namespaces, for tests
  // loads (or migrates) profiles, lands on the picker; sys (wireless updates, the system menu) may be null; ids are
  // the games' stable ids (APP_IDS, games/apps.h), nullptr for 1..nApps (tests)
  void begin(shell::Store& st, App* const* apps, int nApps, shell::System* sys = nullptr, const uint8_t* ids = nullptr);
  void update(uint32_t nowSec, uint32_t ms, const Input& in);   // also writes saves: app saves at most every 5 s
  void render();
  Tint tint() const;
  uint8_t backlight() const { return shell::LIGHT_BACKLIGHT[light_]; }   // % while active (shell::Light)
  Surface surface() const { return screen_ == SH_APP ? shown().surface() : adultScreen() || harborScreen() ? SURFACE_RGB565 : SURFACE_INDEXED; }
  bool asleep() const { return screen_ == SH_APP && shown().asleep(); }
  bool soundOn(uint32_t ms);          // the active game's buzzer, silenced by the profile's mute
  void suspend() { if (screen_ == SH_APP) app_->suspend(); }
  void checkpoint() { if (screen_ == SH_APP) flushApp(true); }   // before sleep or hiding a browser tab
  // The glass lit again after being dark: the touch that woke it was swallowed, but it was someone there (demo
  // mode's posters must not start on a board just woken, nor while it sleeps).
  void woke(uint32_t ms) { activity_.idleFor(ms, 0); slept_ = false; faceDown_.reset(); }
  bool takeSleep() { bool s = sleep_; sleep_ = false; return s; }   // the top strip's sleep hold was let go, or laid face down; once
  uint32_t lastSeen() const;          // newest play time on the device: restores the clock when the RTC lost it
  int profileCount() const { return prof_.count(); }
  // Demo mode (shell/demo.cpp), a switch in Admin for a meetup table: one guest in RAM, no picker, no codes, no limits,
  // the six games that hook a stranger first, then every other game, "What is this?" cards, a QR key, and posters
  // when nobody plays. The screen stays lit while it is on.
  bool demo() const { return demo_; }
  bool keepLit() const { return demo_; }
  bool warmupOn() const { return warmupOn_; }   // the warm-up's switch (shell/warmup.cpp), and whether it shows now
  bool warming() const { return warm_; }
  // serial and sim hooks
  // The RTC was lost and the clock guessed: no cap holds, and the next frame's clock refills a session it hides.
  void clockRestored() { shell::liftCaps(*st_, prof_); clockBack_ = true; }
  // The clock was put right: a board's first day moves to the new date. Set back, every lastPlayed and restUntil ahead
  // of it moves back with it (so a break it would hide still counts and a rest still ends on the true clock). Set
  // forward, what this boot stamped moves forward with it (the jump is no break, and a rest under way lasts in full);
  // stamps from before the boot stay, since the time the board was off really passed.
  void clockMoved(uint32_t from, uint32_t to);
  bool clearPin(int id);              // parent escape hatch (serial "P<n>"); false if the save did not read back
  int createProfile(const char* name, uint8_t age, const char* code);   // code "1234", "" = none; lands on the launcher
  bool openApp(const char* name);     // from the launcher; matches App::name() ignoring case, spaces and dashes
  const char* screenName() const;
  const App* onGlass() const { return screen_ == SH_APP ? &shown() : nullptr; }   // the game drawn now, or none
  bool savesFailing() const { return saveFailing_; }   // the last game save did not land (Info says so)
  void debugPrint();
  void debugCmd(const char* cmd);     // "tired" "bedtime" "rested" "younger" "older" "news" "light" (the next level), then the open game

 private:
  enum Screen : uint8_t { SH_PICK, SH_NAME, SH_AVATAR, SH_AGE, SH_PIN_SET, SH_PIN_AGAIN, SH_PIN, SH_DELETE, SH_NO_DELETE, SH_LAUNCHER, SH_REST,
                         SH_NEWS, SH_SYS_INFO, SH_SYS_UPD, SH_SYS_WIFI, SH_SYS_PASS, SH_SYS_JOIN, SH_SYS_HOME, SH_SYS_ADDR, SH_SYS_FIND, SH_LIGHT,
                         SH_SYS_ADMIN, SH_SYS_PIN, SH_SYS_PIN_SET, SH_SYS_PIN_AGAIN, SH_SYS_RESET, SH_SYS_REMOVE,
                         SH_SYS_PLAYERS, SH_SYS_PLAYER_PIN, SH_SYS_PLAYER,
                         SH_SYS_CLOCK, SH_SYS_TIME, SH_SYS_WINDOW, SH_SYS_ALLOW, SH_SYS_ZONE, SH_SYS_ZONE_SEARCH,
                         SH_SYS_GAMES, SH_SYS_ABOUT, SH_SYS_SETUP_AGAIN, SH_SETUP_WHO, SH_SETUP_TIME, SH_SETUP_CODE, SH_SETUP_DONE,
                         SH_SHUT, SH_SHOW, SH_LOG, SH_APP };   // SH_APP last: the tables in shell.cpp
  // The first-run wizard's steps (shell/setup.cpp), in order; a step that does not apply is passed over both ways.
  enum SetupStep : uint8_t { ST_WHO, ST_WIFI, ST_NAME, ST_TIME, ST_CODE, ST_DONE };

  shell::Store* st_ = nullptr;                     // real_, or demoStore_ while demo mode is on
  shell::Store* real_ = nullptr;                   // the board's flash (the host's files, a test's memory)
  shell::DemoStore demoStore_;
  bool demo_ = false;                              // "sys"/"demo" (one byte, 1 = on; missing = off)
  bool showAuto_ = false;                          // SH_SHOW: nobody played for a while (the posters), or the cards asked for
  uint8_t show_ = 0; uint32_t showMs_ = 0;         // the picture up now and when it came
  shell::System* sys_ = nullptr;
  App* const* apps_ = nullptr; int nApps_ = 0;
  uint8_t ids_[MAX_APPS] = {};                     // each game's stable id (games/apps.h)
  uint32_t gamesOff_ = 0;                          // the games a grown-up switched off, "sys"/"games" (bit id - 1)
  uint8_t gamesPage_ = 0;                          // Info -> Games
  App* app_ = nullptr;                             // the open game, or the last one (its stats stay readable)
  bool opened_[MAX_APPS] = {};                     // games entered since boot: debugPrint shows their pets
  shell::Profiles prof_{};
  int active_ = -1;                                // the profile on the launcher / in a game
  shell::KidTeach teach_{};                        // whether the open game teaches itself (shell/teach.h)
  shell::KidNews news_{};                          // what the active kid has seen of Kid news (shell/news.h)
  int newsLines_[5] = {}; int newsCount_ = 0, newsPage_ = 0;   // the "New for" screen: entry indexes, best first
  shell::Light light_ = shell::LIGHT_AUTO;         // the device's brightness ("sys"/"lite")
  uint16_t adminPin_ = 0;                          // optional device-wide code, "sys"/"admin" (pinCode, 0 = off)
  shell::PinLocks locks_{};                        // wrong tries per code, "sys"/"pinlock" (pinlock.h)
  bool sound_ = true;                              // the buzzer, device-wide: "sys"/"sound" (one byte, 0 = off; missing = on)
  static constexpr uint8_t ADMIN_PAGES = 3, DEV_DEMO_PAGE = 2;   // Device 1/3 to 3/3 (sysmenu.cpp)
  uint8_t adminPage_ = 0;
  Screen afterAdmin_ = SH_SYS_INFO;                // where the admin code leads
  bool grownUpNew_ = false;                        // this New came through the grown-up code, or the wizard: Teen and Adult offered
  shell::Limits limits_{};
  bool limitsOn_ = true;                           // screen time's master switch, "sys"/"stime" (off: no limits at all)
  shell::PlayWindow window_{}, windowDraft_{};
  bool windowSet_ = false;   // a grown-up saved the hours ("sys"/"window"): they hold on the first day too
  shell::Allowance allowance_{};
  shell::Setup setup_{};                           // "sys"/"setup": who plays, and whether teens have screen time
  bool setupSaved_ = false;                        // ... is stored: a fresh board without it gets the wizard
  SetupStep setupFirst_ = ST_WHO;                  // the run's first step: no back there (ST_TIME: a Just me board's first kid)
  struct SetupUndo { shell::Setup setup; bool limitsOn, windowSet; shell::Limits limits; shell::PlayWindow window; bool rerun; } undo_{};   // Set up again's back
  bool wizard_ = false;                            // the wizard runs: Wi-Fi, the name and the code pad are its steps
  shell::TextEntry zoneQuery_{}, zoneSearch_{}; int zonePage_ = 0;
  int page_ = 0;                                   // the launcher's page: 0 for a new kid, else the last game's
  int target_ = -1; bool deleting_ = false;        // the picker row a PIN or a delete is about
  bool holdTop_ = false;                           // the delete button goes to the half the finger was not on
  bool creating_ = false;                          // the age screen is a creation step (else: a migrated profile)
  bool editing_ = false;                           // name, face, age, code set or delete: one field of target_ from Settings > Players
  shell::Record draft_{};                          // the profile being created
  char name_[12] = {0}; int nameLen_ = 0; uint8_t namePage_ = 0;
  char pin_[5] = {0}; int pinLen_ = 0; uint16_t firstPin_ = 0; uint32_t pinWrongUntil_ = 0, pinMs_ = 0;   // pinMs_: the last digit
  uint32_t pinCalmUntil_ = 0, pinNudgeUntil_ = 0;   // the kids' wait: keys hidden until the finger rests; a tap wiggles it
  uint32_t now_ = 0, ms_ = 0, screenMs_ = 0, lastTick_ = 0, lastSaveMs_ = 0, lastRecordSave_ = 0;
  uint32_t wallet_ = 0;   // the open game's kid's stars; rec().stars takes them once the game's save has landed
  uint32_t savedStars_ = 0;                        // rec().stars as last written: a change is saved at the next tick
  uint32_t openedStars_ = 0;                       // telemetry's game_closed: the stars earned
  shell::GameTelemetry played_;                    // the open game's session, screens and heartbeat (telemetry)
  uint32_t playTickMs_ = 0;                        // monotonic duration: network clock corrections are not extra play
  uint32_t activeMs_ = 0;                          // the last touch or move: REST_SEC without one is a break
  bool clockBack_ = false;                         // clockRestored(): refill (shell::restAhead) once now_ is the new clock
  uint32_t bootSec_ = 0;                           // the clock at this boot's first frame, moved with every clockMoved
  bool sleep_ = false, slept_ = false;             // slept_: asked to sleep, not lit again since (woke())
  FaceDown faceDown_;                              // laid face down and still: sleep (os/facedown.h)
  bool faceDownOn_ = true;                         // its switch, Device 3/3: nvs2 "device"/"facedown" (0 = off; missing = on)
  uint32_t titleMs_ = 0;                           // how long the press on the top strip (picker, demo launcher) is held
  ActivityTracker activity_;                       // idle (shell::IDLE_MS without a touch or a move) is not play time
  Screen screen_ = SH_PICK;
  canvas::Frames<1> harborFrames_;
  Input in_{};
  ui::FreshGate gate_;                             // every screen change ignores touches for a moment (os/api/ui.h)
  char toast_[40] = {0}; uint32_t toastUntil_ = 0;
  shell::SysInfo info_{}; shell::UpdStatus upd_{};   // the system menu's view of sys_, read when a menu screen opens
  shell::Network nets_[shell::MAX_NETWORKS] = {}; int nNets_ = 0;   // the last scan; -1 while it runs
  bool scanRefused_ = false; uint8_t netPage_ = 0;
  shell::Network pick_{}; shell::TextEntry pass_{}; int8_t join_ = 0;   // the network being joined (sysmenu.cpp)
  bool passShown_ = false;                         // Show on the password screen: typed in full, not masked
  shell::TextEntry addr_{}; shell::Home found_{}; int8_t look_ = 0;    // the address being looked up (sysmenu.cpp)
  uint8_t blobs_[MAX_PROFILES][shell::BLOB_MAX];   // every profile's save for the game being opened
  uint8_t written_[shell::BLOB_MAX];               // the open game's save as last written (or loaded)
  size_t writtenLen_ = 0;
  bool writtenOk_ = true;                          // false: the last write failed; flushApp retries written_
  bool unreadSave_ = false;                        // the kid's save could not be read: this visit plays from RAM only
  uint8_t side_[shell::BLOB_MAX];                  // the open game's side blob (App::sideStore) as last written or loaded
  size_t sideLen_ = 0;
  bool sideOk_ = true, unreadSide_ = false;        // as writtenOk_ and unreadSave_, for the side blob
  uint8_t saveFails_ = 0;                          // the open game's writes failed this many times in a row: retries back off
  bool saveFailing_ = false;                       // the last game save did not land: Info tells the grown-up
  // The warm-up (shell/warmup.cpp): when a game's round ends, the quiz game's (Times Cards') card before it goes on.
  App* quiz_ = nullptr;                            // the game that takes AppEnter::warmup, if the image has one
  bool warmupOn_ = false;                          // device-wide, "sys"/"warmup" (one byte, 1 = on; missing = off)
  bool warm_ = false;                              // the warm-up is on the glass; the open game waits under it
  uint32_t rounds_ = 0;                            // telemetry::roundsEnded() as last seen
  bool due_ = false;                               // a round ended: the warm-up waits for the kid to move on
  uint8_t owed_ = 0;                               // by profile, a bit each: a card not answered yet, so the next game opened starts with it (RAM only)
  bool left_ = false;                              // ... and the game has left the screen the round was played on
  char playScreen_[24] = {};                       // that screen's name
  uint32_t dueMs_ = 0, warmFrom_ = 0;            // the round's end; the open game's last frame
  uint8_t tapLeft_ = 0; int tapX_ = 0, tapY_ = 0;  // the tap that brought it, for the game after it: its frames still to give, and where
  InputTracker tap_;                               // makes those frames
  uint32_t warmStars_ = 0;                         // wallet_ when it opened
  uint32_t heldMs_ = 0;                            // the open game's clock stops while the warm-up is up: ms_ - this
  uint8_t quizBlob_[shell::BLOB_MAX];              // the active kid's quiz save, as loaded or last written
  size_t quizLen_ = 0;
  bool quizUnread_ = false;   // the deck could not be read: the warm-up plays from RAM only

  shell::Record& rec() { return prof_.rec[active_]; }
  bool restingNow() const;
  shell::PlayWindow playWindow() const;   // window_, or none on a board's first day (shell::firstDay)
  // demo mode, screen time off, a grown-up's 30 minutes, or a player screen time does not hold (a grown-up, a teen)
  bool unlimited() const {
    return demo_ || !limitsOn_ || allowance_.active(ms_) || (active_ >= 0 && !shell::limitedAge(prof_.rec[active_].age, setup_.teens));
  }
  bool kidsHere() const;   // a profile screen time holds: the picker's gear then wants a hold or the code
  void enforceCurrentBudget();
  bool guardScreenTime();
  void go(Screen s);
  void land();   // the picker, the wizard on a fresh device, or the notice for a shut store
  bool adultScreen() const { return (screen_ >= SH_SYS_INFO && screen_ <= SH_SYS_FIND) || (screen_ >= SH_SYS_ADMIN && screen_ <= SH_SHOW); }
  bool harborScreen() const { return screen_ == SH_PICK || screen_ == SH_AVATAR || screen_ == SH_LOG || (screen_ == SH_LAUNCHER && !demo_); }
  void toast(const char* s);
  void drawSysToast();
  void resetPin() { pinLen_ = 0; pin_[0] = 0; }
  void typeDigit(char d) { pin_[pinLen_++] = d; pin_[pinLen_] = 0; pinMs_ = ms_; }
  char kidKey() const; char adminDigit() const; bool adminKeysHeld();   // the key released this frame ('1'..), or 0
  // flow
  void startNew();
  void choose(int id, bool del);
  void authorized();
  void select(int id);
  int appStores(const char** out) const;   // every app's save namespaces (MAX_STORES), for delete and create
  int makeProfile(uint16_t pin);   // draft_ with this code, as a new profile; its id, -1 when full
  void finishCreate(uint16_t pin);
  void openIdx(int k);
  void closeApp(const char* why);   // why: "home", "rest", "time_up" or "idle"
  void tellPlayer();   // telemetry: who plays now, by the kid's player id
  void telemetryTap();
  void drawTelemetry();                // telemetry: the kid's random player id, made the first time it is needed
  void flushApp(bool allowed);
  void writeSave(bool allowed);   // flushApp's write of the game's save
  void writeSide(bool allowed);   // and of its side blob
  void budgetTick();
  void submitPin();
  // A lock is a profile id or shell::ADMIN_LOCK (pinlock.h); its strikes count against the code it has now.
  uint16_t lockCode(int lock) const { return lock == shell::ADMIN_LOCK ? adminPin_ : prof_.rec[lock].pin; }
  // Settles in RAM, so a clock set back counts down from now instead of showing the full wait every frame.
  uint32_t pinWait(int lock) {
    shell::pinSettle(locks_.lock[lock], now_, lockCode(lock));
    return shell::pinWaitLeft(locks_.lock[lock], now_, lockCode(lock));
  }
  void pinStrike(int lock);   // a wrong code; saved
  void pinClear(int lock);    // the right code; saved only if there were strikes
  // screens
  void updatePick(); void drawPick(); void drawBattery(); void batteryLine(char* out, size_t n);
  void updateName(); void drawName();
  void updateAvatar(); void saveAvatar(); void drawAvatar();
  void updateAge(); void drawAge();
  bool kidKeysHidden();
  void fourthShown();   // the kids' pad while its fourth digit shows
  void updatePin(); void drawPin(); void drawPinPrompt(bool hidden, bool del); void drawPinWait(uint32_t wait, bool del); void drawPinDigits(); void drawPinKey(const ui::Box& b, const char* label, uint8_t col);
  void updateDelete(); void drawDelete();
  void updateNoDelete(); void drawNoDelete();   // a long press on a profile with no code to ask: nobody may delete
  bool adminSwitch() const { return screen_ == SH_PIN && deleting_ && adminPin_; }   // "Admin" on a kid's pad: delete
  void updateLauncher(); bool launcherChrome(); void drawLauncher(); void drawAppTile(int k, const ui::Box& b); void drawPageArrow(bool right);
  void drawWheel(); void drawCaption(const ui::Box* tiles, const int* games, int m);
  void updateLog(); void drawLog();
  void setLight(shell::Light l);
  void updateLight(); void drawLight();
  void updateRest(); void drawRest();
  bool newsDue();   // fills newsLines_: true when the active kid has news to see
  bool tileDot(int k) { return news_.tileDot(apps_[k]->store(), now_); }
  void updateNews(); void drawNews(); void drawNewsCard(int y, int line);
  void updateGame(); void updateApp(); void drawApp();
  int games(int* on) const;   // the launcher's list: the games switched on (demo mode: its picks first), then the add-ons
  launcher::Pages pages(const int* on, int n) const;   // that list's pages: the games', then the Workshop's
  // demo.cpp
  void enterMode(bool demo); void startOver(); bool saveDemo(bool on); void debugDemo(const char* cmd); bool adminPaging();
  void startShow(bool attract, bool qr = false); void updateShow(); void updateAttract(); int demoPick(int i) const; void drawShow(); void debugShow() const;
  bool attractDue(bool inGame) const;   // nobody has touched it long enough for the posters
  App& shown() const { return warm_ ? *quiz_ : *app_; }   // what is on the glass in SH_APP
  // warmup.cpp
  void noteRound(const char* before); bool warmupNow(bool beforeUpdate); void keepTap(); void giveTap();
  bool warmupFits() const; void startWarmup(); void updateWarmup(); void endWarmup(); void flushQuiz();
  bool saveWarmup(bool on); void debugWarmup();
  static bool wizardStep(Screen s);
  static bool editStep(Screen s);
  bool setupHoursOff(); bool setupStored(); void setupUndo(); int adultId() const; bool faceTaken(int face) const; bool olderAges() const;
  // setup.cpp: the first-run wizard, and Set up again
  void setupStart(); void setupKid();
  bool setupHas(SetupStep s) const; void setupGo(SetupStep s); void setupNext(SetupStep from); void setupBack(SetupStep from);
  void makeAdult(); void pickTime(int i); void finishSetup(); void wifiDone();
  void updateSetupWho(); void drawSetupWho();
  void updateSetupTime(); void drawSetupTime();
  void updateSetupCode(); void drawSetupCode();
  void updateSetupDone(); void drawSetupDone();
  void updateShut() {} void drawShut();   // the saves would not open (Store::shut): a notice with nothing to tap
  void drawAdminSwitches();   // sysmenu.cpp: Device 3/3's demo mode and Sleep face down
  // sysmenu.cpp: the hidden system menu (hold the picker's title)
  bool titleHeld(); bool pressedTitle() const;
  bool gearUsed();                   // the picker's gear: Settings, through the code or a hold where kids play
  bool askSleep();                   // the sleep hold let go: sleep_ (sysmenu.cpp); call once a frame, the ring reads it
  void drawSleepRing(int w);         // its ring around the battery (w px wide), while the strip is pressed
  void enterSystem();
  void askAdmin(Screen next); void adminPassed();   // next: SH_SYS_INFO, SH_NAME (New), SH_DELETE or SH_LAUNCHER (target_)
  void updateSysAdmin(); void drawSysAdmin();
  void updateSysPin(); void sysPinBack(); void submitSysPin(); void drawSysPin();
  bool saveAdminPin(uint16_t code);
  bool saveSound(bool on);
  bool saveFaceDown(bool on);
  void layDown();
  void updateSysConfirm(); void drawSysConfirm();   // reset all limits, or remove the grown-up code
  void updateSysAbout(); void drawSysAbout();
  void updateSysSetupAgain(); void drawSysSetupAgain();
  void adminPage0(); void adminPage1(); void drawAdminPage0(); void drawAdminPage1();
  bool saveTeens(bool on);
  void updateSysPlayers(); void drawSysPlayers();   // pick a player to edit
  void updateSysPlayer(); void drawSysPlayer();     // one player: name, face, age, PIN, delete
  void updateSysPlayerPin(); void drawSysPlayerPin();   // remove that player's PIN
  // Where kids play and no grown-up code is set, Settings opens on a 5 s hold, so a kid could get here: as on the
  // picker (choose()), with no code nobody deletes.
  bool deleteLocked() const { return !adminPin_ && kidsHere(); }
  void edit(Screen s);                               // open a New screen in edit mode for target_ (draft_ is its record)
  void edited(const shell::Record& changed);         // saved and read back, then the player page (or "Could not save")
  void updateSysClock(); void drawSysClock();
  void updateSysTime(); void drawSysTime(); void stepLimits(); bool timeButtons();
  void updateSysWindow(); void drawSysWindow();
  void updateSysAllowance(); void drawSysAllowance();
  void updateSysZone(); void drawSysZone();
  void updateSysZoneSearch(); void drawSysZoneSearch();
  void updateSysGames(); void drawSysGames(); void toggleGame(int k);
  void debugHome() const;   // debugPrint's [home] line
  void updateSysInfo(); void drawSysInfo();
  void updateSysUpd(); void drawSysUpd(); void drawSysAction();
  void scan(); void pollScan();
  void updateSysWifi(); void drawSysWifi(); void drawNetRow(int i, const shell::Network& n); void drawNetStatus(int y);
  void pickNet(int rows);
  void updateSysPass(); void drawSysPass(); void drawKeys(const shell::TextEntry& t);
  void join(); void pollJoin(); bool save(); void saved();
  void updateSysJoin(); void drawSysJoin();
  void updateSysHome(); void drawSysHome(); void updateSysAddr(); void drawSysAddr();
  void pollLook(); void updateSysFind(); void drawSysFind();
};
