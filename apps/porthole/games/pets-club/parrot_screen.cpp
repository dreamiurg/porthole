// The parrot in Pets Club, step 1: the egg that comes as a day's gift, the swing in the room, hatching, naming, sleep at
// night, and its words (parrot_words.h): it names room things the kid taps, says what it knows when tapped, calls the
// dog's tricks, and plays Find it and Tell the dog. The rules are parrot.h's; the save is the shell's side store.
// The game around it stays English; the parrot speaks only the pack's language, and a tap on its bubble shows the English.
#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include "content.h"
#include "sprites.h"
#include "telemetry.h"
#include "ticks.h"
#include "utf8.h"

using namespace gfx;
using parrot::LINES;

static const PackedSprite* const PARROT_ART[parrot::LOOKS][parrot::POSES] = {
  {&SPR_PARROT_EGG, &SPR_PARROT_EGG, &SPR_PARROT_EGG, &SPR_PARROT_EGG, &SPR_PARROT_EGG},
  {&SPR_PARROT_CHICK_IDLE, &SPR_PARROT_CHICK_TALK, &SPR_PARROT_CHICK_FLAP, &SPR_PARROT_CHICK_TILT, &SPR_PARROT_CHICK_SLEEP},
  {&SPR_PARROT_YOUNG_IDLE, &SPR_PARROT_YOUNG_TALK, &SPR_PARROT_YOUNG_FLAP, &SPR_PARROT_YOUNG_TILT, &SPR_PARROT_YOUNG_SLEEP},
  {&SPR_PARROT_CHATTERBOX_IDLE, &SPR_PARROT_CHATTERBOX_TALK, &SPR_PARROT_CHATTERBOX_FLAP, &SPR_PARROT_CHATTERBOX_TILT, &SPR_PARROT_CHATTERBOX_SLEEP},
};
static const char* const PARROT_NAME_IDEAS[9] = {"Kiwi", "Mango", "Rio", "Polly", "Sunny", "Coco", "Pepper", "Lime", "Peach"};
static const int ROOM_HOOK_Y = 37, ROOM_BAR_Y = 57;   // the room's swing, inside PARROT_SWING
static const int BIG_HOOK_Y = 46, BIG_BAR_Y = 104;    // the parrot's screen: the same swing at 3x
static const ui::Box NAME_BTN = {46, 124, 68, 22}, BIG_BIRD = {44, 44, 72, 64};
// The named parrot's screen: the bird at 2x on its swing, its look and words (a tap opens the list), then Find it, Tell
// the dog and, after a line, a seed.
static const int MID_HOOK_Y = 44, MID_BAR_Y = 80;
static const ui::Box BIRD = {56, 44, 48, 38}, INFO_BTN = {18, 84, 124, 22}, SEED_BTN = {112, 112, 24, 22};
static ui::Box findBtn(bool seed) { return {seed ? 24 : 37, 112, 46, 22}; }   // the row stays centred with no seed
static ui::Box dogBtn(bool seed) { return {seed ? 72 : 85, 112, 38, 22}; }
static const uint32_t SEED_MS = 6000;
static const uint32_t LATE_MS = 700;   // a tap meant for what was just there: the bubble, the seed
static const uint32_t CRACK_MS = 1200, OUT_MS = 900;

void Game::loadParrot(const SaveSlot& side) {
  memset(&parrot_, 0, sizeof parrot_);
  // none: the egg comes with a gift; one this build cannot read (a newer build's) is left alone, and no egg comes
  parrotUnread_ = side.len && !parrot::load(side.data, side.len, parrot_);
  if (parrotUnread_) memset(&parrot_, 0, sizeof parrot_);
  parrotDirty_ = namingParrot_ = eggGift_ = false;
  parrotAct_ = parrot::IDLE; parrotActUntil_ = 0; nextParrotMs_ = ms_ + 3000; hatchPhase_ = 0;
  say_ = {}; pendingWord_ = lastLine_ = -1; scenes_ = 0; nextSceneMs_ = ms_ + 1500; seedUntil_ = 0;
  lastMade_ = {}; saidPatterns_ = 0; roomMade_ = helloed_ = false; keptIn_ = 0;
}
bool Game::takeSide(const void** data, size_t* len, bool allowed) {
  if (!allowed || !parrotDirty_ || !parrotHere()) return false;
  parrot::seal(parrot_); parrotOut_ = parrot_; *data = &parrotOut_; *len = sizeof parrotOut_;
  parrotDirty_ = false;
  if (!dirty_) urgent_ = false;   // the parrot's checkpoint is this write; the dog's save keeps its own cadence
  return true;
}
static void parrotStage(const pt_services* svc, int look) { telemetry::emit(svc, "parrot_stage", {telemetry::P("look", (long)look)}); }

bool Game::parrotAsleep() const {
  return parrot::asleep(save_.asleep, save_.hasDog, !daylight_ && pet::isNightHour(pet::hourOf(now_)));
}
const PackedSprite& Game::parrotFrame(parrot::Look look, int pose) const { return *PARROT_ART[look][pose]; }
int Game::parrotPose() const {
  if (parrotAsleep()) return parrot::SLEEP;
  return os::before(ms_, parrotActUntil_) ? parrotAct_ : int(parrot::IDLE);
}
void Game::parrotBrain() {   // now and then a head tilt or a flap; nothing while it sleeps
  os::settle(ms_, parrotActUntil_, 70000); os::settle(ms_, nextParrotMs_, 70000);
  if (os::before(ms_, nextParrotMs_) || parrotAsleep()) return;
  const int r = (int)(pet::rnd(save_) % 10);
  if (r < 5) { parrotAct_ = parrot::TILT; parrotActUntil_ = ms_ + 1200; }
  else if (r < 8) { parrotAct_ = parrot::FLAP; parrotActUntil_ = ms_ + 700; }
  nextParrotMs_ = ms_ + 4000 + pet::rnd(save_) % 5000;
}

