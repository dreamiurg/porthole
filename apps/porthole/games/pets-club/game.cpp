#include "launcher_icon.h"
#include "game.h"
#include "books.h"
#include "packed_image.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "content.h"
#include "content_reads.h"
#include "sprites.h"
#include "stars.h"
#include "telemetry.h"
#include "ticks.h"
#include "utf8.h"

static_assert(books::SHELF_MAX == 128, "Game::shelf_ holds books::SHELF_MAX");
static const int ANSWER_STEP = 24;   // 22 px answer buttons, 2 px apart; the lowest ends by y 139, inside the chord
static books::Lang L(uint8_t l) { return (books::Lang)l; }

using namespace gfx;

// ---------------------------------------------------------------- small helpers
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int absi(int v) { return v < 0 ? -v : v; }
// Every walking and idling dog picks its frame here, each frame with its own hold (docs/pixel-art.md, section 6).
// Walk: contact, passing, the other contact, passing; the contacts hold a little longer. Idle: breathe out (IDLE0,
// held) and in (IDLE1, the tail wags with it), with a blink in every third breath.
struct Frame { uint8_t pose; uint16_t ms; };
static const Frame WALK_CYCLE[] = {{P_WALK0, 150}, {P_WALK1, 120}, {P_WALK2, 150}, {P_WALK3, 120}};
static const Frame REST_CYCLE[] = {{P_IDLE0, 900}, {P_IDLE1, 500}, {P_IDLE0, 900}, {P_IDLE1, 500}, {P_IDLE0, 500}, {P_BLINK, 120}, {P_IDLE0, 280}, {P_IDLE1, 500}};
template <int N> static int cycle(const Frame (&f)[N], uint32_t ms) {
  uint32_t total = 0;
  for (const Frame& x : f) total += x.ms;
  ms %= total;
  for (const Frame& x : f) { if (ms < x.ms) return x.pose; ms -= x.ms; }
  return f[0].pose;
}
int dogcycle::walk(uint32_t ms) { return cycle(WALK_CYCLE, ms); }
int dogcycle::rest(uint32_t ms) { return cycle(REST_CYCLE, ms); }
static packed565::Kept pictureKept, spritesKept;   // the book picture on show; every sprite
const uint8_t* spritePixels() { return spritesKept.get(SPRITE_PIXELS); }
static const int HOME_FLOOR_Y = 92, DOG_BASE_Y = 116;
static const int BTN_Y = 118, BTN_W = 24, BTN_H = 22;
static const int BTN_X[4] = {28, 54, 80, 106};

const Sprite& Game::icon() const { return LAUNCHER_ICON; }
void Game::enter(const AppEnter& e) {
  svc_ = e.svc;
  now_ = e.nowSec; ms_ = e.ms; daylight_ = e.daylight; wallet_ = e.stars; news_ = e.news; demo_ = e.demo;
  book_ = e.book ? e.book : &own_;
  pet::dropCarry();
  rng_ = 0; readsSeen_ = 0;   // the puzzles' dice start from the dog's seed; a visit's reads start over
  nKids_ = e.n > MAX_PROFILES ? MAX_PROFILES : e.n; self_ = 0;
  for (int i = 0; i < nKids_; i++) {
    kids_[i] = e.all[i];
    kidHas_[i] = e.saves[i].len && pet::loadBlob(e.saves[i].data, e.saves[i].len, kidSaves_[i]);
    if (e.all[i].id == e.who->id) self_ = i;
  }
  loadParrot(e.side);
  memset(&save_, 0, sizeof save_);
  haveSave_ = dirty_ = urgent_ = wantsHome_ = false; sound_ = SND_NONE;
  for (auto& p : parts_) p.life = 0;
  lastTickSec_ = now_; dogX_ = dogTargetX_ = 60; dogAct_ = 0;
  go(SC_SPLASH);
}

// Themes: one color scheme per house, chosen at adoption.
struct Theme { uint8_t wall, dots, floor, plank, rug, rugAlt, rugEdge, roof; };
static const Theme THEMES[4] = {
  {C_WALL, C_PEACH, C_FLOOR, C_WOOD, C_ROSE, C_PINK, C_PLUM, C_RED},
  {C_MINT, C_WHITE, C_TAN, C_WOOD, C_BLUE, C_SKY, C_NAVY, C_DKGREEN},
  {C_LAVENDER, C_WHITE, C_TAN, C_WOOD, C_GOLD, C_YELLOW, C_ORANGE, C_PLUM},
  {C_SKY, C_WHITE, C_WOOD, C_DKWOOD, C_ORANGE, C_YELLOW, C_RED, C_BLUE},
};
static const Theme& themeOf(const Save& s) { return THEMES[s.theme & 3]; }
static void drawHouseIcon(int cx, int groundY, int w, const Theme& th, bool lit) {
  int h = w * 7 / 8, top = groundY - h;
  rect(cx - w / 2, top, w, h, th.wall); frame(cx - w / 2, top, w, h, C_DKBROWN);
  int rh = w / 2 + 2;
  for (int r = 0; r < rh; r++) hline(cx - w / 2 - 3 + r * (w + 6) / (2 * rh), top - 1 - r, (w + 6) - 2 * (r * (w + 6) / (2 * rh)), th.roof);
  int dw = w / 4; rect(cx - dw / 2, groundY - h / 2, dw, h / 2, C_DKWOOD); pixel(cx + dw / 2 - 2, groundY - h / 4, C_GOLD);
  int ww = w / 4; rect(cx + w / 2 - ww - 3, top + 4, ww, ww, lit ? C_YELLOW : C_SKY); frame(cx + w / 2 - ww - 3, top + 4, ww, ww, C_DKWOOD);
}

void Game::enterHouse() {
  save_ = kidSaves_[self_]; haveSave_ = true;
  // the kid's name and age live in the profile; the copies in Save pick the reading level and show on the stats page
  memcpy(save_.kidName, kids_[self_].name, sizeof save_.kidName); save_.kidAge = kids_[self_].age;
  uint32_t ev = pet::simulate(save_, now_, false);
  lastTickSec_ = now_; stickersSeen_ = save_.stickersMask;
  dogX_ = 60; dogX_ = dogTargetX_ = walkClamp(dogX_); dogAct_ = 0; event_ = 0; weather_ = 0; trickShow_ = -1;
  markDirty();
  go(SC_HOME);
  if (ev & pet::EV_LONG_AWAY) {
    char buf[40];
    if (save_.asleep) snprintf(buf, sizeof buf, "%s is napping", save_.petName); else snprintf(buf, sizeof buf, "%s missed you!", save_.petName);
    toast(buf, 3000);
  }
}
void Game::finishAdoption() {
  char name[12]; memcpy(name, save_.petName, sizeof name); const uint8_t theme = save_.theme, breed = save_.breed;
  Save& s = kidSaves_[self_];
  pet::adopt(s, now_, kids_[self_].name, name); s.theme = theme; s.breed = breed; pet::seal(s);
  kidHas_[self_] = true;
  enterHouse();
}
const Book& Game::curBook() const { return books::at(L(lang_), shelf_[bookSel_ < nShelf_ ? bookSel_ : 0]); }

void Game::go(Screen s) {   // a tap acts on one screen only
  if (s == SC_LITTLE_ASK) shownMs_ = ms_;
  say_ = {}; seedUntil_ = 0;   // the parrot's bubble, and the seed for it, belong to the screen it was said on
  screen_ = s; screenMs_ = ms_; toastUntil_ = 0; in_.tap = in_.pressed = in_.longPress = false; gate_.shown(ms_);
  under_ = {}; yesHold_ = {}; buyHold_ = {}; shortBy_ = 0; bounceUntil_ = 0;
}
// To a page whose button or keys sit where the last page's button was: a press there counts once the page has shown a
// second, so a slow double tap does nothing. ui::FreshGate::shownAlone waits for a resting finger instead, which a kid
// going from an arrow straight to Pick me! never gives it.
void Game::goOver(Screen s, const ui::Box& under) { go(s); under_ = under; }
void Game::toast(const char* s, uint32_t ms) { strncpy(toast_, s, sizeof toast_ - 1); toast_[sizeof toast_ - 1] = 0; toastUntil_ = ms_ + ms; }

Tint Game::tint() const {
  if (save_.asleep && screen_ == SC_HOME) return TINT_NIGHT;
  if (screen_ == SC_PARROT_FIND) return TINT_DAY;   // a colour word needs its true colour, whatever the hour
  return daylight_ ? TINT_DAY : clockTint(now_);
}
// The window and Paw Street show stars and the moon from 20:00 to 6:00, unless the kid picked a daylight brightness.
bool Game::nightSky() const { const int hr = pet::hourOf(now_); return !daylight_ && (hr >= 20 || hr < 6); }

bool Game::takeSave(const void** data, size_t* len, bool allowed) {
  if (!allowed || !dirty_ || !haveSave_) return false;   // no pup adopted yet: nothing to write
  pet::seal(save_); out_ = save_; kidSaves_[self_] = save_; *data = &out_; *len = sizeof out_;
  dirty_ = urgent_ = false;
  return true;
}

bool Game::soundOn(uint32_t ms) {
  if (sound_ == SND_NONE) return false;
  uint32_t t = ms - soundStartMs_;
  // patterns: pairs of (on, off) ms; an off of 0 ends the pattern
  // The on-board buzzer is a harsh single-tone piezo: keep every pattern short and rare.
  static const uint16_t TAP[] = {15, 0};
  static const uint16_t YIP[] = {20, 40, 20, 0};
  static const uint16_t HAPPY[] = {25, 50, 25, 0};
  static const uint16_t SAD[] = {60, 0};
  static const uint16_t CHIME[] = {20, 40, 20, 40, 40, 0};
  static const uint16_t BARK[] = {30, 0};
  static const uint16_t FANFARE[] = {25, 40, 25, 40, 25, 40, 70, 0};
  const uint16_t* p = TAP;
  switch (sound_) { case SND_YIP: p = YIP; break; case SND_HAPPY: p = HAPPY; break; case SND_SAD: p = SAD; break;
    case SND_CHIME: p = CHIME; break; case SND_BARK: p = BARK; break; case SND_FANFARE: p = FANFARE; break; default: break; }
  uint32_t acc = 0;
  for (int i = 0; ; i += 2) {
    if (t < acc + p[i]) return true;
    acc += p[i];
    if (p[i + 1] == 0) { sound_ = SND_NONE; return false; }   // checked on the off: no pattern has a 0 at an on
    if (t < acc + p[i + 1]) return false;
    acc += p[i + 1];
  }
}

void Game::debugCmd(const char* cmd) {
  if (parrotDebugCmd(cmd)) return;
  if (!strcmp(cmd, "dirty")) save_.dirty = 1;
  else if (!strcmp(cmd, "poop")) { save_.poop = 1; save_.poopSince = now_; }
  else if (!strcmp(cmd, "hungry")) { save_.food = 20; save_.fun = 25; save_.energy = 22; }
  else if (!strcmp(cmd, "hearts")) save_.bond = 700;
  else if (debugBooks(cmd)) {}
  else if (!strcmp(cmd, "tricks")) { for (int i = 0; i < 4; i++) save_.trickProgress[i] = 3; }
  else if (!strcmp(cmd, "hats")) save_.hatsMask = 0xFE;
  else if (!strcmp(cmd, "collars")) save_.collarsOwned = 0xFE;
  else if (!strcmp(cmd, "rich")) stars::award(wallet_, 50);
  else if (!strcmp(cmd, "sleepy")) save_.energy = 15;
  else if (ukDebugCmd(cmd)) return;
  else if (!strcmp(cmd, "butterfly")) { event_ = 1; eventX_ = -10; eventY_ = 44; eventUntil_ = ms_ + 9000; }   // its box brushes the pips
  else debugAge(cmd);
  markDirty();
}
// "books": six English books read; "read en|uk N": book N marked read; "readlevel en|uk N": the rating at level N;
// "ask en|uk N": book N on its question.
bool Game::debugBooks(const char* cmd) {
  if (!strcmp(cmd, "books")) {
    memset(save_.booksEn, 0, sizeof save_.booksEn); memset(save_.booksEnMore, 0, sizeof save_.booksEnMore);
    for (int i = 0; i < 6; i++) books::markRead(save_, books::EN, i);
    save_.booksRead = 6;
    return true;
  }
  const bool lvl = !strncmp(cmd, "readlevel ", 10), ask = !strncmp(cmd, "ask ", 4);
  if (!lvl && !ask && strncmp(cmd, "read ", 5)) return false;
  const char* a = cmd + (lvl ? 10 : ask ? 4 : 5);
  const books::Lang l = !strncmp(a, "uk", 2) ? books::UK : books::EN; const int n = atoi(a + 2);   // "uk5" or "uk 5": the sim passes one argument
  if (ask) { debugAsk(l, n); return true; }
  if (lvl) { skills::State k = skills::get(*book_, books::skill(l)); k.started = true; k.calibrating = false; k.theta = k.peak = n * skills::LEVEL; skills::put(*book_, books::skill(l), k); }
  else if (n >= 0 && n < books::count(l)) books::markRead(save_, l, n);
  if (screen_ == SC_BOOKS) openShelf(lang_);
  return true;
}
void Game::debugAsk(int l, int n) {   // "ask en|uk N": book N open on its question, as if just turned to
  if (n < 0 || n >= books::count(L(l))) return;
  int at = -1;
  for (int pass = 0; pass < 2 && at < 0; pass++) {   // a later chapter is on the shelf once the chapters before it are read
    if (pass) for (int k = 0; k < n; k++) books::markRead(save_, L(l), k);
    openShelf(l); for (int k = 0; k < nShelf_; k++) if (shelf_[k] == n) at = k;
  }
  if (at < 0) return;
  bookSel_ = at; openBook(); page_ = readTo_ = books::pages(curBook()); askQuestion();
}
void Game::debugAge(const char* cmd) {   // the dog's age and breed, the farm, the kid's age
  if (!strcmp(cmd, "grown")) save_.adoptedAt -= 10 * 86400;
  else if (!strcmp(cmd, "dog")) save_.adoptedAt -= 4 * 86400;
  else if (!strcmp(cmd, "old")) save_.adoptedAt -= RETIRE_DAYS * 86400;
  else if (!strcmp(cmd, "wall5")) {   // five shelter pups through the farm (the oldest frame comes down); the kid's dog stays
    if (!save_.hasDog) return;   // an empty room's wall is Bring back's: never rewritten under it
    Save s = save_;
    for (int i = 2; i < NUM_BREEDS; i++) { pet::adoptFromShelter(s, now_, (uint8_t)i, SHELTER_NAMES[i]); pet::retire(s, now_); }   // ends on Charcoal, the widest name
    memcpy(save_.wallNames, s.wallNames, sizeof s.wallNames); memcpy(save_.wallBreeds, s.wallBreeds, sizeof s.wallBreeds);
    save_.wallCount = s.wallCount; save_.dogsRaised = s.dogsRaised;
  }
  else if (!strncmp(cmd, "breed ", 6)) { const int b = atoi(cmd + 6); save_.breed = (uint8_t)(b >= 0 && b < NUM_BREEDS ? b : 0); }   // as loadBlob: past the art is the Golden pup
  else if (!strcmp(cmd, "younger")) { save_.kidAge = 6; }
  else if (!strcmp(cmd, "older")) { save_.kidAge = 9; }
}
const char* Game::screenName() const {
  static const char* const N[] = {"splash", "intro", "name_pet", "home", "feed", "playmenu", "fetch", "words", "pets_library", "read",
                            "tricks", "train", "bath", "stats", "stickers", "gift", "celebrate", "hats", "street", "theme",
                            "confirm_farm", "farm", "shelter", "wall", "puzzles", "puzzle", "little", "little_ask", "shop", "collars", "ukrainian", "books", "parrot", "parrot_find", "parrot_dog", "parrot_words"};
  static_assert(sizeof N / sizeof *N == SC_COUNT, "one name per screen");
  return N[screen_];
}
void Game::debugBookPrint() {
  const Book& bk = curBook();
  uint32_t gate = 0;   // the longest a page of this book waits before it turns (0: read already, it never waits)
  if (!books::read(save_, L(lang_), shelf_[bookSel_]))
    for (int p = 0; p < books::pages(bk); p++) { const uint32_t g = (uint32_t)books::pageWords(bk.pages[p]) * books::skimMs(save_, L(lang_)); gate = g > gate ? g : gate; }
  int turns = books::pages(bk) - page_ - picView_;   // taps to the question, a picture page each one more
  for (int a = page_ + 1; a <= books::pages(bk); a++) turns += books::pictureAfter(L(lang_), bk, a) != nullptr;
  printf("shelf=%s level=%d covers=%d sel=%d book=%d title=\"%s\" book_level=%d pages=%d page=%d correct=%d read=%d answer_y=%d answer_step=%d page_gate=%lu pace=%lu picture=%d pictures=%d turns=%d\n", lang_ == books::EN ? "en" : "uk",
         shelfLevel_, nShelf_, bookSel_, shelf_[bookSel_], bk.title, bk.level, books::pages(bk), page_, bk.correct, books::read(save_, L(lang_), shelf_[bookSel_]),
         bookAnswerBox(bk, 0).y, ANSWER_STEP, (unsigned long)gate, (unsigned long)books::carefulMs(save_, L(lang_)), picView_ ? page_ + 1 : 0, books::pictureCount(L(lang_), bk), turns);
}
void Game::debugPrint() {
  parrotDebug();
  if (screen_ == SC_TRAIN) printf("train: trick=%d phase=%d round=%d len=%d seq=%d%d%d%d%d%d input=%d\n", trickSel_, trainPhase_, trainRound_, seqLen_, seq_[0], seq_[1], seq_[2], seq_[3], seq_[4], seq_[5], seqInput_);
  printf("[%s/%s age=%d] day=%d stage=%d food=%d fun=%d energy=%d clean=%d bond=%d hearts=%d streak=%d books=%d asleep=%d poop=%d dirty=%d gift=%d screen=%d\n",
         save_.kidName, save_.petName, save_.kidAge, pet::ageDays(save_, now_), save_.stage, save_.food, save_.fun, save_.energy, save_.clean,
         save_.bond, pet::hearts(save_), save_.streak, save_.booksRead, save_.asleep, save_.poop, save_.dirty,
         pet::giftReady(save_, now_), (int)screen_);
  printf("screen=%s pet=%s breed=%d hasDog=%d bringback=%d wall=%d tricks=%d%d%d%d%d%d%d%d hat=%d stickers=%u\n", screenName(), save_.petName, save_.breed, save_.hasDog, pet::canBringBack(save_), save_.wallCount, save_.trickProgress[0], save_.trickProgress[1], save_.trickProgress[2], save_.trickProgress[3],
         save_.trickProgress[4], save_.trickProgress[5], save_.trickProgress[6], save_.trickProgress[7], save_.hat, (unsigned)save_.stickersMask);
  if (screen_ == SC_WORDS && !wordsDone_) printf("word=%s cols=%d typed=%d tiles=%.*s\n", WORDS[wordIdx_[wordRound_]].word, wordCols_, wordTyped_, wordCols_ * 3, tiles_);
  if (screen_ == SC_BOOKS || screen_ == SC_READ) debugBookPrint();
  printf("stars=%lu puzzles_right=%u levels=%d%d%d reviews=%d reads_right=%u read_level=%u read_streak=%u hats=%u collar=%u collars=%lu short=%d\n",
         (unsigned long)stars::balance(wallet_), save_.puzzlesRight, save_.puzzleLevels[0], save_.puzzleLevels[1], save_.puzzleLevels[2],
         save_.puzzleReviewCount, save_.readsRight, save_.readLevel, save_.readStreak, (unsigned)save_.hatsMask, save_.collar, (unsigned long)save_.collarsOwned, shortBy_);
  if (screen_ == SC_PUZZLE) printf("strand=%d level=%d asked=%d right=%d answered=%d answer=%d reviewing=%d\n", strand_, level_, asked_, right_, answered_, puzzle().right, asked_ == reviewAt_);
  ukDebug();
  if (screen_ == SC_LITTLE || screen_ == SC_LITTLE_ASK)
    printf("little=%d read_asked=%d read_right=%d read_answered=%d read_answer=%d read_ay=%d page=%d pages=%d\n", little_, asked_, right_, answered_, learn::READS[little_].right, readAnswerTop(), page_, readPages());
  if (screen_ == SC_FETCH) printf("fetch score=%d left=%d\n", fetchScore_, fetchDone_ ? 0 : (int)((fetchEndMs_ - ms_) / 1000));
  if (screen_ == SC_BATH) printf("bath spots=%d\n", spotsLeft_);
  if (screen_ == SC_WALL) printf("oldest=%.11s newest=%.11s\n", save_.wallNames[0], save_.wallNames[save_.wallCount - 1]);
  if (screen_ == SC_FARM) printf("farm=%.11s visit=%d\n", save_.wallNames[farmSlot_], farmVisit_);
}

