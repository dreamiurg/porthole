#include "shell.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "launcher.h"
#include "lines_writer.h"
#include "news_entries.h"
#include "save.h"
#include "shell_sprites.h"
#include "telemetry_queue.h"

using namespace gfx;
using shell::Record;

// A board from before the wizard has profiles and no answers: it never sees the wizard, and plays on as "My kids".
// A record from a newer firmware is an answer too: it is never written over.
static bool setupKnown(shell::Store& st, shell::Setup& s, bool hasProfiles) {
  if (shell::loadSetup(st, s) || shell::newerSetup(st)) return true;   // a corrupt one of ours is rewritten
  if (hasProfiles) shell::saveSetup(st, s);
  return hasProfiles;   // a write that failed never opens the wizard either
}
// An Admin switch's one byte in "sys": a stored 1 is on, anything else (no key too) off.
static bool storedOn(shell::Store& st, const char* key) {
  uint8_t v = 0;
  return st.load("sys", key, &v, 1) == 1 && v == 1;
}
void Shell::begin(shell::Store& st, App* const* apps, int nApps, shell::System* sys, const uint8_t* ids) {
  st_ = real_ = &st; demoStore_.attach(&st); demo_ = false; bootSec_ = 0; sys_ = sys; apps_ = apps; nApps_ = nApps < MAX_APPS ? nApps : MAX_APPS; app_ = nullptr; active_ = target_ = -1;
  for (bool& o : opened_) o = false;
  activity_ = {};   // a boot is someone there: the first update counts as activity
  for (int k = 0; k < nApps_; k++) ids_[k] = ids ? ids[k] : (uint8_t)(k + 1);
  gamesOff_ = shell::loadGamesOff(st);
  shell::loadAll(st, prof_);
  limits_ = shell::loadLimits(st); limitsOn_ = shell::loadLimitsOn(st); window_ = shell::loadPlayWindow(st, &windowSet_); allowance_.stop(); adminPage_ = 0;
  uint8_t l = shell::LIGHT_AUTO; st.load("sys", "lite", &l, 1);   // nothing saved yet (or a stray value): Auto
  light_ = l < shell::LIGHT_COUNT ? (shell::Light)l : shell::LIGHT_AUTO;
  if (st.load("sys", "admin", &adminPin_, sizeof adminPin_) != sizeof adminPin_) adminPin_ = 0;   // a stray size is no code
  uint8_t sound = 1; sound_ = st.load("sys", "sound", &sound, 1) != 1 || sound != 0;
  warmupOn_ = storedOn(st, "warmup");
  uint8_t face = 1; faceDownOn_ = st.load("device", "facedown", &face, 1) != 1 || face != 0;   // missing: on
  faceDown_.reset();
  quiz_ = nullptr; warm_ = false; owed_ = 0;
  for (int k = 0; k < nApps_; k++) if (apps_[k]->quiz()) quiz_ = apps_[k];
  if (adminPin_ > 10000) adminPin_ = 0;
  locks_ = shell::loadPinLocks(st);
  setupSaved_ = setupKnown(st, setup_, prof_.count() > 0);
  wizard_ = false;
  if (sys_) sys_->info(info_);
  if (storedOn(st, "demo")) enterMode(true); else land();
  gate_.closed = false;   // boot: no finger to guard against
}
void Shell::land() {   // a fresh device asks the grown-up first; once that is done, no profile left means making one
  if (real_->shut()) { go(SH_SHUT); return; }   // the kids are in there: never the wizard, as on a new board
  if (prof_.count()) go(SH_PICK); else if (!setupSaved_) setupStart(); else startNew();
}
bool Shell::kidsHere() const {
  for (int id = 0; id < MAX_PROFILES; id++) if (prof_.used[id] && shell::limitedAge(prof_.rec[id].age, setup_.teens)) return true;
  return false;
}
uint32_t Shell::lastSeen() const {
  uint32_t t = 0;
  for (int id = 0; id < MAX_PROFILES; id++) if (prof_.used[id] && prof_.rec[id].lastPlayed > t) t = prof_.rec[id].lastPlayed;
  return t;
}
// The wizard's steps include screens of its own and a few it borrows; anywhere else it is over.
bool Shell::wizardStep(Screen s) {
  static_assert(SH_SETUP_TIME == SH_SETUP_WHO + 1 && SH_SETUP_CODE == SH_SETUP_WHO + 2 && SH_SETUP_DONE == SH_SETUP_WHO + 3, "the wizard's own screens in a row");
  static_assert(SH_SYS_PASS == SH_SYS_WIFI + 1 && SH_SYS_JOIN == SH_SYS_WIFI + 2, "the wifi screens in a row");
  return s == SH_NAME || (s >= SH_SETUP_WHO && s <= SH_SETUP_DONE) || (s >= SH_SYS_WIFI && s <= SH_SYS_JOIN) || s == SH_SYS_PIN_SET || s == SH_SYS_PIN_AGAIN;
}
// The New screens a player's page opens in edit mode (Shell::edit); anywhere else the edit is over.
bool Shell::editStep(Screen s) { return s == SH_NAME || s == SH_AVATAR || s == SH_AGE || s == SH_PIN_SET || s == SH_PIN_AGAIN || s == SH_DELETE; }
void Shell::go(Screen s) {
  if (demo_ && s == SH_PICK) s = SH_LAUNCHER;   // demo mode has one guest and no picker: "back" is the games
  const Screen screen0 = screen_;
  if (!wizardStep(s)) wizard_ = false;
  screen_ = s; screenMs_ = ms_; titleMs_ = 0; toastUntil_ = pinWrongUntil_ = pinCalmUntil_ = pinNudgeUntil_ = ms_; in_.tap = in_.pressed = in_.longPress = false;   // a tap acts on one screen only
  const bool pad = (s >= SH_PIN_SET && s <= SH_PIN) || (s >= SH_SYS_PIN && s <= SH_SYS_PIN_AGAIN);
  // A keypad, and the faces after the name's OK, take a quick tap away from the finger that opened them (os/api/ui.h).
  if (pad || (s == SH_AVATAR && screen0 == SH_NAME)) gate_.shownAt(ms_, in_.x, in_.y); else gate_.shown(ms_);
  grownUpNew_ &= s != SH_PICK;
  editing_ &= editStep(s);
  if (s == SH_PICK && active_ >= 0) { active_ = -1; telemetry::player(""); }   // nobody is playing while the picker shows
  if (s == SH_SYS_INFO || s == SH_SYS_UPD || s == SH_SYS_ABOUT) { sys_->info(info_); upd_ = sys_->status(); }   // drawn before their first update
}
void Shell::toast(const char* s) { snprintf(toast_, sizeof toast_, "%s", s); toastUntil_ = ms_ + 1500; }

