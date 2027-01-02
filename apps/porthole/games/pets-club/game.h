// Pets Club: screens, animation, and glue around the pet simulation. Platform-agnostic; runs as an App in the
// Porthole shell, which owns profiles, persistence, the rest budget and the mute switch.
#pragma once
#include <stdint.h>
#include "app.h"
#include "skills.h"
#include "gfx.h"
#include "input.h"
#include "pet.h"
#include "parrot.h"
#include "content_reads.h"
#include "puzzles.h"
#include "ukrainian.h"
#include "ui.h"

namespace learn { int lines(int y, const char* s, uint8_t col, int maxLines = 3, int width = 124); }   // learn.cpp
struct PackedSprite;   // sprites.h
namespace dogcycle { int walk(uint32_t ms); int rest(uint32_t ms); }   // the dog's walk and idle pose at a time (game.cpp)

enum Sound : uint8_t { SND_NONE = 0, SND_TAP, SND_YIP, SND_HAPPY, SND_SAD, SND_CHIME, SND_BARK, SND_FANFARE };

// The parrot's swing in the room, between the door and the window: 2 px clear of the door's, the left stat pips' and
// the Farm friends frames' hotspots under it (game.cpp WALL).
inline bool tapBoxAt(int x, int y, const ui::Box& b) { return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h; }
inline bool tapBox(const Input& in, const ui::Box& b) { return in.tapIn(b.x, b.y, b.w, b.h); }
constexpr ui::Box PARROT_SWING = {41, 37, 25, 22};

class Game final : public App {
 public:
  const char* name() const override { return "Pets Club"; }
  const gfx::Sprite& icon() const override;
  const char* store() const override { return "crago"; }   // Pets Club's namespace from before Porthole: never rename
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Tint tint() const override;
  bool asleep() const override { return save_.asleep != 0; }
  bool soundOn(uint32_t ms) override;   // buzzer pattern player: true while the buzzer should be on
  bool takeSave(const void** data, size_t* len, bool allowed) override;
  bool saveUrgent() const override { return urgent_; }   // a dog moved to the farm or adopted, or the parrot's big moments: written within a second
  const char* sideStore() const override { return parrot::STORE; }   // the parrot, in the second store (parrot.h)
  bool takeSide(const void** data, size_t* len, bool allowed) override;   // the parrot's record, in nvs2
  bool wantsHome() override { bool w = wantsHome_; wantsHome_ = false; return w; }
  void leave() override;
  const char* screenName() const override;
  Surface surface() const override { return screen_ == SC_UK || ukBook() ? SURFACE_RGB565 : SURFACE_INDEXED; }   // Andika over the frame
  void debugBookPrint();   // the shelf and the open book, for debugPrint
  void debugPrint() override;
  void debugCmd(const char* cmd) override;  // test hook: "dirty" "poop" "hungry" "hearts" "books" "tricks" "hats" "grown" "dog" "old" "wall5" "sleepy" "younger" "older" "breed N" "rich" "ukmeaning|uklook|uksyl MEANING" "uksent N" "read en|uk N" "readlevel en|uk N" "ask en|uk N" (or "uk5": the sim passes one argument)
  bool nightSky() const;                    // stars in the window and over Paw Street (public for host/test_pet.cpp)
  const struct Book& debugBook() const { return curBook(); }   // the book open on the reader (host/test_pet.cpp)
  bool questionClearsArrow(bool* swallows) const;   // the open question's answers: whole on the glass, none on the forward arrow's spot unless its press is swallowed (*swallows; host/test_pet.cpp)

 private:
  const pt_services* svc_ = nullptr;   // AppEnter::svc
  enum Screen : uint8_t { SC_SPLASH, SC_INTRO, SC_NAME_PET, SC_HOME, SC_FEED, SC_PLAYMENU, SC_FETCH, SC_WORDS,
                          SC_LIBRARY, SC_READ, SC_TRICKS, SC_TRAIN, SC_BATH, SC_STATS, SC_STICKERS, SC_GIFT, SC_CELEBRATE, SC_HATS,
                          SC_STREET, SC_THEME, SC_CONFIRM_FARM, SC_FARM, SC_SHELTER, SC_WALL,
                          SC_PUZZLES, SC_PUZZLE, SC_LITTLE, SC_LITTLE_ASK, SC_SHOP, SC_COLLARS, SC_UK, SC_BOOKS, SC_PARROT, SC_PARROT_FIND, SC_PARROT_DOG, SC_PARROT_WORDS, SC_COUNT };
  struct Particle { int16_t x, y; int8_t vx, vy; uint8_t kind, life; };