// ---------------------------------------------------------------- particles
void Game::spawn(int x, int y, int kind, int n) {
  for (int i = 0; i < 24 && n > 0; i++) if (!parts_[i].life) {
    Particle& p = parts_[i]; p.x = (int16_t)x; p.y = (int16_t)y; p.kind = (uint8_t)kind;
    int r = (int)(pet::rnd(save_) % 7) - 3;
    p.vx = (int8_t)r; p.vy = (int8_t)(kind == 2 ? 1 + (int)(pet::rnd(save_) % 3) : -(1 + (int)(pet::rnd(save_) % 3)));
    p.life = (uint8_t)(18 + (pet::rnd(save_) % 12)); n--;
  }
}
void Game::updateParticles() {
  for (auto& p : parts_) if (p.life) { p.x = (int16_t)(p.x + p.vx / 2); p.y = (int16_t)(p.y + p.vy); if (p.kind == 0) p.vy++; if ((p.life & 3) == 0 && p.vx) p.vx += p.vx > 0 ? -1 : 1; p.life--; }
}
static const ui::Box CELEB_CARD = {14, 28, 132, 70};
static const ui::Box NEXT_PART_BTN = {36, 120, 88, 24};   // The End of a part: where "Read to me!" is on the shelf
static bool inCard(int x, int y) { return x > CELEB_CARD.x - 2 && x < CELEB_CARD.x + CELEB_CARD.w && y > CELEB_CARD.y - 2 && y < CELEB_CARD.y + CELEB_CARD.h; }
void Game::drawParticles() {
  for (auto& p : parts_) if (p.life) {
    switch (p.kind) {
      case 0: blit(SPR_HEART, p.x - 3, p.y - 3); break;            // hearts
      case 1: blit(SPR_SPARKLE, p.x - 2, p.y - 2); break;          // sparkles
      case 2: blit(SPR_DROP, p.x - 1, p.y - 2); break;             // water
      case 3: blit(SPR_BUBBLE, p.x - 2, p.y - 2); break;           // bubbles
      case 4: if (screen_ != SC_CELEBRATE || !inCard(p.x, p.y)) rect(p.x, p.y, 2, 2, (uint8_t)(C_RED + (p.life % 6))); break;  // confetti, behind the card
      case 5: blit(SPR_NOTE, p.x - 3, p.y - 4); break;             // music
      case 6: pixel(p.x, p.y, C_BROWN); pixel(p.x + 1, p.y, C_TAN); break;  // crumbs
    }
  }
}

// ---------------------------------------------------------------- dog drawing
static_assert(NUM_BREEDS_ART == NUM_BREEDS, "art.py BREEDS and pet.h NUM_BREEDS must agree");
static_assert(sizeof SHELTER_NAMES / sizeof *SHELTER_NAMES == NUM_BREEDS && sizeof BREED_NAMES / sizeof *BREED_NAMES == NUM_BREEDS, "one name per breed");
int Game::dogSize() const { return save_.stage == STAGE_GROWN ? SZ_BIG : save_.stage == STAGE_DOG ? SZ_DOG : SZ_PUP; }
const PackedSprite& Game::dogFrame(int pose) const { return DOG_FRAMES[save_.breed][dogSize()][pose]; }
void Game::drawDog(int x, int y, int pose, bool flip, int scale) {
  // x,y = bottom-left of the sprite's bounding box (feet on y)
  const Sprite s = dogFrame(pose);
  int top = y - s.h * scale;
  blitScaled(s, x, top, scale, flip);
  if (save_.collar) {   // the Shop's collar: repaint the band (RED) and tag (GOLD) that every dog frame has, tools/art.py
    const Collar& c = COLLARS[save_.collar];
    const uint8_t tag = save_.collar == 7 && ms_ % 2000 < 250 ? (uint8_t)C_WHITE : c.tag;   // the Gold Collar's tag twinkles
    for (int sy = 0; sy < s.h; sy++) for (int sx = 0; sx < s.w; sx++) {
      const uint8_t p = s.px[sy * s.w + sx];
      if (p != C_RED && p != C_GOLD) continue;
      const int ox = flip ? s.w - 1 - sx : sx;
      rect(x + ox * scale, top + sy * scale, scale, scale, p == C_GOLD ? tag : sx % 2 ? c.band2 : c.band);
    }
  }
  if (save_.dirty) {  // mud spots
    const DogParts& dp = DOG_PARTS[save_.breed][dogSize()][pose];
    int bx = flip ? s.w - dp.bodyX : dp.bodyX;
    blit(SPR_MUD, x + (bx - 3) * scale, top + (dp.bodyY - 1) * scale);
    blit(SPR_MUD, x + (bx + 2) * scale, top + (dp.bodyY + 2) * scale);
  }
  drawHat(x, top, pose, flip, scale);
}
int Game::wornHat() const {
  if (save_.hat || save_.stage < STAGE_DOG) return save_.hat;
  return save_.variant == VAR_BOOKWORM ? 3 : save_.variant == VAR_SPORTY ? 4 : 0;  // personality accessory once grown
}
void Game::drawHat(int x, int top, int pose, bool flip, int scale) {
  const int hat = wornHat();
  if (!hat || pose == P_BACK || pose == P_DEAD) return;
  const DogParts& dp = DOG_PARTS[save_.breed][dogSize()][pose];
  const PackedSprite& s = dogFrame(pose);
  const PackedSprite& h = SPR_HATS[hat];
  if (hat == 3) {  // glasses sit on the eye
    int ex = flip ? s.w - 1 - dp.eyeX : dp.eyeX;
    int gx = x + ex * scale - 1 * scale, gy = top + dp.eyeY * scale - 1 * scale;
    blitScaled(h, flip ? gx - 3 * scale : gx, gy, scale, flip);
    return;
  }
  if (hat == 4) {  // bandana hangs from the neck
    int nx = flip ? s.w - dp.headX : dp.headX;
    blitScaled(h, x + (nx - h.w / 2 - (flip ? 3 : -3)) * scale, top + (dp.headY + dp.headR - 2) * scale, scale, flip);
    return;
  }
  int hx = flip ? s.w - 1 - dp.headX : dp.headX;
  blitScaled(h, x + (hx - h.w / 2 + (flip ? -1 : 1)) * scale, top + (dp.headY - dp.headR - h.h + 2) * scale, scale, flip);
}

// ---------------------------------------------------------------- UI widgets
// The shared widgets live in os/ui; these bind them to this frame's input.
static uint8_t inkOn(uint8_t fill) { return ui::inkOn(fill); }
void Game::drawBackButton() { ui::drawBack(); }
bool Game::backButton() { return ui::back(in_); }
bool Game::homeButton() { return ui::home(in_); }   // the house: only where the button leaves for the launcher
// The farm's and the shelter's buttons act on release however long they were held (ui::clicked): a 6-year-old who
// presses long when a tap seems not to work must find No! and the way out working, not only the 2 s Yes.
bool Game::backClicked() { ui::drawBack(); return ui::clicked(in_, 80, 12, 16); }   // ui::back's circle
void Game::drawToast() {
  if (ms_ >= toastUntil_ || !toast_[0]) return;
  ui::toast(toast_);
}
void Game::drawHearts(int cx, int y, int hearts) {
  int x = cx - (10 * 8) / 2;
  for (int i = 0; i < 10; i++) blit(i < hearts ? SPR_HEART : SPR_HEART_EMPTY, x + i * 8, y);
}
void Game::drawStatPips(int x, int y, int value, const PackedSprite& icon, uint8_t col) {
  blit(icon, x, y - 1);
  int pips = (value + 12) / 25; if (pips > 4) pips = 4;
  for (int i = 0; i < 4; i++) rect(x + icon.w + 2 + i * 4, y + 1, 3, 5, i < pips ? col : (uint8_t)C_LTGRAY);
  if (value < 30 && (ms_ / 400) % 2 == 0) frame(x + icon.w + 1, y, 17, 7, C_RED);
}

// ---------------------------------------------------------------- update / render dispatch
using ScreenFn = void (Game::*)();
void Game::update(uint32_t nowSec, uint32_t ms, const Input& in) {
  static const ScreenFn UPDATE[] = {&Game::updateSplash, &Game::updateIntro, &Game::updateNamePet, &Game::updateHome, &Game::updateFeed,
    &Game::updatePlayMenu, &Game::updateFetch, &Game::updateWords, &Game::updateLibrary, &Game::updateRead, &Game::updateTricks,
    &Game::updateTrain, &Game::updateBath, &Game::updateStats, &Game::updateStickers, &Game::updateGift, &Game::updateCelebrate,
    &Game::updateWear, &Game::updateStreet, &Game::updateTheme, &Game::updateConfirmFarm,
    &Game::updateFarm, &Game::updateShelter, &Game::updateWall,
    &Game::updatePuzzles, &Game::updatePuzzle, &Game::updateLittle, &Game::updateLittleAsk,
    &Game::updateShop, &Game::updateWear, &Game::updateUk, &Game::updateBooks, &Game::updateParrot, &Game::updateFind, &Game::updateTellDog, &Game::updateParrotWords};
  static_assert(sizeof UPDATE / sizeof UPDATE[0] == SC_COUNT, "one update per screen, in Screen order");
  now_ = nowSec; ms_ = ms; in_ = in;
  gate_.filter(in_, ms_);
  if (in_.pressed) pressMs_ = ms_;
  if (in_.pressed && ms_ - screenMs_ >= 1000) under_ = {};
  if (tapBoxAt(in_.downX, in_.downY, under_)) in_.down = in_.pressed = in_.released = in_.tap = in_.longPress = false;
  // The home screen's deadlines outlive a visit, and millis() wraps every 49.7 days: one stranded just under the wrap
  // stopped the dog's wandering and the window's visitors until a restart. None is set more than 65 s ahead.
  uint32_t* const timers[] = {&nextIdleMs_, &nextEventMs_, &dogActUntil_, &eventUntil_};
  for (uint32_t* t : timers) os::settle(ms_, *t, 70000);
  if (haveSave_ && now_ != lastTickSec_) tick();
  if (in_.pressed && haveSave_ && screen_ != SC_SPLASH) pet::touchDay(save_, now_);
  updateParticles();
  const ScreenFn fn = UPDATE[screen_];   // never (this->*TABLE[i])(): gcc 13.3/14.2 -fsanitize=bounds on aarch64 miscompiles it
  (this->*fn)();
  if (screen_ == SC_HOME || screen_ == SC_BOOKS) checkStickers(screen_);   // a sticker from a book shows on the way back to its shelf
}
void Game::tick() {
  uint32_t ev = pet::simulate(save_, now_, true);
  if (ev & pet::EV_STAGE_UP) {
    char t[24], b[48];
    snprintf(t, sizeof t, "%s grew up!", save_.petName);
    snprintf(b, sizeof b, save_.stage == STAGE_GROWN ? "All grown up. What a good dog!" : "Not a puppy anymore!");
    celebrate(t, b, 1, SC_HOME);
  }
  if ((now_ % 300) == 0) markDirty();  // periodic checkpoint; actions save on their own
  lastTickSec_ = now_;
}

void Game::render() {
  static const ScreenFn DRAW[] = {&Game::drawSplash, &Game::drawIntro, &Game::drawNamePet, &Game::drawHome, &Game::drawFeed,
    &Game::drawPlayMenu, &Game::drawFetch, &Game::drawWords, &Game::drawLibrary, &Game::drawRead, &Game::drawTricks,
    &Game::drawTrain, &Game::drawBath, &Game::drawStats, &Game::drawStickers, &Game::drawGift, &Game::drawCelebrate,
    &Game::drawWear, &Game::drawStreet, &Game::drawTheme, &Game::drawConfirmFarm, &Game::drawFarm,
    &Game::drawShelter, &Game::drawWall, &Game::drawPuzzles, &Game::drawPuzzle, &Game::drawLittle, &Game::drawLittleAsk,
    &Game::drawShop, &Game::drawWear, &Game::drawUk, &Game::drawBooks, &Game::drawParrot, &Game::drawFind, &Game::drawTellDog, &Game::drawParrotWords};
  static_assert(sizeof DRAW / sizeof DRAW[0] == SC_COUNT, "one draw per screen, in Screen order");
  const ScreenFn fn = DRAW[screen_];     // see update()
  (this->*fn)();
  drawParticles();
  drawToast();
  if (screen_ == SC_UK) drawUkText();   // the frame goes RGB565 and the Ukrainian goes on top (ukrainian.cpp)
  else if (ukBook()) drawBookText();
}

bool Game::checkStickers(Screen next) {   // true: a new sticker's card shows, and leads on to next
  uint16_t fresh = (uint16_t)(save_.stickersMask & ~stickersSeen_);
  if (!fresh) return false;
  for (int i = 0; i < NUM_STICKERS; i++) if (fresh & (1u << i)) {
    stickersSeen_ |= (uint16_t)(1u << i);
    char t[48]; snprintf(t, sizeof t, "You earned the %s sticker!", STICKER_NAMES[i]);
    celebrate("New sticker!", t, 2, next);
    markDirty();
    return true;
  }
  return false;
}
void Game::celebrate(const char* title, const char* text, int icon, Screen next) {
  strncpy(celebTitle_, title, sizeof celebTitle_ - 1); strncpy(celebText_, text, sizeof celebText_ - 1);
  celebIcon_ = icon; nextAfterCelebrate_ = next == SC_CELEBRATE ? SC_HOME : next; celebAnyRelease_ = false; nextPart_ = false;
  toastUntil_ = 0;
  sound(SND_FANFARE); spawn(80, 60, 4, 16); go(SC_CELEBRATE);
}

// ---------------------------------------------------------------- splash
void Game::updateSplash() {
  if (ms_ - screenMs_ <= 1800 && !in_.tap) return;
  if (kidHas_[self_]) { enterHouse(); return; }
  memset(&save_, 0, sizeof save_); dogAct_ = 0;
  if (!demo_) { go(SC_INTRO); gate_.shownAt(ms_, -999, -999); return; }   // any new press opens the parcel, even one meant for the splash
  snprintf(save_.petName, sizeof save_.petName, "%s", SHELTER_NAMES[0]);   // the Golden pup, the first house
  finishAdoption();
}
void Game::drawSplash() {
  clear(C_NAVY);
  for (int i = 0; i < 24; i++) { int x = (i * 53) % 160, y = (i * 29) % 160; if (((ms_ / 300) + i) % 4) pixel(x, y, C_WHITE); }
  blitTint(SPR_PAW, 36, 44, C_PEACH); blitTint(SPR_PAW, 116, 44, C_PEACH);
  // two stacked lines read as a logo; paws sit outside "PETS" (58 px at scale 2)
  textCenteredShadow(80, 38, "PETS", C_YELLOW, C_PLUM, 2);
  textCenteredShadow(80, 56, "CLUB", C_YELLOW, C_PLUM, 2);
  textCentered(80, 80, "a pixel puppy", C_LTGRAY);
  blit(DOG_FRAMES[BR_GOLDEN][SZ_DOG][dogcycle::rest(ms_)], 64, 92);
  if ((ms_ / 500) % 2) textCentered(80, 126, "tap to start", C_WHITE);
}

// ---------------------------------------------------------------- intro (adoption)
static const ui::Box PICK_BTN = {48, 128, 64, 22};   // the kennels' Pick me!
static const ui::Box BACK_BOX = {64, -4, 32, 32};    // around ui::back's circle
// The parcel's three pups, side by side: a tap on one opens the kennels on it, a tap anywhere else on the Golden pup.
static const uint8_t LINEUP[] = {BR_DALMATIAN, BR_GOLDEN, BR_HUSKY};
static const int LINEUP_X = 44, LINEUP_STEP = 24;
static uint8_t lineupPup(int x, int y) {
  const int i = (x - LINEUP_X) / LINEUP_STEP;
  return x >= LINEUP_X && i < 3 && y >= 60 && y < 104 ? LINEUP[i] : (uint8_t)BR_GOLDEN;
}
void Game::updateIntro() {
  // phase encoded in dogAct_: 0 box wobbling, 1 opened
  if (ms_ - screenMs_ >= ui::FreshGate::FRESH_MS && homeButton()) { wantsHome_ = true; return; }   // the parcel's open gate leaves the house to wait
  if (dogAct_ == 0 && in_.tap) { dogAct_ = 1; screenMs_ = ms_; spawn(80, 96, 1, 12); }
  else if (dogAct_ == 1 && ms_ - screenMs_ > 900 && in_.tap) { dogAct_ = 0; shelterSel_ = lineupPup(in_.x, in_.y); goOver(SC_SHELTER, PICK_BTN); }   // "tap to pick" blinks where Pick me! is
}
void Game::drawIntro() {
  clear(C_SKY);
  rect(0, 100, 160, 60, C_LEAF); rect(0, 100, 160, 2, C_DKGREEN);
  blit(SPR_CLOUD, 20 + (ms_ / 200) % 60, 30); blit(SPR_SUN, 112, 20);
  if (dogAct_ == 0) {
    int wob = ((ms_ / 250) % 2) ? 1 : -1;
    blitScaled(SPR_PARCEL, 66 + wob, 76, 2);
    textCentered(80, 40, "Knock knock!", C_NAVY);
    textCentered(80, 52, "A package for you.", C_NAVY);
    if ((ms_ / 500) % 2) textCentered(80, 136, "tap to open", C_NAVY);
  } else {
    rect(46, 96, 68, 8, C_WOOD); rect(42, 88, 76, 6, C_DKWOOD);
    int hop = ms_ - screenMs_ < 600 ? -(int)((600 - (ms_ - screenMs_)) / 60) : 0;
    for (int i = 0; i < 3; i++) blit(DOG_FRAMES[LINEUP[i]][SZ_PUP][(ms_ / 300 + i) % 2 ? P_JUMP : P_IDLE1], LINEUP_X + i * LINEUP_STEP, 72 + hop);
    textCentered(80, 40, "Puppies!", C_NAVY);
    textCentered(80, 52, "Pick one to take home.", C_NAVY);
    if (ms_ - screenMs_ > 900 && (ms_ / 500) % 2) textCentered(80, 136, "tap to pick", C_NAVY);
  }
  ui::drawHome();
}

// ---------------------------------------------------------------- pup name (the kid's name comes from the profile)
// Prefilled with the kennel's name, and back to the kennels. A first pup's house comes next; a later one has its house.
void Game::setNameBuf(const char* name) { utf8::copy(nameBuf_, sizeof nameBuf_, name, ui::NAME_LEN); nameLen_ = (int)strlen(nameBuf_); }
void Game::updateNamePet() {
  if (namingParrot_) { nameParrot(); return; }
  if (backButton()) { goOver(SC_SHELTER, BACK_BOX); return; }   // the way out sits where Back was
  if (in_.tapInCircle(123, 28, 12)) {                  // random name (hit circle ends 0.5 px inside the bezel)
    setNameBuf(PET_NAME_IDEAS[pet::rnd(save_) % 9]);
    return;
  }
  if (!ui::keyboard(in_, nameBuf_, nameLen_, namePage_, sizeof nameBuf_)) return;
  if (haveSave_) adoptShelterPup();   // the house keeps its colors: no theme step
  else { save_.breed = shelterSel_; strncpy(save_.petName, nameBuf_, sizeof save_.petName - 1); go(SC_THEME); }
}
void Game::drawNamePet() {
  clear(C_WALL);
  ui::drawKeyboard(in_, nameBuf_, namePage_, namingParrot_ ? "Its name" : "Pup's name", sizeof nameBuf_);
  circle(123, 29, 9, C_DKBROWN); circle(123, 28, 8, C_PINK); textCentered(123, 25, "?", C_DKBROWN);
  drawBackButton();
}