using ScreenFn = void (Shell::*)();
void Shell::update(uint32_t nowSec, uint32_t ms, const Input& in) {
  static const ScreenFn UPDATE[] = {&Shell::updatePick, &Shell::updateName, &Shell::updateAvatar, &Shell::updateAge, &Shell::updatePin,
    &Shell::updatePin, &Shell::updatePin, &Shell::updateDelete, &Shell::updateNoDelete, &Shell::updateLauncher, &Shell::updateRest,
    &Shell::updateNews, &Shell::updateSysInfo, &Shell::updateSysUpd, &Shell::updateSysWifi, &Shell::updateSysPass,
    &Shell::updateSysJoin, &Shell::updateSysHome, &Shell::updateSysAddr, &Shell::updateSysFind, &Shell::updateLight, &Shell::updateSysAdmin, &Shell::updateSysPin, &Shell::updateSysPin,
    &Shell::updateSysPin, &Shell::updateSysConfirm, &Shell::updateSysConfirm, &Shell::updateSysPlayers, &Shell::updateSysPlayerPin, &Shell::updateSysPlayer,
    &Shell::updateSysClock, &Shell::updateSysTime, &Shell::updateSysWindow, &Shell::updateSysAllowance,
    &Shell::updateSysZone, &Shell::updateSysZoneSearch, &Shell::updateSysGames, &Shell::updateSysAbout, &Shell::updateSysSetupAgain,
    &Shell::updateSetupWho, &Shell::updateSetupTime, &Shell::updateSetupCode, &Shell::updateSetupDone, &Shell::updateShut, &Shell::updateShow, &Shell::updateApp};
  static_assert(sizeof UPDATE / sizeof UPDATE[0] == SH_APP + 1, "one update per screen, in Screen order");
  now_ = nowSec; ms_ = ms; in_ = in; allowance_.tick(ms_);
  if (!bootSec_) bootSec_ = now_;
  if (clockBack_) { clockBack_ = false; shell::restAhead(*st_, prof_, now_); }
  // None is ever set more than 2 s ahead. Without this a screen left alone for 24.8 days shows its old ones again.
  uint32_t* const timers[] = {&toastUntil_, &pinWrongUntil_, &pinCalmUntil_, &pinNudgeUntil_};
  for (uint32_t* t : timers) os::settle(ms_, *t, 60000);
  activity_.step(in, in.down, ms);
  layDown();
  if (activity_.idleMs(ms_) == 0) {   // someone is here: REST_SEC since the last time was a break, wherever it was spent
    // (a game left open keeps lastPlayed moving, so select()'s recharge would never see it)
    if (active_ >= 0 && ms_ - activeMs_ >= shell::REST_SEC * 1000u && !shell::resting(rec(), now_) && rec().playSec) {
      rec().playSec = 0; shell::saveRecord(*st_, prof_, active_);
    }
    activeMs_ = ms_;
  }
  gate_.filter(in_, ms_);   // the game's screens count as one: it gates its own
  if (guardScreenTime()) return;
  const ScreenFn fn = UPDATE[screen_];   // never (this->*TABLE[i])(): gcc 13.3/14.2 -fsanitize=bounds on aarch64 miscompiles it
  (this->*fn)();
}
// Laid face down and still (os/facedown.h): the strip hold's sleep, from any screen, a game's included (its save goes
// first). Not while an update downloads; the firmware's own refusals (a radio job, the update screen) hold it as they
// hold the strip's.
void Shell::layDown() {
  if (!faceDown_.step(in_, ms_) || !faceDownOn_ || !sys_ || sys_->status().state == shell::UP_DOWNLOADING) return;
  if (screen_ == SH_APP) flushApp(true);
  sleep_ = slept_ = true;
}
void Shell::render() {
  static const ScreenFn DRAW[] = {&Shell::drawPick, &Shell::drawName, &Shell::drawAvatar, &Shell::drawAge, &Shell::drawPin,
    &Shell::drawPin, &Shell::drawPin, &Shell::drawDelete, &Shell::drawNoDelete, &Shell::drawLauncher, &Shell::drawRest,
    &Shell::drawNews, &Shell::drawSysInfo, &Shell::drawSysUpd, &Shell::drawSysWifi, &Shell::drawSysPass,
    &Shell::drawSysJoin, &Shell::drawSysHome, &Shell::drawSysAddr, &Shell::drawSysFind, &Shell::drawLight, &Shell::drawSysAdmin, &Shell::drawSysPin, &Shell::drawSysPin,
    &Shell::drawSysPin, &Shell::drawSysConfirm, &Shell::drawSysConfirm, &Shell::drawSysPlayers, &Shell::drawSysPlayerPin, &Shell::drawSysPlayer,
    &Shell::drawSysClock, &Shell::drawSysTime, &Shell::drawSysWindow, &Shell::drawSysAllowance,
    &Shell::drawSysZone, &Shell::drawSysZoneSearch, &Shell::drawSysGames, &Shell::drawSysAbout, &Shell::drawSysSetupAgain,
    &Shell::drawSetupWho, &Shell::drawSetupTime, &Shell::drawSetupCode, &Shell::drawSetupDone, &Shell::drawShut, &Shell::drawShow, &Shell::drawApp};
  static_assert(sizeof DRAW / sizeof DRAW[0] == SH_APP + 1, "one draw per screen, in Screen order");
  const ScreenFn fn = DRAW[screen_];     // see update()
  (this->*fn)();
  bool pinScreen = (screen_ >= SH_PIN_SET && screen_ <= SH_PIN) || (screen_ >= SH_SYS_PIN && screen_ <= SH_SYS_PIN_AGAIN);
  if (os::before(ms_, toastUntil_) && !pinScreen && adultScreen()) drawSysToast();
  else if (os::before(ms_, toastUntil_) && !pinScreen && surface() == SURFACE_INDEXED) ui::toast(toast_);   // gfx::fb is not on the glass under an RGB565 game
}
Tint Shell::tint() const {   // the game's light, or the clock's: a night game never hands back to a daylight launcher
  if (screen_ == SH_APP) return shown().tint();
  if (light_ != shell::LIGHT_AUTO) return TINT_DAY;   // a picked brightness is daylight on every screen, resting too
  Tint t = clockTint(now_);
  return screen_ == SH_REST && t == TINT_DAY ? TINT_EVENING : t;   // resting is never broad daylight
}
// One switch for the whole device, in the grown-ups' Admin menu: kids never reach for the buzzer, so the launcher has no
// mute button. A profile's old `muted` byte stays in its record (append-only) and is no longer read.
bool Shell::soundOn(uint32_t ms) { return screen_ == SH_APP && shown().soundOn(ms) && sound_; }