  // ---- state
  Save save_{};                                    // working copy of this kid's pet
  Save out_{};                                     // the sealed copy takeSave hands to the shell
  // every profile on the device, for Paw Street; kids_[self_] is the one playing
  Profile kids_[MAX_PROFILES] = {}; Save kidSaves_[MAX_PROFILES]; bool kidHas_[MAX_PROFILES] = {}; int nKids_ = 0, self_ = 0;
  bool dirty_ = false, urgent_ = false, haveSave_ = false, wantsHome_ = false;
  bool demo_ = false;   // AppEnter::demo: a guest gets a pup at once, no parcel, naming or house
  ui::Box under_{};      // goOver: where the last page's button was
  ui::FreshGate gate_;   // every screen change ignores touches for a moment (os/api/ui.h)
  int wordCols_ = 3;
  uint32_t now_ = 0, ms_ = 0, screenMs_ = 0, pressMs_ = 0, lastTickSec_ = 0;   // pressMs_: when the current (or last) press began
  bool daylight_ = false;   // AppEnter::daylight: the launcher's brightness overrides the clock's night
  Screen screen_ = SC_SPLASH, nextAfterCelebrate_ = SC_HOME;
  Input in_{};
  Sound sound_ = SND_NONE; uint32_t soundStartMs_ = 0;
  char toast_[40] = {0}; uint32_t toastUntil_ = 0;
  Particle parts_[24] = {};
  // home / dog
  int dogX_ = 64, dogTargetX_ = 64; bool dogFlip_ = false; int8_t dogAct_ = 0; uint32_t dogActUntil_ = 0; int trickShow_ = -1;
  uint32_t nextIdleMs_ = 0, nextEventMs_ = 0; uint8_t event_ = 0; int eventX_ = 0, eventY_ = 0; uint32_t eventUntil_ = 0;
  uint8_t weather_ = 0;  // 0 clear 1 rain
  // keyboard
  char nameBuf_[12] = {0}; int nameLen_ = 0; uint8_t namePage_ = 0;
  // feed
  int feedAnimFood_ = -1; uint32_t feedAnimUntil_ = 0;
  // fetch minigame
  struct Falling { int16_t x, y, vy; uint8_t kind, alive; } falling_[6];
  int fetchScore_ = 0, fetchMiss_ = 0; uint32_t fetchEndMs_ = 0, fetchNextSpawn_ = 0; int fetchDogX_ = 64; bool fetchDone_ = false;
  // words minigame
  int wordIdx_[5] = {0}; int wordRound_ = 0, wordTyped_ = 0, wordCorrect_ = 0; char tiles_[12] = {0}; bool tileUsed_[12] = {false};
  int wordWrongTile_ = -1; uint32_t wordWrongUntil_ = 0; uint32_t wordSolvedUntil_ = 0; bool wordsDone_ = false;
  // library (the two shelves), the cover picker (SC_BOOKS) and the reader; books.h picks the shelf
  uint8_t lang_ = 0, shelf_[128] = {}; int nShelf_ = 0, shelfLevel_ = 1;   // books::Lang, books::SHELF_MAX (game.cpp asserts)
  int shelfDrag_ = -1, shelfMoves_ = 0;   // the shelf picker: the book a drag began at, moves since the shelf opened
  int bookSel_ = 0, page_ = 0, answerPick_ = -1; uint32_t answerUntil_ = 0, bookOpenMs_ = 0, bookAskMs_ = 0, pageAtMs_ = 0;
  bool picView_ = false; int readTo_ = 0; uint32_t picAtMs_ = 0, picMs_ = 0, pokeMs_ = 0;   // the reader shows the picture after page_; time spent on pictures; pages before readTo_ were turned past once; pokeMs_: the last tap the page did not turn for (the arrow nods)
  bool arrowGuard_ = false; uint32_t spotTapMs_ = 0;   // the question still swallows a tap on the forward arrow's spot (answersOnArrow); spotTapMs_ = the last tap there (spotRunOn)
  // tricks / training
  int trickSel_ = 0; uint8_t seq_[6] = {0}; int seqLen_ = 2, seqShow_ = -1, seqInput_ = 0, trainRound_ = 0; uint32_t seqStepMs_ = 0;
  uint8_t trainPhase_ = 0;  // 0 intro 1 showing 2 input 3 round ok 4 fail 5 passed
  // bath
  struct Spot { int8_t x, y; bool on; } spots_[6]; int spotsLeft_ = 0; uint32_t bathDoneMs_ = 0;
  // gift / celebrate
  pet::Gift gift_{}; bool giftOpened_ = false; char celebTitle_[24] = {0}, celebText_[48] = {0}; int celebIcon_ = 0;
  uint16_t stickersSeen_ = 0;
  int statsPage_ = 0; int hatSel_ = 0, collarSel_ = 0;
  ui::Hold buyHold_;          // the Shop's Buy, held BUY_HOLD_MS (go() resets it)
  int shortBy_ = 0;           // the Shop's "N more" panel: stars still missing, 0 = closed (go() closes it)
  uint8_t shelterSel_ = 0;   // the kennel on show, one of NUM_BREEDS
  uint8_t farmSlot_ = 0; bool farmVisit_ = false;   // the wall slot the farm shows; a visit from Farm friends goes back there
  ui::Hold yesHold_;          // the farm's Yes, held (go() resets it)
  uint32_t bounceUntil_ = 0;  // a screen's short reaction: a confirm's hint wiggles, the farm dog jumps (go() ends it)
  bool nextPart_ = false;               // The End of a part offers the next one, which stands after it on the shelf
  bool celebAnyRelease_ = false;        // the shelter's welcome card ends on any release, however long the press
  // the parrot (parrot.h, parrot_screen.cpp): this kid's, from AppEnter::side
  parrot::Save parrot_{}, parrotOut_{};
  bool parrotDirty_ = false, namingParrot_ = false;
  bool eggGift_ = false;        // today's gift was the egg
  bool parrotUnread_ = false;   // a record this build cannot read: left alone, and no egg comes
  uint8_t parrotAct_ = parrot::IDLE; uint32_t parrotActUntil_ = 0, nextParrotMs_ = 0;   // the room's parrot: a pose for a while
  uint8_t hatchPhase_ = 0; uint32_t hatchMs_ = 0;   // the parrot screen's hatching: 0 waiting, 1 cracking, 2 out
  // what the parrot says: a word (count times, the chick's twice), a line or one it made up; flipped shows its English
  struct Say {
    int8_t word = -1, line = -1, count = 1; bool flip = false; uint32_t until = 0; char name[16] = {};
    parrot::Made made = {}; bool kept = false;   // kept: it once got a seed, and shows one
    char ln[2][40] = {}; uint8_t n = 0, w = 0;   // the text wrapped (sayLayout)
  };
  Say say_{};
  int8_t pendingWord_ = -1;     // said once the room is clear: back from the screen a room thing opened, or after its toast
  uint8_t scenes_ = 0; uint32_t nextSceneMs_ = 0;   // the room's parrot scenes this visit
  int8_t lastLine_ = -1; uint32_t seedUntil_ = 0, seedGivenMs_ = 0, spokeMs_ = 0;   // the parrot screen: a seed for the line just said
  parrot::Made lastMade_ = {}; const char* lastKind_ = "";   // the made-up line it was, and its kind for telemetry
  uint64_t saidPatterns_ = 0; bool roomMade_ = false, helloed_ = false;   // the made-up lines said this visit (parrot::makeLine); the room had one
  uint8_t keptIn_ = 0;   // the line that just got a seed comes back as the keptIn_-th made-up one from here; 0 none waits
  int8_t find_[parrot::ROUND] = {}; int8_t findOpt_[3] = {}; uint8_t findAt_ = 0, findRight_ = 0, findFirst_ = 0;   // findFirst_: a bit per word found first try
  bool missed_ = false;   // this prompt (Find it, Tell the dog) already had a wrong pick
  int8_t findWiggle_ = -1, findGot_ = -1; uint32_t findMs_ = 0;   // Find it: the round and this word
  int8_t dogTrick_ = -1, dogDid_ = -1, dogTiles_[3] = {}; uint8_t dogTileN_ = 0, dogAt_ = 0, dogPhase_ = 0;
  uint32_t dogMs_ = 0;          // Tell the dog: 0 the parrot shows, 1 the kid's turn, 2 the dog does a tile, 3 done
  uint8_t wordsPage_ = 0;
  // puzzles and little reads (learn.cpp)
  uint32_t* wallet_ = nullptr;            // the kid's stars (os/api/stars.h), kept and saved by the shell
  NewSpots* news_ = nullptr;              // the red dot on Play and Puzzles (Kid news)
  uint32_t rng_ = 0, questionSeed_ = 0, seen_ = 0, roundEndMs_ = 0;
  learn::puzzles::Item question_{}, review_{};
  uint8_t strand_ = 0, level_ = 0, little_ = 0, readLevelWas_ = 0, pageLines_ = 8; int8_t easyAt_ = 0, reviewAt_ = -1;
  bool levelUp_ = false; int asked_ = 0, right_ = 0, answered_ = -1, roundStars_ = 0;
  skills::Book* book_ = nullptr;   // the kid's skill ratings (AppEnter::book), or own_ when the shell gives none
  skills::Book own_{};
  skills::Round pay_{};   // this round's points toward stars (os/api/skills.h)
  uint32_t shownMs_ = 0;   // when the current question showed: an answer's time counts from here
  uint8_t readLevelNow() const;   // the Little reads level (1..READ_LEVELS) the engine's reading rating serves
  uint8_t roundLevel_ = 0;   // the strand's level when the round began: a higher one at its end is a level up
  uint64_t readsSeen_ = 0;
  char readLines_[learn::READ_LINES][40] = {}; int readLineCount_ = 0;
  // Ukrainian words (ukrainian.cpp); asked_, right_, answered_ and roundStars_ are the puzzles'
  learn::uk::Question ukQ_{}; uint32_t ukSeed_ = 0; uint16_t ukAsked_[learn::uk::ROUND] = {};
  uint16_t ukRecent_[16] = {}; uint8_t ukRecentN_ = 0;   // words asked lately (this visit), so the next rounds vary
  int16_t ukReview_ = -1; int8_t ukReviewAt_ = -1; uint8_t ukBuilt_ = 0; uint16_t ukUsed_ = 0;
  // A miss leaves the question up: the options (or tiles) missed stay red and off (ukMissed_), a tile that is only out
  // of order flashes (ukFlash_). Only the first answer rates; ukDots_ is each question's: 0 not yet answered, 1 right
  // the first time, 2 found later. ukSeen_: the exercises whose line was shown this visit, which only the first one gets.
  uint16_t ukMissed_ = 0; uint8_t ukSeen_ = 0, ukDots_[learn::uk::ROUND] = {}; int8_t ukFlash_ = -1;
  // A sentence (ukQ_.kind SENTENCE, sentences_uk.h): which one, the round's places for them (bits), its tiles and where
  // they are, the tiles tapped into the translation in order (ukBuilt_ of them), the misses, and when it was put up.
  int8_t ukSent_ = -1; uint8_t ukSentAt_ = 0, ukMisses_ = 0, ukSeq_[learn::uk::MAX_BANK] = {};
  learn::uk::Bank ukBank_{}; ui::Box ukTileBox_[learn::uk::MAX_BANK] = {}; uint32_t ukStartMs_ = 0;