// ---------------------------------------------------------------- the swing
void Game::drawSwing(int cx, int top, int bar, int sway) {
  rect(cx - 1, top - 2, 3, 2, C_DKBROWN);   // the hook
  line(cx, top, cx - 9 + sway, bar, C_DKWOOD); line(cx, top, cx + 9 + sway, bar, C_DKWOOD);
  rect(cx - 11 + sway, bar, 23, 2, C_WOOD); rect(cx - 11 + sway, bar + 2, 23, 1, C_DKWOOD);
}
void Game::drawParrotOnSwing(int cx, int bar, int scale, int pose) {
  const parrot::Look look = parrot::lookOf(parrot_);
  const PackedSprite* f = &parrotFrame(look, pose);
  int x = cx - f->w * scale / 2;
  if (look == parrot::EGG && parrot::hatchDue(parrot_, now_)) {   // the day it hatches: it rocks, and cracks at the end
    x += ((ms_ / 250) % 2 ? 1 : -1) * scale;
    if (hatchPhase_ == 1) f = &SPR_PARROT_EGG_CRACK;
  }
  blitScaled(*f, x, bar - f->h * scale, scale);
}
static int swaying(uint32_t ms, bool still) { static const int8_t S[4] = {0, 1, 0, -1}; return still ? 0 : S[(ms / 700) % 4]; }
void Game::drawRoomParrot() {
  const int sway = swaying(ms_, !parrotHere() || parrotAsleep());
  const int cx = PARROT_SWING.x + PARROT_SWING.w / 2;
  drawSwing(cx, ROOM_HOOK_Y, ROOM_BAR_Y, sway);   // it hangs empty until the egg comes
  if (!parrotHere()) return;
  drawParrotOnSwing(cx + sway, ROOM_BAR_Y, 1, parrot::lookOf(parrot_) == parrot::EGG ? parrot::IDLE : parrotPose());
  if (parrot_.hatched && parrotAsleep()) text(cx + 6, ROOM_HOOK_Y - (int)((ms_ / 400) % 3), "z", C_NAVY);
}
bool Game::parrotTapped() {
  if (!parrotHere()) return false;
  parrotBrain();
  if (!tapBox(in_, PARROT_SWING)) return false;
  hatchPhase_ = 0; go(SC_PARROT);
  return true;
}

// ---------------------------------------------------------------- the egg, a day's gift
void Game::openEggGift() {
  save_.lastGiftDay = (uint16_t)pet::dayIndex(now_); markDirty();   // the day's gift is the egg
  parrot::eggCame(parrot_, now_); parrotChanged(true);
  giftOpened_ = eggGift_ = true; screenMs_ = ms_;
  sound(SND_FANFARE); spawn(80, 70, 4, 18);
  parrotStage(svc_, parrot::EGG);
}
void Game::drawEggGift() {
  textCentered(80, 36, "An egg!", C_PLUM);
  const int wob = (ms_ / 400) % 2;
  blitScaled(SPR_PARROT_EGG, 80 - SPR_PARROT_EGG.w * 3 / 2, 48 + wob, 3);
  textCentered(80, 88, "What is inside?", C_DKBROWN);
  textCentered(80, 98, "On the swing now!", C_DKBROWN);
  if ((ms_ / 500) % 2) textCentered(80, 116, "tap", C_DKGRAY);
}