// ---------------------------------------------------------------- flow
void Shell::startNew() {
  memset(&draft_, 0, sizeof draft_); nameLen_ = 0; name_[0] = 0; namePage_ = 0; creating_ = true;
  go(SH_NAME);
}
// Deleting always takes a code (a parent decision of 2026-11-09: two long presses by a small kid must not delete a
// profile): the kid's own, or the grown-up's from "Admin" on that pad; with no kid code, the grown-up's; with
// neither, nobody can, and a card says who can fix that.
// A grown-up's (or an unlimited teen's) profile with no code of its own is behind the grown-up code where kids play,
// so a kid out of time cannot open it instead.
void Shell::choose(int id, bool del) {
  target_ = id; deleting_ = del;
  if (prof_.rec[id].pin) { resetPin(); go(SH_PIN); }
  else if (!del && adminPin_ && kidsHere() && !shell::limitedAge(prof_.rec[id].age, setup_.teens)) askAdmin(SH_LAUNCHER);
  else if (!del) select(id);
  else if (adminPin_) askAdmin(SH_DELETE);
  else go(SH_NO_DELETE);
}
void Shell::authorized() {
  if (!deleting_) { select(target_); return; }
  holdTop_ = in_.y >= 80; go(SH_DELETE);   // the finger (long press or the code's last digit) is where "No" is safe
}
shell::PlayWindow Shell::playWindow() const {
  shell::PlayWindow w = window_;
  if (!windowSet_ && shell::firstDay(prof_, now_)) w.enabled = 0;
  return w;
}
// One kid's stamps across a time fix (Shell::clockMoved), so it is no break and no rest; true if any moved.
static bool moveStamps(shell::Record& r, uint32_t from, uint32_t to, uint32_t bootSec) {
  if (to < from) {   // back: every stamp ahead of the new clock
    const bool played = r.lastPlayed > to, rest = r.restUntil > to;
    if (played) r.lastPlayed -= from - to;
    if (rest) r.restUntil -= from - to;
    return played || rest;
  }
  // Forward: only what this boot stamped (not what a clock once ahead wrote); time off before the boot really passed.
  if (!bootSec || r.lastPlayed < bootSec || r.lastPlayed > from) return false;
  if (shell::resting(r, from) && r.restUntil - shell::REST_SEC >= bootSec) r.restUntil += to - from;   // begun this boot
  r.lastPlayed += to - from;
  return true;
}
void Shell::clockMoved(uint32_t from, uint32_t to) {   // a new board is set up before wifi sets its clock
  for (int id = 0; id < MAX_PROFILES; id++)
    if (prof_.used[id] && moveStamps(prof_.rec[id], from, to, bootSec_)) shell::saveRecord(*st_, prof_, id);
  if (bootSec_ && to > from) bootSec_ += to - from;
  else if (bootSec_ > to)   // back, never to the new clock: a stamp an earlier boot left at or below it stays older
    bootSec_ = bootSec_ > from ? bootSec_ - (from - to) : to + 1;
  if (windowSet_ || !shell::firstDay(prof_, from)) return;
  for (int id = 0; id < MAX_PROFILES; id++)
    if (prof_.used[id]) { prof_.rec[id].madeDay = (uint16_t)os::dayOf(to); shell::saveRecord(*st_, prof_, id); }
}
bool Shell::restingNow() const {
  return !unlimited() && (!shell::windowAllows(playWindow(), now_) || shell::restLeft(prof_.rec[active_], now_, limits_) > 0);
}
void Shell::enforceCurrentBudget() {
  if (unlimited()) return;
  const uint32_t before = rec().restUntil;
  shell::enforceBudget(rec(), now_, limits_);
  if (rec().restUntil != before) shell::saveRecord(*st_, prof_, active_);
}
bool Shell::guardScreenTime() {
  if (active_ < 0 || (screen_ != SH_APP && screen_ != SH_LAUNCHER && screen_ != SH_LIGHT)) return false;
  enforceCurrentBudget();
  if (!restingNow()) return false;
  if (screen_ == SH_APP) closeApp("rest");
  go(SH_REST); return true;
}
void Shell::select(int id) {
  active_ = id; page_ = 0;
  tellPlayer();
  shell::recharge(rec(), now_); enforceCurrentBudget();
  if (!rec().age) { creating_ = false; go(SH_AGE); return; }   // migrated from a v1 Pets Club save: ask once
  news_.load(*st_, prof_, id);
  go(restingNow() ? SH_REST : !demo_ && newsDue() ? SH_NEWS : SH_LAUNCHER);   // news waits out a rest; a demo guest has none
}
// The kid's player id (os/telemetry_queue.h): from the profile and the device's secret, never stored and never the name; the
// owner labels the ids in their own dashboard.
void Shell::tellPlayer() {
  if (!telemetry::active()) return;
  char id[telemetry::ID];
  if (demo_) snprintf(id, sizeof id, "demo");   // strangers at a demo table: one player, never mixed in with the kids
  else telemetry::slot()->playerId(active_, rec().name, id);
  telemetry::player(id);
  telemetry::emit("player_selected", {telemetry::P("avatar", (long)rec().avatar), telemetry::P("age", (long)rec().age)});
}
int Shell::makeProfile(uint16_t pin) {
  draft_.pin = pin; draft_.madeDay = (uint16_t)os::dayOf(now_);
  const char* stores[MAX_STORES]; int n = appStores(stores);
  const int id = shell::create(*st_, prof_, draft_, stores, n);
  if (id < 0) return id;
  owed_ &= (uint8_t)~(1 << id);
  pinClear(id);   // a new kid never inherits a deleted one's strikes, even with the same code
  news_.load(*st_, prof_, id); news_.fresh();   // nor news from before they came: everything there is now is theirs to find
  return id;
}
void Shell::finishCreate(uint16_t pin) {
  const bool firstKid = setup_.who == shell::WHO_ME && !kidsHere() && shell::limitedAge(draft_.age, setup_.teens);
  const int id = makeProfile(pin);
  if (id < 0) { go(SH_PICK); return; }   // full: the picker hides "+" at four, so only a sim script gets here
  if (firstKid) { setupKid(); return; }
  select(id);
}
int Shell::appStores(const char** out) const {
  int n = 0;
  for (int k = 0; k < nApps_ && n < MAX_STORES - 1; k++) {
    out[n++] = apps_[k]->store();
    if (apps_[k]->sideStore()) out[n++] = apps_[k]->sideStore();
  }
  if (n < MAX_STORES) out[n++] = shell::TEACH_NS;   // erased with the profile like a save
  return n;
}
int Shell::createProfile(const char* name, uint8_t age, const char* code) {   // a board set up outside the wizard
  if (!setupSaved_) setupSaved_ = shell::saveSetup(*st_, setup_);
  memset(&draft_, 0, sizeof draft_);
  snprintf(draft_.name, sizeof draft_.name, "%s", name); draft_.age = age;
  const int id = prof_.firstFree();
  if (id >= 0) draft_.avatar = (uint8_t)(id % NUM_AVATARS);
  finishCreate(shell::pinCode(code));
  gate_.closed = false;   // a hook, not a touch
  return screen_ == SH_PICK ? -1 : active_;
}
static bool sameName(const char* a, const char* b) {   // "pets-club" matches "Pets Club"
  for (;; a++, b++) {
    while (*a == ' ' || *a == '-') a++;
    while (*b == ' ' || *b == '-') b++;
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false;
    if (!*a) return true;
  }
}
bool Shell::openApp(const char* name) {
  if (active_ < 0 || screen_ == SH_APP) return false;
  int on[MAX_APPS]; const int n = games(on);   // a game switched off is not there
  for (int i = 0; i < n; i++) {   // by its label or its store (which never changes: scripts outlive a renamed label)
    const int k = on[i];
    if (sameName(apps_[k]->name(), name) || sameName(apps_[k]->store(), name)) { openIdx(k); gate_.closed = false; return screen_ == SH_APP; }
  }
  return false;
}
void Shell::openIdx(int k) {
  enforceCurrentBudget();
  if (restingNow()) { go(SH_REST); return; }
  app_ = apps_[k]; opened_[k] = true;
  const bool card = (owed_ >> active_ & 1) && warmupFits();   // left unanswered: before any play
  news_.open(app_->store(), now_, !card);
  int on[MAX_APPS]; const int m = games(on);
  for (int i = 0; i < m; i++) if (on[i] == k) page_ = pages(on, m).pageOf(i);   // back from a game: its page
  Profile all[MAX_PROFILES]; SaveSlot saves[MAX_PROFILES]; int n = 0, who = 0;
  for (int id; (id = prof_.nth(n)) >= 0; n++) {
    all[n] = shell::toProfile(prof_, id);
    saves[n] = {blobs_[n], shell::loadRetry(*st_, app_->store(), shell::key('s', id), blobs_[n], shell::BLOB_MAX)};
    if (id == active_) { who = n; unreadSave_ = st_->failed(); }
  }
  memcpy(written_, blobs_[who], saves[who].len); writtenLen_ = saves[who].len; writtenOk_ = true;   // on flash already
  sideLen_ = 0; sideOk_ = true; unreadSide_ = false;
  if (app_->sideStore()) { sideLen_ = shell::loadRetry(*st_, app_->sideStore(), shell::key('s', active_), side_, shell::BLOB_MAX); unreadSide_ = st_->failed(); }
  wallet_ = savedStars_ = openedStars_ = rec().stars;   // before enter: a game may read or pay them there
  AppEnter e{&all[who], all, saves, n, now_, ms_, light_ != shell::LIGHT_AUTO, &wallet_, SPR_AVATARS, NUM_AVATARS, &rec().book, &news_};
  teach_.open(*st_, active_, app_->store(), now_, demo_);
  e.demo = demo_; e.side = {side_, sideLen_}; e.teach = &teach_;
  app_->enter(e);
  played_.open(app_->name(), ms_, app_->screenName());
  lastTick_ = lastRecordSave_ = now_; lastSaveMs_ = playTickMs_ = ms_; saveFails_ = 0;
  warm_ = due_ = false; tapLeft_ = 0; heldMs_ = 0; rounds_ = telemetry::roundsEnded();
  go(SH_APP);
  if (card) { warmFrom_ = ms_; startWarmup(); }
}
void Shell::flushApp(bool allowed) {
  writeSave(allowed);
  // The record's stars follow the game's: once a game asked for its save (allowed) has handed what goes with them,
  // and that save has landed. While it has not (its store full: with two stores the record's can still land), stars
  // spent wait for it, so none are gone for something the save lost; stars earned go anyway, never taken from a kid.
  if (allowed && (writtenOk_ || wallet_ > rec().stars)) rec().stars = wallet_;
}
void Shell::writeSide(bool allowed) {   // writeSave's rules, below, for the side blob: no erase, no newer, no unread
  const char* ns = app_->sideStore();
  if (!ns) return;
  const void* data; size_t len;
  if (app_->takeSide(&data, &len, allowed) && len && len <= shell::BLOB_MAX) {
    if (sideOk_ && len == sideLen_ && !memcmp(data, side_, len)) return;
    if (unreadSide_ || os::save::newer(side_, sideLen_, data, len)) return;
    memcpy(side_, data, len); sideLen_ = len;
  } else if (sideOk_ || !allowed || !sideLen_) return;
  sideOk_ = st_->save(ns, shell::key('s', active_), side_, sideLen_);
  saveFailing_ = !writtenOk_ || !sideOk_;
  if (!sideOk_) { saveFails_ = (uint8_t)(saveFails_ + (saveFails_ < 6)); lastSaveMs_ = ms_; }   // retried with the save's backoff
}
void Shell::writeSave(bool allowed) {
  writeSide(allowed);
  // The shell keeps what it last wrote: the same bytes again are not rewritten (a story reader's view change), and a
  // write that failed is retried from this copy at the save cadence, not every frame.
  const void* data; size_t len;
  if (app_->takeSave(&data, &len, allowed) && len <= shell::BLOB_MAX) {
    if (writtenOk_ && len == writtenLen_ && !memcmp(data, written_, len)) return;   // keeps the cadence: a page turn next is still prompt
    // A newer firmware's save (an older build was flashed over it) is not this build's to replace: the game plays on
    // from nothing, and that save and the stars it accounts for are there again after the next update. Nor is any
    // save a game's to erase (an erase has no version to compare): a game starts over by writing a fresh one.
    // A save it could not read is the same: maybe the kid's progress, so never written over from a fresh start.
    if (!len) return;
    if (unreadSave_ || os::save::newer(written_, writtenLen_, data, len)) { wallet_ = rec().stars; return; }
    memcpy(written_, data, len); writtenLen_ = len;
  } else if (writtenOk_ || !allowed) return;
  const char* k = shell::key('s', active_);
  if (writtenLen_) writtenOk_ = st_->save(app_->store(), k, written_, writtenLen_);
  else { st_->erase(app_->store(), k); writtenOk_ = true; }   // App contract: a 0-byte save erases; no game uses it today
  saveFailing_ = !writtenOk_ || !sideOk_;
  if (!writtenOk_) saveFails_ = (uint8_t)(saveFails_ + (saveFails_ < 6));
  else if (sideOk_) saveFails_ = 0;   // the side blob failing keeps its backoff
  lastSaveMs_ = ms_;
}
void Shell::closeApp(const char* why) {
  if (warm_) endWarmup();   // the house, or screen time ran out in the warm-up: its answers are kept
  played_.close(ms_, (long)(wallet_ - openedStars_), why);
  app_->leaveAt(ms_ - heldMs_, why);
  lines::stop();    // a line the game asked for is not written for the next one, and the model's RAM comes back
  flushApp(true);   // a save still refused is lost, and the stars spent on it are back
  shell::saveRecord(*st_, prof_, active_);
}
void Shell::budgetTick() {   // per profile, across every game
  uint32_t dt = (ms_ - playTickMs_) / 1000; playTickMs_ += dt * 1000; lastTick_ = now_;
  const bool idle = activity_.idleMs(ms_) >= shell::IDLE_MS;
  if (unlimited()) shell::playUnrestricted(rec(), now_, dt, idle);
  else if (shell::play(rec(), now_, dt, idle, limits_)) { closeApp("time_up"); go(SH_REST); return; }
  // Stars a game changed go right away, after its save (flushApp); a failed one retries at its own cadence, not here.
  if (wallet_ != rec().stars && writtenOk_) flushApp(true);
  if (now_ - lastRecordSave_ >= 60 || rec().stars != savedStars_) {   // checkpoint, or stars that landed
    shell::saveRecord(*st_, prof_, active_); lastRecordSave_ = now_; savedStars_ = rec().stars;
  }
}