// ---------------------------------------------------------------- home
void Game::drawWindow(int x, int y, int w, int h) {
  const bool night = nightSky();
  rect(x - 2, y - 2, w + 4, h + 4, C_DKWOOD);
  rect(x, y, w, h, night ? C_NIGHT : C_SKY);
  if (night) { for (int i = 0; i < 8; i++) { int sx = x + 3 + (i * 11) % (w - 6), sy = y + 3 + (i * 7) % (h - 8); if (((ms_ / 700) + i) % 3) pixel(sx, sy, C_WHITE); } blit(SPR_MOON, x + w - 12, y + 3); }
  else {
    blit(SPR_SUN, x + 3, y + 3);
    int cx = x + (int)((ms_ / 300) % (uint32_t)(w + 12)) - 12;
    const Sprite cloud = SPR_CLOUD;
    for (int i = 0; i < cloud.h; i++) for (int j = 0; j < cloud.w; j++) { uint8_t c = cloud.px[i * cloud.w + j]; int px = cx + j; if (c != C_T && px >= x && px < x + w) pixel(px, y + 14 + i, c); }
  }
  rect(x, y + h - 6, w, 6, night ? C_DKGREEN : C_LEAF);
  if (weather_ == 1) for (int i = 0; i < 10; i++) { int rx = x + 2 + (i * 7) % (w - 4), ry = y + (int)((ms_ / 40 + i * 13) % (uint32_t)(h - 6)); rect(rx, ry, 1, 3, C_WATER); }
  if (event_ == 2) blit(SPR_SQUIRREL, x + w - 16, y + h - 16);
  rect(x + w / 2 - 1, y, 2, h, C_DKWOOD); rect(x, y + h / 2 - 1, w, 2, C_DKWOOD);
}
void Game::drawShelf(int x, int y) {
  rect(x, y, 36, 52, C_WOOD); frame(x, y, 36, 52, C_DKWOOD);
  for (int s = 0; s < 3; s++) rect(x + 2, y + 16 + s * 16, 32, 2, C_DKWOOD);
  // The top two boards are English, the bottom one Ukrainian (a blue-and-yellow ribbon): a spine per book read and one
  // for the next, so a kid sees both piles grow.
  for (int l = 0; l < 2; l++) {
    const books::Lang lang = (books::Lang)l;
    for (int i = 0, n = 0, next = 0; i < books::count(lang) && n < (l ? 5 : 10); i++) {
      if (!books::read(save_, lang, i) && next++) continue;
      const int board = l ? 2 : n / 5, h = 10 + i % 3, bx = x + 3 + (n % 5) * 6, top = y + 16 + board * 16 - h;
      rect(bx, top, 5, h, books::at(lang, i).cover); pixel(bx + 2, top + 2, C_WHITE);
      if (l) { pixel(bx + 2, top, C_BLUE); pixel(bx + 2, top + 1, C_YELLOW); }
      n++;
    }
  }
  blit(SPR_HEART, x + 27, y + 2);  // a little decoration on top shelf
}
// The room's light comes from the top left, so what stands on the floor casts a short flat shadow: each color under
// it becomes a darker one of its ramp (an index lookup, like the night tint, never a blend). A rug's two checker
// colors (THEMES) share one, so the shadow on a rug is solid, not dithered; a floor's (FLOOR, WOOD) is BROWN, not
// its plank lines' color, so the shadow never reads as wood grain.
static const uint8_t SHADOW[C_COUNT] = {
  C_BLACK, C_NIGHT, C_DKBROWN, C_SLATE, C_DKWOOD, C_SLATE, C_LAVENDER, C_LTGRAY,
  C_PLUM, C_BROWN, C_BROWN, C_LEAF, C_NAVY, C_DKGRAY, C_PLUM, C_TAN,
  C_FLOOR, C_BLACK, C_WALL, C_NAVY, C_BLACK, C_BROWN, C_DKBROWN, C_TAN,
  C_BROWN, C_LEAF, C_DKGREEN, C_BROWN, C_SLATE, C_BLUE, C_PLUM, C_NIGHT,
};
static void shade(int x, int y, int w) {
  for (int i = x; i < x + w; i++) if ((unsigned)i < W && (unsigned)y < H) fb[y * W + i] = SHADOW[fb[y * W + i] % C_COUNT];
}
// Under a sprite drawn with its bottom-left at (x, y), the drawDog/blit convention: as wide as its lowest drawn row and
// a pixel more each side on that row, a pixel less each side on the row below. Drawn before the sprite, which then
// covers its own part, so the shadow shows between the feet and under them.
static void contactShadow(const Sprite& s, int x, int y, int scale = 1, bool flip = false) {
  for (int row = s.h - 1; row >= 0; row--) {
    int lo = s.w, hi = -1;
    for (int i = 0; i < s.w; i++) if (s.px[row * s.w + i] != C_T) { if (lo > i) lo = i; hi = i; }
    if (hi < 0) continue;
    if (flip) { const int l = s.w - 1 - hi; hi = s.w - 1 - lo; lo = l; }
    const int left = x + lo * scale, w = (hi - lo + 1) * scale, feet = y - (s.h - row - 1) * scale;
    shade(left - 1, feet - 1, w + 2);
    shade(left + 1, feet, w - 2);
    return;
  }
}
static void wallpaper(const Theme& th, int h) {   // the room's wall color and its dots, rows 0..h-1
  rect(0, 0, 160, h, th.wall);
  for (int y = 6; y < h; y += 12) for (int x = (y / 12) % 2 ? 6 : 0; x < 160; x += 12) pixel(x, y, th.dots);
}
static void fitName(const char* name, char* out, int maxW) {   // cut to fit a name plate; a house is known by its pup too
  utf8::copy(out, 12, name);   // out is a name buffer; drop whole letters until it fits
  for (int n = (int)strlen(out); n && textWidth(out) > maxW;) utf8::popLetter(out, n);
}
// The memory wall: each dog on the farm, oldest first, as a gold-edged picture of its pup sitting on the grass. Frames
// fill a 2x2 grid; one or two share a middle row and a lone last one centers, so slot() counts in half cells.
static void slot(int n, int i, int& col2, int& row2) {
  col2 = i == n - 1 && n % 2 ? 1 : (i % 2) * 2; row2 = n <= 2 ? 1 : (i / 2) * 2;
}
static void framedPup(int x, int y, const PackedSprite& pic, int scale) {   // pic: a DOG_PORTRAIT(_SMALL), cut from the sitting pup
  const int w = pic.w * scale, h = pic.h * scale, sky = h * 3 / 4;
  frame(x, y, w + 2, h + 2, C_GOLD);
  rect(x + 1, y + 1, w, sky, C_SKY); rect(x + 1, y + 1 + sky, w, h - sky, C_LEAF);
  blitScaled(pic, x + 1, y + 1, scale);
}
// The frames hang between the door and the window, 12 px each and 1 px apart, under the parrot's swing (SWING in
// parrot_screen.cpp), 2 px clear of the door's, the lamp's, the swing's and the grown dog's hotspots.
static const ui::Box WALL = {41, 61, 25, 22};
void Game::drawRoom() {
  bool night = save_.asleep;
  const Theme& th = themeOf(save_);
  wallpaper(th, HOME_FLOOR_Y);
  rect(0, HOME_FLOOR_Y, 160, 160 - HOME_FLOOR_Y, th.floor);
  rect(0, HOME_FLOOR_Y, 160, 2, C_DKWOOD);
  for (int y = HOME_FLOOR_Y + 8; y < 160; y += 8) hline(0, y, 160, th.plank);
  // rug
  rect(46, 108, 68, 12, th.rug); frame(46, 108, 68, 12, th.rugEdge); checker(50, 111, 60, 6, th.rug, th.rugAlt);
  // front door (to the street)
  rect(20, 40, 14, 26, C_DKWOOD); rect(22, 42, 10, 24, C_WOOD); rect(24, 44, 6, 8, C_DKWOOD); pixel(30, 55, C_GOLD);
  drawWindow(70, 30, 34, 34);
  drawShelf(112, 40);
  const int n = save_.wallCount;
  for (int i = 0; i < n; i++) {   // 1x: the pup's head
    int c2, r2; slot(n, i, c2, r2);
    framedPup(WALL.x + c2 * 13 / 2, WALL.y + r2 * 13 / 2, DOG_PORTRAIT_SMALL[save_.wallBreeds[i]], 1);
  }
  drawRoomParrot();
  blitScaled(night ? SPR_LAMP_OFF : SPR_LAMP_ON, 14, 68, 2);
  if (!night) { for (int i = 0; i < 3; i++) pixel(32 + i * 2, 70 + i, C_YELLOW); }
  contactShadow(SPR_BOWL, 20, 114, 2); blitScaled(SPR_BOWL, 20, 100, 2);
  contactShadow(SPR_BALL, 124, 114, 2); blitScaled(SPR_BALL, 124, 98, 2);
}
int Game::idlePose() {
  if (save_.asleep) return (ms_ / 1000) % 2 ? P_SLEEP1 : P_SLEEP0;
  Want w = pet::computeWant(save_, now_);
  if (dogAct_ == 1) return dogcycle::walk(ms_);                         // walking
  if (dogAct_ == 2) return P_SIT;
  if (dogAct_ == 3) return (ms_ / 250) % 2 ? P_JUMP : P_IDLE1;           // excited
  if (dogAct_ == 4) return P_BARK;
  if (dogAct_ == 5) return P_LISTEN;
  if (w == WANT_FOOD || w == WANT_POOP || save_.fun < 35) return (ms_ / 900) % 3 == 0 ? P_IDLE0 : P_SAD;
  if (w == WANT_SLEEP) return (ms_ / 1200) % 2 ? P_SIT : P_LISTEN;
  return dogcycle::rest(save_.fun > 60 ? ms_ * 2 : ms_);   // a happy dog breathes and wags twice as fast
}
void Game::startTrickShow(int trick) { trickShow_ = trick; dogAct_ = 10; dogActUntil_ = ms_ + 2600; }

// Home layout: the back button sits top center; the stat pips (they open the stats page) stand in two pairs either side.
// The left pair's hotspot sits 2 px higher than its pips, so the parrot's swing fits under it (parrot_screen.cpp).
// The memory wall's frames (WALL, above) hang in the 25 px between the door's hotspot and the window, under the pips.
static const int PIPS_L = 30, PIPS_R = 106, PIPS_Y = 19;
// Every home hotspot is at least 2 px from the others (the UI audit's spacing), the dog's included wherever it walks:
// it keeps to the rug between the bowl and the ball (its box x-4 .. x+w+4 stays within 48..118), under the shelf's
// hotspot (it ends at 83, above the grown dog's box). Poop lands on the side away from the dog, 2 px clear of the bowl
// or the ball, and the dog then keeps to its own side of it.
static const int WALK_L = 52, WALK_R = 114;
static const int POOP_L = 48, POOP_R = 94, POOP_Y = 94, POOP_W = 24, POOP_H = 22;
static const ui::Box DOOR = {15, 39, 24, 24}, GIFT = {76, 46, 28, 22}, LAMP = {10, 65, 26, 26}, BOWL = {18, 93, 28, 23},
                     BALL = {120, 94, 26, 22}, SHELF = {110, 39, 40, 44}, PIPS_LBOX = {PIPS_L - 4, PIPS_Y - 6, 36, 22},
                     PIPS_RBOX = {PIPS_R - 6, PIPS_Y - 4, 36, 22};
// The window answers only to the parrot, and only while the parcel is not on its sill (GIFT is then the hotspot).
static const ui::Box WINDOW = {72, 39, 32, 24};
static bool apart(const ui::Box& a, const ui::Box& b) {   // at least the audit's 2 px spacing between them
  return a.x + a.w + 2 <= b.x || b.x + b.w + 2 <= a.x || a.y + a.h + 2 <= b.y || b.y + b.h + 2 <= a.y;
}
int Game::poopX() const { return dogX_ + dogFrame(P_IDLE0).w / 2 > 83 ? POOP_L : POOP_R; }
int Game::walkClamp(int x) const {
  int w = dogFrame(P_IDLE0).w, lo = WALK_L, hi = WALK_R - w;
  if (save_.poop) { if (poopX() == POOP_R) hi = POOP_R - 6 - w; else lo = POOP_L + POOP_W + 6; }
  return clampi(x, lo, hi);
}
void Game::dogBox(int& x, int& y, int& w, int& h) const {   // from 4 px above the head down to the feet
  const PackedSprite& f = dogFrame(P_IDLE0); x = dogX_ - 4; y = DOG_BASE_Y - f.h - 4; w = f.w + 8; h = f.h + 4;
}
// On the floor where the dog stood: clear of the farm's Go home and the shelter's Pick me!, so taps a little slower
// than the screens' fresh gate never chain from the farm through the empty room into naming a pup (or bringing the dog
// back). Bring back, with the newest farm dog's picture, sits where the farm's own Bring back is; the Shelter beside it.
static const ui::Box SHELTER_BTN = {78, 90, 66, 24}, ROOM_BRING_BACK_BTN = {12, 90, 62, 26};
void Game::updateHome() {
  if (homeButton()) { wantsHome_ = true; return; }
  roomSayFlip();   // the parrot's word, then its English; a word waiting is said
  if (tapBox(in_, DOOR)) { pendingWord_ = parrot::W_DOOR; go(SC_STREET); return; }   // the front door: Paw Street, from an empty room too
  if (save_.wallCount && ui::clicked(in_, WALL)) { go(SC_WALL); return; }   // the frames: Farm friends, however long pressed
  const int look = parrot::lookOf(parrot_);
  parrot::grow(parrot_); parrotGrew(look);   // words learned before this build knew the look they earn
  parrotScenes();
  if (parrotTapped()) return;   // the swing: the parrot's own screen, from an empty room too (it stays with the kid)
  if (!save_.hasDog) { updateEmptyRoom(); return; }
  homeBrain();
  homeEvents();
  homeTouches();
  if (in_.longPress && !save_.asleep) {
    int bx, by, bw, bh; dogBox(bx, by, bw, bh);
    if (in_.hit(bx, by, bw, bh) && !save_.dirty) { pet::petDog(save_, now_); spawn(in_.x, in_.y - 6, 0, 6); dogAct_ = 2; markDirty(); }
  }
}
void Game::updateEmptyRoom() {   // the shelter, and the newest farm dog until a pup is adopted
  // Bring back sits where taps from Paw Street's own house, the splash pup and a sticker card land: a slow double
  // tap's second press gets past the fresh gate, so only a press begun once the room has shown a second takes it.
  if (pet::canBringBack(save_) && ui::clicked(in_, ROOM_BRING_BACK_BTN) && pressedAfter(1000)) bringDogBack();
  else if (ui::clicked(in_, SHELTER_BTN)) { shelterSel_ = 0; go(SC_SHELTER); }
}
void Game::homeBrain() {   // idle wandering, sitting and showing off tricks
  if (!save_.asleep && dogAct_ != 10 && !os::before(ms_, nextIdleMs_)) pickIdle();
  if (!save_.asleep && dogAct_ != 10) keepToRug();
  if (dogAct_ == 1) homeWalk();
  if (dogAct_ == 10 && !os::before(ms_, dogActUntil_)) { dogAct_ = 0; trickShow_ = -1; if (!save_.asleep) { save_.tricksShown++; pet::addBond(save_, now_, 1); markDirty(); } }
  if ((dogAct_ == 3 || dogAct_ == 4 || dogAct_ == 5) && !os::before(ms_, dogActUntil_)) dogAct_ = 0;
}
void Game::keepToRug() {   // back onto the rug after growing, off the poop's side, never onto it
  int goal = dogAct_ == 1 ? dogTargetX_ : dogX_, want = walkClamp(goal);
  if (want != goal) { dogAct_ = 1; dogTargetX_ = want; dogFlip_ = want < dogX_; nextIdleMs_ = ms_ + 6000; }
}
void Game::pickIdle() {
  int r = (int)(pet::rnd(save_) % 100);
  if (r < 35) { dogAct_ = 1; dogTargetX_ = WALK_L + (int)(pet::rnd(save_) % (uint32_t)(WALK_R - dogFrame(P_IDLE0).w - WALK_L + 1)); dogFlip_ = dogTargetX_ < dogX_; }
  else if (r < 50) dogAct_ = 2;
  else if (r < 58 && pet::learnedTrickCount(save_) > 0) startTrickShow(pet::randomLearnedTrick(save_));
  else dogAct_ = 0;
  nextIdleMs_ = ms_ + 2500 + pet::rnd(save_) % 4000;
  if (dogAct_ == 1) nextIdleMs_ = ms_ + 6000;
}
void Game::homeWalk() {
  if (dogX_ < dogTargetX_) dogX_++; else if (dogX_ > dogTargetX_) dogX_--; else { dogAct_ = 0; }
  if ((ms_ / 33) % 2) { if (dogX_ < dogTargetX_) dogX_++; else if (dogX_ > dogTargetX_) dogX_--; }
}
void Game::homeEvents() {   // butterflies, the squirrel at the window, rain
  if (!save_.asleep && !os::before(ms_, nextEventMs_)) {
    int r = (int)(pet::rnd(save_) % 100);
    if (event_ == 0) {
      if (r < 40) { event_ = 1; eventX_ = -10; eventY_ = 40 + (int)(pet::rnd(save_) % 30); eventUntil_ = ms_ + 9000; }
      else if (r < 65) { event_ = 2; eventUntil_ = ms_ + 4500; dogAct_ = 4; dogActUntil_ = ms_ + 1500; dogFlip_ = false; }
      else if (r < 80) { weather_ = weather_ ? 0 : 1; }
    }
    nextEventMs_ = ms_ + 25000 + pet::rnd(save_) % 40000;
  }
  if (event_ == 1) { eventX_ += (ms_ / 33) % 3 ? 1 : 0; if (eventX_ > 170 || !os::before(ms_, eventUntil_)) event_ = 0; }
  if (event_ == 2 && !os::before(ms_, eventUntil_)) event_ = 0;
}
// Every hotspot is tested each frame (the UI audit relies on it); only a tap acts, and only the first one that matches.
void Game::homeTouches() {
  int bx, by, bw, bh; dogBox(bx, by, bw, bh);
  bool onDog = in_.tapIn(bx, by, bw, bh) && !(in_.longTap && !save_.asleep && !save_.dirty);   // the long press already petted it (updateHome)
  ui::Box fly = {eventX_ - 8, eventY_ - 8, 24, 22};
  if (event_ == 1 && butterflyClear(fly) && tapBox(in_, fly)) {  // caught the butterfly's attention
    event_ = 0; dogAct_ = 3; dogActUntil_ = ms_ + 1500; spawn(in_.x, in_.y, 1, 6);
    save_.fun = (uint8_t)clampi(save_.fun + 5, 0, 100); pet::addBond(save_, now_, 2); markDirty();
  } else if (save_.poop && tapBox(in_, {poopX(), POOP_Y, POOP_W, POOP_H})) {
    pet::cleanPoop(save_, now_); spawn(in_.x, in_.y, 1, 8); toast("All clean!"); markDirty();
  } else if (homeWindowSide()) {
  } else if (save_.asleep && in_.tap) toast("Shh... sleeping");
  else if (onDog) { tapDog(); parrotNames(parrot::W_DOG); }
  else homeFurniture();
}
bool Game::homeWindowSide() {   // the parcel on the sill, else the window (only the parrot answers); the lamp
  if (pet::giftReady(save_, now_) && tapBox(in_, GIFT)) { giftOpened_ = eggGift_ = false; go(SC_GIFT); return true; }
  if (tapBox(in_, LAMP)) { toggleLamp(); pendingWord_ = parrot::W_LAMP; return true; }   // named once the lamp's own word is read
  if (!pet::giftReady(save_, now_) && tapBox(in_, WINDOW)) { parrotNames(parrot::W_WINDOW); return true; }
  return false;
}
void Game::homeFurniture() {   // the floor bowl, the toy ball, the bookshelf and the stat pips open their pages
  if (tapBox(in_, BOWL)) { pendingWord_ = parrot::W_BOWL; go(SC_FEED); feedAnimFood_ = -1; }
  else if (tapBox(in_, BALL)) { pendingWord_ = parrot::W_BALL; go(SC_PLAYMENU); }
  else if (tapBox(in_, SHELF)) { pendingWord_ = parrot::W_SHELF; go(SC_LIBRARY); }
  else if (tapBox(in_, PIPS_LBOX) || tapBox(in_, PIPS_RBOX)) { statsPage_ = 0; go(SC_STATS); }
}
// The butterfly crosses the whole room, so it is a hotspot only while it is on the glass and 2 px clear of every
// other one (the back button needs no check: the butterfly's box starts at row 32, the button's ends at 27).
bool Game::butterflyClear(const ui::Box& b) const {
  if (!inCircle(eventX_ + 4, eventY_ + 3, 14)) return false;
  static const ui::Box FIXED[] = {DOOR, LAMP, BOWL, BALL, SHELF, PIPS_LBOX, PIPS_RBOX};
  for (const ui::Box& o : FIXED) if (!apart(b, o)) return false;
  if (!apart(b, pet::giftReady(save_, now_) ? GIFT : WINDOW)) return false;
  if (save_.wallCount && !apart(b, WALL)) return false;
  if (parrotHere() && !apart(b, PARROT_SWING)) return false;
  if (save_.poop && !apart(b, {poopX(), POOP_Y, POOP_W, POOP_H})) return false;
  ui::Box dog; dogBox(dog.x, dog.y, dog.w, dog.h);
  return apart(b, dog);
}
void Game::toggleLamp() {
  if (save_.asleep) {
    if (pet::canWake(save_)) { pet::setAsleep(save_, now_, false); toast("Good morning!"); }
    else { char b[40]; snprintf(b, sizeof b, "%s is too sleepy", save_.petName); toast(b); }
  } else { pet::setAsleep(save_, now_, true); toast("Sweet dreams..."); pet::addBond(save_, now_, pet::isNightHour(pet::hourOf(now_)) ? 5 : 1); }
  markDirty();
}
void Game::tapDog() {
  if (save_.dirty) { startBath(); return; }
  pet::petDog(save_, now_); spawn(in_.x, in_.y - 6, 0, 3); dogAct_ = 3; dogActUntil_ = ms_ + 900; markDirty();
}
void Game::drawHome() {
  drawRoom();
  if (!save_.hasDog) {   // no dog, no gift
    ui::button(in_, {SHELTER_BTN, "Shelter", nullptr, C_PLUM});
    if (pet::canBringBack(save_)) drawBringBack(ROOM_BRING_BACK_BTN, true);
    if (saying()) drawBubble(0, -1, PARROT_SWING.x + PARROT_SWING.w / 2);
    ui::drawHome(); return;
  }
  drawStatPips(PIPS_L, PIPS_Y, save_.food, SPR_BONE, C_ORANGE);
  drawStatPips(PIPS_L, PIPS_Y + 10, save_.fun, SPR_BALL, C_RED);
  drawStatPips(PIPS_R, PIPS_Y, save_.energy, SPR_MOON, C_BLUE);
  drawStatPips(PIPS_R, PIPS_Y + 10, save_.clean, SPR_BUBBLE, C_WATER);
  if (pet::giftReady(save_, now_)) {  // the mail arrives on the window sill
    int b = (ms_ / 300) % 2; blit(SPR_PARCEL, 83, 52 - b);
    circle(90, 41 - b * 2, 5, C_DKBROWN); circle(90, 41 - b * 2, 4, C_YELLOW); textCentered(90, 37 - b * 2, "!", C_DKBROWN);
  }
  if (save_.poop) blit(SPR_POOP, poopX() + (POOP_W - SPR_POOP.w) / 2, POOP_Y + POOP_H - SPR_POOP.h - 4);
  bool flip = dogFlip_;
  int pose = dogAct_ == 10 && trickShow_ >= 0 ? trickPose(flip) : idlePose();
  contactShadow(dogFrame(pose), dogX_, DOG_BASE_Y, 1, flip); drawDog(dogX_, DOG_BASE_Y, pose, flip);
  drawThought();
  if (saying()) drawBubble(0, -1, PARROT_SWING.x + PARROT_SWING.w / 2);   // the parrot's word, over the room
  if (save_.asleep) { textCentered(dogX_ + 20, DOG_BASE_Y - 40 - (int)((ms_ / 400) % 4), "z", C_NAVY); textCentered(dogX_ + 26, DOG_BASE_Y - 46 - (int)((ms_ / 400) % 4), "Z", C_NAVY); }
  if (event_ == 1) blit((ms_ / 150) % 2 ? SPR_BUTTERFLY0 : SPR_BUTTERFLY1, eventX_, eventY_ + (int)((ms_ / 200) % 3));
  drawHomeButtons();
  ui::drawHome();
}
int Game::trickPose(bool& flip) { return trickPose(flip, dogX_, DOG_BASE_Y, trickShow_); }
int Game::trickPose(bool& flip, int x, int base, int trick) {
  uint32_t t = ms_ % 600;
  switch (trick) {
    case 0: return P_SIT;
    case 1: return t < 300 ? P_SIT : P_SIT_PAW;
    case 2: if (t < 300) { textCentered(x + 16, base - 34, "Woof!", C_DKBROWN); return P_BARK; } return P_SIT;
    case 3: flip = (ms_ / 240) % 2; blit(SPR_DUST, x + 12, base - 3); return dogcycle::walk(ms_);
    case 4: flip = (ms_ / 300) % 4 >= 2; return (ms_ / 300) % 2 ? P_BACK : P_IDLE0;
    case 5: return P_DEAD;
    case 6: return P_BEG;
    default: flip = (ms_ / 400) % 2; if ((ms_ / 200) % 3 == 0) blit(SPR_NOTE, x + 30, base - 34); return (ms_ / 200) % 2 ? P_JUMP : P_BEG;
  }
}
void Game::drawThought() {
  Want w = pet::computeWant(save_, now_);
  if (w == WANT_NONE || save_.asleep || dogAct_ == 10 || (ms_ / 3000) % 2) return;
  int bx = dogX_ + (dogFlip_ ? -14 : dogFrame(P_IDLE0).w - 6), by = DOG_BASE_Y - dogFrame(P_IDLE0).h - 18;
  bx = clampi(bx, 8, 134);
  roundRect(bx, by, 18, 14, C_WHITE); frame(bx, by, 18, 14, C_DKGRAY); pixel(bx + (dogFlip_ ? 15 : 2), by + 15, C_WHITE); pixel(bx + (dogFlip_ ? 17 : 0), by + 17, C_WHITE);
  const PackedSprite* ic = &SPR_BONE;
  switch (w) { case WANT_PLAY: ic = &SPR_BALL; break; case WANT_SLEEP: ic = &SPR_MOON; break; case WANT_BATH: ic = &SPR_TUB; break; case WANT_POOP: ic = &SPR_POOP; break; case WANT_STORY: ic = &SPR_BOOK; break; default: break; }
  blit(*ic, bx + (18 - ic->w) / 2, by + (14 - ic->h) / 2);
}
void Game::drawHomeIcon(int i, bool pr) {
  static const PackedSprite* BTN_ICONS[4] = {&SPR_BOWL, &SPR_BALL, &SPR_BOOK, &SPR_PAW};
  static const char* const BTN_NEWS[4] = {nullptr, "puzzles", "books", nullptr};   // Puzzles is in Play; the Ukrainian shelf
  const Sprite ic = *BTN_ICONS[i]; int ix = BTN_X[i] + (BTN_W - ic.w * 2) / 2, iy = BTN_Y + (BTN_H - ic.h * 2) / 2 + (pr ? 1 : 0);
  if (i == 3) { for (int sy = 0; sy < ic.h; sy++) for (int sx = 0; sx < ic.w; sx++) if (ic.px[sy * ic.w + sx] != C_T) rect(ix + sx * 2, iy + sy * 2, 2, 2, C_WHITE); }
  else blitScaled(ic, ix, iy, 2);
  if (BTN_NEWS[i] && news_ && news_->isNew(BTN_NEWS[i])) ui::newDot({BTN_X[i], BTN_Y + (pr ? 1 : 0), BTN_W, BTN_H});
}
void Game::drawHomeButtons() {
  static const uint8_t BTN_COLS[4] = {C_ORANGE, C_GREEN, C_BLUE, C_PLUM};
  for (int i = 0; i < 4; i++) {
    bool pr = ui::pressing(in_, {BTN_X[i], BTN_Y, BTN_W, BTN_H + 2});   // the drawn button and its shadow, 2 px apart
    ui::drawButton({{BTN_X[i], BTN_Y, BTN_W, BTN_H}, nullptr, nullptr, BTN_COLS[i]}, pr);
    drawHomeIcon(i, pr);
    if (!in_.tapIn(BTN_X[i], BTN_Y, BTN_W, BTN_H + 2)) continue;
    if (i == 0) { go(SC_FEED); feedAnimFood_ = -1; } else if (i == 1) go(SC_PLAYMENU); else if (i == 2) go(SC_LIBRARY); else go(SC_TRICKS);
  }
}