// ---------------------------------------------------------------- the parrot's screen
void Game::giveParrotSeed(uint16_t today) {
  if (parrot::giveSeed(parrot_, lastLine_, today) && lastMade_.pattern) {
    parrot::keep(parrot_, lastMade_);
    if (!strcmp(lastKind_, "made")) keptIn_ = 2;   // its first return is soon, so the kid sees what the seed did
  }
  parrotChanged(); seedUntil_ = 0; seedGivenMs_ = ms_;
  parrotLine(pet::rnd(save_) % 2 ? parrot::L_YUM : parrot::L_THANKS);
  parrotAct_ = parrot::FLAP; parrotActUntil_ = ms_ + 900; spawn(SEED_BTN.x + 12, SEED_BTN.y, 0, 4);
  telemetry::emit(svc_, "parrot_seed", {telemetry::P("left", (long)parrot::seedsLeft(parrot_, today)), telemetry::P("kind", lastKind_)});
}
void Game::tapInfo() {   // the bubble while it shows (its English), else the words list
  if (!saying()) { if (ms_ - spokeMs_ >= LATE_MS) openWords(); return; }
  flipSay(); say_.until = ms_ + sayMs();
  if (say_.made.pattern && seedShown()) seedUntil_ = say_.until;
}
void Game::updateParrot() {
  if (backButton()) { helloed_ = false; go(SC_HOME); return; }
  if (!parrot_.hatched) { updateHatch(); return; }
  if (!parrot::named(parrot_)) { updateUnnamed(); return; }
  os::settle(ms_, seedUntil_, 70000); os::settle(ms_, say_.until, 70000);
  if (saying()) spokeMs_ = ms_;
  if (tapBox(in_, BIRD)) { parrotTalk(); return; }
  if (tapBox(in_, INFO_BTN)) { tapInfo(); return; }
  const uint16_t today = parrot::today(now_);
  const bool seed = seedShown();
  if (ui::clicked(in_, findBtn(seed))) { startFind(); return; }
  const bool twice = ms_ - seedGivenMs_ < LATE_MS && tapBox(in_, SEED_BTN);   // Dog slides under a double tap on the seed
  if (!twice && ui::clicked(in_, dogBtn(seed))) { tellDogOrSay(); return; }
  if (seed && ui::clicked(in_, SEED_BTN)) giveParrotSeed(today);
}
void Game::updateUnnamed() {
  if (hatchPhase_ == 2 && ms_ - hatchMs_ <= OUT_MS) return;   // the chick hops out: Name me is not up yet
  if (ui::clicked(in_, NAME_BTN)) { namingParrot_ = true; setNameBuf(""); namePage_ = 0; go(SC_NAME_PET); return; }
  if (tapBox(in_, BIG_BIRD) && !parrotAsleep()) {   // a little show for a tap
    parrotAct_ = parrotAct_ == parrot::FLAP ? parrot::TILT : parrot::FLAP; parrotActUntil_ = ms_ + 900;
    spawn(in_.x, in_.y - 6, 0, 3);
  }
}
void Game::tellDogOrSay() {   // Tell the dog, or why not now
  char b[40];
  if (!save_.hasDog) toast("Your dog is on the farm");
  else if (save_.asleep) { snprintf(b, sizeof b, "%s is asleep", save_.petName); toast(b); }
  else if (!pet::learnedTrickCount(save_)) toast("Teach a trick first!");
  else startTellDog();
}
bool Game::seedShown() const { return os::before(ms_, seedUntil_) && parrot::seedsLeft(parrot_, parrot::today(now_)) > 0; }
void Game::updateHatch() {
  if (!parrot::hatchDue(parrot_, now_)) return;   // the egg's day: nothing to do but wait for tomorrow
  if (hatchPhase_ == 0 && in_.tap && ms_ - screenMs_ > 300) { hatchPhase_ = 1; hatchMs_ = ms_; return; }
  if (hatchPhase_ == 1 && ms_ - hatchMs_ >= CRACK_MS) {
    parrot::hatch(parrot_); parrotChanged(true); hatchPhase_ = 2; hatchMs_ = ms_;
    sound(SND_HAPPY); spawn(80, 80, 4, 16); spawn(80, 80, 0, 6);
    parrotStage(svc_, parrot::CHICK);
  }
}
void Game::drawParrot() {
  clear(C_WALL);
  if (!parrot_.hatched || hatchPhase_ == 2) drawHatch();
  else if (!parrot::named(parrot_)) {
    textCentered(80, 30, "Your parrot", C_PLUM);
    const int pose = parrotPose(), sway = swaying(ms_, pose == parrot::SLEEP);
    drawSwing(80, BIG_HOOK_Y, BIG_BAR_Y, sway * 2);
    drawParrotOnSwing(80 + sway * 2, BIG_BAR_Y, 3, pose);
    ui::button(in_, {NAME_BTN, "Name me", nullptr, C_GREEN});
  } else {
    const int scale = textWidth(parrot_.name, 2) <= 108 ? 2 : 1;
    textCentered(80, scale == 2 ? 24 : 30, parrot_.name, C_PLUM, scale);
    const int pose = os::before(ms_, say_.until) && !parrotAsleep() && !os::before(ms_, parrotActUntil_) ? (int)parrot::TALK : parrotPose();
    const int sway = swaying(ms_, pose == parrot::SLEEP);
    drawSwing(80, MID_HOOK_Y, MID_BAR_Y, sway);
    drawParrotOnSwing(80 + sway, MID_BAR_Y, 2, pose);
    if (pose == parrot::SLEEP) textCentered(108, 50 - (int)((ms_ / 400) % 3), "z Z", C_NAVY);
    if (saying()) drawBubble(80, INFO_BTN.y, 80);
    else { char b[32]; parrotGoal(b, sizeof b); ui::button(in_, {INFO_BTN, b, nullptr, C_CREAM}); }
    const bool seed = seedShown();
    ui::button(in_, {findBtn(seed), "Find it", nullptr, C_YELLOW});
    ui::button(in_, {dogBtn(seed), "Dog", nullptr, C_ORANGE});
    if (seed)
      { ui::button(in_, {SEED_BTN, nullptr, nullptr, C_PEACH}); blitScaled(SPR_SEED, SEED_BTN.x + 8, SEED_BTN.y + 5, 2); }
  }
  drawBackButton();
}
void Game::parrotGoal(char* out, size_t n) const {   // learned, of those the next look takes; before the first, the words on their way
  const int have = parrot::learnedCount(parrot_), on = parrot::learningCount(parrot_);
  const parrot::Look look = parrot::lookOf(parrot_);
  if (!have && on) snprintf(out, n, "Learning %d", on);
  else if (look >= parrot::CHATTERBOX) snprintf(out, n, "%d words learned", have);
  else snprintf(out, n, "%d of %d words", have, look == parrot::YOUNG ? parrot::CHATTERBOX_WORDS : parrot::YOUNG_WORDS);
}
void Game::drawHatch() {
  if (hatchPhase_ == 2) {   // out: the chick says hello, then the kid names it
    textCentered(80, 24, "A chick!", C_PLUM, 2);
    const int hop = ms_ - hatchMs_ < 600 ? -(int)((600 - (ms_ - hatchMs_)) / 100) : 0;
    drawSwing(80, BIG_HOOK_Y, BIG_BAR_Y, 0);
    blitScaled((ms_ / 300) % 2 ? SPR_PARROT_CHICK_FLAP : SPR_PARROT_CHICK_IDLE, 80 - SPR_PARROT_CHICK_IDLE.w * 3 / 2,
               BIG_BAR_Y - SPR_PARROT_CHICK_IDLE.h * 3 + hop, 3);
    textCentered(80, 112, "Give it a name!", C_DKBROWN);
    if (ms_ - hatchMs_ > OUT_MS) ui::button(in_, {NAME_BTN, "Name me", nullptr, C_GREEN});
    return;
  }
  drawEggCard();
}
void Game::drawEggCard() {
  const bool due = parrot::hatchDue(parrot_, now_);
  textCentered(80, 30, due ? "It is moving!" : "What is inside?", C_PLUM);
  drawSwing(80, BIG_HOOK_Y, BIG_BAR_Y, 0);
  drawParrotOnSwing(80, BIG_BAR_Y, 3, parrot::IDLE);
  if (!due) { textCentered(80, 112, "Come back", C_DKBROWN); textCentered(80, 122, "tomorrow!", C_DKBROWN); }
  else if (hatchPhase_ == 0 && (ms_ / 500) % 2) textCentered(80, 116, "tap the egg", C_DKGRAY);
}

// ---------------------------------------------------------------- naming, on the pup's keyboard
void Game::nameParrot() {
  if (backButton()) { namingParrot_ = false; go(SC_PARROT); return; }
  if (in_.tapInCircle(123, 28, 12)) { setNameBuf(PARROT_NAME_IDEAS[pet::rnd(save_) % 9]); return; }
  if (!ui::keyboard(in_, nameBuf_, nameLen_, namePage_, sizeof nameBuf_)) return;
  parrot::setName(parrot_, nameBuf_); parrotChanged(true);
  namingParrot_ = false; hatchPhase_ = 0; go(SC_PARROT);
  parrotAct_ = parrot::FLAP; parrotActUntil_ = ms_ + 1200; spawn(80, 70, 0, 8);
}