  // ---- helpers
  void go(Screen s);
  void sound(Sound s) { sound_ = s; soundStartMs_ = ms_; }
  void toast(const char* s, uint32_t ms = 2200);
  void spawn(int x, int y, int kind, int n);
  void updateParticles();
  void drawParticles();
  void markDirty() { dirty_ = true; }
  // The press now lifting began at least ms after the screen, or its phase (screenMs_), started: a finger already
  // down when results or a quiz appear in place, or held from just after a screen change, never answers on its lift.
  bool pressedAfter(uint32_t ms) const { return (int32_t)(pressMs_ - screenMs_) >= (int32_t)ms; }
  void setNameBuf(const char* name);   // the pet-name keyboard's text, cut to ui::NAME_LEN
  bool debugBooks(const char* cmd);
  void debugAge(const char* cmd);
  int dogSize() const;
  const PackedSprite& dogFrame(int pose) const;
  void drawDog(int x, int y, int pose, bool flip, int scale = 1);
  void drawHat(int x, int y, int pose, bool flip, int scale);
  int wornHat() const;
  void drawCover(int x, int y, int w, int h, const struct Book& bk);
  void drawBackButton();
  bool backButton();
  bool homeButton();
  bool backClicked();   // the back button on release, however long it was held
  void drawToast();
  void drawHearts(int cx, int y, int hearts);
  void drawStatPips(int x, int y, int value, const PackedSprite& icon, uint8_t col);
  void drawRoom();
  void drawWindow(int x, int y, int w, int h);
  void drawShelf(int x, int y);
  int  idlePose();
  int  trickPose(bool& flip);
  int  trickPose(bool& flip, int x, int base, int trick);   // trick's pose for a dog at x on base (and what it draws beside it)
  void drawThought();
  void drawHomeButtons(); void drawHomeIcon(int i, bool pr);
  void tick();
  void startTrickShow(int trick);
  bool checkStickers(Screen next); void leaveCard(Screen to);
  void celebrate(const char* title, const char* text, int icon, Screen next);