// ---------------------------------------------------------------- feed
void Game::updateFeed() {
  if (feedAnimFood_ >= 0) {
    if (ms_ >= feedAnimUntil_) { feedAnimFood_ = -1; go(SC_HOME); }
    else if ((ms_ / 300) % 2 == 0 && (ms_ / 33) % 9 == 0) spawn(78, 98, 6, 1);
    return;
  }
  if (backButton()) go(SC_HOME);
  static const Food foods[3] = {FOOD_KIBBLE, FOOD_BONE, FOOD_COOKIE};
  for (int i = 0; i < 3; i++) {
    int x = 22 + i * 40;
    if (in_.tapIn(x - 3, 46 - 3, 42, 42)) {
      int d = 0;
      if (save_.asleep) { toast("Shh... sleeping"); }
      else if (save_.food >= 100) { char b[40]; snprintf(b, sizeof b, "%s is full!", save_.petName); toast(b); }
      else if (!pet::feed(save_, now_, foods[i], &d)) { toast("No more cookies today"); }
      else { feedAnimFood_ = i; feedAnimUntil_ = ms_ + 2200; markDirty(); char b[24]; snprintf(b, sizeof b, "Yum! +%d", d); toast(b, 2200); }
    }
  }
}
void Game::drawFeed() {
  drawRoom();
  if (feedAnimFood_ >= 0) {
    static const PackedSprite* icons[3] = {&SPR_BOWL, &SPR_BONE, &SPR_COOKIE};
    blitScaled(*icons[feedAnimFood_], 90, 100, 2);
    const int pose = (ms_ / 250) % 2 ? P_EAT0 : P_EAT1;
    contactShadow(dogFrame(pose), 56, DOG_BASE_Y); drawDog(56, DOG_BASE_Y, pose, false);
    return;
  }
  ui::panel({14, 40, 132, 62}, C_CREAM, C_DKBROWN);
  textCentered(80, 44, "What's for dinner?", C_DKBROWN);
  static const char* names[3] = {"Kibble", "Bone", "Cookie"};
  static const PackedSprite* icons[3] = {&SPR_BOWL, &SPR_BONE, &SPR_COOKIE};
  for (int i = 0; i < 3; i++) {
    int x = 22 + i * 40; bool pr = ui::pressing(in_, {x - 3, 43, 42, 42});
    bool out = i == 2 && save_.treatsToday >= 3;   // cookies are rationed: three a day
    roundRect(x, 56 + (pr ? 1 : 0), 36, 30, C_DKBROWN); roundRect(x + 1, 57 + (pr ? 1 : 0), 34, 28, out ? C_LTGRAY : pr ? C_YELLOW : C_WHITE);
    blitScaled(*icons[i], x + 18 - icons[i]->w, 60 + (pr ? 1 : 0) + (8 - icons[i]->h), 2);
    textCentered(x + 18, 90, names[i], C_DKBROWN);
  }

  drawDog(64, DOG_BASE_Y + 20, save_.food >= 100 ? P_SIT : P_BEG, false);
  drawBackButton();
}

// ---------------------------------------------------------------- play menu
// Fetch!, Word Fetch, Puzzles and Little reads (learn.cpp), one row each.
static ui::Box playBox(int i) { return {34, 40 + i * 24, 92, 22}; }
void Game::updatePlayMenu() {
  if (backButton()) go(SC_HOME);
  if (save_.asleep) { if (in_.tap) toast("Shh... sleeping"); return; }
  if (tapBox(in_, playBox(0))) { if (save_.energy < 20) { toast("Too sleepy to play"); } else startFetch(); }
  if (tapBox(in_, playBox(1))) startWords();
  if (tapBox(in_, playBox(2))) { if (news_) news_->seen("puzzles"); go(SC_PUZZLES); }
  if (tapBox(in_, playBox(3))) startReads();
}
void Game::drawPlayMenu() {
  drawRoom();
  ui::panel({26, 34, 108, 106}, C_CREAM, C_DKBROWN);
  static const char* const LABELS[4] = {"Fetch!", "Word Fetch", "Puzzles", "Little reads"};
  static const uint8_t COLS[4] = {C_GREEN, C_BLUE, C_ORANGE, C_PLUM};
  for (int i = 0; i < 4; i++) ui::button(in_, {playBox(i), LABELS[i], nullptr, COLS[i]});
  if (news_ && news_->isNew("puzzles")) ui::newDot(playBox(2));
  drawBackButton();
}

// ---------------------------------------------------------------- fetch minigame
static const ui::Box RESULT_OK = {56, 84, 48, 22};   // the fetch and Word Fetch results: a visible OK (any tap counts)
void Game::startFetch() {
  for (auto& f : falling_) f.alive = 0;
  fetchScore_ = 0; fetchMiss_ = 0; fetchEndMs_ = ms_ + 30000; fetchNextSpawn_ = ms_ + 800; fetchDogX_ = 64; fetchDone_ = false;
  go(SC_FETCH);
}
void Game::updateFetch() {
  if (fetchDone_) {   // the sweeping finger, still down as the round ends, never dismisses the results
    if (in_.tap && ms_ - screenMs_ > 600 && pressedAfter(0)) {
      bool muddy = (pet::rnd(save_) % 100) < 40;
      pet::playResult(save_, now_, fetchScore_, muddy); markDirty();
      if (muddy) { toast("Uh oh, muddy paws!", 3000); }
      go(SC_HOME); dogAct_ = 3; dogActUntil_ = ms_ + 1500;
    }
    return;
  }
  if (backButton()) { fetchDone_ = true; screenMs_ = ms_; return; }   // quitting early keeps the score so far
  int dogW = dogFrame(P_IDLE0).w;
  if (in_.down && in_.y > 26) fetchDogX_ = clampi(in_.x - dogW / 2, 6, 154 - dogW);
  if (ms_ >= fetchNextSpawn_) {
    for (auto& f : falling_) if (!f.alive) {
      f.alive = 1; f.x = (int16_t)(20 + pet::rnd(save_) % 120); f.y = -8;
      uint32_t elapsed = 30000 - (fetchEndMs_ - ms_);
      f.vy = (int16_t)(1 + (elapsed > 15000 ? 1 : 0)); f.kind = (pet::rnd(save_) % 100) < 18 ? 1 : 0; break;
    }
    fetchNextSpawn_ = ms_ + 650 + pet::rnd(save_) % 500;
  }
  int catchY = DOG_BASE_Y + 6 - dogFrame(P_IDLE0).h;
  for (auto& f : falling_) if (f.alive) {
    f.y = (int16_t)(f.y + f.vy + ((ms_ / 33) % 2 ? 1 : 0) * (f.vy > 1 ? 1 : 0));
    if (f.y + 6 >= catchY && f.y <= DOG_BASE_Y && absi(f.x + 4 - (fetchDogX_ + dogW / 2)) < dogW / 2 + 2) {
      f.alive = 0;
      if (f.kind == 0) { fetchScore_++; spawn(f.x, f.y, 0, 2); dogAct_ = 3; dogActUntil_ = ms_ + 250; }
      else { fetchScore_ = fetchScore_ > 0 ? fetchScore_ - 1 : 0; toast("Ouch, a bee!", 900); dogAct_ = 4; dogActUntil_ = ms_ + 500; }
    } else if (f.y > 150) { f.alive = 0; if (f.kind == 0) fetchMiss_++; }
  }
  if (dogAct_ && !os::before(ms_, dogActUntil_)) dogAct_ = 0;
  if (ms_ >= fetchEndMs_) { fetchDone_ = true; screenMs_ = ms_; sound(SND_HAPPY); spawn(80, 70, 4, 12); }
}
void Game::drawFetch() {
  clear(C_SKY);
  blit(SPR_CLOUD, 20 + (ms_ / 250) % 80, 22); blit(SPR_CLOUD, 90 + (ms_ / 400) % 50, 44); blit(SPR_SUN, 112, 14);
  rect(0, DOG_BASE_Y, 160, 44, C_LEAF); rect(0, DOG_BASE_Y, 160, 2, C_DKGREEN);
  for (int x = 4; x < 160; x += 9) pixel(x, DOG_BASE_Y + 6 + (x % 5), C_DKGREEN);
  for (auto& f : falling_) if (f.alive) blit(f.kind ? SPR_BEE : SPR_BONE, f.x, f.y);
  int pose = dogAct_ == 3 ? P_JUMP : dogAct_ == 4 ? P_SAD : (in_.down && absi(in_.x - (fetchDogX_ + 16)) > 6) ? dogcycle::walk(ms_) : P_IDLE1;
  bool flip = in_.down && in_.x < fetchDogX_ + dogFrame(P_IDLE0).w / 2 - 6;
  drawDog(fetchDogX_, DOG_BASE_Y, pose, flip);
  drawFetchHud();
  if (!fetchDone_) {
    if (ms_ - screenMs_ < 2000) { textCenteredShadow(80, 60, "Catch the bones!", C_NAVY, C_WHITE); textCentered(80, 72, "(slide your finger)", C_NAVY); }
    drawBackButton();
    return;
  }
  ui::panel({30, 36, 100, 76}, C_CREAM, C_DKBROWN);
  textCentered(80, 42, "Time's up!", C_DKBROWN);
  char b[16]; snprintf(b, sizeof b, "%d bones!", fetchScore_); textCentered(80, 55, b, C_PLUM, 1);
  textCentered(80, 68, fetchScore_ >= 12 ? "Amazing!" : fetchScore_ >= 6 ? "Great job!" : "Good try!", C_DKBROWN);
  ui::button(in_, {RESULT_OK, "OK", nullptr, C_GREEN});
}
void Game::drawFetchHud() {   // score and seconds left, either side of the home button
  int left = fetchDone_ ? 0 : (int)((fetchEndMs_ - ms_) / 1000);
  ui::panel({30, 14, 36, 13}, C_WHITE, C_DKBROWN);
  blit(SPR_BONE, 33, 17); char b[16]; snprintf(b, sizeof b, "%d", fetchScore_); text(46, 17, b, C_DKBROWN);
  ui::panel({94, 14, 36, 13}, C_WHITE, left <= 5 ? (uint8_t)C_RED : (uint8_t)C_DKBROWN);   // red frame, readable plum digits
  snprintf(b, sizeof b, "%ds", left); textCentered(112, 17, b, left <= 5 ? C_PLUM : C_DKBROWN);
}

// ---------------------------------------------------------------- word fetch
void Game::startWords() {
  int lo, hi; pet::wordLenRange(save_.kidAge ? save_.kidAge : 7, lo, hi);
  static_assert(NUM_WORDS <= 255, "cand holds word indexes in a byte");
  uint8_t cand[NUM_WORDS]; int nc = 0;   // on the stack for this call: not 424 bytes of static RAM for good
  for (;;) {
    nc = 0;
    for (int i = 0; i < NUM_WORDS; i++) { int L = (int)strlen(WORDS[i].word); if (L >= lo && L <= hi) cand[nc++] = (uint8_t)i; }
    if (nc >= 8 || lo <= 3) break;
    lo--;
  }
  int maxLen = 0;
  for (int i = 0; i < 5; i++) {
    int pick; bool dup;
    do { pick = cand[pet::rnd(save_) % (uint32_t)nc]; dup = false; for (int j = 0; j < i; j++) if (wordIdx_[j] == pick) dup = true; } while (dup && nc > 5);
    wordIdx_[i] = pick; int L = (int)strlen(WORDS[pick].word); if (L > maxLen) maxLen = L;
  }
  wordCols_ = maxLen > 6 ? 4 : 3;
  wordRound_ = 0; wordCorrect_ = 0; wordsDone_ = false; nextWord(); go(SC_WORDS);
}
void Game::nextWord() {
  const char* w = WORDS[wordIdx_[wordRound_]].word; int n = (int)strlen(w);
  int nt = wordCols_ * 3; if (n > nt) n = nt;
  char pool[12]; int k = 0;
  for (int i = 0; i < n; i++) pool[k++] = w[i];
  while (k < nt) { char c = (char)('A' + pet::rnd(save_) % 26); pool[k++] = c; }
  for (int i = nt - 1; i > 0; i--) { int j = (int)(pet::rnd(save_) % (uint32_t)(i + 1)); char t = pool[i]; pool[i] = pool[j]; pool[j] = t; }
  memcpy(tiles_, pool, (size_t)nt); for (auto& u : tileUsed_) u = false;
  wordTyped_ = 0; wordWrongTile_ = -1; wordSolvedUntil_ = 0; screenMs_ = ms_;   // a press begun in the pause types nothing
}
void Game::updateWords() {
  if (wordsDone_) {
    if (in_.tap && ms_ - screenMs_ > 600 && pressedAfter(0)) { pet::wordsResult(save_, now_, wordCorrect_); markDirty(); go(SC_HOME); dogAct_ = 3; dogActUntil_ = ms_ + 1500; }
    return;
  }
  if (backButton()) { go(SC_PLAYMENU); return; }
  if (wordSolvedUntil_) {
    if (ms_ >= wordSolvedUntil_) {
      wordRound_++;
      if (wordRound_ >= 5) { wordsDone_ = true; screenMs_ = ms_; sound(SND_HAPPY); spawn(80, 60, 4, 12); }
      else nextWord();
    }
    return;
  }
  const char* w = WORDS[wordIdx_[wordRound_]].word; int n = (int)strlen(w);
  for (int i = 0; i < wordCols_ * 3; i++) {
    int x = tileX(i), y = tileY(i);
    if (!tileUsed_[i] && in_.tapIn(x - 2, y - 2, 28, 28) && pressedAfter(0)) {
      if (tiles_[i] == w[wordTyped_]) {
        tileUsed_[i] = true; wordTyped_++; spawn(x + 12, y + 12, 1, 2);
        if (wordTyped_ >= n) { wordCorrect_++; wordSolvedUntil_ = ms_ + 1600; spawn(80, 50, 0, 5); }
      } else { wordWrongTile_ = i; wordWrongUntil_ = ms_ + 500; }
    }
  }
}
void Game::drawWords() {
  clear(C_WALL);
  for (int y = 6; y < 160; y += 12) for (int x = (y / 12) % 2 ? 6 : 0; x < 160; x += 12) pixel(x, y, C_PEACH);
  if (wordsDone_) { drawWordsDone(); return; }
  const WordClue& wc = WORDS[wordIdx_[wordRound_]]; int n = (int)strlen(wc.word);
  char b[24];
  char lines[2][40]; int nl = wrap(wc.clue, 118, lines, 2);
  for (int i = 0; i < nl; i++) textCentered(80, 28 + i * 9, lines[i], C_NAVY);
  // blanks
  int by = wordCols_ == 4 ? 47 : 52;
  int bw = n > 8 ? 10 : 12, bx = 80 - (n * bw) / 2;
  for (int i = 0; i < n; i++) {
    rect(bx + i * bw, by, bw - 2, 11, i < wordTyped_ ? C_YELLOW : C_WHITE); frame(bx + i * bw, by, bw - 2, 11, C_DKBROWN);
    if (i < wordTyped_) { char l[2] = {wc.word[i], 0}; textCentered(bx + i * bw + bw / 2 - 1, by + 2, l, C_DKBROWN); }
  }
  drawWordTiles();
  if (wordSolvedUntil_) textCenteredShadow(80, 96, "WOOF! Got it!", C_PLUM, C_WHITE);
  snprintf(b, sizeof b, "word %d/5", wordRound_ + 1); textCentered(80, wordCols_ == 4 ? 140 : 145, b, C_DKGRAY);   // 146 cuts the corners at the rim
  drawBackButton();
}
void Game::drawWordsDone() {
  ui::panel({26, 36, 108, 76}, C_CREAM, C_DKBROWN);
  textCentered(80, 42, "Word Fetch done!", C_DKBROWN);
  char b[32]; snprintf(b, sizeof b, "%d of 5 words", wordCorrect_); textCentered(80, 55, b, C_NAVY);
  textCentered(80, 68, "Super speller!", C_DKBROWN);
  ui::button(in_, {RESULT_OK, "OK", nullptr, C_GREEN});
  drawDog(64, 140, P_JUMP, false);
}
void Game::drawWordTiles() {
  for (int i = 0; i < wordCols_ * 3; i++) {
    int x = tileX(i), y = tileY(i);
    if (tileUsed_[i]) { roundRect(x + 2, y + 4, 20, 18, C_LTGRAY); continue; }
    if (wordSolvedUntil_) continue;
    bool wrong = wordWrongTile_ == i && ms_ < wordWrongUntil_;
    int sh = wrong ? ((ms_ / 50) % 2 ? 1 : -1) : 0;
    bool pr = ui::pressing(in_, {x - 2, y - 2, 28, 28}) && pressedAfter(0);
    roundRect(x + sh, y + 2, 24, 24, C_DKBROWN); roundRect(x + sh, y + (pr ? 1 : 0), 24, 24, C_DKBROWN);
    roundRect(x + 1 + sh, y + 1 + (pr ? 1 : 0), 22, 22, wrong ? C_RED : pr ? C_YELLOW : C_WHITE);
    char l[2] = {tiles_[i], 0}; textCentered(x + 12 + sh, y + 5 + (pr ? 1 : 0), l, C_DKBROWN, 2);
  }
}