// ---------------------------------------------------------------- what the parrot says
static bool latin(const char* s) {   // a name the parrot can say after "Привіт," with no change (no vocative case)
  return s && *s && utf8::count(s) == (int)strlen(s);
}
static const int BUBBLE_MAX = 120;   // px of text a bubble line holds
static const int FIND_BUBBLE_MAX = 92;   // and in Find it, between the parrot and the glass's edge
bool Game::saying() const { return (say_.word >= 0 || say_.line >= 0 || say_.made.pattern) && os::before(ms_, say_.until); }
void Game::sayText(char* out, size_t n) const {
  const Say& s = say_;
  if (s.word >= 0) {
    const parrot::Word& wd = parrot::WORDS[s.word];
    if (s.flip) { snprintf(out, n, "%s = %s", wd.uk, wd.en); return; }
    char w[40]; utf8::copy(w, sizeof w, wd.uk); learn::uk::capitalFirst(w);
    if (s.count > 1) snprintf(out, n, "%s! %s!", w, w); else snprintf(out, n, "%s!", w);
    return;
  }
  if (s.made.pattern) { parrot::madeText(s.made, s.flip, out, n); return; }
  const parrot::Line& l = LINES[s.line];
  if (s.name[0] && s.line == parrot::L_HELLO) snprintf(out, n, s.flip ? "Hello, %s!" : "Привіт, %s!", s.name);
  else snprintf(out, n, "%s", s.flip ? l.en : l.uk);
}
void Game::sayLayout() {   // what is said, wrapped once, whenever it changes
  char t[96]; sayText(t, sizeof t);
  say_.n = (uint8_t)gfx::wrap(t, screen_ == SC_PARROT_FIND ? FIND_BUBBLE_MAX : BUBBLE_MAX, say_.ln, 2);
  say_.w = (uint8_t)std::max(textWidth(say_.ln[0]), say_.n > 1 ? textWidth(say_.ln[1]) : 0);
}
ui::Box Game::bubbleBox(int cx, int top) const {
  const int bw = std::max(24, say_.w + 10);
  return {cx - bw / 2, top, bw, say_.n == 2 ? 24 : 22};
}
ui::Box Game::roomBubble() const { ui::Box b = bubbleBox(80, 0); b.y = 83 - b.h; return b; }   // above the dog's box (85)
// A line of the bubble. In a made-up one the parrot's Ukrainian words stand out from the English around them.
static void bubbleLine(int cx, int y, const char* s, uint8_t ink, bool mixed) {
  if (!mixed) { textCentered(cx, y, s, ink); return; }
  int x = cx - textWidth(s) / 2;
  while (*s) {
    char part[40]; size_t n = strcspn(s, " "); n += s[n] == ' ';
    memcpy(part, s, n); part[n] = 0; s += n;
    x = text(x, y, part, (uint8_t)part[0] >= 0x80 ? C_PLUM : C_DKBROWN);
  }
}
void Game::drawBubble(int cx, int top, int tipX) {
  ui::Box b = top < 0 ? roomBubble() : bubbleBox(cx, top);
  roundRect(b.x, b.y, b.w, b.h, C_CREAM); frame(b.x, b.y, b.w, b.h, C_DKBROWN);
  if (tipX >= 0) {   // the tip, up to the parrot
    for (int i = 0; i < 3; i++) { hline(tipX - (2 - i), b.y - 1 - i, 2 * (2 - i) + 1, C_CREAM); pixel(tipX - (3 - i), b.y - 1 - i, C_DKBROWN); pixel(tipX + (3 - i), b.y - 1 - i, C_DKBROWN); }
    pixel(tipX, b.y - 4, C_DKBROWN);
  } else {   // a tip to the left, to the parrot beside it
    for (int i = 0; i < 3; i++) { rect(b.x - 1 - i, b.y + b.h / 2 - (2 - i), 1, 2 * (2 - i) + 1, C_CREAM); pixel(b.x - 1 - i, b.y + b.h / 2 - (3 - i), C_DKBROWN); pixel(b.x - 1 - i, b.y + b.h / 2 + (3 - i), C_DKBROWN); }
    pixel(b.x - 4, b.y + b.h / 2, C_DKBROWN);
  }
  if (say_.kept) blitScaled(SPR_SEED, b.x - SPR_SEED.w, b.y - SPR_SEED.h, 2);   // the seed that kept it, on the corner
  const uint8_t ink = say_.flip ? C_NAVY : C_PLUM;
  const bool mixed = say_.made.pattern && !say_.flip;
  for (int i = 0; i < say_.n; i++) bubbleLine(b.x + b.w / 2, b.y + (say_.n == 1 ? (b.h - 8) / 2 : 3 + i * 10), say_.ln[i], ink, mixed);
}
void Game::flipSay() { say_.flip = !say_.flip; sayLayout(); }
void Game::parrotSay(int word, int count, uint32_t holdMs) {
  if (word < 0 || word >= parrot::NUM_WORDS) return;
  say_ = {}; say_.word = (int8_t)word;
  say_.count = (int8_t)(count ? count : parrot::lookOf(parrot_) == parrot::CHICK ? 2 : 1);   // the chick says it twice
  say_.until = ms_ + holdMs; parrotAct_ = parrot::TALK; parrotActUntil_ = ms_ + 900; sayLayout();
}
void Game::parrotLine(int line, const char* name) {
  say_ = {}; say_.line = (int8_t)line;
  if (latin(name)) snprintf(say_.name, sizeof say_.name, "%s", name);
  say_.until = ms_ + SAY_MS; parrotAct_ = parrot::TALK; parrotActUntil_ = ms_ + 900; sayLayout();
}
// In the room the bubble is no button (the room's things stay live under it): the word, then its English.
void Game::roomSayFlip() {
  if (pendingWord_ >= 0 && !os::before(ms_, toastUntil_)) { parrotNames(pendingWord_); pendingWord_ = -1; }   // back from what was tapped (and its toast)
  os::settle(ms_, say_.until, 70000);
  if (saying() && !say_.flip && say_.until - ms_ <= sayMs() / 2) flipSay();
}
// A room thing the kid tapped: the parrot says its word, if it is out of the egg and awake. What the tap did stays.
void Game::parrotNames(int word) {
  if (!parrot_.hatched || parrotAsleep()) return;
  parrotSay(word);
  const parrot::Word& w = parrot::WORDS[word];
  telemetry::emit(svc_, "parrot_object", {telemetry::P("object", w.theme == parrot::TH_ROOM ? w.en : "other")});
}
// One line a Chatterbox makes up, at most once a visit.
bool Game::madeScene() {
  if (roomMade_ || parrot::lookOf(parrot_) < parrot::CHATTERBOX || !(pet::rnd(save_) % 2) || !sayMade()) return false;
  roomMade_ = true; scenes_++;
  return true;
}
// A trick called in the pack's language, that the dog then does.
bool Game::trickScene() {
  if (!(pet::rnd(save_) % 2) || !pet::learnedTrickCount(save_) || dogAct_ == 10) return false;
  const int t = pet::randomLearnedTrick(save_);
  parrotSay(parrot::commandWord(t), 1); startTrickShow(t); scenes_++;
  return true;
}
// A few times a visit: good morning (once a day), one line a Chatterbox makes up, a trick called in the pack's language
// that the dog then does, or the word for what the dog wants.
void Game::parrotScenes() {
  os::settle(ms_, nextSceneMs_, 120000);
  if (!parrot_.hatched || parrotAsleep() || scenes_ >= 3 || saying() || os::before(ms_, nextSceneMs_)) return;
  nextSceneMs_ = ms_ + 40000 + pet::rnd(save_) % 40000;
  const uint16_t today = parrot::today(now_);
  if (parrot::greetDue(parrot_, today)) {
    parrotLine(latin(save_.kidName) ? parrot::L_HELLO : parrot::L_MORNING, save_.kidName); parrot_.greetDay = today; parrotChanged(); scenes_++;
    return;
  }
  if (madeScene()) return;
  if (!save_.hasDog || save_.asleep) return;
  if (trickScene()) return;
  const Want w = pet::computeWant(save_, now_);
  if (w == WANT_FOOD) { parrotSay(parrot::W_BONE); scenes_++; }
  else if (w == WANT_PLAY) { parrotSay(parrot::W_BALL); scenes_++; }
}
// A tap on the parrot on its screen: the chick says a word it knows twice; the young parrot a line, a word or hello to
// the dog; the Chatterbox a line it made up, two times in three. With nothing learned yet, hello.
void Game::parrotTalk() {
  if (parrotAsleep()) { parrotLine(parrot::L_NIGHT); return; }   // sleepy: good night
  lastLine_ = -1;
  const char* made = parrot::lookOf(parrot_) >= parrot::CHATTERBOX && pet::rnd(save_) % 3 ? sayMade() : nullptr;
  lastKind_ = made ? made : sayKnown();
  lastMade_ = say_.made;
  seedUntil_ = ms_ + (made ? MADE_MS : SEED_MS);
  telemetry::emit(svc_, "parrot_tap", {telemetry::P("look", (long)parrot::lookOf(parrot_)), telemetry::P("learned", (long)parrot::learnedCount(parrot_)), telemetry::P("kind", lastKind_)});
}
// Hello to the dog: never twice in a row, and once a visit to the page when grown up.
bool Game::helloDue() const {
  if (!save_.hasDog || !latin(save_.petName)) return false;
  return parrot::lookOf(parrot_) >= parrot::CHATTERBOX ? !helloed_ : strcmp(lastKind_, "hello") != 0;
}
const char* Game::sayKnown() {
  int known[parrot::NUM_WORDS], n = 0;
  for (int w = 0; w < parrot::NUM_WORDS; w++) if (parrot::learned(parrot_, w)) known[n++] = w;
  const bool young = parrot::lookOf(parrot_) >= parrot::YOUNG;
  int r = (int)(pet::rnd(save_) % 3);
  if (r == 1 && !helloDue()) r = pet::rnd(save_) % 2 ? 0 : 2;   // a line or a word takes its turn
  const int line = young ? parrot::pickLine(parrot_, pet::rnd(save_)) : -1;
  if (young && r == 0 && line >= 0) { parrotLine(line); lastLine_ = (int8_t)line; return "line"; }
  if (young && r == 1) { parrotLine(parrot::L_HELLO, save_.petName); helloed_ = true; return "hello"; }
  if (n) { parrotSay(known[pet::rnd(save_) % (uint32_t)n]); return "word"; }
  parrotLine(parrot::L_HELLO);
  return "hello";
}
// A line made up by chance, whole in the bubble in both its forms. About one in twenty is too long and is drawn again.
bool Game::newLine(parrot::Made& m) {
  for (int tries = 0; tries < 40; tries++) {
    if (tries == 20) saidPatterns_ = 0;   // the few patterns left hold only long words
    if (!parrot::makeLine(parrot_, pet::rnd(save_), saidPatterns_, m)) return false;
    bool fits = m.pattern != lastMade_.pattern;   // not the last one again when all were said
    for (bool english : {false, true}) {
      char t[96], ln[3][40]; parrot::madeText(m, english, t, sizeof t);
      fits &= gfx::wrap(t, BUBBLE_MAX, ln, 3) <= 2;
    }
    if (fits) return true;
  }
  return false;
}
// One in four is a line that got a seed. A line's first return is the second made-up one after its seed. Its kind,
// nullptr when there is none to say.
const char* Game::sayMade() {
  parrot::Made m = parrot_.kept[0];
  const bool waits = keptIn_ > 0, back = waits && --keptIn_ == 0;
  const bool kept = back || (!waits && pet::rnd(save_) % 4 == 0 && parrot::pickKept(parrot_, pet::rnd(save_), m)
                    && m.pattern != lastMade_.pattern);   // never twice in a row
  if (!kept && !newLine(m)) return nullptr;
  saidPatterns_ |= parrot::saidBit(m);
  say_ = {}; say_.made = m; say_.kept = kept;
  say_.until = ms_ + MADE_MS; parrotAct_ = parrot::TALK; parrotActUntil_ = ms_ + 900; sayLayout();
  return kept ? "kept" : "made";
}
void Game::parrotGrew(int before) {
  if (parrot::lookOf(parrot_) == before) return;
  parrotStage(svc_, parrot::lookOf(parrot_)); toast("Your parrot grew!", 4000); parrotChanged();
  nextSceneMs_ = ms_ + 5000;   // no bubble under the news
}
void Game::wordRight(int w) {
  const int look = parrot::lookOf(parrot_);
  if (parrot::right(parrot_, w, now_)) {
    telemetry::emit(svc_, "parrot_word_learned", {telemetry::P("learned", (long)parrot::learnedCount(parrot_))});
    char t[48]; snprintf(t, sizeof t, "%s = %s!", parrot::WORDS[w].uk, parrot::WORDS[w].en);   // which one
    if (textWidth(t) > 140) snprintf(t, sizeof t, "New: %s!", parrot::WORDS[w].uk);
    toast(t);
  }
  parrotGrew(look);
  parrotChanged();
}