  // ---- screens
  void updateSplash(); void drawSplash();
  void updateIntro(); void drawIntro();
  void updateNamePet(); void drawNamePet();
  void updateHome(); void drawHome();
  int poopX() const; int walkClamp(int x) const; void dogBox(int& x, int& y, int& w, int& h) const; bool butterflyClear(const ui::Box& b) const;
  void homeBrain(); void keepToRug(); void pickIdle(); void homeWalk(); void homeEvents(); void homeTouches(); void homeFurniture(); bool homeWindowSide(); void updateEmptyRoom(); void toggleLamp(); void tapDog();
  void updateFeed(); void drawFeed();
  void updatePlayMenu(); void drawPlayMenu();
  void startFetch(); void updateFetch(); void drawFetch(); void drawFetchHud();
  void startWords(); void nextWord(); void updateWords(); void drawWords(); void drawWordsDone(); void drawWordTiles();
  void updateLibrary(); void drawLibrary();
  void updateBooks(); void drawBooks(); void drawPaws(int cx, int y, int paws);
  void refreshShelf(); void openShelf(int lang); void openBook(); void drawBookShelf(); void updateBookShelf();
  void drawCoverIcon(int cx, int cy, int icon); bool pageWaits() const; void bookDone(bool right);
  int bookTitleLines(const struct Book& bk) const; int bookAnswerTop(const struct Book& bk) const;
  ui::Box bookAnswerBox(const struct Book& bk, int i) const; bool answersOnArrow(const struct Book& bk) const; void askQuestion(); void debugAsk(int lang, int n); bool spotRunOn();
  void updateRead(); void turnPage(int dir); void drawRead(); void drawReadPage(int top, int npages); void drawReadMarks(int npages); void drawPicture(int top); void drawReadQuestion(int qTop);
  bool ukBook() const { return lang_ == 1 && (screen_ == SC_BOOKS || screen_ == SC_READ); }
  void drawBookText();   // a Ukrainian book's Andika over the expanded frame (ukrainian.cpp)
  void updateTricks(); void drawTricks();
  void startTrain(); void updateTrain(); void drawTrain();
  void trainZones(int zx[3], int zy[3], int& scale, int& dx, int& dy) const;
  int trainHitZone(int x, int y) const;
  void startBath(); void updateBath(); void drawBath();
  void updateStats(); void drawStats();
  void updateStickers(); void drawStickers();
  void updateGift(); void drawGift();
  void updateCelebrate(); void drawCelebrate();
  void updateShop(); void drawShop();
  void updateWear(); void drawWear();   // Hats and Collars: flip, try on, wear; buy with a hold
  void wearIt(bool collars, int sel); void buyIt(bool collars, int sel, int price, const char* name);
  void drawBuyButton(int price); void drawShortPanel();
  void updateStreet(); void drawStreet(); void drawStreetHouse(int i, bool night);
  void updateTheme(); void drawTheme();
  void updateConfirmFarm(); void drawConfirmFarm();
  int askNoYes(); float drawNoYes();   // the farm's No! (on release) / Yes (held YES_HOLD_MS)
  void updateFarm(); void drawFarm();
  bool farmBringBack() const { return !farmVisit_ && pet::canBringBack(save_); }   // never on a visit
  void bringDogBack(); void drawBringBack(const ui::Box& b, bool picture);
  void updateShelter(); void drawShelter(); void adoptShelterPup();
  void updateWall(); void drawWall();
  void fillNames(const char* src, char* out, size_t cap) const;
  void payRound();   // the round's points into stars, at its end (os/api/skills.h)
  skills::Skill puzzleSkill() const;
  void drawStarCount(int y) const;
  void updatePuzzles(); void drawPuzzles();
  uint8_t puzzleLevel(int strand) const; void startPuzzles(int strand); void nextPuzzle();
  learn::puzzles::Puzzle puzzle() const;
  void updatePuzzle(); void drawPuzzle(); void drawPuzzleDone();
  void drawPuzzleAnswers(const learn::puzzles::Puzzle& p); void drawPuzzleFeedback(const learn::puzzles::Puzzle& p, bool right);
  void startReads(); void nextRead(); int readPages() const; int readAnswerTop() const;
  void updateLittle(); void drawLittle();
  void updateLittleAsk(); void updateLittleNext(); void drawLittleAsk(); void drawLittleDone();
  void startUk(); void nextUk(); bool nextUkSentence(); void layUkBank(); void ukBuiltTexts(char (*out)[learn::uk::TILE_CHARS]) const; void ukSentenceDone(int last); void ukAnswer(bool right); void ukTried(int i, bool right); void ukAdvance(); void ukFresh(); bool ukFlashing() const;
  bool ukOpen(int i) const; uint8_t ukFill(int i) const;
  void updateUk(); void updateUkOptions(); void updateUkTiles(); void updateUkSentence(); void drawUk(); void drawUkSentence(); void drawUkSentenceText(const uint16_t* pal); void drawUkDone(); void drawUkDots(int y); void drawUkText(); void drawUkPrompt(const learn::uk::Word& w); void drawUkChoices(const learn::uk::Word& w);
  void ukDebug() const; void ukDebugTiles() const; void ukDebugSentence() const; bool ukDebugCmd(const char* cmd);
  // the parrot (parrot_screen.cpp)
  void loadParrot(const SaveSlot& side);
  bool eggComes() const { return !parrotUnread_ && parrot::eggDue(parrot_) && !pet::partyDue(save_, now_); }   // as today's gift
  void parrotChanged(bool urgent = false) { parrotDirty_ = true; urgent_ |= urgent; }   // urgent: the egg, hatching, its name
  bool parrotHere() const { return parrot::hasEgg(parrot_); }
  bool parrotAsleep() const;
  const PackedSprite& parrotFrame(parrot::Look look, int pose) const;
  int parrotPose() const;
  void parrotBrain();
  void drawSwing(int cx, int top, int bar, int sway);
  void drawParrotOnSwing(int cx, int bar, int scale, int pose);
  void drawRoomParrot();
  bool parrotTapped();   // the room's swing: true when it opened the parrot's screen
  void openEggGift(); void drawEggGift();
  void updateParrot(); void giveParrotSeed(uint16_t today); void tapInfo(); bool helloDue() const; void drawParrot(); void updateHatch(); void drawHatch(); void drawEggCard();
  void nameParrot();
  ui::Box roomBubble() const; void roomSayFlip();
  ui::Box bubbleBox(int cx, int top) const;
  bool saying() const; void sayText(char* out, size_t n) const; void sayLayout(); void flipSay();
  static constexpr uint32_t SAY_MS = 5000, MADE_MS = 12000;   // a made-up line is a sentence or two to read
  uint32_t sayMs() const { return say_.made.pattern ? MADE_MS : SAY_MS; }
  void parrotSay(int word, int count = 0, uint32_t holdMs = SAY_MS); void parrotLine(int line, const char* name = nullptr);
  void parrotScenes(); bool madeScene(); bool trickScene(); void parrotNames(int word);
  void drawBubble(int cx, int top, int tipX);
  void parrotTalk(); const char* sayKnown(); const char* sayMade(); bool newLine(parrot::Made& m); void parrotGrew(int before); void parrotGoal(char* out, size_t n) const;
  void startFind(); void updateUnnamed(); void tellDogOrSay(); void drawFindDots(int y); bool seedShown() const; void nextFind(); void updateFind(); void drawFind(); void drawWordPic(int w, int cx, int cy);
  void openWords();   // the words list, at the first word not learned yet
  void startTellDog(); void nextTellDog(); void updateTellDog(); void drawTellDog(); void updateParrotWords(); void drawParrotWords();
  void wordRight(int w);
  void parrotDebug() const; bool parrotDebugCmd(const char* cmd);
  void enterHouse();
  void finishAdoption();
  void goOver(Screen s, const ui::Box& under);
  int tileX(int i) const { return (wordCols_ == 3 ? 41 : 28) + (i % wordCols_) * 26; }
  int tileY(int i) const { return (wordCols_ == 3 ? 66 : 60) + (i / wordCols_) * 26; }
  const struct Book& curBook() const;
};