// ---------------------------------------------------------------- library & reading
// The paging arrows either side of a picker (books, hats, kennels), centered on row y.
static const int ARROW_LX = 26, ARROW_RX = 134, ARROW_R = 16;   // centers and the hit radius (drawn 12)
static void drawArrows(const Input& in, int y) {   // sunk and darker while a press that began on one is held
  for (int right = 0; right < 2; right++) {
    const int cx = right ? ARROW_RX : ARROW_LX, dy = ui::pressing(in, cx, y, ARROW_R) ? 1 : 0;
    circle(cx, y + 1, 12, C_DKBROWN); circle(cx, y + dy, 11, dy ? (uint8_t)C_BROWN : (uint8_t)C_ORANGE);
    blitTint(SPR_ARROW, cx - (right ? 2 : 4), y - 4 + dy, C_WHITE, !right);
  }
}
static int arrowTap(const Input& in, int y) { return in.tapInCircle(ARROW_LX, y, ARROW_R) ? -1 : in.tapInCircle(ARROW_RX, y, ARROW_R) ? 1 : 0; }
static int arrowClick(const Input& in, int y) { return ui::clicked(in, ARROW_LX, y, ARROW_R) ? -1 : ui::clicked(in, ARROW_RX, y, ARROW_R) ? 1 : 0; }   // on release
// ---------------------------------------------------------------- library: two shelves, English and Ukrainian
// books.h picks each shelf for the kid's reading level in that language. A Ukrainian book's text is Andika, drawn over
// the expanded frame by drawBookText (ukrainian.cpp); everything else here is the indexed frame's own art.
static const ui::Box SHELVES[2] = {{30, 32, 100, 50}, {30, 88, 100, 50}};
static const ui::Box READ_BTN = {36, 120, 88, 24};   // "Read to me!" with room; inside the round edge at y 144
// The reader's forward arrow (drawn at 118,124) with room around it. A kid taps through a book there, and the taps run
// on past the last page, the question and The End: one there within 2 s of the last one there runs on from it, and
// never answers the question nor presses "Read again" (which lies under it) on the cover picker.
static const ui::Box ARROW_SPOT = {109, 117, 24, 22};
static const uint32_t SPOT_RUN_MS = 2000;
// by hand, not tapIn: the spot is no target, and it may lie over an answer, which the UI audit would flag
static bool onSpot(const Input& in) {
  return in.tap && in.x >= ARROW_SPOT.x && in.x < ARROW_SPOT.x + ARROW_SPOT.w && in.y >= ARROW_SPOT.y && in.y < ARROW_SPOT.y + ARROW_SPOT.h;
}
bool Game::spotRunOn() {   // this frame's tap is on the spot and runs on from the last one there; records it
  if (!onSpot(in_)) return false;
  const bool run = pressMs_ - spotTapMs_ < SPOT_RUN_MS;
  if (!nextPart_) spotTapMs_ = ms_;   // not on Next part, or a kid tapping its right end over and over never gets through
  return run;
}
namespace sv = books::shelfview;
static const ui::Box BOOK_SHELF = {sv::X0 - 2, sv::TOP - 6, sv::W + 4, sv::BASE - sv::TOP + 7};   // y 94..117, 2 px over Read
constexpr int SHELF_STEP = 8;   // px of drag a book: the books follow the finger
static const uint32_t ANSWER_PAUSE_MS = 1400;   // the picked answer shows green or red this long before The End
void Game::refreshShelf() {
  shelfLevel_ = books::target(*book_, save_, L(lang_));
  nShelf_ = books::shelf(save_, L(lang_), shelfLevel_, shelf_);
  bookSel_ = books::opensAt(save_, L(lang_), shelf_, nShelf_); shelfMoves_ = 0; shelfDrag_ = -1;
}
void Game::openShelf(int l) { lang_ = (uint8_t)l; refreshShelf(); if (nShelf_) go(SC_BOOKS); }
void Game::updateLibrary() {
  if (backButton()) { go(SC_HOME); return; }
  for (int l = 0; l < 2; l++) if (tapBox(in_, SHELVES[l])) { if (l == books::UK && news_) news_->seen("books"); openShelf((books::Lang)l); return; }
}
void Game::drawLibrary() {
  clear(C_DKWOOD);
  for (int y = 0; y < 160; y += 16) hline(0, y, 160, C_DKBROWN);
  static const char* const NAMES[2] = {"English", "Ukrainian"};
  for (int l = 0; l < 2; l++) {
    const ui::Box& b = SHELVES[l]; const books::Lang lang = (books::Lang)l;
    const int dy = ui::pressing(in_, b) ? 1 : 0, tw = textWidth(NAMES[l]);
    rect(b.x + 2, b.y + 2, b.w, b.h, C_DKBROWN); rect(b.x, b.y + dy, b.w, b.h, C_WOOD); frame(b.x, b.y + dy, b.w, b.h, C_DKBROWN);
    rect(80 - tw / 2 - 3, b.y + 3 + dy, tw + 6, 12, C_DKBROWN);   // a name plate: cream on the light wood is too faint
    textCentered(80, b.y + 5 + dy, NAMES[l], C_CREAM);
    uint8_t sh[books::SHELF_MAX]; const int nAll = books::shelf(save_, lang, books::target(*book_, save_, lang), sh);
    const int n = nAll < 8 ? nAll : 8;   // the first eight spines, a new book among the first: the box holds no more
    const int x0 = 80 - n * 7 / 2, base = b.y + 42 + dy;
    rect(b.x + 6, base, b.w - 12, 3, C_DKWOOD);
    for (int i = 0; i < n; i++) {
      const int h = 16 + sh[i] % 4, x = x0 + i * 7;
      rect(x, base - h, 5, h, books::shelfview::color(lang, sh, 0, i)); pixel(x + 2, base - h + 2, C_WHITE);
      if (lang == books::UK) { pixel(x + 2, base - h, C_BLUE); pixel(x + 2, base - h + 1, C_YELLOW); }
    }
    if (lang == books::UK && news_ && news_->isNew("books")) ui::newDot({b.x, b.y + dy, b.w, b.h});
    if (n && !books::read(save_, lang, sh[books::opensAt(save_, lang, sh, nAll)])) blit(SPR_SPARKLE, b.x + b.w - 14, b.y + 3 + dy + (int)((ms_ / 400) % 2));   // a new book waits
  }
  drawBackButton();
}
// The cover picker: one shelf's books, open on a new one (books::opensAt). Paws say how hard a book is for this kid.
void Game::updateBooks() {
  if (backButton()) { go(SC_LIBRARY); return; }
  if (spotRunOn()) return;   // still tapping on from the book just read
  if (bookSel_ >= nShelf_) bookSel_ = 0;
  const int was = bookSel_;
  if (const int d = arrowTap(in_, 60)) bookSel_ = (bookSel_ + nShelf_ + d) % nShelf_;
  updateBookShelf();
  if (bookSel_ != was) shelfMoves_++;
  if (in_.tapIn(READ_BTN.x, READ_BTN.y, READ_BTN.w, READ_BTN.h) || in_.tapIn(56, 33, 48, 55)) openBook();
}
// The shelf under the cover: dragged, the books follow the finger; a tap picks the spine under it.
void Game::updateBookShelf() {
  const bool onShelf = in_.hit(BOOK_SHELF.x, BOOK_SHELF.y, BOOK_SHELF.w, BOOK_SHELF.h);
  if (in_.pressed && onShelf) shelfDrag_ = bookSel_;
  if (in_.down && shelfDrag_ >= 0) {
    const int to = shelfDrag_ + (in_.downX - in_.x) / SHELF_STEP;
    bookSel_ = to < 0 ? 0 : to >= nShelf_ ? nShelf_ - 1 : to;
  }
  if (in_.tap && onShelf) { const int i = sv::spineAt(L(lang_), shelf_, nShelf_, bookSel_, in_.x); if (i >= 0) bookSel_ = i; }
  if (!in_.down) shelfDrag_ = -1;
}
void Game::openBook() {
  using telemetry::P;   // how far down the shelf the kid went for it, and how many moves it took
  telemetry::emit(svc_, "book_opened", {P("lang", lang_ == books::EN ? "en" : "uk"), P("pos", (long)bookSel_),
                                        P("shelf", (long)nShelf_), P("moves", (long)shelfMoves_)});
  page_ = 0; answerPick_ = -1; bookOpenMs_ = bookAskMs_ = pageAtMs_ = ms_; picView_ = false; readTo_ = 0; picMs_ = 0; go(SC_READ); }