// ---------------------------------------------------------------- word pictures (Find it)
static const PackedSprite* const WORD_ART[parrot::NUM_WORDS] = {
  &SPR_BALL, &SPR_BOWL, &SPR_WORD_WINDOW, &SPR_WORD_DOOR, &SPR_LAMP_ON, &SPR_WORD_RUG, &SPR_WORD_SHELF, nullptr,
  nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,   // the dog's commands: no pictures
  &SPR_BONE, &SPR_COOKIE, &SPR_CAKE, &SPR_WORD_APPLE, &SPR_WORD_CARROT, &SPR_WORD_MILK, &SPR_WORD_CHEESE, &SPR_WORD_FISH,
  &SPR_WORD_CAT, &SPR_WORD_MOUSE, &SPR_WORD_FROG, &SPR_WORD_DUCK, &SPR_PARROT_YOUNG_IDLE, &SPR_BEE, &SPR_BUTTERFLY0, &SPR_SQUIRREL,
  nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,   // colours: a splash
  nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,   // numbers: dots
  &SPR_WORD_HAT, &SPR_WORD_SCARF, &SPR_WORD_SHIRT, &SPR_WORD_PANTS, &SPR_WORD_DRESS, &SPR_WORD_SOCK, &SPR_WORD_BOOT, &SPR_WORD_MITTEN,
  &SPR_WORD_HEAD, &SPR_WORD_EYE, &SPR_WORD_EAR, &SPR_WORD_NOSE, &SPR_WORD_MOUTH, &SPR_WORD_HAND, &SPR_WORD_LEG, &SPR_WORD_TAIL,
  &SPR_WORD_SUN, &SPR_WORD_MOON, &SPR_WORD_STAR, &SPR_WORD_CLOUD, &SPR_WORD_RAIN, &SPR_WORD_SNOW, &SPR_WORD_TREE, &SPR_WORD_FLOWER,
  &SPR_WORD_BOOK, &SPR_WORD_TABLE, &SPR_WORD_CHAIR, &SPR_WORD_BED, &SPR_WORD_KEY, &SPR_WORD_CLOCK, &SPR_WORD_UMBRELLA, &SPR_WORD_PRESENT,
  &SPR_WORD_CAR, &SPR_WORD_BUS, &SPR_WORD_TRAIN, &SPR_WORD_PLANE, &SPR_WORD_BOAT, &SPR_WORD_BIKE, &SPR_WORD_ROCKET, &SPR_WORD_TRACTOR,
  &SPR_WORD_COW, &SPR_WORD_HORSE, &SPR_WORD_PIG, &SPR_WORD_HEN, &SPR_WORD_SHEEP, &SPR_WORD_RABBIT, &SPR_WORD_BEAR, &SPR_WORD_FOX,
};
static const uint8_t WORD_COLOR[8] = {C_RED, C_NAVY, C_YELLOW, C_GREEN, C_WHITE, C_BLACK, C_PINK, C_ORANGE};
static void drawCount(int n, int cx, int cy) {   // that many dots, in rows of four
  const int rows = n > 4 ? 2 : 1;
  for (int i = 0; i < n; i++) {
    const int inRow = rows == 1 ? n : (i < 4 ? 4 : n - 4), col = rows == 1 ? i : i % 4, row = rows == 1 ? 0 : i / 4;
    circle(cx - (inRow - 1) * 4 + col * 8, cy - (rows - 1) * 4 + row * 8, 3, C_PLUM);
  }
}
void Game::drawWordPic(int w, int cx, int cy) {
  if (w == parrot::W_DOG) { const PackedSprite& d = DOG_PORTRAIT_SMALL[save_.breed]; blitScaled(d, cx - d.w, cy - d.h, 2); return; }
  if (w >= parrot::W_RED && w <= parrot::W_ORANGE) {   // a splash of the colour
    rect(cx - 11, cy - 8, 22, 16, C_DKBROWN); rect(cx - 10, cy - 7, 20, 14, WORD_COLOR[w - parrot::W_RED]);
    return;
  }
  if (w >= parrot::W_ONE && w <= parrot::W_EIGHT) { drawCount(w - parrot::W_ONE + 1, cx, cy); return; }
  const PackedSprite* f = WORD_ART[w];
  if (!f) return;
  if (f == &SPR_BUTTERFLY0 && (ms_ / 250) % 2) f = &SPR_BUTTERFLY1;   // it flaps: a butterfly, not a shape
  const int k = f->w <= 16 && f->h <= 15 ? 2 : 1;
  blitScaled(*f, cx - f->w * k / 2, cy - f->h * k / 2, k);
}