// ---------------------------------------------------------------- the picker: one row per profile, "+" below
static ui::Box pickRow(int i, int rows) { return {24, 80 - (rows * 26 - 2) / 2 + i * 26, 112, 24}; }   // an 8-letter name clears the lock
// A 6-year-old holds their own name 1-3 s to play (playtest 8): any shorter press opens it, and only a hold this long
// asks to delete. A bar fills under the name from DELETE_HINT_MS, so the longer meaning shows before it acts.
static const uint32_t DELETE_HOLD_MS = 3000, DELETE_HINT_MS = 1000;
void Shell::updatePick() {
  if (titleHeld()) { enterSystem(); return; }
  if (askSleep() || gearUsed()) return;
  int n = prof_.count(), rows = prof_.firstFree() < 0 ? n : n + 1;
  for (int i = 0; i < rows; i++) {
    ui::Box b = pickRow(i, rows);
    bool tap = in_.tapIn(b.x, b.y, b.w, b.h);
    if (i == n) { if (tap) askAdmin(SH_NAME); }
    else if (tap) choose(prof_.nth(i), false);
    else if (ui::pressing(in_, b) && in_.heldMs >= DELETE_HOLD_MS) choose(prof_.nth(i), true);
    if (screen_ != SH_PICK) return;
  }
}
// The battery, at the top where the glass is about 70 px wide: an outline filled to the charge, the percentage
// rounded to 5 (an estimate from the voltage, os/battery.h), and a bolt while charging. It lies inside the top strip:
// a 1 s hold there sleeps the board, with its ring around it, a 5 s hold opens Admin (sysmenu.cpp). Without a reading
// only the ring, while the strip is held.
void Shell::drawBattery() {
  const battery::Reading b = sys_ ? sys_->battery() : battery::Reading{};
  if (!b.present()) { drawSleepRing(textWidth("100%") + 16); return; }   // as wide as a full battery
  const int shown = (b.pct + 2) / 5 * 5, edge = shown <= 20 ? C_ORANGE : C_NAVY;   // low: an orange outline too
  char pct[8]; snprintf(pct, sizeof pct, "%d%%", shown);
  const int body = 12, w = body + 4 + textWidth(pct) + (b.charging ? 2 + SPR_BOLT.w : 0), y = 12;   // "100%" and the bolt clear the glass
  int x = 80 - w / 2;
  frame(x, y + 1, body, 7, edge); rect(x + body, y + 3, 2, 3, edge);
  rect(x + 1, y + 2, (body - 2) * shown / 100, 5, shown <= 20 ? C_ORANGE : C_DKGREEN);
  x = text(x + body + 4, y, pct, C_NAVY);
  if (b.charging) blitTint(SPR_BOLT, x + 2, y, C_NAVY);
  drawSleepRing(w);
}
void Shell::drawPick() {
  clear(C_SKY);
  drawBattery();
  int n = prof_.count(), rows = prof_.firstFree() < 0 ? n : n + 1;
  for (int i = 0; i < rows; i++) {
    ui::Box b = pickRow(i, rows);
    int dy = ui::pressing(in_, b) ? 1 : 0;
    ui::drawButton({b, nullptr, nullptr, i == n ? (uint8_t)C_MINT : (uint8_t)C_CREAM}, dy);
    if (i == n) { blitTint(SPR_PLUS, 58, b.y + 8 + dy, C_DKBROWN); text(72, b.y + 9 + dy, "New", C_DKBROWN); continue; }
    const Record& r = prof_.rec[prof_.nth(i)];
    blit(SPR_AVATARS[r.avatar % NUM_AVATARS], b.x + 4, b.y + 2 + dy);
    text(b.x + 30, b.y + 9 + dy, r.name, C_DKBROWN);
    if (r.pin) blitTint(SPR_LOCK, b.x + b.w - 12, b.y + 8 + dy, C_DKGRAY);
    if (dy && in_.heldMs > DELETE_HINT_MS)   // under the name, clear of the face and the lock
      rect(b.x + 30, b.y + 19 + dy, (int)((b.w - 46) * (in_.heldMs - DELETE_HINT_MS) / (DELETE_HOLD_MS - DELETE_HINT_MS)), 2, C_PLUM);
  }
  if (!sys_) return;   // Settings, under the rows (the version is in Settings now)
  const int dy = ui::pressing(in_, shell::GEAR) ? 1 : 0;
  ui::drawButton({shell::GEAR, nullptr, nullptr, C_CREAM}, dy);
  blitTint(SPR_GEAR, shell::GEAR.x + (shell::GEAR.w - SPR_GEAR.w) / 2, shell::GEAR.y + (shell::GEAR.h - SPR_GEAR.h) / 2 + dy, C_DKBROWN);
}

// ---------------------------------------------------------------- new profile: name -> face -> age -> code
void Shell::updateName() {   // in the wizard, the grown-up's own name: their profile, with no face, age or code to pick
  if (ui::back(in_)) { if (wizard_) setupBack(ST_NAME); else go(editing_ ? SH_SYS_PLAYER : SH_PICK); return; }
  if (!ui::keyboard(in_, name_, nameLen_, namePage_, sizeof name_)) return;
  snprintf(draft_.name, sizeof draft_.name, "%s", name_);
  if (editing_) { edited(draft_); return; }
  if (wizard_) makeAdult(); else go(SH_AVATAR);
}
void Shell::drawName() { clear(C_WALL); ui::drawKeyboard(in_, name_, namePage_, editing_ ? "New name?" : "Your name?", sizeof name_); ui::drawBack(); }

bool Shell::faceTaken(int face) const {
  for (int id = 0; id < MAX_PROFILES; id++)   // a player's own face is not taken from them
    if (prof_.used[id] && !(editing_ && id == target_) && prof_.rec[id].avatar % NUM_AVATARS == face) return true;
  return false;
}
static ui::Box avatarCell(int i) { return {20 + (i % 4) * 30, 42 + (i / 4) * 32, 28, 30}; }
void Shell::updateAvatar() {
  if (ui::back(in_)) { go(editing_ ? SH_SYS_PLAYER : SH_NAME); return; }
  for (int i = 0; i < NUM_AVATARS; i++) {
    ui::Box b = avatarCell(i);
    if (!in_.tapIn(b.x, b.y, b.w, b.h)) continue;
    draft_.avatar = (uint8_t)i;
    if (editing_) edited(draft_); else go(SH_AGE);
    return;
  }
}
void Shell::drawAvatar() {
  clear(C_WALL);
  textCentered(80, 28, "Pick a face!", C_DKBROWN);
  for (int i = 0; i < NUM_AVATARS; i++) {
    ui::Box b = avatarCell(i);
    int dy = ui::pressing(in_, b) ? 1 : 0;
    const bool taken = faceTaken(i);   // another profile's face: a gray tile (still allowed, faces may repeat)
    ui::drawButton({{b.x + 1, b.y + 1, b.w - 2, b.h - 4}, nullptr, nullptr, dy ? (uint8_t)C_YELLOW : taken ? (uint8_t)C_LTGRAY : (uint8_t)C_WHITE}, dy);
    blit(SPR_AVATARS[i], b.x + 4, b.y + 4 + dy);
    if (editing_ && i == prof_.rec[target_].avatar % NUM_AVATARS) frame(b.x - 1, b.y - 1, b.w + 2, b.h, C_ORANGE);   // theirs now
  }
  textCentered(80, 112, draft_.name, C_PLUM);
  ui::drawBack();
}

// 5 to 10, then a teen and a grown-up on a row of their own (screen time holds neither unless a grown-up says so).
// That row is only for a New no kid could have reached alone: no kid on the board, or behind the grown-up code or
// in the wizard; the age asked once of an old profile is always a kid's.
static const int AGES[] = {5, 6, 7, 8, 9, 10, shell::AGE_TEEN, shell::AGE_ADULT};
constexpr int N_AGES = sizeof AGES / sizeof AGES[0], N_KID_AGES = 6;
bool Shell::olderAges() const { return editing_ || (creating_ && (grownUpNew_ || !kidsHere())); }
static ui::Box ageButton(int i) { return i < N_KID_AGES ? ui::Box{17 + (i % 3) * 42, 56 + (i / 3) * 32, 40, 26} : ui::Box{35 + (i - N_KID_AGES) * 46, 119, 44, 22}; }
void Shell::updateAge() {
  if (ui::back(in_)) { go(editing_ ? SH_SYS_PLAYER : creating_ ? SH_AVATAR : SH_PICK); return; }
  const int n = olderAges() ? N_AGES : N_KID_AGES;
  for (int i = 0; i < n; i++) {
    ui::Box b = ageButton(i);
    if (!in_.tapIn(b.x, b.y, b.w, b.h)) continue;
    if (editing_) { draft_.age = (uint8_t)AGES[i]; edited(draft_); return; }
    if (creating_) { draft_.age = (uint8_t)AGES[i]; resetPin(); go(SH_PIN_SET); return; }
    rec().age = (uint8_t)AGES[i]; shell::saveRecord(*st_, prof_, active_);
    select(active_);
    return;
  }
}
void Shell::drawAge() {
  clear(C_WALL);
  textCentered(80, 30, editing_ ? "How old?" : "How old are you?", C_DKBROWN);
  static const uint8_t COLS[N_AGES] = {C_GREEN, C_GREEN, C_BLUE, C_BLUE, C_PLUM, C_PLUM, C_DKWOOD, C_SLATE};   // dark wood: C_WOOD holds no ink at 4:1
  const int n = olderAges() ? N_AGES : N_KID_AGES;
  for (int i = 0; i < n; i++) {
    const ui::Box b = ageButton(i); const bool pr = ui::pressing(in_, b);
    if (editing_ && AGES[i] == prof_.rec[target_].age) frame(b.x - 2, b.y - 2, b.w + 4, b.h + 4, C_ORANGE);   // theirs now
    if (i >= N_KID_AGES) { ui::drawButton({b, i == N_KID_AGES ? "Teen" : "Adult", nullptr, COLS[i]}, pr); continue; }
    char l[4]; snprintf(l, sizeof l, "%d", AGES[i]);
    ui::drawButton({b, nullptr, nullptr, COLS[i]}, pr);
    textCentered(b.x + 20, b.y + 5 + (pr ? 1 : 0), l, ui::inkOn(COLS[i]), 2);
  }
  ui::drawBack();
}