// A book not read yet turns a page only once its words had time at the kid's pace (books::pageTooSoon); a page already
// turned past once (back to look at a picture again) never waits again.
bool Game::pageWaits() const {
  const int i = shelf_[bookSel_];
  return !picView_ && page_ >= readTo_ && !books::read(save_, L(lang_), i) && page_ < books::pages(curBook()) &&
         books::pageTooSoon(save_, L(lang_), curBook().pages[page_], ms_ - pageAtMs_);
}
void Game::drawPaws(int cx, int y, int n) {
  for (int i = 0; i < 3; i++) blitTint(SPR_PAW, cx - 14 + i * 10, y, i < n ? C_YELLOW : C_DKBROWN);
}
// The picture on screen, a book's cover or a page of its own, unpacked once.
void Game::leave() { if (haveSave_) markDirty(); sound_ = SND_NONE; pictureKept.drop(); spritesKept.drop(); }
void Game::drawCover(int x, int y, int w, int h, const Book& bk) {
  const bool ribbon = &bk >= UK_BOOKS && &bk < UK_BOOKS + NUM_UK_BOOKS;
  rect(x + 2, y + 2, w, h, C_DKBROWN);
  rect(x, y, w, h, bk.cover); frame(x, y, w, h, C_DKBROWN);
  const covers::Cover* art = books::coverOf(ribbon ? books::UK : books::EN, bk);
  if (art) {   // the generated picture right of a spine in its color
    if (const uint8_t* px = pictureKept.get(art->px)) blit(Sprite{covers::W, covers::H, px}, x + 5, y + 1);
    rect(x + 1, y + 1, 4, h - 2, art->spine[0]); rect(x + 3, y + 1, 1, h - 2, C_CREAM);
  } else { rect(x + 3, y, 2, h, C_CREAM); rect(x + 8, y + 5, w - 12, h - 10, C_CREAM); frame(x + 8, y + 5, w - 12, h - 10, C_DKBROWN); }
  if (ribbon) { rect(x + w - 8, y, 4, 7, C_BLUE); rect(x + w - 8, y + 7, 4, 6, C_YELLOW); }   // a Ukrainian book's bookmark
  if (art) return;
  drawCoverIcon(x + 8 + (w - 12) / 2, y + h / 2, bk.icon);
}
// A cover with no picture yet: its icon, or the pup itself for icon 0.
void Game::drawCoverIcon(int cx, int cy, int icon) {
  static const PackedSprite* const ICONS[] = {nullptr, &SPR_MOON, &SPR_STAR, &SPR_HEART, &SPR_CLOUD, &SPR_BONE, &SPR_BOOK, &SPR_PAW};
  const PackedSprite* ic = icon >= 0 && icon < 8 ? ICONS[icon] : &SPR_HEART;
  if (!ic) blit(DOG_FRAMES[save_.breed][SZ_PUP][dogcycle::rest(ms_)], cx - 12, cy - 9);
  else if (icon == 7) blitTint(*ic, cx - ic->w / 2, cy - ic->h / 2, C_DKBROWN);
  else blit(*ic, cx - ic->w / 2, cy - ic->h / 2);
}
// The close-up shelf under the cover (books::shelfview): the chosen book raised and outlined, a white dot over each
// unread one, a cream band near each top (two for a chapter book), and the plank lit where the shown stretch sits.
void Game::drawBookShelf() {
  const books::Lang lg = L(lang_);
  const sv::Window w = sv::window(lg, shelf_, nShelf_, bookSel_);
  rect(sv::X0 - 2, sv::TOP, sv::W + 4, sv::BASE - sv::TOP + 3, C_DKBROWN);
  for (int i = w.lo, x = w.x; i <= w.hi; i++) {
    const Book& k = books::at(lg, shelf_[i]); const bool sel = i == bookSel_;
    const int sw = sv::width(k) + (sel ? sv::SEL_GROW : 0), h = sv::height(k) + (sel ? sv::SEL_GROW : 0), top = sv::BASE - h;
    if (sel) rect(x - 1, top - 1, sw + 2, h + 1, C_YELLOW);
    rect(x, top, sw, h, sv::color(lg, shelf_, w.lo, i));
    hline(x, top + 2, sw, C_CREAM); if (k.part) hline(x, top + 4, sw, C_CREAM);
    rect(x + sw - 1, top, 1, h, C_DKBROWN);   // its shadow side
    if (!books::read(save_, lg, shelf_[i])) pixel(x + sw / 2, top - (sel ? 3 : 2), C_WHITE);
    x += sw + 1;
  }
  rect(sv::X0, sv::BASE, sv::W, 2, C_WOOD);   // the plank is the whole shelf's map: lit where these books stand
  const int a = sv::X0 + sv::W * w.lo / nShelf_, b = sv::X0 + sv::W * (w.hi + 1) / nShelf_;
  rect(a, sv::BASE, b - a, 2, C_YELLOW);
}
void Game::drawBooks() {
  clear(C_DKWOOD);
  for (int y = 0; y < 160; y += 16) hline(0, y, 160, C_DKBROWN);
  const Book& bk = curBook();
  drawCover(56, 33, 48, 54, bk);
  const bool done = books::read(save_, L(lang_), shelf_[bookSel_]);
  if (!done) { blit(SPR_SPARKLE, 108, 30 + (int)((ms_ / 400) % 2)); textCentered(122, 40, "NEW!", C_YELLOW); }
  else blitTint(SPR_CHECK, 96, 78, C_GREEN);
  // The title's plate, one line: an English title cut with ".." to fit; a Ukrainian one is Andika, over the frame
  // (drawBookText, held to one line by test_pets_books).
  rect(12, 89, 136, 11, C_DKBROWN);
  if (lang_ == books::EN) {
    char t[44]; snprintf(t, sizeof t, "%s", bk.title);
    for (int n = (int)strlen(t); n > 2 && textWidth(t) > 130;) { t[--n] = 0; t[n - 2] = t[n - 1] = '.'; }
    textCentered(80, 91, t, C_WHITE);
  }
  drawPaws(38, 79, books::paws(bk.level, shelfLevel_));
  drawBookShelf();
  drawArrows(in_, 60);
  ui::button(in_, {READ_BTN, done ? "Read again" : "Read to me!", nullptr, C_GREEN});
  char b[32];   // a chapter book (one title for its parts) says which part here
  if (bk.part) snprintf(b, sizeof b, "Part %d, %d of %d", bk.part, bookSel_ + 1, nShelf_);
  else snprintf(b, sizeof b, "%s %d of %d", lang_ == books::EN ? "English" : "Ukrainian", bookSel_ + 1, nShelf_);
  textCentered(80, 24, b, C_CREAM);
  drawBackButton();
}
// The reader's layout (logical px), the same for a tap and a draw. English is the 8x8 font; Ukrainian Andika, whose
// title is one line (the gate's) and whose 24 px lines are 29 physical px.
int Game::bookTitleLines(const Book& bk) const {
  if (lang_ == books::UK) return 1;
  char tl[2][40]; return wrap(bk.title, 108, tl, 2);
}
int Game::bookAnswerTop(const Book& bk) const {
  const int qTop = bookTitleLines(bk) == 2 ? 46 : 36;
  if (lang_ == books::UK) {
    const int qn = books::ukbox::lines(ukfont::FONT24, bk.question, books::ukbox::QUESTION_W);
    return qTop + (qn * ukfont::FONT24.lineHeight + 2) / 3 + 4;
  }
  char ql[3][40]; return qTop + wrap(bk.question, 116, ql, 3) * 9 + 4;
}
// No answer sits on the arrow's spot (ARROW_SPOT): the answers move up 2 px if that clears it, or else narrow to end
// left of it (x 26..108). A book whose answers do not fit that narrow keeps them wide and swallows the question's first
// tap on the spot instead (arrowGuard_); spotRunOn swallows the rest of the run.
static const int ANSWER_W = 108, NARROW_W = 83;
static bool overlaps(const ui::Box& a, const ui::Box& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }
static bool fitsNarrow(bool uk, const char* s) {   // two lines in the narrow box's text width (the box less 3 px a side)
  if (uk) return books::ukbox::lines(ukfont::FONT24, s, (NARROW_W - 6) * 3) <= 2;
  char l[3][40]; const int n = wrap(s, NARROW_W - 6, l, 3);
  for (int i = 0; i < n; i++) if (textWidth(l[i]) > NARROW_W - 6) return false;
  return n <= 2;
}
ui::Box Game::bookAnswerBox(const Book& bk, int i) const {
  const int na = books::answers(bk), top = bookAnswerTop(bk), over = top + (na - 1) * ANSWER_STEP + 22 - ARROW_SPOT.y;   // only the last can reach it
  const int ay = top - (over > 0 && over <= 2 ? over : 0);   // a brush: lifted clear, closer to the question
  bool narrow = overlaps({26, ay + (na - 1) * ANSWER_STEP, ANSWER_W, 22}, ARROW_SPOT);
  for (int k = 0; narrow && k < na; k++) narrow = fitsNarrow(lang_ == books::UK, bk.answers[k]);
  return {26, ay + i * ANSWER_STEP, narrow ? NARROW_W : ANSWER_W, 22};
}
bool Game::answersOnArrow(const Book& bk) const { return overlaps(bookAnswerBox(bk, books::answers(bk) - 1), ARROW_SPOT); }
void Game::askQuestion() {   // the book's question opens
  bookAskMs_ = ms_; arrowGuard_ = answersOnArrow(curBook());
  for (auto& p : parts_) p.life = 0;   // no hearts here: the question has no dog
}
bool Game::questionClearsArrow(bool* swallows) const {
  const Book& bk = curBook();
  for (int i = 0; i < books::answers(bk); i++) {
    const ui::Box b = bookAnswerBox(bk, i);
    if (b.w < 24 || b.h < 22 || !inCircle(b.x, b.y) || !inCircle(b.x + b.w - 1, b.y) || !inCircle(b.x, b.y + b.h - 1) ||
        !inCircle(b.x + b.w - 1, b.y + b.h - 1)) return false;
  }
  *swallows = answersOnArrow(bk);
  return !*swallows || arrowGuard_;
}
// A picture ignores a forward tap for its first 600 ms, so a double tap's second tap never skips it unseen; the
// question ignores a press begun in its first second, so it is never answered blind (and keeps the arrow's spot clear,
// above).
static const uint32_t SETTLE_MS = 600, QUESTION_SETTLE_MS = 1000;
// The picture's frame on the reader (drawPicture): a poke at the picture is not a page turn.
static bool inPicture(const Input& in, int top) { return in.x >= 29 && in.x < 131 && in.y >= top + 2 && in.y < top + 72; }
void Game::updateRead() {
  const Book& bk = curBook();
  const int npages = books::pages(bk);
  if (backButton()) { go(SC_BOOKS); return; }
  const bool runOn = spotRunOn();
  if (page_ < npages) {
    if (!in_.tap || in_.y <= 26) return;
    if (picView_ && inPicture(in_, bookTitleLines(bk) == 2 ? 48 : 38)) { spawn(in_.x, in_.y, 0, 2); pokeMs_ = ms_; return; }   // and the arrow nods
    turnPage(in_.x >= 80 ? 1 : -1);   // the left half turns back
    return;
  }
  // question page
  if (answerPick_ >= 0) { if (ms_ >= answerUntil_) bookDone(answerPick_ == bk.correct); return; }
  if ((int32_t)(pressMs_ - bookAskMs_) < (int32_t)QUESTION_SETTLE_MS) return;
  if (runOn || (arrowGuard_ && onSpot(in_))) { arrowGuard_ = false; return; }   // swallowed: never an answer
  for (int i = 0; i < books::answers(bk); i++) {
    const ui::Box b = bookAnswerBox(bk, i);
    if (!in_.tapIn(b.x, b.y, b.w, b.h)) continue;
    answerPick_ = i; answerUntil_ = ms_ + ANSWER_PAUSE_MS;
    if (i == bk.correct) spawn(b.x + b.w / 2, b.y + 11, 1, 8);
  }
}
// A picture is a page of its own after the text page it shows (books::pictureAfter): it turns at once both ways, and
// its time is kept apart (picMs_) so it never makes the kid look like a slower reader.
void Game::turnPage(int dir) {
  const Book& bk = curBook(); const int npages = books::pages(bk);
  if (picView_) {
    if (dir > 0 && ms_ - picAtMs_ < SETTLE_MS) return;   // a double tap's second tap does not skip the picture
    picView_ = false; picMs_ += ms_ - picAtMs_;
  } else if (dir > 0) {
    if (pageWaits()) { pokeMs_ = ms_; return; }   // the grey arrow nods: still reading
    if (readTo_ < page_ + 1) readTo_ = page_ + 1;
    if (books::pictureAfter(L(lang_), bk, page_ + 1)) { picView_ = true; picAtMs_ = ms_; return; }
  } else {
    if (page_ == 0) return;
    if (!pageWaits() && readTo_ < page_ + 1) readTo_ = page_ + 1;   // read to its end: coming back to it costs no wait
    page_--;
    if (books::pictureAfter(L(lang_), bk, page_ + 1)) { picView_ = true; picAtMs_ = ms_; return; }
    pageAtMs_ = ms_; return;
  }
  if (dir > 0) page_++;
  pageAtMs_ = ms_;
  if (page_ == npages) askQuestion();
}
// The question answered: the book is read. Its first read is one answer to the engine, unless it was paged through
// faster than this kid reads with care (books::skimmed at books::skimMs): then it is read all the same, and rates and
// pays nothing. A counted first read answered right teaches the kid's pace (books::learnPace).
void Game::bookDone(bool right) {
  const Book& bk = curBook(); const int i = shelf_[bookSel_];
  const bool first = !books::read(save_, L(lang_), i);
  // secs counts the pictures' time too (a kid stuck on one shows there); the pace and the skim check do not
  const uint32_t allMs = bookAskMs_ - bookOpenMs_, pagesMs = allMs - picMs_, tookMs = answerUntil_ - ANSWER_PAUSE_MS - bookOpenMs_;
  const bool counted = first && !books::skimmed(bk, pagesMs, books::skimMs(save_, L(lang_)));
  if (counted && right) books::learnPace(save_, L(lang_), bk, pagesMs);
  const int paws = books::paws(bk.level, shelfLevel_);
  books::markRead(save_, L(lang_), i);
  pet::bookFinished(save_, now_, first, right);
  roundStars_ = 0;
  if (counted) {
    pay_ = skills::start(*book_, now_);
    skills::answer(*book_, pay_, books::item(L(lang_), i), right, tookMs);
    payRound();
    if (lang_ == books::EN) save_.readLevel = readLevelNow();   // Little reads follow the same rating
  }
  using telemetry::P;
  telemetry::emit(svc_, "book_finished", {P("lang", lang_ == books::EN ? "en" : "uk"), P("level", (long)bk.level),
                                          P("paws", (long)paws), P("pages", (long)books::pages(bk)), P("secs", (long)(allMs / 1000)),
                                          P("right", (long)right), P("first", (long)first), P("counted", (long)counted),
                                          P("pace", (long)books::carefulMs(save_, L(lang_))),
                                          P("rating", (long)skills::get(*book_, books::skill(L(lang_))).theta)});
  markDirty();
  char b[48];
  if (right && roundStars_) snprintf(b, sizeof b, "%s loved that story! +%d stars", save_.petName, roundStars_);
  else if (right) snprintf(b, sizeof b, "%s loved that story!", save_.petName);
  else if (lang_ == books::EN) snprintf(b, sizeof b, "It was: %s", bk.answers[bk.correct]);
  else snprintf(b, sizeof b, "%s loved it anyway!", save_.petName);   // a Ukrainian answer in UTF-8 can outgrow the card's 48 bytes
  refreshShelf();   // back to the shelf, still on the book just read
  for (int k = 0; k < nShelf_; k++) if (shelf_[k] == i) bookSel_ = k;
  celebrate("The End!", b, right ? (roundStars_ ? 2 : 0) : 3, SC_BOOKS);
  nextPart_ = books::nextPart(L(lang_), i) >= 0;
}
void Game::drawRead() {
  const Book& bk = curBook();
  const int npages = books::pages(bk), tn = bookTitleLines(bk), top = tn == 2 ? 48 : 38;
  clear(C_CREAM);
  if (lang_ == books::EN) {   // Ukrainian: no ruling, its lines are Andika's (drawBookText)
    char tl[2][40]; wrap(bk.title, 108, tl, 2);
    for (int y = top + 2; y < 160; y += 10) if (!picView_ || y > 122) hline(24, y, 112, C_PEACH);  // ruled paper, none under a picture
    for (int i = 0; i < tn; i++) textCentered(80, 24 + i * 9, tl[i], C_PLUM);   // both lines under the back button
  }
  hline(30, top - 5, 100, C_PLUM);
  if (page_ < npages) drawReadPage(top, npages); else drawReadQuestion(tn == 2 ? 46 : 36);
  drawBackButton();
}
void Game::drawReadPage(int top, int npages) {
  if (picView_) drawPicture(top);
  else if (lang_ == books::EN) {
    char lines[8][40]; int nl = wrap(curBook().pages[page_], 122, lines, top == 48 ? 7 : 8);
    for (int i = 0; i < nl; i++) text(19, top + i * 10, lines[i], C_DKBROWN);
  }
  drawReadMarks(npages);
  const uint32_t since = ms_ - pokeMs_;   // after a tap the page did not turn for: this way on (or wait), four nods
  const int nod = pokeMs_ && since < 800 ? (int)(since / 100 % 2) * 6 : 0;
  blitTint(SPR_ARROW, 118 + nod, 124, pageWaits() ? (uint8_t)C_LTGRAY : (uint8_t)C_ORANGE);   // grey: still reading
  if (page_ > 0 || picView_) blitTint(SPR_ARROW, 36, 124, C_ORANGE, true);
  // listening dog
  int pose = (ms_ / 700) % 5 == 0 ? P_LISTEN : P_SIT;
  drawDog(58, 152, pose, false);
  if ((ms_ / 5000) % 3 == 1) blit(SPR_HEART, 76, 136);
}
// The picture after page_, framed on a white mat (96x64 under the title; generated/pictures.h, inflated once a page).
void Game::drawPicture(int top) {
  const pictures::Picture* p = books::pictureAfter(L(lang_), curBook(), page_ + 1);
  const uint8_t* px = p ? pictureKept.get({p->data, p->size, pictures::W * pictures::H}) : nullptr;
  const int x = 32, y = top + 5;
  rect(x - 1, y - 1, pictures::W + 6, pictures::H + 6, C_PEACH);   // its shadow
  rect(x - 3, y - 3, pictures::W + 6, pictures::H + 6, C_DKBROWN);
  rect(x - 2, y - 2, pictures::W + 4, pictures::H + 4, C_WHITE);
  if (px) blit(Sprite{pictures::W, pictures::H, px}, x, y);
}
// The row of marks under a page: a dot a text page, a little framed picture for each picture page, the heart for the
// question; the one open is plum. Long books squeeze the row to stay between the arrows (11 pages, 5 pictures).
namespace {
enum Mark : uint8_t { MARK_PAGE, MARK_PIC, MARK_HEART };
int markWidth(Mark k, bool on, bool small) { return k == MARK_HEART ? 7 : k == MARK_PIC || on ? 5 : small ? 2 : 3; }
// The row's width at a gap and dot size: the gap goes 2 -> 1, then the dots get small, until it fits 72 px.
int fitMarks(const Mark* kind, const uint8_t* on, int n, int* gap, bool* small) {
  for (;;) {
    int total = *gap * (n - 1);
    for (int i = 0; i < n; i++) total += markWidth(kind[i], on[i], *small);
    if (total <= 72 || *small) return total;
    if (*gap > 1) *gap = 1; else *small = true;
  }
}
void drawMark(Mark k, bool on, bool small, int x) {
  if (k == MARK_HEART) blit(SPR_HEART, x, 127);
  else if (k == MARK_PIC) { rect(x, 128, 5, 5, on ? C_PLUM : C_GOLD); rect(x + 1, 129, 3, 2, C_SKY); rect(x + 1, 131, 3, 1, C_LEAF); }
  else if (on) { rect(x, 128, 5, 5, C_PLUM); pixel(x, 128, C_CREAM); pixel(x + 4, 128, C_CREAM); pixel(x, 132, C_CREAM); pixel(x + 4, 132, C_CREAM); }
  else rect(x, small ? 130 : 129, markWidth(k, on, small), small ? 2 : 3, C_LTGRAY);
}
}  // namespace
void Game::drawReadMarks(int npages) {
  const Book& bk = curBook();
  Mark kind[24]; uint8_t on[24]; int n = 0;
  for (int p = 0; p < npages; p++) {
    kind[n] = MARK_PAGE; on[n++] = !picView_ && p == page_;
    if (books::pictureAfter(L(lang_), bk, p + 1)) { kind[n] = MARK_PIC; on[n++] = picView_ && p == page_; }
  }
  kind[n] = MARK_HEART; on[n++] = 0;
  int gap = 2; bool small = false;
  const int total = fitMarks(kind, on, n, &gap, &small);
  for (int i = 0, x = 80 - total / 2; i < n; x += markWidth(kind[i], on[i], small) + gap, i++) drawMark(kind[i], on[i], small, x);
}
void Game::drawReadQuestion(int qTop) {
  const Book& bk = curBook();
  if (lang_ == books::EN) {
    char lines[3][40]; int nl = wrap(bk.question, 116, lines, 3);
    for (int i = 0; i < nl; i++) textCentered(80, qTop + i * 9, lines[i], C_DKBROWN);
  }
  for (int i = 0; i < books::answers(bk); i++) {
    const ui::Box b = bookAnswerBox(bk, i);
    uint8_t col = answerPick_ < 0 ? C_BLUE : i == bk.correct ? C_GREEN : i == answerPick_ ? C_RED : C_LTGRAY;
    bool pr = ui::pressing(in_, b);
    int by = b.y + (pr ? 1 : 0);
    ui::drawButton({b, nullptr, nullptr, col}, pr);
    if (lang_ == books::UK) continue;
    char al[2][40]; int an = wrap(bk.answers[i], b.w - 6, al, 2);
    for (int k = 0; k < an; k++) textCentered(b.x + b.w / 2, by + (an == 2 ? 3 + k * 9 : 7), al[k], inkOn(col));
  }
  if (answerPick_ >= 0) drawDog(64, 158, answerPick_ == bk.correct ? P_JUMP : P_SAD, false);
}

// ---------------------------------------------------------------- tricks
void Game::updateTricks() {
  if (backButton()) { go(SC_HOME); return; }
  for (int i = 0; i < NUM_TRICKS; i++) {
    int x = i % 2 ? 82 : 20, y = 34 + (i / 2) * 24;
    if (!in_.tapIn(x, y, 60, 22)) continue;
    if (pet::trickLearned(save_, i)) { go(SC_HOME); startTrickShow(i); }
    else if (!pet::trickAvailable(save_, i)) { char b[32]; snprintf(b, sizeof b, "Needs %d hearts", pet::TRICK_UNLOCK_HEARTS[i]); toast(b); }
    else if (save_.asleep) { toast("Shh... sleeping"); }
    else if (pet::trickLessonToday(save_, now_, i)) { toast("More practice tomorrow!"); }
    else { trickSel_ = i; startTrain(); }
  }
}
void Game::drawTricks() {
  drawRoom();
  ui::panel({18, 28, 124, 112}, C_CREAM, C_DKBROWN);
  for (int i = 0; i < NUM_TRICKS; i++) {
    int x = i % 2 ? 82 : 20, y = 34 + (i / 2) * 24;
    bool learned = pet::trickLearned(save_, i), avail = pet::trickAvailable(save_, i);
    uint8_t col = learned ? C_GREEN : avail ? C_BLUE : C_DKGRAY, ink = inkOn(col);
    bool pr = ui::pressing(in_, {x, y, 60, 22});
    int dy = pr ? 1 : 0;
    ui::drawButton({{x, y, 60, 22}, nullptr, nullptr, col}, pr);
    char nl[2][40]; int nn = wrap(TRICK_NAMES[i], 36, nl, 2);   // "Roll Over" and "Play Dead" take two lines
    for (int k = 0; k < nn; k++) text(x + 3, y + 2 + k * 9 + dy, nl[k], ink);
    if (learned) blitTint(SPR_CHECK, x + 49, y + 12 + dy, ink);
    else if (!avail) { blit(SPR_HEART, x + 42, y + 12 + dy); char b[4]; snprintf(b, sizeof b, "%d", pet::TRICK_UNLOCK_HEARTS[i]); text(x + 51, y + 12 + dy, b, ink); }
    else { for (int k = 0; k < 3; k++) rect(x + 44 + k * 5, y + 13 + dy, 4, 4, k < save_.trickProgress[i] ? C_YELLOW : C_NAVY); }
  }
  textCentered(80, 131, "tap to learn", C_DKBROWN);
  drawBackButton();
}

// ---------------------------------------------------------------- training (simon says on the dog)
static const int ZONE_N = 3;  // 0 head, 1 belly, 2 tail
void Game::trainZones(int zx[3], int zy[3], int& scale, int& dx, int& dy) const {
  scale = dogSize() == SZ_PUP ? 3 : 2;
  const PackedSprite& s = dogFrame(P_SIT); const DogParts& dp = DOG_PARTS[save_.breed][dogSize()][P_SIT];
  dx = 80 - s.w * scale / 2; dy = 118;
  int top = dy - s.h * scale;
  zx[0] = dx + dp.headX * scale; zy[0] = top + (dp.headY - dp.headR / 2) * scale;   // top of the head
  zx[1] = dx + dp.bodyX * scale; zy[1] = top + (dp.bodyY + dp.bodyRY * 2 / 3) * scale;  // low belly
  zx[2] = dx + dp.tailX * scale; zy[2] = top + dp.tailY * scale;                      // tail tip
}
int Game::trainHitZone(int x, int y) const {
  int zx[3], zy[3], sc, dx, dy; trainZones(zx, zy, sc, dx, dy);
  int best = -1, bestD = 22 * 22;  // nearest anchor wins; anything farther than 22px is not a zone tap
  for (int z = 0; z < ZONE_N; z++) { int d = (x - zx[z]) * (x - zx[z]) + (y - zy[z]) * (y - zy[z]); if (d < bestD) { bestD = d; best = z; } }
  return best;
}
void Game::startTrain() {
  seqLen_ = 2; trainRound_ = 0; trainPhase_ = 0; seqInput_ = 0; seqShow_ = -1; go(SC_TRAIN);
}
void Game::updateTrain() {
  int zx[ZONE_N], zy[ZONE_N], scale, DX, DY; trainZones(zx, zy, scale, DX, DY);
  if (backButton()) { go(SC_TRICKS); return; }
  switch (trainPhase_) {
    case 0:  // intro: tap anywhere to start
      if (in_.tap && ms_ - screenMs_ > 400) {
        for (int i = 0; i < 6; i++) seq_[i] = (uint8_t)(pet::rnd(save_) % ZONE_N);
        for (int i = 1; i < 6; i++) if (seq_[i] == seq_[i - 1]) seq_[i] = (uint8_t)((seq_[i] + 1) % ZONE_N);
        trainPhase_ = 1; seqShow_ = -1; seqStepMs_ = ms_ + 500;
      }
      break;
    case 1:  // showing
      if (ms_ >= seqStepMs_) {
        seqShow_++;
        if (seqShow_ >= seqLen_) { trainPhase_ = 2; seqInput_ = 0; seqShow_ = -1; screenMs_ = ms_; }   // the kid's turn starts
        else { seqStepMs_ = ms_ + 700; }
      }
      break;
    case 2:  // player input
      for (int z = 0; z < ZONE_N; z++) UiAudit::add(zx[z] - 12, zy[z] - 12, 24, 24);   // anchors; taps resolve to the nearest one
      if (in_.tap && pressedAfter(0)) {   // a finger held across the demo is no answer
        int hitZone = trainHitZone(in_.x, in_.y);
        if (hitZone < 0) break;
        if (seqInput_ > 0 && hitZone == seq_[seqInput_ - 1] && ms_ - seqStepMs_ < 350) break;  // double tap on the same spot
        if (hitZone == seq_[seqInput_]) {
          spawn(zx[hitZone], zy[hitZone], 0, 2); seqInput_++; seqStepMs_ = ms_;
          if (seqInput_ >= seqLen_) { trainPhase_ = 3; seqStepMs_ = ms_ + 1200; spawn(80, 60, 1, 8); }
        } else { trainPhase_ = 4; seqStepMs_ = ms_ + 1400; }
      }
      break;
    case 3:  // round passed
      if (ms_ >= seqStepMs_) {
        trainRound_++;
        if (trainRound_ >= 3) {
          pet::trickLessonPassed(save_, now_, trickSel_); markDirty(); trainPhase_ = 5;
          char t[24], b[48];
          if (pet::trickLearned(save_, trickSel_)) { snprintf(t, sizeof t, "%s learned", save_.petName); snprintf(b, sizeof b, "%s! Tap the tricks button to see it.", TRICK_NAMES[trickSel_]); celebrate(t, b, 0, SC_HOME); go(SC_CELEBRATE); startTrickShow(trickSel_); }
          else { snprintf(t, sizeof t, "Lesson %d of 3", save_.trickProgress[trickSel_]); snprintf(b, sizeof b, "Practice %s again tomorrow!", TRICK_NAMES[trickSel_]); celebrate(t, b, 2, SC_HOME); }
        } else { seqLen_++; trainPhase_ = 1; seqShow_ = -1; seqStepMs_ = ms_ + 600; }
      }
      break;
    case 4:  // wrong: show again
      if (ms_ >= seqStepMs_) { trainPhase_ = 1; seqShow_ = -1; seqStepMs_ = ms_ + 500; }
      break;
  }
}
void Game::drawTrain() {
  int zx[ZONE_N], zy[ZONE_N], scale, DX, DY; trainZones(zx, zy, scale, DX, DY);
  static const char* ZONE_NAMES[ZONE_N] = {"head", "tummy", "tail"};
  clear(C_MINT);
  rect(0, DY - 2, 160, 42, C_LEAF); rect(0, DY - 2, 160, 2, C_DKGREEN);
  char b[40]; snprintf(b, sizeof b, "Learn: %s", TRICK_NAMES[trickSel_]); textCentered(80, 24, b, C_DKBROWN);
  snprintf(b, sizeof b, "round %d of 3", trainRound_ + 1); textCentered(80, 34, b, C_DKGRAY);
  int pose = trainPhase_ == 4 ? P_SAD : trainPhase_ == 3 || trainPhase_ == 5 ? P_JUMP : P_SIT;
  if (pose == P_SAD || pose == P_JUMP) { const PackedSprite& s = dogFrame(pose); blitScaled(s, DX, DY - s.h * scale, scale); }
  else drawDog(DX, DY, P_SIT, false, scale);
  int activeZone = -1;
  if (trainPhase_ == 1 && seqShow_ >= 0 && ms_ < seqStepMs_ - 200) activeZone = seq_[seqShow_];
  for (int z = 0; z < ZONE_N; z++) {
    uint8_t col = z == activeZone ? C_YELLOW : C_WHITE;
    if (trainPhase_ == 2 || z == activeZone) { ring(zx[z], zy[z], 10 + (z == activeZone ? (int)((ms_ / 100) % 3) : 0), col); ring(zx[z], zy[z], 9, z == activeZone ? C_ORANGE : C_DKBROWN); }
    if (z == activeZone) { blit(SPR_SPARKLE, zx[z] - 2, zy[z] - 18); textCentered(zx[z], zy[z] + 16, ZONE_NAMES[z], C_NAVY); }
  }
  switch (trainPhase_) {
    case 0: textCentered(80, 46, "Watch me glow,", C_NAVY); textCentered(80, 56, "then tap the spots!", C_NAVY); if ((ms_ / 500) % 2) textCentered(80, 138, "tap to start", C_NAVY); break;
    case 1: textCentered(80, 46, "Watch...", C_NAVY); break;
    case 2: snprintf(b, sizeof b, "Your turn! %d of %d", seqInput_, seqLen_); textCentered(80, 46, b, C_NAVY); break;
    case 3: textCentered(80, 46, "Good dog!", C_DKBROWN); break;
    case 4: textCentered(80, 46, "Oops! Watch again.", C_PLUM); break;
  }
  drawBackButton();
}