// ---------------------------------------------------------------- Find it: the parrot names, the kid finds
static const ui::Box FIND_PIC[3] = {{16, 76, 40, 36}, {60, 76, 40, 36}, {104, 76, 40, 36}};
static const ui::Box AGAIN_BTN = {50, 118, 60, 22};
static const uint32_t FIND_NEXT_MS = 800, WIGGLE_MS = 700, WIGGLE_EVERY_MS = 2500;
void Game::startFind() {
  parrot::pickRound(parrot_, parrot::today(now_), pet::rnd(save_), find_, parrot::ROUND);
  findAt_ = findRight_ = findFirst_ = 0; go(SC_PARROT_FIND); nextFind();
}
void Game::nextFind() {   // the word and two others of its theme, in a random order
  missed_ = false; findWiggle_ = findGot_ = -1;
  const int w = find_[findAt_];
  const uint32_t a = pet::rnd(save_), b = pet::rnd(save_);
  int8_t others[2]; parrot::pickOthers(w, a, b, others);
  const int at = (int)(pet::rnd(save_) % 3);
  int k = 0;
  for (int i = 0; i < 3; i++) findOpt_[i] = i == at ? (int8_t)w : others[k++];
  parrotSay(w, 1, 600000);   // the word stays up for the whole question
  findMs_ = ms_;
}
void Game::updateFind() {
  if (backButton()) { go(SC_PARROT); return; }
  if (findAt_ >= parrot::ROUND) {
    if (ui::clicked(in_, AGAIN_BTN)) startFind();
    return;
  }
  if (findGot_ >= 0) {   // right: a moment to see it, then the next word
    if (ms_ - findMs_ >= FIND_NEXT_MS) {
      if (++findAt_ < parrot::ROUND) nextFind();
      else {
        say_ = {};
        const uint32_t paid = skills::earnForPlay(book_, wallet_, now_, findRight_ == parrot::ROUND ? 2 : 1);
        roundStars_ = (int)paid; findMs_ = ms_; sound(SND_HAPPY); spawn(80, 60, 4, 12);
        telemetry::emit(svc_, "parrot_find", {telemetry::P("right", (long)findRight_), telemetry::P("of", (long)parrot::ROUND)});
      }
    }
    return;
  }
  for (int i = 0; i < 3; i++) {
    if (!tapBox(in_, FIND_PIC[i])) continue;
    if (findOpt_[i] == find_[findAt_]) {
      findGot_ = (int8_t)i; findMs_ = ms_; spawn(FIND_PIC[i].x + 20, FIND_PIC[i].y + 18, 0, 5);
      if (!missed_) { findRight_++; findFirst_ |= (uint8_t)(1u << findAt_); wordRight(find_[findAt_]); }
    } else {   // nothing lost: the parrot says it again; the right one is marked and wiggles until it is tapped
      missed_ = true; findMs_ = ms_;
      for (int j = 0; j < 3; j++) if (findOpt_[j] == find_[findAt_]) findWiggle_ = (int8_t)j;
      parrotSay(find_[findAt_], 2, 600000);
    }
    return;
  }
}
void Game::drawFind() {
  clear(C_WALL);
  if (findAt_ >= parrot::ROUND) {
    char b[32]; snprintf(b, sizeof b, "All %d found!", parrot::ROUND);   // every word is found; the dots say how
    textCentered(80, 34, b, C_PLUM, 1);
    drawFindDots(44);
    const bool more = parrot::moreTomorrow(parrot_, parrot::today(now_));
    if (more) textCentered(80, 108, "More tomorrow!", C_DKBROWN);
    blitScaled(parrotFrame(parrot::lookOf(parrot_), (ms_ / 300) % 2 ? parrot::FLAP : parrot::IDLE), 64, 54, 2);
    if (roundStars_) { snprintf(b, sizeof b, "+%d star%s", roundStars_, roundStars_ == 1 ? "" : "s"); blit(SPR_STAR, 56, 98 - 4); text(66, 98 - 4, b, C_DKBROWN); }
    else if (!more) textCentered(80, 98 - 4, "More stars tomorrow!", C_DKBROWN);   // the day's stars for play are used up
    ui::button(in_, {AGAIN_BTN, "Again", nullptr, C_YELLOW});
    drawBackButton();
    return;
  }
  const PackedSprite& bird = parrotFrame(parrot::lookOf(parrot_), parrot::TALK);
  drawBubble(100, 46, -1);   // this low, the glass is wide enough for the longest word and the parrot side by side
  blitScaled(bird, 28 - bird.w, 70 - bird.h * 2, 2);
  for (int i = 0; i < 3; i++) {
    const ui::Box& b = FIND_PIC[i];
    const bool got = findGot_ == i, mark = findWiggle_ == i && !got, wig = mark && (ms_ - findMs_) % WIGGLE_EVERY_MS < WIGGLE_MS;
    const int dx = wig ? ((ms_ / 80) % 2 ? 2 : -2) : 0;
    if (mark) roundRect(b.x + dx - 2, b.y - 2, b.w + 4, b.h + 4, C_ORANGE);   // as its dot will be: found after a miss
    roundRect(b.x + dx, b.y, b.w, b.h, got ? C_GREEN : C_SKY); frame(b.x + dx, b.y, b.w, b.h, got ? C_DKGREEN : C_DKBROWN);
    drawWordPic(findOpt_[i], b.x + dx + b.w / 2, b.y + b.h / 2);
  }
  drawFindDots(122);
  drawBackButton();
}