// ---------------------------------------------------------------- secret code: set twice (or skip), or asked on the picker
// Nine keys, 1-9, as big as the glass holds under the prompt and the four boxes: no 0, no erase, no OK, because fewer
// and bigger keys are what a small finger hits on this screen. The fourth digit submits by itself once its box has
// shown for PIN_SHOW_MS (touches wait meanwhile), so a kid sees what they typed. A slip is fixed by typing on: a wrong
// or mismatched code just starts over. "skip" (no code, only while choosing one) sits under the pad.
static const uint32_t PIN_SHOW_MS = 400, PIN_CALM_MS = 1000;
static ui::Box pinKey(int k) { return {23 + (k % 3) * 39, 50 + (k / 3) * 28, 36, 25}; }   // rows 50..131
static const ui::Box PIN_SKIP = {60, 134, 40, 22};
void Shell::updatePin() {
  static const Screen BACK[3] = {SH_AGE, SH_PIN_SET, SH_PICK};   // from SH_PIN_SET, SH_PIN_AGAIN, SH_PIN
  if (pinLen_ == 4) { fourthShown(); return; }
  if (ui::back(in_)) { resetPin(); go(editing_ && screen_ == SH_PIN_SET ? SH_SYS_PLAYER : BACK[screen_ - SH_PIN_SET]); return; }
  if (adminSwitch() && ui::clicked(in_, PIN_SKIP)) { askAdmin(SH_DELETE); return; }   // its own lock
  if (kidKeysHidden()) {   // too many wrong tries: the keys come back once the wait is over and the finger rests
    if (in_.down) pinCalmUntil_ = ms_ + PIN_CALM_MS;   // a kid tapping the hourglass never types into the keys' return
    if (in_.pressed) pinNudgeUntil_ = ms_ + 300;
    return;
  }
  if (screen_ == SH_PIN_SET && !editing_ && in_.tapIn(PIN_SKIP.x, PIN_SKIP.y, PIN_SKIP.w, PIN_SKIP.h)) { finishCreate(0); return; }   // no code
  if (const char d = kidKey()) typeDigit(d);
}
void Shell::fourthShown() {   // a key pressed while the fourth digit shows is already the next screen's first: never lost
  const char next = kidKey();
  if (!next && (ms_ - pinMs_ < PIN_SHOW_MS || in_.down)) return;   // a finger down waits: its lift is that key
  submitPin();
  if (next && screen_ >= SH_PIN_SET && screen_ <= SH_PIN && !kidKeysHidden()) typeDigit(next);
}
char Shell::kidKey() const {   // on release, however long: a slow, deliberate press counts too
  for (int k = 0; k < 9; k++) if (ui::clicked(in_, pinKey(k))) return (char)('1' + k);
  return 0;
}
// A failed write keeps the strikes in RAM until a reboot.
void Shell::pinStrike(int lock) { shell::pinWrong(locks_.lock[lock], now_, lockCode(lock)); shell::savePinLocks(*st_, locks_); }
void Shell::pinClear(int lock) {
  if (!locks_.lock[lock].strikes) return;   // the usual right code: no write
  locks_.lock[lock] = shell::PinLock{};
  shell::savePinLocks(*st_, locks_);
}
bool Shell::kidKeysHidden() { return screen_ == SH_PIN && (pinWait(target_) || os::before(ms_, pinCalmUntil_)); }
void Shell::submitPin() {
  uint16_t code = shell::pinCode(pin_);
  resetPin();
  if (screen_ == SH_PIN_SET) { firstPin_ = code; go(SH_PIN_AGAIN); }
  else if (screen_ == SH_PIN_AGAIN && code == firstPin_ && editing_) { draft_.pin = code; edited(draft_); }
  else if (screen_ == SH_PIN_AGAIN && code == firstPin_) finishCreate(code);
  else if (screen_ == SH_PIN_AGAIN) { go(SH_PIN_SET); toast("Not the same!"); }
  else if (code == prof_.rec[target_].pin) { pinClear(target_); authorized(); }
  else { pinStrike(target_); pinWrongUntil_ = ms_ + 900; toast("Hmm, that's not it"); }
}
// A delete's pad is navy like "Delete <name>?" and says so: a kid who types their code by habit on a pad that looked
// like signing in landed on the delete question.
void Shell::drawPin() {
  const bool del = screen_ == SH_PIN && deleting_;
  clear(del ? C_NAVY : C_WALL);
  const bool hidden = kidKeysHidden();
  const uint32_t wait = hidden ? pinWait(target_) : 0;
  drawPinPrompt(hidden, del);
  drawPinDigits();
  if (adminSwitch()) drawPinKey(PIN_SKIP, "Admin", C_SKY);   // in the wait too: the grown-up's code is not slowed
  if (hidden) { drawPinWait(wait, del); ui::drawBack(); return; }
  for (int k = 0; k < 9; k++) { char l[2] = {(char)('1' + k), 0}; drawPinKey(pinKey(k), l, C_WHITE); }
  if (screen_ == SH_PIN_SET && !editing_) drawPinKey(PIN_SKIP, "skip", C_SKY);
  ui::drawBack();
}
void Shell::drawPinPrompt(bool hidden, bool del) {
  char prompt[sizeof toast_];   // holds a whole toast: the message takes the prompt's place
  const bool msg = os::before(ms_, toastUntil_);
  if (msg) snprintf(prompt, sizeof prompt, "%s", toast_);
  else if (hidden) snprintf(prompt, sizeof prompt, "Wait a little");
  else if (del) snprintf(prompt, sizeof prompt, "Delete %s?", prof_.rec[target_].name);
  else if (screen_ == SH_PIN) snprintf(prompt, sizeof prompt, "%s's code?", prof_.rec[target_].name);
  else snprintf(prompt, sizeof prompt, "%s", screen_ == SH_PIN_SET ? "Pick 4 numbers" : "Once more!");
  const uint8_t ink = del ? (uint8_t)C_WHITE : (uint8_t)C_DKBROWN, alert = del ? (uint8_t)C_YELLOW : (uint8_t)C_PLUM;
  textCentered(80, 26, prompt, msg ? alert : ink);
}
// While a wait runs, the keys give way to an hourglass whose sand runs down, its seconds and a bar that empties: a
// kid who cannot read the number still sees the wait end, and nothing looks like a key. A tap wiggles it, silently.
// On a delete's navy pad its edges, the seconds and the bar's frame are white: dark brown on navy barely shows.
void Shell::drawPinWait(uint32_t wait, bool del) {
  const uint32_t of = shell::pinWaitFor(locks_.lock[target_].strikes);
  const int top = of ? (int)(24 * wait / of) : 0;   // rows of sand still in the top bulb, of 24
  const int dx = os::before(ms_, pinNudgeUntil_) ? ((ms_ / 50) % 2 ? 2 : -2) : 0, cx = 80 + dx;
  const uint8_t edge = del ? (uint8_t)C_WHITE : (uint8_t)C_DKBROWN;
  rect(cx - 18, 50, 37, 4, edge); rect(cx - 18, 103, 37, 4, edge);   // the caps
  for (int r = 0; r < 24; r++) {   // r = 0 at a cap, 23 at the waist; the top bulb above y 78, the bottom below
    const int hw = 15 - r * 14 / 23, yt = 54 + r, yb = 102 - r;
    hline(cx - hw, yt, 2 * hw + 1, r >= 24 - top ? (uint8_t)C_ORANGE : (uint8_t)C_CREAM);
    hline(cx - hw, yb, 2 * hw + 1, r < 24 - top ? (uint8_t)C_ORANGE : (uint8_t)C_CREAM);
    hline(cx - hw - 1, yt, 1, edge); hline(cx + hw + 1, yt, 1, edge);
    hline(cx - hw - 1, yb, 1, edge); hline(cx + hw + 1, yb, 1, edge);
  }
  if (wait) line(cx, 78, cx, 101 - (24 - top), C_ORANGE);   // the falling stream
  char n[4]; snprintf(n, sizeof n, "%u", (unsigned)wait);
  textCentered(80, 110, n, edge, 2);
  const int w = of ? (int)(80 * wait / of) : 0;
  rect(40, 128, 80, 6, edge); rect(41, 129, w > 2 ? w - 2 : 0, 4, C_SKY);
}
void Shell::drawPinDigits() {   // four boxes: the digits while choosing a code, dots while asked for one
  bool wrong = os::before(ms_, pinWrongUntil_); int shake = wrong ? ((ms_ / 50) % 2 ? 1 : -1) : 0;
  for (int i = 0; i < 4; i++) {
    int x = 58 + i * 12 + shake; rect(x, 36, 10, 11, C_WHITE); frame(x, 36, 10, 11, wrong ? C_RED : C_DKBROWN);
    if (i >= pinLen_) continue;
    if (screen_ == SH_PIN) circle(x + 5, 41, 2, C_NAVY); else { char l[2] = {pin_[i], 0}; textCentered(x + 5, 38, l, C_NAVY); }
  }
}
void Shell::drawPinKey(const ui::Box& b, const char* l, uint8_t col) {
  int dy = pinLen_ < 4 && ui::pressing(in_, b) ? 1 : 0;   // no press look while the last digit shows: taps wait
  roundRect(b.x, b.y + 1, b.w, b.h, C_DKBROWN); roundRect(b.x, b.y + dy, b.w, b.h, C_DKBROWN); roundRect(b.x + 1, b.y + 1 + dy, b.w - 2, b.h - 2, dy ? (uint8_t)C_YELLOW : col);
  int s = l[1] ? 1 : 2;   // a digit at double size; "skip" fits only at one
  textCentered(b.x + b.w / 2, b.y + (b.h - 8 * s) / 2 + dy, l, C_DKBROWN, s);
}