// ---------------------------------------------------------------- bath
void Game::startBath() {
  const int scale = 2; const PackedSprite& s = dogFrame(P_IDLE0); const DogParts& dp = DOG_PARTS[save_.breed][dogSize()][P_IDLE0];
  int DX = 80 - s.w, top = 120 - s.h * scale;
  spotsLeft_ = 6;
  static const int8_t SPREAD[6][2] = {{-6, -3}, {0, -5}, {6, -2}, {-3, 4}, {4, 5}, {0, 0}};  // tenths of the body radii
  for (int i = 0; i < 6; i++) {
    int ox = dp.bodyX + dp.bodyRX * SPREAD[i][0] / 10, oy = dp.bodyY + dp.bodyRY * SPREAD[i][1] / 10;
    if (i == 5) { ox = dp.headX; oy = dp.headY + 2; }
    spots_[i].x = (int8_t)(DX + ox * scale - 3); spots_[i].y = (int8_t)(top + oy * scale - 2); spots_[i].on = true;
  }
  bathDoneMs_ = 0; go(SC_BATH);
}
void Game::updateBath() {
  if (bathDoneMs_) { if (ms_ >= bathDoneMs_ || backButton()) { pet::bathe(save_, now_); markDirty(); go(SC_HOME); toast("Squeaky clean!"); dogAct_ = 3; dogActUntil_ = ms_ + 1200; } return; }
  if (backButton()) { go(SC_HOME); return; }
  if (in_.down) {
    if ((ms_ / 33) % 3 == 0) spawn(in_.x, in_.y, 3, 1);
    for (auto& sp : spots_) if (sp.on) {
      int dx = in_.x - sp.x - 3, dy = in_.y - sp.y - 2;
      if (dx * dx + dy * dy <= 15 * 15 && (in_.x != in_.px || in_.y != in_.py)) { sp.on = false; spotsLeft_--; spawn(sp.x + 3, sp.y + 2, 3, 4); }
    }
    if (spotsLeft_ <= 0) { bathDoneMs_ = ms_ + 1800; spawn(80, 80, 2, 14); }
  }
}
void Game::drawBath() {
  const int scale = 2; const PackedSprite& s = dogFrame(P_IDLE0);
  int DX = 80 - s.w;
  clear(C_SKY);
  rect(0, 120, 160, 40, C_WATER); for (int x = 0; x < 160; x += 10) hline(x + (ms_ / 150) % 10, 122, 5, C_WHITE);
  // tub rim
  rect(20, 112, 120, 10, C_WHITE); rect(24, 122, 112, 30, C_LTGRAY); frame(20, 112, 120, 10, C_DKGRAY);
  if (bathDoneMs_) { blitScaled(s, DX, 120 - s.h * scale, scale, (ms_ / 120) % 2); }
  else {
    bool saved = save_.dirty; save_.dirty = 0; drawDog(DX, 120, spotsLeft_ ? P_IDLE0 : P_JUMP, false, scale); save_.dirty = (uint8_t)saved;
    for (auto& sp : spots_) if (sp.on) blit(SPR_MUD, sp.x, sp.y);
  }
  textCentered(80, 34, bathDoneMs_ ? "Shake shake shake!" : "Rub the mud away!", C_NAVY);
  if (!bathDoneMs_) { char b[24]; snprintf(b, sizeof b, "%d spots left", spotsLeft_); textCentered(80, 46, b, C_DKGRAY); }
  drawBackButton();
}

// ---------------------------------------------------------------- stats / stickers / hats
// "Stickers" (54 px) gets 5 px either side; the row's bottom corners (24,134) and (136,134) are 78 px from the middle.
static const ui::Box STICKERS_BTN = {24, 112, 64, 22}, SHOP_BTN = {92, 112, 44, 22};
static const ui::Box FARM_BTN = {40, 66, 80, 22};   // an old dog's page swaps its stat pips (home shows them too) for this
void Game::updateStats() {
  if (backButton()) { go(SC_HOME); return; }
  if (tapBox(in_, STICKERS_BTN)) { go(SC_STICKERS); }
  if (tapBox(in_, SHOP_BTN)) go(SC_SHOP);
  if (pet::canRetire(save_, now_) && ui::clicked(in_, FARM_BTN)) go(SC_CONFIRM_FARM);
}
void Game::drawStats() {
  clear(C_WALL);
  ui::panel({16, 22, 128, 88}, C_CREAM, C_DKBROWN);
  textCentered(80, 26, save_.petName, C_PLUM, 2);
  char b[48];
  static const char* STAGE_NAMES[3] = {"Puppy", "Dog", "Grown dog"};
  snprintf(b, sizeof b, "%s - day %d", STAGE_NAMES[save_.stage], pet::ageDays(save_, now_) + 1); textCentered(80, 46, b, C_DKBROWN);
  drawHearts(80, 56, pet::hearts(save_));
  if (pet::canRetire(save_, now_)) ui::button(in_, {FARM_BTN, "To the farm", nullptr, C_SKY});   // calm: not a call to action
  else {
    drawStatPips(22, 68, save_.food, SPR_BONE, C_ORANGE); text(54, 67, "food", C_DKGRAY);
    drawStatPips(86, 68, save_.fun, SPR_BALL, C_RED); text(116, 67, "fun", C_DKGRAY);
    drawStatPips(22, 80, save_.energy, SPR_MOON, C_BLUE); text(52, 79, "sleep", C_DKGRAY);
    drawStatPips(86, 80, save_.clean, SPR_BUBBLE, C_WATER); text(114, 79, "clean", C_DKGRAY);
  }
  int nt = pet::learnedTrickCount(save_);
  snprintf(b, sizeof b, "%d book%s, %d trick%s", save_.booksRead, save_.booksRead == 1 ? "" : "s", nt, nt == 1 ? "" : "s"); textCentered(80, 91, b, C_NAVY);
  snprintf(b, sizeof b, "%d day streak", save_.streak); textCentered(80, 100, b, C_NAVY);
  if (save_.streak >= 3) blit(SPR_STAR, 80 + textWidth(b) / 2 + 4, 99);
  ui::button(in_, {STICKERS_BTN, "Stickers", nullptr, C_PINK});
  ui::button(in_, {SHOP_BTN, "Shop", nullptr, C_PLUM});
  snprintf(b, sizeof b, "%s, age %d", save_.kidName, save_.kidAge); textCentered(80, 136, b, C_DKGRAY);
  drawBackButton();
}
void Game::updateStickers() {
  if (backButton()) { go(SC_STATS); return; }
  for (int i = 0; i < 16; i++) { int x = 32 + (i % 4) * 26, y = 30 + (i / 4) * 26; if (in_.tapIn(x, y, 24, 24)) { toast((save_.stickersMask & (1u << i)) ? STICKER_NAMES[i] : "???"); } }
}
void Game::drawStickers() {
  clear(C_WALL);
  static const PackedSprite* ICONS[16] = {&SPR_BOWL, &SPR_BOOK, &SPR_BOOK, &SPR_BOOK, &SPR_BONE, &SPR_STAR, &SPR_SUN, &SPR_SUN,
                                    &SPR_PAW, &SPR_TROPHY, &SPR_BUBBLE, &SPR_HEART, &SPR_SUN, &SPR_CAKE, &SPR_TROPHY, &SPR_HAT_PARTY};
  int n = 0;
  for (int i = 0; i < 16; i++) {
    int x = 32 + (i % 4) * 26, y = 30 + (i / 4) * 26; bool got = save_.stickersMask & (1u << i); if (got) n++;
    roundRect(x, y, 24, 24, got ? C_WHITE : C_LTGRAY); frame(x, y, 24, 24, got ? C_GOLD : C_DKGRAY);
    if (got) { if (ICONS[i] == &SPR_PAW) blitTint(*ICONS[i], x + 8, y + 8, C_PLUM); else blit(*ICONS[i], x + 12 - ICONS[i]->w / 2, y + 12 - ICONS[i]->h / 2); }
    else textCentered(x + 12, y + 8, "?", C_DKGRAY);
  }
  char b[24]; snprintf(b, sizeof b, "%d / 16", n); textCentered(80, 138, b, C_DKBROWN);
  drawBackButton();
}
// ---------------------------------------------------------------- the Shop: stars buy hats and collars
// Stats > Shop opens a hub with one tile a shelf; a shelf (Hats, Collars) flips its things with the arrows while the
// dog tries each one on. Wearing what you own is a tap. Buying is a BUY_HOLD_MS hold that fills the button (the farm's
// Yes pattern, shorter: a sibling's tap buys nothing); letting go early wiggles "Hold to buy". A tap on a Buy the kid
// can't afford opens the "N more" panel instead. Stars are the kid's one wallet (os/api/stars.h, earned by
// os/api/skills.h across every game), read and spent only through stars:: on wallet_. Prices go through shopPrice (content.h PRICE_PCT).
static const ui::Box SHOP_HATS = {22, 58, 56, 40}, SHOP_COLLARS = {82, 58, 56, 40};
static const ui::Box WEAR_BTN = {40, 122, 80, 24};
static const uint32_t BUY_HOLD_MS = 1000;
static int ownedCount(uint32_t mask, int n) { int k = 1; for (int i = 1; i < n; i++) if (mask & (1u << i)) k++; return k; }   // item 0 is everyone's
void Game::updateShop() {
  if (backButton()) { go(SC_STATS); return; }
  if (tapBox(in_, SHOP_HATS)) { hatSel_ = save_.hat; go(SC_HATS); }
  else if (tapBox(in_, SHOP_COLLARS)) { collarSel_ = save_.collar; go(SC_COLLARS); }
}
static void shopTile(const Input& in, const ui::Button& t, int owned, int all) {
  ui::drawButton({t.box, nullptr, nullptr, t.col}, ui::pressing(in, t.box));
  textCentered(t.box.x + t.box.w / 2, t.box.y + t.box.h - 10, t.label, C_WHITE);
  char n[16]; snprintf(n, sizeof n, "%d/%d", owned, all); text(t.box.x + t.box.w - 3 - textWidth(n), t.box.y + 3, n, C_WHITE);
}
void Game::drawShop() {
  clear(C_WALL);
  textCentered(80, 24, "Shop", C_PLUM, 2);
  drawStarCount(42);
  shopTile(in_, {SHOP_HATS, "Hats", nullptr, C_PLUM}, ownedCount(save_.hatsMask, NUM_HATS), NUM_HATS);
  blitScaled(SPR_HATS[2], SHOP_HATS.x + 8, SHOP_HATS.y + 6, 2);
  shopTile(in_, {SHOP_COLLARS, "Collars", nullptr, C_NAVY}, ownedCount(save_.collarsOwned, NUM_COLLARS), NUM_COLLARS);
  const uint8_t keep = save_.hat; save_.hat = 0;   // the dog in the tile shows its collar, nothing on its head
  if (save_.hasDog) drawDog(SHOP_COLLARS.x + 4, SHOP_COLLARS.y + 29, P_SIT, false);
  save_.hat = keep;
  drawBackButton();
}

// Hats and Collars, one page: which shelf is screen_.
struct WearItem { const char* name; int price; bool owned, worn; int needs; };
static WearItem wearItem(const Save& s, bool collars, int i) {
  if (collars) return {COLLARS[i].name, shopPrice(COLLARS[i].price), !i || (s.collarsOwned & (1u << i)) != 0, s.collar == i, COLLARS[i].needs};
  return {HAT_NAMES[i], shopPrice(HAT_PRICES[i]), !i || (s.hatsMask & (1u << i)) != 0, s.hat == i, -1};
}
static bool lockedFor(const Save& s, const WearItem& it) { return !it.owned && it.needs >= 0 && !(s.stickersMask & (1u << it.needs)); }
static_assert(ST_BESTFRIENDS == 11 && ST_GROWN == 14, "COLLARS (content.h) names these stickers by number");
void Game::updateWear() {
  const bool collars = screen_ == SC_COLLARS;
  int& sel = collars ? collarSel_ : hatSel_;
  const int n = collars ? NUM_COLLARS : NUM_HATS;
  if (shortBy_) { if (in_.tap) shortBy_ = 0; return; }   // the "N more" panel: any tap closes it
  if (backButton()) { go(SC_SHOP); return; }
  if (const int d = arrowTap(in_, 80)) { sel = (sel + n + d) % n; buyHold_ = {}; bounceUntil_ = 0; }
  const WearItem it = wearItem(save_, collars, sel);
  if (it.owned) { if (tapBox(in_, WEAR_BTN)) wearIt(collars, sel); return; }
  if (lockedFor(save_, it)) { if (tapBox(in_, WEAR_BTN)) bounceUntil_ = ms_ + 500; return; }   // wiggles what it needs
  const uint32_t have = stars::balance(wallet_);
  if (have < (uint32_t)it.price) { if (tapBox(in_, WEAR_BTN)) shortBy_ = it.price - (int)have; return; }
  buyHold_.step(ui::pressing(in_, WEAR_BTN), ms_);
  if (buyHold_.progress(BUY_HOLD_MS) >= 1) buyIt(collars, sel, it.price, it.name);
  else if (ui::clicked(in_, WEAR_BTN)) bounceUntil_ = ms_ + 500;   // let go early
}
void Game::wearIt(bool collars, int sel) {
  if (collars) save_.collar = (uint8_t)sel; else save_.hat = (uint8_t)sel;
  markDirty(); toast("Looking good!");
}
void Game::buyIt(bool collars, int sel, int price, const char* name) {
  if (!stars::spend(wallet_, price)) return;
  telemetry::emit(svc_, "bought", {telemetry::P("game", this->name()), telemetry::P("item", name), telemetry::P("cost", (long)price)});
  if (collars) { save_.collarsOwned |= (uint8_t)(1u << sel); save_.collar = (uint8_t)sel; }
  else { pet::gotHat(save_, sel); save_.hat = (uint8_t)sel; }
  save_.lastBuyDay = (uint16_t)pet::dayIndex(now_); save_.lastBuyItem = (uint8_t)(collars ? 0x80 | sel : sel);   // for a later Give back
  markDirty();
  celebrate(collars ? "A new collar!" : "A new hat!", name, 3, screen_);
}
void Game::drawWear() {
  const bool collars = screen_ == SC_COLLARS;
  const int sel = collars ? collarSel_ : hatSel_;
  const WearItem it = wearItem(save_, collars, sel);
  clear(C_WALL);
  textCentered(80, 28, it.name, C_PLUM);
  const uint8_t keepHat = save_.hat, keepCollar = save_.collar;   // try it on: nothing changes until it's worn
  if (collars) { save_.collar = (uint8_t)sel; if (save_.hat == 4) save_.hat = 0; }   // the bandana would hide it
  else save_.hat = (uint8_t)sel;
  drawDog(80 - dogFrame(P_SIT).w, 112, P_SIT, false, 2);
  save_.hat = keepHat; save_.collar = keepCollar;
  drawArrows(in_, 80);
  const bool locked = lockedFor(save_, it);
  const int wig = ms_ < bounceUntil_ ? ((ms_ / 60) % 2 ? 2 : -2) : 0;
  if (locked) textCentered(80 + wig, 113, it.needs == ST_GROWN ? "Grow a dog up first" : "Get 10 hearts first", wig ? C_PLUM : C_DKGRAY);
  else if (wig) textCentered(80 + wig, 113, "Hold to buy", C_PLUM);
  if (it.owned) ui::button(in_, {WEAR_BTN, it.worn ? "Wearing" : "Wear it", nullptr, it.worn ? C_DKGRAY : C_GREEN});
  else if (locked) ui::button(in_, {WEAR_BTN, "Locked", nullptr, C_DKGRAY});
  else drawBuyButton(it.price);
  drawStarCount(40);
  if (shortBy_) drawShortPanel();
  drawBackButton();
}
void Game::drawBuyButton(int price) {
  const bool rich = stars::balance(wallet_) >= (uint32_t)price, pr = rich && ui::pressing(in_, WEAR_BTN);
  const int dy = pr ? 1 : 0;
  const uint8_t base = rich ? (uint8_t)C_ORANGE : (uint8_t)C_LTGRAY;
  ui::drawButton({WEAR_BTN, nullptr, nullptr, base}, pr);
  const int fill = (int)(buyHold_.progress(BUY_HOLD_MS) * (WEAR_BTN.w - 2));
  if (fill > 0) roundRect(WEAR_BTN.x + 1, WEAR_BTN.y + 1 + dy, fill, WEAR_BTN.h - 2, C_PLUM);
  const int ty = WEAR_BTN.y + dy + (WEAR_BTN.h - 7) / 2;
  if (pr) { textCentered(80, ty, "Hold...", ui::inkOn(fill * 2 > WEAR_BTN.w ? (uint8_t)C_PLUM : base)); return; }
  char b[16]; snprintf(b, sizeof b, "Buy %d", price);
  const int w = textWidth(b) + 10;
  text(80 - w / 2, ty, b, rich ? ui::inkOn(base) : (uint8_t)C_DKGRAY); blit(SPR_STAR, 80 - w / 2 + textWidth(b) + 2, ty - 1);
}
void Game::drawShortPanel() {   // where stars come from; any tap closes it
  ui::panel({28, 88, 104, 46}, C_CREAM, C_DKBROWN);
  char b[24]; snprintf(b, sizeof b, "%d more", shortBy_); textCentered(80, 93, b, C_PLUM);
  const int have = (int)stars::balance(wallet_), all = have + shortBy_;
  roundRect(36, 104, 88, 6, C_LTGRAY);
  if (have > 0) roundRect(36, 104, 88 * have / all, 6, C_GOLD);
  textCentered(80, 116, "Do puzzles!", C_DKBROWN);
}
// The farm asks No / Yes. No! acts on release, however long it was held. Yes sends the dog away, so it takes a
// YES_HOLD_MS hold that slowly fills the button: a sibling mashing the glass got to the farm in three taps, and a firm
// 6-year-old's press in ui::HOLD_MS. Letting go or sliding off starts over; letting go early only wiggles the
// "Hold Yes" hint.
static const ui::Box NO_BTN = {20, 90, 50, 24}, YES_BTN = {90, 90, 50, 24};
static const uint32_t YES_HOLD_MS = 2000;
int Game::askNoYes() {   // -1: No!, 1: Yes held all the way, 0: neither yet
  if (ui::clicked(in_, NO_BTN)) return -1;
  yesHold_.step(ui::pressing(in_, YES_BTN), ms_);
  if (yesHold_.progress(YES_HOLD_MS) >= 1) return 1;
  if (ui::clicked(in_, YES_BTN)) bounceUntil_ = ms_ + 500;   // let go early
  return 0;
}
float Game::drawNoYes() {   // the buttons and the hint; returns how far Yes is held, 0..1
  ui::button(in_, {NO_BTN, "No!", nullptr, C_GREEN});
  const bool pr = ui::pressing(in_, YES_BTN); const int dy = pr ? 1 : 0;
  const float held = yesHold_.progress(YES_HOLD_MS);
  ui::drawButton({YES_BTN, nullptr, nullptr, C_BROWN}, pr);
  const int fill = (int)(held * (YES_BTN.w - 2));   // white on plum and on brown: both readable
  if (fill > 0) roundRect(YES_BTN.x + 1, YES_BTN.y + 1 + dy, fill, YES_BTN.h - 2, C_PLUM);
  textCentered(YES_BTN.x + YES_BTN.w / 2, YES_BTN.y + dy + (YES_BTN.h - 7) / 2, "Yes", C_WHITE);
  const int wig = ms_ < bounceUntil_ ? ((ms_ / 60) % 2 ? 2 : -2) : 0;
  textCentered(80 + wig, 119, "Hold Yes", wig ? C_WHITE : C_YELLOW);
  return held;
}