void Game::drawFindDots(int y) {   // the round: green found first try, orange found after a miss, grey to come
  for (int i = 0; i < parrot::ROUND; i++) {
    const bool done = i < findAt_ || (i == findAt_ && findGot_ >= 0);
    circle(60 + i * 8, y, 2, !done ? C_LTGRAY : findFirst_ & (1u << i) ? C_GREEN : C_ORANGE);
  }
}

// ---------------------------------------------------------------- Tell the dog: commands in the pack's language
static const int TELL_DOG_X = 66, TELL_DOG_BASE = 72, TELL_PROMPTS = 4;
static const ui::Box TILE[3] = {{40, 76, 80, 22}, {40, 100, 80, 22}, {40, 124, 80, 22}};
void Game::startTellDog() {
  dogAt_ = 0; dogTrick_ = -1; go(SC_PARROT_DOG);
  const int t = pet::randomLearnedTrick(save_);
  dogDid_ = (int8_t)t; dogPhase_ = 0; dogMs_ = ms_;   // the parrot shows one first
  parrotSay(parrot::commandWord(t), 1, 2600);
}
void Game::nextTellDog() {   // a learned trick, not the last one if there is another; its tile among up to two others
  const int n = pet::learnedTrickCount(save_);
  int t; do { t = pet::randomLearnedTrick(save_); } while (n > 1 && t == dogTrick_);
  dogTrick_ = (int8_t)t; dogDid_ = -1; dogPhase_ = 1; dogMs_ = ms_; missed_ = false;
  int8_t pool[NUM_TRICKS]; int m = 0;
  for (int o = 0; o < NUM_TRICKS; o++) if (o != t && pet::trickLearned(save_, o)) pool[m++] = (int8_t)o;
  for (int i = m - 1; i > 0; i--) { const int j = (int)(pet::rnd(save_) % (uint32_t)(i + 1)); int8_t x = pool[i]; pool[i] = pool[j]; pool[j] = x; }
  dogTileN_ = (uint8_t)(1 + (m < 2 ? m : 2));
  const int at = (int)(pet::rnd(save_) % dogTileN_);
  for (int i = 0, k = 0; i < dogTileN_; i++) dogTiles_[i] = i == at ? (int8_t)t : pool[k++];
}
void Game::updateTellDog() {
  if (backButton()) { go(SC_PARROT); return; }
  if (dogPhase_ == 0) { if (ms_ - dogMs_ >= 2600) nextTellDog(); return; }
  if (dogPhase_ == 3) { if (ui::clicked(in_, AGAIN_BTN)) startTellDog(); return; }
  if (dogPhase_ == 2) {   // the dog does the tile picked
    if (ms_ - dogMs_ < 1800) return;
    if (dogDid_ != dogTrick_) { dogPhase_ = 1; dogDid_ = -1; return; }   // the prompt stays
    if (++dogAt_ >= TELL_PROMPTS) { dogPhase_ = 3; dogMs_ = ms_; sound(SND_HAPPY); spawn(80, 50, 4, 10); }
    else nextTellDog();
    return;
  }
  for (int i = 0; i < dogTileN_; i++) {
    if (!tapBox(in_, TILE[i])) continue;
    const bool right = dogTiles_[i] == dogTrick_;
    dogDid_ = dogTiles_[i]; dogPhase_ = 2; dogMs_ = ms_;
    if (right) { spawn(80, 50, 0, 5); if (!missed_) wordRight(parrot::commandWord(dogTrick_)); }
    missed_ |= !right;
    telemetry::emit(svc_, "parrot_tell_dog", {telemetry::P("right", (long)right)});
    return;
  }
}
void Game::drawTellDog() {
  clear(C_WALL);
  bool flip = false;
  const int pose = dogPhase_ == 0 || dogPhase_ == 2 ? trickPose(flip, TELL_DOG_X, TELL_DOG_BASE, dogDid_) : (dogPhase_ == 3 ? P_JUMP : P_LISTEN);
  drawDog(TELL_DOG_X, TELL_DOG_BASE, (dogPhase_ == 3 && (ms_ / 250) % 2) ? P_IDLE1 : pose, flip);
  char b[48];
  if (dogPhase_ == 0) {   // the parrot calls it, the dog does it
    const PackedSprite& bird = parrotFrame(parrot::lookOf(parrot_), parrot::TALK);
    blitScaled(bird, 44 - bird.w, 120 - bird.h * 2, 2);
    drawBubble(100, 92, -1);
  } else if (dogPhase_ == 3) {
    snprintf(b, sizeof b, "Good job, %s!", save_.petName); textCentered(80, 84, b, C_PLUM);
    ui::button(in_, {AGAIN_BTN, "Again", nullptr, C_YELLOW});
  } else {
    snprintf(b, sizeof b, "Tell %s", save_.petName); textCentered(80, 28, b, C_PLUM);
    snprintf(b, sizeof b, "to %s!", parrot::WORDS[parrot::commandWord(dogTrick_)].en); textCentered(80, 37, b, C_PLUM);
    for (int i = 0; i < dogTileN_; i++) {
      char w[32]; utf8::copy(w, sizeof w, parrot::WORDS[parrot::commandWord(dogTiles_[i])].uk); learn::uk::capitalFirst(w);
      const bool on = dogPhase_ == 2 && dogTiles_[i] == dogDid_;
      ui::button(in_, {TILE[i], w, nullptr, on ? (dogDid_ == dogTrick_ ? C_GREEN : C_PEACH) : C_CREAM});
    }
  }
  drawBackButton();
}