// ---------------------------------------------------------------- delete a profile (long press on the picker)
// "No" is big and central; deleting takes a deliberate HOLD_MS press on a button in the half the finger was not on,
// so neither the long press that got here nor one more tap can delete.
static const uint32_t HOLD_MS = 900;   // under the sim's 1 s `hold`, still a clear press-and-hold for a kid
static const ui::Box DEL_NO = {30, 66, 100, 28};
static ui::Box delHold(bool top) { return {32, top ? 30 : 104, 96, 24}; }
void Shell::updateDelete() {
  if (ui::button(in_, {DEL_NO, "No, keep!", nullptr, C_GREEN})) { go(editing_ ? SH_SYS_PLAYER : SH_PICK); return; }
  if (!(ui::pressing(in_, delHold(holdTop_)) && in_.heldMs >= HOLD_MS)) return;
  const char* stores[MAX_STORES]; int n = appStores(stores);
  shell::removeProfile(*st_, prof_, target_, stores, n);
  if (editing_) go(SH_SYS_PLAYERS); else land();
}
// No code anywhere, so nobody may delete: a kid-safe card, the profile's face with a lock beside it (a pre-reader's
// "it stays"), and the ways back.
static const ui::Box NO_DELETE_OK = {50, 120, 60, 24};
void Shell::updateNoDelete() {
  if (ui::back(in_) || ui::button(in_, {NO_DELETE_OK, "OK", nullptr, C_GREEN})) go(SH_PICK);
}
void Shell::drawNoDelete() {
  clear(C_SKY);
  const Record& r = prof_.rec[target_];
  blitScaled(SPR_AVATARS[r.avatar % NUM_AVATARS], 50, 28, 2);
  for (int y = 0; y < SPR_LOCK.h; y++)   // the picker's lock, twice the size, in its dark gray
    for (int x = 0; x < SPR_LOCK.w; x++) if (SPR_LOCK.px[y * SPR_LOCK.w + x] != C_T) rect(96 + 2 * x, 39 + 2 * y, 2, 2, C_DKGRAY);
  char b[32]; snprintf(b, sizeof b, "To delete %s,", r.name); textCentered(80, 74, b, C_NAVY);
  textCentered(80, 86, "ask a grown-up", C_NAVY);
  textCentered(80, 96, "to set a code", C_NAVY);
  textCentered(80, 106, "in Settings.", C_NAVY);
  ui::drawButton({NO_DELETE_OK, "OK", nullptr, C_GREEN}, ui::pressing(in_, NO_DELETE_OK));
  ui::drawBack();
}
void Shell::drawDelete() {
  clear(C_NAVY);
  const Record& r = prof_.rec[target_];
  int ty = holdTop_ ? 98 : 30;
  char b[32]; snprintf(b, sizeof b, "Delete %s?", r.name); textCentered(80, ty, b, C_WHITE);
  textCentered(80, ty + 12, "Their pets and games", C_YELLOW);
  textCentered(80, ty + 22, "will be gone.", C_YELLOW);
  ui::drawButton({DEL_NO, "No, keep!", nullptr, C_GREEN}, ui::pressing(in_, DEL_NO));
  ui::Box h = delHold(holdTop_); bool pr = ui::pressing(in_, h);
  ui::drawButton({h, nullptr, nullptr, C_PLUM}, pr);   // white on plum and on the brown fill: both >= 4.5:1
  int fill = pr ? (int)(in_.heldMs >= HOLD_MS ? h.w - 2 : in_.heldMs * (uint32_t)(h.w - 2) / HOLD_MS) : 0;
  if (fill > 0) roundRect(h.x + 1, h.y + 2, fill, h.h - 3, C_BROWN);
  textCentered(80, h.y + (h.h - 7) / 2 + (pr ? 1 : 0), "Hold to delete", C_WHITE);
}

// ---------------------------------------------------------------- the launcher: back or who is playing (tap: switch), the games
// Every game switched on, six a page in the grid of shell/launcher.h, with page arrows; then the Workshop's add-ons.
using launcher::HEADER;
using launcher::LIGHT;
static_assert(sizeof SPR_LIGHTS / sizeof SPR_LIGHTS[0] == shell::LIGHT_COUNT, "one icon per shell::Light, in its order");
// Demo mode (shell/demo.cpp): no back arrow, profile or sun; "What is this?" in the header row, the QR key between
// the page arrows (which stand 12 px further apart for it), and the picker's top strip with its battery: held 1 s it
// sleeps the board, held 5 s it is the grown-up's way back to Admin.
bool Shell::launcherChrome() {   // everything on the launcher but the pages and tiles; true when it left the screen
  if (demo_) {
    if (askSleep()) return true;
    if (titleHeld()) { askAdmin(SH_SYS_ADMIN); return true; }
    if (attractDue(false)) { startShow(true); return true; }
    if (ui::clicked(in_, launcher::DEMO_WHAT)) { startShow(false); return true; }
    if (ui::clicked(in_, launcher::DEMO_QR)) { startShow(false, true); return true; }
    return false;
  }
  if (ui::back(in_) || in_.tapIn(HEADER.x, HEADER.y, HEADER.w, HEADER.h)) { go(SH_PICK); return true; }
  if (ui::clicked(in_, LIGHT)) { go(SH_LIGHT); return true; }
  return false;
}
void Shell::updateLauncher() {
  if (launcherChrome()) return;
  int on[MAX_APPS]; const int n = games(on);
  const launcher::Pages pg = pages(on, n);
  if (page_ >= pg.total()) page_ = 0;
  const ui::Box l = launcher::arrow(false, demo_), r = launcher::arrow(true, demo_);   // only where there is a page that way
  // A page turned is a new screen: a quick second tap must not turn another (or open the tile now under the finger).
  if (page_ > 0 && in_.tapIn(l.x, l.y, l.w, l.h)) { page_--; gate_.shown(ms_); return; }
  if (page_ + 1 < pg.total() && in_.tapIn(r.x, r.y, r.w, r.h)) { page_++; gate_.shown(ms_); return; }
  const int k0 = pg.first(page_), m = pg.count(page_);
  for (int i = 0; i < m; i++) {
    const ui::Box b = pg.tile(page_, i);
    if (in_.tapIn(b.x, b.y, b.w, b.h)) { openIdx(on[k0 + i]); return; }
  }
}
void Shell::drawLauncher() {
  clear(C_SKY);
  rect(0, launcher::GRASS_Y, 160, 160 - launcher::GRASS_Y, C_LEAF);
  drawHeader();
  int on[MAX_APPS]; const int n = games(on);
  const launcher::Pages pg = pages(on, n);
  if (page_ >= pg.total()) page_ = 0;
  if (pg.workshop(page_)) textCentered(80, launcher::WORKSHOP_Y, "Workshop", C_DKBROWN);   // the add-ons' own pages
  const int k0 = pg.first(page_), m = pg.count(page_);
  int games[launcher::PER_PAGE] = {}; ui::Box tiles[launcher::PER_PAGE];
  for (int i = 0; i < m; i++) { tiles[i] = pg.tile(page_, i); games[i] = on[k0 + i]; drawAppTile(games[i], tiles[i]); }
  drawCaption(tiles, games, m);
  bool before = false, after = false;   // a new game on another page: its arrow gets the dot
  for (int i = 0; i < n; i++) if (pg.pageOf(i) != page_ && tileDot(on[i])) (pg.pageOf(i) < page_ ? before : after) = true;
  if (page_ > 0) { drawPageArrow(false); if (before) ui::newDot(launcher::arrow(false, demo_)); }
  if (page_ + 1 < pg.total()) { drawPageArrow(true); if (after) ui::newDot(launcher::arrow(true, demo_)); }
  if (!demo_) { ui::drawBack(); return; }
  const int dy = ui::pressing(in_, launcher::DEMO_QR) ? 1 : 0;
  ui::drawButton({launcher::DEMO_QR, nullptr, nullptr, C_YELLOW}, dy);
  blit(SPR_QR, launcher::DEMO_QR.x + 5, launcher::DEMO_QR.y + 4 + dy);
}
void Shell::drawHeader() {   // who is playing, and the sun showing the level picked now
  if (demo_) {
    ui::drawButton({launcher::DEMO_WHAT, "What is this?", nullptr, C_YELLOW}, ui::pressing(in_, launcher::DEMO_WHAT));
    drawBattery();
    return;
  }
  ui::drawButton({HEADER, nullptr, nullptr, C_CREAM}, ui::pressing(in_, HEADER));
  blit(SPR_AVATARS[rec().avatar % NUM_AVATARS], HEADER.x + 3, HEADER.y + 2);
  text(HEADER.x + 26, HEADER.y + 8, rec().name, C_DKBROWN);
  const int dy = ui::pressing(in_, LIGHT) ? 1 : 0;
  ui::drawButton({LIGHT, nullptr, nullptr, C_WHITE}, dy);
  const Sprite& sun = SPR_LIGHTS[light_]; blit(sun, LIGHT.x + (LIGHT.w - sun.w) / 2, LIGHT.y + (LIGHT.h - sun.h) / 2 + dy);
}
void Shell::drawCaption(const ui::Box* tiles, const int* games, int m) {   // a finger on a tile names it over the header row
  const ui::Box& c = launcher::CAPTION;
  for (int i = 0; i < m; i++) {   // only a press that started on it
    if (!ui::pressing(in_, tiles[i])) continue;
    ui::drawButton({c, nullptr, nullptr, C_YELLOW}, 0);   // yellow over the header row
    textCentered(c.x + (c.w + 1) / 2, c.y + (c.h - 7) / 2, apps_[games[i]]->name(), C_DKBROWN);   // rounds up: CAPTION (odd width) centers at x 80
  }
}
void Shell::drawAppTile(int k, const ui::Box& b) {   // a game's picture
  const int dy = ui::pressing(in_, b) ? 1 : 0;
  ui::drawButton({b, nullptr, nullptr, C_WHITE}, dy);   // a picture fills its tile inside the border
  const Sprite& ic = apps_[k]->icon(); blit(ic, b.x + (b.w - ic.w) / 2, b.y + (b.h - ic.h) / 2 + dy);
  if (tileDot(k)) ui::newDot({b.x, b.y + dy, b.w, b.h});   // news this kid has not opened yet (shell/news.h)
}
void Shell::drawPageArrow(bool right) {   // a yellow button with a brown triangle pointing the way
  const ui::Box b = launcher::arrow(right, demo_);
  const int dy = ui::pressing(in_, b) ? 1 : 0, cy = b.y + b.h / 2 + dy;
  ui::drawButton({b, nullptr, nullptr, C_YELLOW}, dy);
  for (int i = 0; i < 6; i++) { const int x = right ? b.x + 9 + i : b.x + 14 - i; line(x, cy - 5 + i, x, cy + 5 - i, C_DKBROWN); }
}