// ---------------------------------------------------------------- the farm: an old dog leaves only on the kid's yes
// Yes is held (askNoYes) while the dog walks off to the right. A longer habit still gets there, so the farm right after
// and the empty room offer Bring back (pet::bringBack) until a pup is adopted.
void Game::updateConfirmFarm() {
  const int a = askNoYes();
  if (a < 0) { go(SC_STATS); return; }
  if (a > 0) {   // no sound: a goodbye, not a fanfare; the room's window goes quiet with the dog
    pet::retire(save_, now_); markDirty(); urgent_ = true;
    farmSlot_ = (uint8_t)(save_.wallCount - 1); farmVisit_ = false; event_ = 0; weather_ = 0;
    go(SC_FARM);
  }
}
void Game::drawConfirmFarm() {   // says plainly that the dog stays and a new pup comes next
  clear(C_NAVY);
  char b[64], lines[3][40]; snprintf(b, sizeof b, "Move %s to the farm?", save_.petName);
  int n = wrap(b, 120, lines, 2);           // the chord is 124 px wide at row 30
  for (int i = 0; i < n; i++) textCentered(80, 30 + i * 10, lines[i], C_WHITE);
  snprintf(b, sizeof b, "%s will live there.\nThen pick a new pup.", save_.petName);
  n = wrap(b, 150, lines, 3);               // and 151 px at row 54; an 11-letter name takes two lines, never a fourth
  for (int i = 0; i < n; i++) textCentered(80, 54 + i * 9, lines[i], C_YELLOW);
  const float held = drawNoYes();
  for (int r = 0; r < 6; r++) hline(114 - r, 129 + r, 2 * r + 1, C_DKWOOD);   // the farm's barn, where the dog walks to
  rect(108, 135, 13, 9, C_RED); rect(112, 138, 5, 6, C_WHITE); rect(113, 139, 3, 5, C_DKWOOD); rect(106, 144, 17, 2, C_LEAF);
  if (held > 0) drawDog(80 - dogFrame(P_WALK0).w / 2 + (int)(held * 12), 155, dogcycle::walk(ms_), false);
  else drawDog(80 - dogFrame(P_SIT).w / 2, 155, P_SIT, false);
}
// Bring back sits left, where No! was, never under the finger that held Yes; the dog steps right to make room.
static const ui::Box GO_HOME_BTN = {48, 126, 64, 22}, BRING_BACK_BTN = {14, 90, 44, 26};
static ui::Box farmDog(int breed, bool bringBack) {   // the farm's dog at 2x, feet on y 120: a pat makes it jump
  const PackedSprite& d = DOG_FRAMES[breed][SZ_BIG][P_IDLE0];
  return {(bringBack ? 98 : 80) - d.w, 120 - d.h * 2, d.w * 2, d.h * 2};
}
// The dog back home as it was (pet::bringBack), written within a second; a few hearts and its name, no sound.
void Game::bringDogBack() {
  pet::bringBack(save_, now_); markDirty(); urgent_ = true;
  dogX_ = dogTargetX_ = walkClamp(60); dogAct_ = 0; trickShow_ = -1;
  go(SC_HOME);
  char name[12], b[40]; fitName(save_.petName, name, 64); snprintf(b, sizeof b, "%s is home!", name); toast(b);
  spawn(80, 96, 0, 6);
}
void Game::drawBringBack(const ui::Box& b, bool picture) {   // two lines: "Bring back" on one (70 px) would reach the farm's dog
  const bool pr = ui::pressing(in_, b) && (screen_ != SC_HOME || pressedAfter(1000));   // sinks only under a press it takes
  const int dy = pr ? 1 : 0, cx = b.x + (picture ? 38 : b.w / 2);
  ui::drawButton({b, nullptr, nullptr, C_ORANGE}, pr);
  if (picture) framedPup(b.x + 4, b.y + 7 + dy, DOG_PORTRAIT_SMALL[save_.wallBreeds[save_.wallCount - 1]], 1);   // who comes back
  textCentered(cx, b.y + 5 + dy, "Bring", inkOn(C_ORANGE)); textCentered(cx, b.y + 14 + dy, "back", inkOn(C_ORANGE));
}
void Game::updateFarm() {   // just moved here: Go home to the empty room (or Bring back); a visit: back to Farm friends
  if (farmBringBack() && ui::clicked(in_, BRING_BACK_BTN)) { bringDogBack(); return; }
  if (farmVisit_ ? backClicked() : ui::clicked(in_, GO_HOME_BTN)) { go(farmVisit_ ? SC_WALL : SC_HOME); return; }
  const ui::Box d = farmDog(save_.wallBreeds[farmSlot_], farmBringBack());   // a finger on the dog, a tap, a hold or a rub: it jumps
  if (in_.hit(d.x, d.y, d.w, d.h) && in_.down && ms_ + 300 >= bounceUntil_) {   // and a heart every 300 ms; no sound
    spawn(in_.x, in_.y - 6, 0, 2); bounceUntil_ = ms_ + 600;
  }
}
void Game::drawFarm() {   // a dog on the farm (farmSlot_ on the wall) in the sun, under a sign with its name
  const char* who = save_.wallNames[farmSlot_];
  char name[12]; fitName(who, name, 76);   // inside the sign's 80 px
  char b[40], lines[2][40]; snprintf(b, sizeof b, "%.11s lives here now!", who);
  const int n = wrap(b, 100, lines, 2);    // "<name> lives" / "here now!", or the name over "lives here now!" (95 px): inside the chord's 118 at row 26
  clear(C_SKY);
  for (int i = 0; i < n; i++) textCentered(80, 26 + i * 9, lines[i], C_NAVY);
  blit(SPR_SUN, 128, 48); blit(SPR_CLOUD, 30 + (int)((ms_ / 300) % 70), 64);
  rect(0, 92, 160, 68, C_LEAF); rect(0, 92, 160, 2, C_DKGREEN);
  for (int x = 6; x < 160; x += 16) rect(x, 76, 4, 18, C_WOOD);   // the fence
  rect(0, 80, 160, 3, C_WOOD); rect(0, 87, 160, 3, C_WOOD);
  rect(78, 60, 4, 16, C_DKWOOD);                                   // the sign's post, behind the dog
  ui::panel({40, 46, 80, 15}, C_TAN, C_DKBROWN); textCentered(80, 50, name, C_DKBROWN);
  const bool hop = ms_ + 400 < bounceUntil_;   // a heart's first 200 ms: up off the grass, so a held finger bounces
  const PackedSprite& d = DOG_FRAMES[save_.wallBreeds[farmSlot_]][SZ_BIG][hop ? P_JUMP : dogcycle::rest(ms_)];
  blitScaled(d, (farmBringBack() ? 98 : 80) - d.w, (hop ? 114 : 120) - d.h * 2, 2);
  if (farmVisit_) drawBackButton(); else ui::button(in_, {GO_HOME_BTN, "Go home", nullptr, C_GREEN});
  if (farmBringBack()) drawBringBack(BRING_BACK_BTN, false);   // the dog itself is the picture here
}

// ---------------------------------------------------------------- the shelter: one kennel a page, each pup with its name
// A first pup is picked here too, from the parcel: no save yet, so no empty room behind it and the way out is the launcher.
void Game::updateShelter() {
  if (backClicked()) { if (haveSave_) go(SC_HOME); else wantsHome_ = true; return; }   // nothing was adopted: the empty room, or for a first pup the launcher
  if (const int d = arrowClick(in_, 80))
    shelterSel_ = (uint8_t)((shelterSel_ + NUM_BREEDS + d) % NUM_BREEDS);
  if (ui::clicked(in_, PICK_BTN)) {
    setNameBuf(SHELTER_NAMES[shelterSel_]); namePage_ = 0;
    goOver(SC_NAME_PET, PICK_BTN);   // keys sit where Pick me! was
  }
}
void Game::drawShelter() {
  clear(C_PEACH);
  rect(0, 100, 160, 60, C_TAN);
  textCentered(80, 27, "Pick a pup!", C_NAVY);
  for (int r = 0; r < 12; r++) hline(80 - 8 - r * 3, 37 + r, 16 + r * 6, C_RED);   // the kennel's roof
  rect(46, 49, 68, 48, C_WOOD); frame(46, 49, 68, 48, C_DKWOOD);
  roundRect(55, 56, 50, 41, C_SKY);   // the doorway: as in the pups' framed pictures, no pup's outline or legs are lost in it
  blitScaled(DOG_FRAMES[shelterSel_][SZ_PUP][dogcycle::rest(ms_)], 56, 61, 2);
  ui::panel({38, 99, 84, 22}, C_WHITE, C_DKBROWN);
  textCentered(80, 101, SHELTER_NAMES[shelterSel_], C_PLUM); textCentered(80, 111, BREED_NAMES[shelterSel_], C_DKGRAY);
  for (int i = 0; i < NUM_BREEDS; i++) rect(80 - 3 * 7 - 1 + i * 7, 123, 3, 3, i == shelterSel_ ? C_PLUM : C_WHITE);
  drawArrows(in_, 80);
  ui::button(in_, {PICK_BTN, "Pick me!", nullptr, C_GREEN});
  if (haveSave_) drawBackButton(); else ui::drawHome();
}
void Game::adoptShelterPup() {
  pet::adoptFromShelter(save_, now_, shelterSel_, nameBuf_); markDirty(); urgent_ = true;
  dogX_ = dogTargetX_ = walkClamp(60); dogAct_ = 0; event_ = 0; trickShow_ = -1;
  char t[32], b[48];
  snprintf(t, sizeof t, "Welcome home, %s!", save_.petName); snprintf(b, sizeof b, "%s and %s, best friends.", save_.kidName, save_.petName);
  celebrate(t, b, 0, SC_HOME); celebAnyRelease_ = true;
}

// ---------------------------------------------------------------- Farm friends: the memory wall up close
// Pups at 2x (head and body: the paws are cropped) in a 2x2 grid, a name over each. No names under the bottom row, where
// the chord is too narrow for two 8-letter names (about 132 px) side by side.
static ui::Box wallPicture(int n, int i) {   // a picture's gold frame on Farm friends; a tap visits that dog on the farm
  int c2, r2; slot(n, i, c2, r2);
  return {32 + c2 * 25, 66 + r2 * 23, 46, 30};
}
void Game::updateWall() {
  if (backClicked()) { go(SC_HOME); return; }
  // A picture takes only a press begun once the screen has shown a second: the room's frames hang right over the top
  // row, so a slow double tap on them would otherwise visit a dog.
  for (int i = 0; i < save_.wallCount; i++) if (ui::clicked(in_, wallPicture(save_.wallCount, i)) && pressedAfter(1000)) { farmSlot_ = (uint8_t)i; farmVisit_ = true; go(SC_FARM); return; }
}
void Game::drawWall() {
  wallpaper(themeOf(save_), 160);
  textCentered(80, 30, "Farm friends", C_DKBROWN);
  const int n = save_.wallCount;
  for (int i = 0; i < n; i++) {
    const ui::Box p = wallPicture(n, i);
    rect(p.x - 1, p.y - 1, p.w + 2, p.h + 2, C_DKBROWN);
    framedPup(p.x, p.y, DOG_PORTRAIT[save_.wallBreeds[i]], 2);
    char name[12]; fitName(save_.wallNames[i], name, 64);
    const int w = textWidth(name), cx = p.x + p.w / 2; int x = cx - w / 2;   // over the picture, but a long name
    if (cx < 80 && x > 78 - w) x = 78 - w;                                    // keeps to its own half of the glass
    if (cx > 80 && x < 82) x = 82;
    text(x, p.y - 10, name, C_DKBROWN);
  }
  drawBackButton();
}

// ---------------------------------------------------------------- gift & celebrate
void Game::updateGift() {
  // the egg is the day's gift, but never on the pup's seventh day (its one Party gift) or over a record unread
  if (!giftOpened_ && eggComes()) { if (in_.tap && ms_ - screenMs_ > 300) openEggGift(); return; }
  if (eggGift_) { if (in_.tap && ms_ - screenMs_ > 700) go(SC_HOME); return; }
  if (!giftOpened_) {
    if (in_.tap && ms_ - screenMs_ > 300) { gift_ = pet::openGift(save_, now_); giftOpened_ = true; screenMs_ = ms_; markDirty(); sound(SND_FANFARE); spawn(80, 70, 4, 18); spawn(80, 70, 1, 8); }
  } else if (in_.tap && ms_ - screenMs_ > 700) {
    if (gift_.kind == pet::GIFT_PARTY) { save_.hat = 2; celebrate("Party time!", "One whole week together!", 4, SC_HOME); }
    else go(SC_HOME);
  }
}
void Game::drawGift() {
  drawRoom();
  ui::panel({18, 30, 124, 98}, C_CREAM, C_DKBROWN);
  char b[48];
  if (!giftOpened_) {
    snprintf(b, sizeof b, "A gift for %s!", save_.petName); textCentered(80, 36, b, C_PLUM);
    int wob = (ms_ / 200) % 2 ? 1 : 0; blitScaled(SPR_PARCEL, 66, 56 + wob, 2);
    snprintf(b, sizeof b, "Day %d together", pet::ageDays(save_, now_) + 1); textCentered(80, 88, b, C_DKBROWN);
    if ((ms_ / 500) % 2) textCentered(80, 108, "tap to open", C_DKGRAY);
  } else if (eggGift_) drawEggGift();
  else {
    switch (gift_.kind) {
      case pet::GIFT_HAT: textCentered(80, 36, "A new hat!", C_PLUM); blitScaled(SPR_HATS[gift_.index], 80 - SPR_HATS[gift_.index].w, 52, 2);
        textCentered(80, 94, HAT_NAMES[gift_.index], C_DKBROWN); textCentered(80, 104, "Find it in the Shop", C_DKGRAY); break;
      case pet::GIFT_TREATS: textCentered(80, 36, "Treats!", C_PLUM); blitScaled(SPR_COOKIE, 56, 56, 2); blitScaled(SPR_BONE, 84, 60, 2);
        textCentered(80, 94, "Yum, a snack basket.", C_DKBROWN); break;
      case pet::GIFT_PARTY: textCentered(80, 36, "One week party!", C_PLUM); blitScaled(SPR_CAKE, 54, 50, 2); blitScaled(SPR_HAT_PARTY, 96, 54, 2);
        textCentered(80, 96, "Cake and a hat!", C_DKBROWN); break;
    }
    if ((ms_ / 500) % 2) textCentered(80, 116, "tap", C_DKGRAY);
  }
}
void Game::updateCelebrate() {
  if ((ms_ / 200) % 3 == 0 && (ms_ / 33) % 4 == 0) spawn(20 + (int)(pet::rnd(save_) % 120), 10, 4, 1);
  const bool runOn = spotRunOn();   // every card keeps the run going; only a book's The End leads to the cover picker, which reads it
  if (ms_ - screenMs_ <= 700) return;
  if (nextPart_) {   // two ways on, so the whole glass is no button here
    if (backButton()) go(SC_BOOKS);
    else if (!runOn && tapBox(in_, NEXT_PART_BTN)) { bookSel_++; leaveCard(SC_READ); }
  } else if (celebAnyRelease_ ? in_.released : in_.tap) leaveCard(nextAfterCelebrate_);
}
// On to the next screen. Only The End's next part leads to a book: a sticker the last part earned shows first.
void Game::leaveCard(Screen to) {
  if (to != SC_READ) go(to);
  else if (!checkStickers(SC_READ)) openBook();
}
void Game::drawCelebrate() {
  clear(C_NAVY);
  for (int i = 0; i < 20; i++) { int x = (i * 41) % 160, y = (i * 23) % 160; if (((ms_ / 250) + i) % 3) pixel(x, y, C_YELLOW); }
  ui::panel(CELEB_CARD, C_CREAM, C_GOLD);
  char lines[2][40]; int nl = wrap(celebTitle_, 120, lines, 2);
  for (int i = 0; i < nl; i++) textCentered(80, 34 + i * 10, lines[i], C_PLUM);
  char body[4][40]; int nb = wrap(celebText_, 122, body, 4);
  for (int i = 0; i < nb; i++) textCentered(80, 56 + i * 9, body[i], C_DKBROWN);
  int pose = celebIcon_ == 3 ? P_SIT : (ms_ / 250) % 2 ? P_JUMP : P_IDLE1;
  if (save_.hasDog) drawDog(80 - dogFrame(pose).w / 2, nextPart_ ? NEXT_PART_BTN.y : 134, pose, false);   // a sticker in the empty room: no dog
  if (celebIcon_ == 2) blit(SPR_STAR, 112, 104);
  if (celebIcon_ == 4) blitScaled(SPR_CAKE, 108, 100, 1);
  if (nextPart_) { ui::button(in_, {NEXT_PART_BTN, "Next part", nullptr, C_GREEN}); drawBackButton(); }
  else if ((ms_ / 500) % 2) textCentered(80, 146, "tap", C_LTGRAY);
}

// ---------------------------------------------------------------- Paw Street: every profile's house, only your own opens
// Slots: one row of up to two houses, or two rows once there are three or four.
static void streetSlot(int i, int n, int& cx, int& gy) {
  int row = n > 2 ? i / 2 : 0, inRow = row ? n - 2 : (n < 2 ? n : 2);
  cx = inRow == 1 ? 80 : (i % 2 ? 110 : 50);
  gy = n > 2 ? 72 + row * 52 : 104;
}
void Game::updateStreet() {
  if (backButton()) { go(SC_HOME); return; }
  int cx, gy; streetSlot(self_, nKids_, cx, gy);
  if (in_.tapIn(cx - 18, gy - 36, 36, 50)) go(SC_HOME);
}
static void namePlate(int cx, int gy, const char* name, bool mine) {
  char nm[12]; fitName(name, nm, 42);
  int w = textWidth(nm) + 6; ui::panel({cx - w / 2, gy + 1, w, 11}, mine ? C_YELLOW : C_CREAM, C_DKBROWN); textCentered(cx, gy + 3, nm, C_DKBROWN);
}
void Game::drawStreet() {
  const bool night = nightSky();
  clear(night ? C_NIGHT : C_SKY);
  if (night) { for (int i = 0; i < 16; i++) { int x = (i * 37) % 160, y = (i * 17) % 50; if (((ms_ / 500) + i) % 3) pixel(x, y, C_WHITE); } blit(SPR_MOON, 118, 20); }
  else { blit(SPR_SUN, 112, 18); blit(SPR_CLOUD, 14 + (ms_ / 300) % 70, 40); }
  rect(0, 56, 160, 104, night ? C_DKGREEN : C_LEAF);
  textCenteredShadow(80, 26, "Paw Street", C_NAVY, C_WHITE);
  for (int i = 0; i < nKids_; i++) drawStreetHouse(i, night);
  drawBackButton();
}
void Game::drawStreetHouse(int i, bool night) {   // the house, its pup by the door (if one lives there), the kid's name plate
  int cx, gy; streetSlot(i, nKids_, cx, gy);
  bool mine = i == self_, has = mine ? haveSave_ : kidHas_[i];
  const Save& h = mine ? save_ : kidSaves_[i];
  bool pr = mine && ui::pressing(in_, {cx - 18, gy - 36, 36, 50});
  drawHouseIcon(cx, gy + (pr ? 1 : 0), 24, has ? themeOf(h) : THEMES[0], night && has && !h.asleep);
  if (has && h.asleep) textCentered(cx - 12, gy - 22 - (int)((ms_ / 400) % 3), "z", night ? C_WHITE : C_NAVY);
  else if (has && h.hasDog) blit(DOG_FRAMES[h.breed][SZ_PUP][dogcycle::rest(ms_ + (uint32_t)i * 700)], cx - 24, gy - 18, false);
  namePlate(cx, gy, kids_[i].name, mine);
}

// ---------------------------------------------------------------- house colors
void Game::updateTheme() {
  if (backButton()) { goOver(SC_NAME_PET, BACK_BOX); return; }
  for (int i = 0; i < 4; i++) if (in_.tapIn(17 + i * 32, 56, 30, 44)) {
      save_.theme = (uint8_t)i; finishAdoption();
      char b[48]; snprintf(b, sizeof b, "%s and %s, best friends.", save_.kidName, save_.petName);
      celebrate("Welcome home!", b, 0, SC_HOME);
      return;
    }
}
void Game::drawTheme() {
  clear(C_SKY);
  rect(0, 100, 160, 60, C_LEAF);
  textCentered(80, 30, "Pick your house!", C_NAVY);
  for (int i = 0; i < 4; i++) {
    bool pr = ui::pressing(in_, {17 + i * 32, 56, 30, 44});
    drawHouseIcon(32 + i * 32, 100 + (pr ? 1 : 0), 24, THEMES[i], false);
  }
  char b[40]; snprintf(b, sizeof b, "for %s and %s", kids_[self_].name, save_.petName); textCentered(80, 118, b, C_NAVY);
  drawBackButton();
}