// ---------------------------------------------------------------- the words list
static const int WORDS_A_PAGE = 4;
void Game::openWords() { wordsPage_ = (uint8_t)(parrot::firstToLearn(parrot_) / WORDS_A_PAGE); go(SC_PARROT_WORDS); }
static const ui::Box PREV_BTN = {32, 122, 24, 22}, NEXT_BTN = {104, 122, 24, 22};
void Game::updateParrotWords() {
  if (backButton()) { go(SC_PARROT); return; }
  const int pages = (parrot::NUM_WORDS + WORDS_A_PAGE - 1) / WORDS_A_PAGE;
  if (ui::clicked(in_, PREV_BTN)) wordsPage_ = (uint8_t)((wordsPage_ + pages - 1) % pages);
  else if (ui::clicked(in_, NEXT_BTN)) wordsPage_ = (uint8_t)((wordsPage_ + 1) % pages);
}
void Game::drawParrotWords() {
  clear(C_WALL);
  char b[32]; const int n = parrot::learnedCount(parrot_);
  snprintf(b, sizeof b, "%d learned", n); textCentered(80, 28, b, C_PLUM);
  for (int i = 0; i < WORDS_A_PAGE; i++) {
    const int w = wordsPage_ * WORDS_A_PAGE + i;
    if (w >= parrot::NUM_WORDS) break;
    const int y = 42 + i * 19; const bool got = parrot::learned(parrot_, w);
    textCentered(80, y, parrot::WORDS[w].uk, got ? C_NAVY : C_DKGRAY);
    textCentered(80, y + 9, parrot::WORDS[w].en, C_SLATE);
    if (got) blit(SPR_CHECK, 80 - textWidth(parrot::WORDS[w].uk) / 2 - 11, y + 1);
    else for (int d = 0; d < parrot::LEARN_DAYS; d++)   // a dot a day it was found, of the days it takes
      circle(80 + textWidth(parrot::WORDS[w].uk) / 2 + 6 + d * 6, y + 3, 2, d < parrot::hits(parrot_, w) ? C_GREEN : C_LTGRAY);
  }
  const int pages = (parrot::NUM_WORDS + WORDS_A_PAGE - 1) / WORDS_A_PAGE;
  snprintf(b, sizeof b, "%d/%d", wordsPage_ + 1, pages); textCentered(80, 129, b, C_DKBROWN);
  ui::button(in_, {PREV_BTN, "<", nullptr, C_ORANGE});
  ui::button(in_, {NEXT_BTN, ">", nullptr, C_ORANGE});
  drawBackButton();
}

// ---------------------------------------------------------------- test hooks
void Game::parrotDebug() const {
  char t[96] = ""; if (saying()) sayText(t, sizeof t);
  printf("parrot: here=%d look=%d hatched=%d named=%d hatch_due=%d asleep=%d pose=%d phase=%d name=%s learned=%d say=\"%s\" "
         "find_at=%d find_right=%d find_word=%d dog_phase=%d dog_trick=%d seeds=%d made=%d kept=%d,%d,%d,%d\n", parrotHere(),
         (int)parrot::lookOf(parrot_), parrot_.hatched, parrot::named(parrot_), parrot::hatchDue(parrot_, now_),
         parrotAsleep(), parrotPose(), hatchPhase_, parrot_.name, parrot::learnedCount(parrot_), t, findAt_, findRight_,
         findAt_ < parrot::ROUND ? find_[findAt_] : -1, dogPhase_, dogTrick_, parrot::seedsLeft(parrot_, parrot::today(now_)),
         saying() ? say_.made.pattern : 0, parrot_.kept[0].pattern, parrot_.kept[1].pattern, parrot_.kept[2].pattern, parrot_.kept[3].pattern);
}
bool Game::parrotDebugCmd(const char* cmd) {   // "egg": an egg today; "hatchday": an egg from yesterday; "chick", "young"
  if (!strcmp(cmd, "egg")) parrot::eggCame(parrot_, now_);
  else if (!strcmp(cmd, "hatchday")) { parrot::eggCame(parrot_, now_ - 86400); }
  else if (!strcmp(cmd, "chick") || !strcmp(cmd, "young")) {
    parrot::eggCame(parrot_, now_ - 86400); parrot::hatch(parrot_); parrot::setName(parrot_, "Kiwi");
    if (cmd[0] == 'y') parrot_.look = parrot::YOUNG;
  } else if (!strncmp(cmd, "words ", 6)) {   // the first N words learned, three days ago
    const uint16_t today = parrot::today(now_);
    for (int w = 0; w < parrot::NUM_WORDS && w < atoi(cmd + 6); w++) { parrot::hits(parrot_, w) = parrot::LEARN_DAYS; parrot::lastDay(parrot_, w) = (uint16_t)(today - 3); }
  } else if (!strcmp(cmd, "find")) { startFind(); return true; }
  else if (!strcmp(cmd, "telldog")) { startTellDog(); return true; }
  else if (!strcmp(cmd, "parrotwords")) { openWords(); return true; }
  else return false;
  parrotChanged();
  return true;
}