// ---------------------------------------------------------------- brightness (the launcher's sun): three suns, big to small,
// and Auto (a sun and a moon) under them. A tap picks, saves and goes back to the launcher, already in the new light;
// the level picked now is the mint one.
static ui::Box lightBox(int l) { return l == shell::LIGHT_AUTO ? launcher::LIGHT_AUTO : launcher::sun(l - 1); }
void Shell::setLight(shell::Light l) {
  if (l == light_) return;   // no flash write for the same level
  light_ = l; const uint8_t v = l; st_->save("sys", "lite", &v, 1);
}
void Shell::updateLight() {
  if (ui::home(in_)) { go(SH_LAUNCHER); return; }
  for (int l = 0; l < shell::LIGHT_COUNT; l++) {
    const ui::Box b = lightBox(l);
    if (in_.tapIn(b.x, b.y, b.w, b.h)) { setLight((shell::Light)l); go(SH_LAUNCHER); return; }
  }
}
void Shell::drawLight() {
  clear(C_SKY);
  textCentered(80, 40, "How bright?", C_NAVY);
  for (int l = 0; l < shell::LIGHT_COUNT; l++) {
    const ui::Box b = lightBox(l);
    const int dy = ui::pressing(in_, b) ? 1 : 0;
    ui::drawButton({b, nullptr, nullptr, l == light_ ? (uint8_t)C_MINT : (uint8_t)C_WHITE}, dy);
    const Sprite& sun = SPR_LIGHTS[l];
    if (l != shell::LIGHT_AUTO) { blitScaled(sun, b.x + (b.w - 2 * sun.w) / 2, b.y + (b.h - 2 * sun.h) / 2 + dy, 2); continue; }
    const int w = sun.w + 3 + textWidth("Auto"), x = b.x + (b.w - w) / 2;   // the icon, then its word
    blit(sun, x, b.y + (b.h - sun.h) / 2 + dy);
    text(x + sun.w + 3, b.y + (b.h - 8) / 2 + dy, "Auto", C_DKBROWN);
  }
  ui::drawHome();
}

// ---------------------------------------------------------------- "New for Sam!": what updates brought since this kid last looked
// A line per game, the biggest news first; two lines a screen, a second screen behind a yellow arrow, and a red-dot card
// for the rest ("Look for dots"): never more than two screens. OK counts it all as seen. No sound, no back button.
bool Shell::newsDue() {
  bool ok[shell::NEWS_COUNT];   // the launcher's own news, and the games in the image and switched on
  int on[MAX_APPS]; const int n = games(on);
  for (int i = 0; i < shell::NEWS_COUNT; i++) {
    ok[i] = !shell::NEWS[i].store[0];
    for (int j = 0; j < n && !ok[i]; j++) ok[i] = !strcmp(apps_[on[j]]->store(), shell::NEWS[i].store);
  }
  newsCount_ = shell::newsLines(shell::NEWS, shell::NEWS_COUNT, {news_.seen(), now_, ok}, newsLines_, 5);
  newsPage_ = 0;
  if (!newsCount_) news_.showed();   // nothing for this kid in it (a hidden game's, or old): not asked again
  return newsCount_ > 0;
}
static const ui::Box NEWS_OK = {45, 116, 70, 26}, NEWS_NEXT = {68, 117, 24, 22};
static int newsCards(int count, int page) { return page ? (count > 3 ? 2 : count - 2) : (count < 2 ? count : 2); }   // the More card counts
void Shell::updateNews() {
  if (newsPage_ == 0 && newsCount_ > 2) { if (ui::clicked(in_, NEWS_NEXT)) { newsPage_ = 1; gate_.shown(ms_); } return; }   // a new screen: OK sits under the arrow
  if (ui::clicked(in_, NEWS_OK)) { news_.showed(); go(SH_LAUNCHER); }
}
void Shell::drawNewsCard(int y, int line) {   // line -1: "More! Look for dots"
  ui::panel({18, y, 124, 36}, C_CREAM, C_DKBROWN);
  const char* s = line < 0 ? "More! Look for dots" : shell::NEWS[line].text;
  int k = -1;
  for (int j = 0; line >= 0 && j < nApps_; j++) if (!strcmp(apps_[j]->store(), shell::NEWS[line].store)) k = j;
  if (k >= 0) { const Sprite& ic = apps_[k]->icon(); blit(ic, 22 + (38 - ic.w) / 2, y + 4 + (28 - ic.h) / 2); }
  else { circle(41, y + 18, 9, C_WHITE); circle(41, y + 18, 8, C_RED); }   // the dot itself: the launcher's own news, and More
  char lines[2][40]; const int nl = wrap(s, 76, lines, 2);
  for (int i = 0; i < nl; i++) text(64, y + (nl == 1 ? 14 : 9) + i * 10, lines[i], C_DKBROWN);
}
void Shell::drawNews() {
  clear(C_SKY);
  char title[24]; snprintf(title, sizeof title, "New for %s!", rec().name);
  textCentered(80, 19, textWidth(title) <= 100 ? title : "New stuff!", C_NAVY);
  const int cards = newsCards(newsCount_, newsPage_), first = newsPage_ * 2;
  for (int i = 0; i < cards; i++) drawNewsCard(34 + i * 40, newsPage_ && i == 1 && newsCount_ > 4 ? -1 : newsLines_[first + i]);
  if (newsPage_ == 0 && newsCount_ > 2) {   // the second screen: a yellow arrow, like the launcher's pages
    const int dy = ui::pressing(in_, NEWS_NEXT) ? 1 : 0;
    ui::drawButton({NEWS_NEXT, nullptr, nullptr, C_YELLOW}, dy);
    for (int i = 0; i < 6; i++) line(77 + i, 122 + i + dy, 77 + i, 134 - i + dy, C_DKBROWN);
  } else ui::drawButton({NEWS_OK, "OK", nullptr, C_GREEN}, ui::pressing(in_, NEWS_OK));
}

// ---------------------------------------------------------------- resting: the play budget ran out (a turn, or the day)
void Shell::updateRest() {
  if (!restingNow()) { go(SH_PICK); return; }   // over while showing: whoever is here next picks
  if (ui::button(in_, {{50, 120, 60, 24}, "OK", nullptr, C_GREEN})) go(SH_PICK);
}
void Shell::drawRest() {
  clear(C_NAVY);
  for (int i = 0; i < 20; i++) { int x = (i * 41) % 160, y = (i * 23) % 70; if (((ms_ / 600) + i) % 3) pixel(x, y, C_WHITE); }
  blitScaled(SPR_AVATARS[rec().avatar % NUM_AVATARS], 60, 24, 2);
  textCentered(106, 20 - (int)((ms_ / 400) % 3), "z", C_YELLOW);
  textCentered(80, 70, rec().name, C_YELLOW);
  const shell::RestHint hint = shell::restHint(rec(), playWindow(), now_, limits_);
  if (hint == shell::REST_DAY) {
    textCentered(80, 80, "played today.", C_WHITE);
    textCentered(80, 94, "Back tomorrow!", C_LTGRAY);
  } else if (hint == shell::REST_WINDOW) {
    textCentered(80, 80, "is taking a break.", C_WHITE);
    textCentered(80, 94, "Come back at", C_LTGRAY);
    const int hour = window_.startMinute / 60, minute = window_.startMinute % 60;
    char when[20];
    if (minute) snprintf(when, sizeof when, "%d:%02d %s", hour % 12 ? hour % 12 : 12, minute, hour < 12 ? "AM" : "PM");
    else snprintf(when, sizeof when, "%d %s", hour % 12 ? hour % 12 : 12, hour < 12 ? "AM" : "PM");
    textCentered(80, 106, when, C_WHITE);
  } else {
    textCentered(80, 80, "is resting.", C_WHITE);
    uint32_t left = shell::restLeft(rec(), now_, limits_);
    char b[32]; snprintf(b, sizeof b, "Back in %lu min", (unsigned long)((left + 59) / 60)); textCentered(80, 94, b, C_LTGRAY);
    textCentered(80, 106, prof_.count() >= 2 ? "Let a friend play!" : "Time for a break!", C_WHITE);
  }
  ui::drawButton({{50, 120, 60, 24}, "OK", nullptr, C_GREEN}, ui::pressing(in_, {50, 120, 60, 24}));
}

// ---------------------------------------------------------------- a game is open
void Shell::updateGame() {
  char before[sizeof playScreen_];
  snprintf(before, sizeof before, "%s", app_->screenName());
  if (tapLeft_) giveTap();
  app_->update(now_, ms_ - heldMs_, in_);
  warmFrom_ = ms_;   // the game's last frame: a warm-up from here stops its clock here
  noteRound(before);
}
void Shell::updateApp() {
  if (warmupNow(true)) { startWarmup(); keepTap(); }   // the tap that moves on from a round's results opens it, and waits
  if (warm_) updateWarmup(); else updateGame();
  played_.tick(ms_, activity_.idleMs(ms_) >= shell::IDLE_MS, app_->screenName());
  if (shown().wantsHome()) { closeApp("home"); go(SH_LAUNCHER); return; }
  if (attractDue(true)) { closeApp("idle"); startShow(true); return; }   // demo mode: a game a stranger put down
  if (warmupNow(false)) startWarmup();
  if (now_ != lastTick_ || ms_ - playTickMs_ >= 1000) budgetTick();
  const uint32_t sinceSave = ms_ - lastSaveMs_;   // an urgent checkpoint still waits a second: one flash write per tap at most
  // A write that keeps failing (storage full, or worn out) is tried ever less often, from 5 s up to about 5 minutes:
  // each try stalls a frame and wears the flash for nothing. Leaving the game still tries once (closeApp).
  const uint32_t cadence = 5000u << saveFails_;
  if (screen_ == SH_APP) flushApp(sinceSave > cadence || (!saveFails_ && app_->saveUrgent() && sinceSave >= 1000));
}
void Shell::drawApp() { shown().render(); }

// ---------------------------------------------------------------- serial and sim hooks
bool Shell::clearPin(int id) {
  if (id < 0 || id >= MAX_PROFILES || !prof_.used[id]) return false;
  Record r = prof_.rec[id]; r.pin = 0;
  return shell::saveChecked(*st_, prof_, id, r);
}
const char* Shell::screenName() const {
  static const char* const N[] = {"picker", "new_name", "new_avatar", "age", "pin_set", "pin_again", "pin", "delete", "no_delete", "launcher", "rest", "news", "sys_info", "sys_updates",
                              "sys_wifi", "sys_pass", "sys_join", "sys_home", "sys_addr", "sys_find", "light", "sys_admin", "sys_pin", "sys_pin_set", "sys_pin_again",
                              "sys_reset", "sys_remove", "sys_players", "sys_player_pin", "sys_player", "sys_clock", "sys_time", "sys_window", "sys_allow", "sys_zone", "sys_zone_search",
                              "sys_games", "sys_about", "sys_setup_again", "setup_who", "setup_time", "setup_code", "setup_done", "saves_shut", "show"};
  static_assert(sizeof N / sizeof N[0] == SH_APP, "one name per shell screen, in Screen order");
  return screen_ == SH_APP ? shown().screenName() : N[screen_];
}
void Shell::debugPrint() {
  // Every game's pet (a kid may have wandered from one game into another), the open or last one last so its keys win
  // where two games share a name, then the profile, whose keys (age, screen) win over a game's stale ones.
  for (int k = 0; k < nApps_; k++) if (opened_[k] && apps_[k] != app_) apps_[k]->debugPrint();
  if (app_) app_->debugPrint();
  debugWarmup();
  const Record* r = active_ >= 0 ? &prof_.rec[active_] : nullptr;
  static const char* const TINTS[TINT_COUNT] = {"day", "evening", "night"};
  static const char* const LIGHTS[shell::LIGHT_COUNT] = {"auto", "bright", "medium", "soft"};
  debugShow();
  printf("[shell profile=%d/%d age=%d sound=%d play=%lus today=%lu rest=%lu tint=%s bright=%s backlight=%u]\n", active_, prof_.count(),
         r ? r->age : 0, sound_ ? 1 : 0, (unsigned long)(r ? r->playSec : 0),
         (unsigned long)(r && r->playDay == now_ / shell::DAY_SEC ? r->dayPlaySec : 0),
         (unsigned long)(r ? shell::restLeft(*r, now_, limits_) : 0), TINTS[tint()], LIGHTS[light_], (unsigned)backlight());
  printf("[limits limits_on=%u session_min=%u daily_min=%u]\n", (unsigned)limitsOn_, (unsigned)limits_.sessionMinutes, (unsigned)limits_.dailyMinutes);
  printf("[setup setup_saved=%d setup_who=%u setup_teens=%u wizard=%d]\n", (int)setupSaved_, (unsigned)setup_.who, (unsigned)setup_.teens, (int)wizard_);
  printf("[hours window_on=%u window_start=%u window_end=%u allow_min=%lu]\n", (unsigned)window_.enabled, (unsigned)window_.startMinute, (unsigned)window_.endMinute, (unsigned long)allowance_.minutesLeft(ms_));
  printf("[codes pin_wait=%lu admin_wait=%lu]\n", (unsigned long)(target_ >= 0 ? pinWait(target_) : 0),
         (unsigned long)pinWait(shell::ADMIN_LOCK));
  debugHome();
  if (screen_ != SH_APP) printf("screen=%s\n", screenName());
}
void Shell::debugHome() const {   // the launcher's page: its tiles, the first one's game by its store ("-" for none)
  int on[MAX_APPS]; const int n = games(on);
  const launcher::Pages pg = pages(on, n);
  const int page = page_ < pg.total() ? page_ : 0, m = pg.count(page);
  printf("[home home_tiles=%d home_first=%s home_page=%d home_pages=%d workshop=%d games_off=%lu]\n", m,
         m ? apps_[on[pg.first(page)]]->store() : "-", page, pg.total(), pg.workshop(page), (unsigned long)gamesOff_);
}
void Shell::debugCmd(const char* cmd) {
  if (!strcmp(cmd, "anytime")) { window_.enabled = 0; windowSet_ = shell::savePlayWindow(*st_, window_); }   // declared host test fixture
  debugDemo(cmd);
  if (!strcmp(cmd, "light")) setLight((shell::Light)((light_ + 1) % shell::LIGHT_COUNT));   // the sim's `b` key
  if (active_ >= 0) {
    if (!strcmp(cmd, "tired")) rec().playSec = (uint32_t)limits_.sessionMinutes * 60;
    else if (!strcmp(cmd, "bedtime")) { rec().playDay = now_ / shell::DAY_SEC; rec().dayPlaySec = (uint32_t)limits_.dailyMinutes * 60; }
    else if (!strcmp(cmd, "rested")) { rec().restUntil = 0; rec().playSec = 0; rec().dayPlaySec = 0; }
    else if (!strcmp(cmd, "younger")) rec().age = 6;
    else if (!strcmp(cmd, "older")) rec().age = 9;
    else if (!strcmp(cmd, "news")) news_.forget();   // as if this kid came from before Kid news: an update's news is all theirs
  }
  if (!strcmp(cmd, "roundend")) {   // as if the open game's round just ended, played on another page: a tap moves on
    telemetry::roundsEnded()++;
    if (screen_ == SH_APP && !warm_) noteRound("");
  }
  if (screen_ == SH_APP) shown().debugCmd(cmd);
}
