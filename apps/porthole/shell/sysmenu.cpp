// The grown-ups' system menu behind a 5 s hold on the picker's title (Info, then Updates and Wifi). Shell palette only
// (root rule 7), no sound. Adult screens render at native resolution with an anti-aliased reading font; logical touch
// coordinates stay unchanged. (What an update brought the kids is shell/news.h.) Design: docs/superpowers/specs/2026-10-17-wireless-updates-design.md.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "shell.h"
#include "sysui.h"
#include "adult_fonts.h"
#include "canvas.h"
#include "launcher.h"
#include "shell_sprites.h"
#include "telemetry_queue.h"
#include "timezone.h"

using namespace gfx;
using namespace shell;

// ---------------------------------------------------------------- the picker's top strip (the battery)
// Held SYS_HOLD_MS: Admin, long enough that no kid gets in by accident; the portraits' long press (delete) is below it, so
// neither sees the other. Held SLEEP_HOLD_MS and let go on the strip (a user decision of 2026-12-09, replacing the
// short tap of 2026-11-28, which kids missed): the board sleeps (takeSleep()), while a ring filling around the battery
// shows it coming; let go sooner, or slide off, and nothing happens. It sleeps only once the finger is up, so the finger
// that asked can never wake it, and a grown-up holding on for Admin passes through it. Device only (a System).
static const uint32_t SLEEP_HOLD_MS = 1000;
static const ui::Box TITLE = {44, 5, 72, 22};   // the battery and the ring shown while holding it
bool Shell::titleHeld() {
  if (!sys_) return false;
  return ui::pressing(in_, TITLE) && in_.heldMs >= SYS_HOLD_MS;   // pressing logs TITLE, finger up or not: the audit sees it
}
bool Shell::pressedTitle() const {   // the press began on the strip: a hold for sleep or Admin, not a tap on what lies under it
  return sys_ && in_.downX >= TITLE.x && in_.downX < TITLE.x + TITLE.w && in_.downY >= TITLE.y && in_.downY < TITLE.y + TITLE.h;
}
bool Shell::askSleep() {
  if (!sys_) return false;
  if (ui::clicked(in_, TITLE) && titleMs_ >= SLEEP_HOLD_MS) sleep_ = slept_ = true;   // the lift's frame: heldMs is already 0
  titleMs_ = ui::pressing(in_, TITLE) ? in_.heldMs : 0;
  return sleep_;
}
static uint8_t ringInk(int i, int admin, int done, int len) {
  if (i < admin) return C_ORANGE;
  if (done == len) return C_DKGREEN;
  return i < done ? C_NAVY : C_WHITE;
}
// The ring: 2 px around the battery (w wide), white, filling navy
// clockwise from the top's middle over SLEEP_HOLD_MS, then green and pulsing: let go now. Held on, orange fills over the
// green the same way until SYS_HOLD_MS, so a grown-up sees Admin coming. Its corners stay inside the glass.
void Shell::drawSleepRing(int w) {
  if (!titleMs_) return;
  const bool native = screen_ == SH_PICK;
  const int l = 80 - w / 2 - 5, r = 80 + (w + 1) / 2 + 4, t = native ? 6 : 8, b = native ? 19 : 23;   // 2x2 blocks' corners: [l, r-1] x [t, b-1]
  const int top = r - 1 - l, side = b - 1 - t, len = 2 * (top + side);
  const int done = titleMs_ >= SLEEP_HOLD_MS ? len : (int)(titleMs_ * (uint32_t)len / SLEEP_HOLD_MS);
  const int admin = done == len ? (int)((titleMs_ - SLEEP_HOLD_MS) * (uint32_t)len / (SYS_HOLD_MS - SLEEP_HOLD_MS)) : 0;
  for (int i = 0; i < len; i++) {
    int k = (i + top / 2) % len, x, y;   // the top's middle first
    if (k < top) { x = l + k; y = t; }
    else if ((k -= top) < side) { x = r - 1; y = t + k; }
    else if ((k -= side) < top) { x = r - 1 - k; y = b - 1; }
    else { k -= top; x = l; y = b - 1 - k; }
    const uint8_t col = ringInk(i, admin, done, len);
    if (native) gfx565::rect(x * 3, y * 3, 5, 5, rgb888_to_565(PALETTE_RGB[col]));
    else rect(x, y, 2, 2, col);
  }
  if (!native && done == len && titleMs_ / 250 % 2) frame(l + 2, t + 2, r - l - 3, b - t - 3, C_DKGREEN);   // full: it pulses, let go
}
using namespace sysui;
// A text field, terminal style: s left-aligned (its tail after a gray "<" when long) and a solid block after it, so nothing moves while
// it waits for a key; while empty, the hint in gray after the block. No block once t is full.
static void sfield(const char* s, const TextEntry& t, const char* hint) {
  spanel({28, 25, 104, 11}, C_WHITE, C_DKBROWN);
  const bool cursor = t.len < TEXT_MAX;
  const int room = cursor ? 93 : 98, lead = stextW("<") + 1;
  int x = 31;
  if (stextW(s) > room) {   // a gray "<" says the start is cut off
    stext(x, 27, "<", C_DKGRAY); x += lead;
    while (stextW(s) > room - lead) s++;
  }
  stext(x, 27, s, C_NAVY);
  x += stextW(s);
  if (cursor) { srect(x + 1, 27, 4, 8, C_NAVY); x += 6; }
  if (!t.len) stext(x, 27, hint, C_DKGRAY);
}

// ---------------------------------------------------------------- Info: label | value rows on navy
static const int ROW = 9, COL = 76;   // labels end at COL, values start 5 px after it
// Widest a value starting at x may be on the row at y, inside a 78 px circle (the audit clips at 79).
static int valueRoom(int x, int y) {
  int d = y < 80 ? 80 - y : y + 8 - 80;
  return (int)sqrtf((float)(78 * 78 - d * d)) + 80 - x;
}
static void row(int y, const char* label, const char* value) {
  stext(COL - stextW(label), y, label, C_LTGRAY);
  char v[40]; fit(v, sizeof v, value, valueRoom(COL + 5, y));   // a long SSID: "HomeNe.."
  stext(COL + 5, y, v, C_WHITE);
}
static void ago(char* out, size_t n, uint32_t now, uint32_t then) {
  uint32_t d = now > then ? now - then : 0;
  if (!then) snprintf(out, n, "never");
  else if (d < 60) snprintf(out, n, "just now");
  else if (d < 3600) snprintf(out, n, "%lu min ago", (unsigned long)(d / 60));
  else if (d < 86400) snprintf(out, n, "%lu h ago", (unsigned long)(d / 3600));
  else snprintf(out, n, "%lu days ago", (unsigned long)(d / 86400));
}
// The status is RAM (IDLE after every boot) but lastCheck is persisted: an IDLE with a lastCheck tried before this boot.
static void wifiResult(char* out, size_t n, const UpdStatus& u, uint32_t now) {
  if (u.state == UP_IDLE && u.lastCheck) ago(out, n, now, u.lastCheck);
  else snprintf(out, n, "%s", u.state == UP_IDLE ? "not yet" : u.state == UP_NO_WIFI ? "no wifi" : u.state == UP_CHECKING ? "trying" : "ok");
}

// Settings: the players and their screen time at the top, where a grown-up looks first; the version under them;
// Games beside Wifi and Updates; Radar's home says whose it is (not the kids' Home); the device's own settings last.
static const ui::Box SET_PLAYERS = {30, 40, 100, 20}, SET_TIME = {30, 64, 100, 20};
static const ui::Box WIFI_BTN = {14, 98, 42, 20}, GAMES_BTN = {59, 98, 42, 20}, UPD_BTN = {104, 98, 42, 20};
static const ui::Box HOME_BTN = {28, 120, 52, 20}, DEVICE_BTN = {82, 120, 50, 20};
void Shell::updateSysInfo() {
  upd_ = sys_->status();
  if (ui::back(in_)) { go(SH_PICK); return; }
  if (tapped(in_, SET_PLAYERS)) { target_ = -1; go(SH_SYS_PLAYERS); return; }
  if (tapped(in_, SET_TIME)) { go(SH_SYS_TIME); return; }
  if (tapped(in_, DEVICE_BTN)) { adminPage_ = 0; go(SH_SYS_ADMIN); return; }
  if (tapped(in_, UPD_BTN)) { go(SH_SYS_UPD); return; }
  if (tapped(in_, GAMES_BTN)) { gamesPage_ = 0; go(SH_SYS_GAMES); return; }
  if (sys_->hasHome() && tapped(in_, HOME_BTN)) { go(SH_SYS_HOME); return; }
  if (tapped(in_, WIFI_BTN)) { netPage_ = 0; scan(); go(SH_SYS_WIFI); }
}
void Shell::drawSysInfo() {
  sclear(C_NAVY); shead(80, 27, "Settings", C_WHITE);
  sbutton(SET_PLAYERS, "Players", C_SKY, down(in_, SET_PLAYERS));
  sbutton(SET_TIME, limitsOn_ ? "Screen time" : "Screen time: off", C_SKY, down(in_, SET_TIME));
  char ver[32]; snprintf(ver, sizeof ver, "Version %.20s", info_.version);
  // The last game save did not land: the grown-up hears it here, in the version's place (About still has the version).
  if (saveFailing_) stextC(80, 87, "Saves failing: storage full?", C_YELLOW);
  else stextC(80, 87, ver, C_LTGRAY);
  sbutton(WIFI_BTN, "Wifi", C_SKY, down(in_, WIFI_BTN));
  sbutton(UPD_BTN, "Updates", C_SKY, down(in_, UPD_BTN));
  sbutton(GAMES_BTN, "Games", C_SKY, down(in_, GAMES_BTN));
  if (sys_->hasHome()) sbutton(HOME_BTN, "Radar home", C_SKY, down(in_, HOME_BTN));
  sbutton(DEVICE_BTN, "Device", C_SKY, down(in_, DEVICE_BTN));
  sback();
}
// About (Device 1/3): what the old Info page listed, for a grown-up chasing a problem.
void Shell::updateSysAbout() { upd_ = sys_->status(); if (ui::back(in_)) go(SH_SYS_ADMIN); }
void Shell::drawSysAbout() {
  sclear(C_NAVY); shead(80, 27, "About", C_WHITE);
  char heap[16], tried[24]; snprintf(heap, sizeof heap, "%lu KB", (unsigned long)(info_.heapFree / 1024));
  wifiResult(tried, sizeof tried, upd_, now_);
  int y = 40;
  row(y, "Version", info_.version); y += ROW;
  row(y, "Slot", info_.slot); y += ROW;
  row(y, "Reset", info_.reset); y += ROW;
  row(y, "Free heap", heap); y += ROW;
  row(y, "SD card", info_.sd ? "yes" : "no"); y += ROW;
  row(y, "Wifi", info_.wifiSaved ? info_.ssid : "none"); y += ROW;
  row(y, upd_.state == UP_IDLE && upd_.lastCheck ? "Checked" : "Last try", tried);   // before this boot: a time, no result
  sback();
}

// ---------------------------------------------------------------- the optional grown-up code
// A separate key: existing devices stay unlocked, and no shipped profile/save layout changes. Leaving Settings for
// the picker ends access; every new way in asks again. The post-update news card never grants menu access.
void Shell::enterSystem() { askAdmin(SH_SYS_INFO); }
// The system menu and the picker's New: behind the grown-up code when one is set, so a new profile cannot dodge the
// limits. Delete comes here only as the grown-up's way in: a profile's own code deletes it too (shell.cpp's choose).
void Shell::askAdmin(Screen next) {
  resetPin(); firstPin_ = 0; afterAdmin_ = next; grownUpNew_ = false;
  if (adminPin_) go(SH_SYS_PIN); else adminPassed();
}
void Shell::adminPassed() {
  if (afterAdmin_ == SH_NAME) { startNew(); grownUpNew_ = adminPin_ != 0; }
  else if (afterAdmin_ == SH_LAUNCHER) select(target_);   // a grown-up's profile, opened where kids play
  else if (afterAdmin_ == SH_DELETE) authorized();
  else if (afterAdmin_ == SH_SYS_ADMIN) { adminPage_ = DEV_DEMO_PAGE; go(SH_SYS_ADMIN); }   // demo mode's way out (shell/demo.cpp)
  else go(SH_SYS_INFO);
}
// The picker's gear: with no kid on the board, or behind a grown-up code, a tap opens Settings (through the code);
// where kids play and no code is set, only a 5 s hold does.
bool Shell::gearUsed() {
  if (!sys_) return false;
  if (ui::pressing(in_, GEAR) && in_.heldMs >= SYS_HOLD_MS) { enterSystem(); return true; }
  if (!tapped(in_, GEAR)) return false;
  if (!kidsHere() || adminPin_) enterSystem(); else toast("For grown-ups");
  return true;
}
// Device 1/3: Clock and Sound share the top row, the warm-up (shell/warmup.cpp) and Usage stats the next two, About last.
static const ui::Box DEV_CLOCK = {30, 58, 48, 19}, DEV_SOUND = {82, 58, 48, 19}, DEV_WARMUP = {30, 80, 100, 19};
static const ui::Box DEV_STATS = {30, 102, 100, 19}, DEV_ABOUT = {52, 133, 56, 18};
// Device 2/3: the grown-up code, its removal and the wizard again.
static const ui::Box DEV_CODE = {30, 58, 100, 19}, DEV_REMOVE = {42, 81, 76, 18}, DEV_AGAIN = {30, 102, 100, 19};
// Device 3/3: demo mode (shell/demo.cpp), its switch and how a grown-up gets back here.
static const ui::Box DEV_DEMO = {30, 68, 100, 18};
static const ui::Box DEV_FACE = {30, 118, 100, 19};   // Sleep face down (os/facedown.h), under demo mode's block
static ui::Box adminPageArrow(bool next) { return {next ? 114 : 26, 26, 20, 18}; }
static const char* const ADMIN_TITLES[] = {"Device 1/3", "Device 2/3", "Device 3/3"};
// Device's page arrows, and all of page 3 (the demo switch): true when the tap was theirs.
bool Shell::adminPaging() {
  if (adminPage_ > 0 && tapped(in_, adminPageArrow(false))) { adminPage_--; return true; }
  if (adminPage_ + 1 < ADMIN_PAGES && tapped(in_, adminPageArrow(true))) { adminPage_++; return true; }
  if (adminPage_ != DEV_DEMO_PAGE) return false;
  if (tapped(in_, DEV_FACE) && !saveFaceDown(!faceDownOn_)) toast("Could not save");
  if (!tapped(in_, DEV_DEMO)) return true;
  const bool on = !demo_;
  if (!saveDemo(on)) toast("Could not save");
  else toast(on ? "Hold the top 5 s to leave" : "Demo mode off");   // on: the demo launcher shows it
  return true;
}
void Shell::updateSysAdmin() {
  if (ui::back(in_)) { go(SH_SYS_INFO); return; }
  if (adminPaging()) return;
  if (adminPage_) adminPage1(); else adminPage0();
}
void Shell::adminPage0() {
  if (tapped(in_, DEV_CLOCK)) { go(SH_SYS_CLOCK); return; }
  if (tapped(in_, DEV_ABOUT)) { go(SH_SYS_ABOUT); return; }
  if (tapped(in_, DEV_SOUND)) saveSound(!sound_);   // a failed write leaves the switch as it was
  if (tapped(in_, DEV_WARMUP) && !saveWarmup(!warmupOn_)) toast("Could not save");
  if (tapped(in_, DEV_STATS)) telemetryTap();
}
void Shell::adminPage1() {
  if (tapped(in_, DEV_CODE)) { resetPin(); firstPin_ = 0; go(SH_SYS_PIN_SET); return; }
  if (!demo_ && tapped(in_, DEV_AGAIN)) { go(SH_SYS_SETUP_AGAIN); return; }   // a demo's guest is not the board's
  if (adminPin_ && tapped(in_, DEV_REMOVE)) go(SH_SYS_REMOVE);
}
// Device 1/3's top line: the battery (os/battery.h) in volts, the estimate and a time left once one is known.
void Shell::batteryLine(char* out, size_t n) {
  const battery::Reading b = sys_->battery();
  if (!b.present()) { snprintf(out, n, "Device settings"); return; }
  const unsigned cv = (b.mv + 5) / 10;   // 3.92 V
  const int k = snprintf(out, n, "Battery %u%%, %s%u.%02u V", b.pct, b.charging ? "charging, " : "", cv / 100, cv % 100);
  if (b.minutesLeft >= 90) snprintf(out + k, n - k, ", ~%d h left", (b.minutesLeft + 30) / 60);
  else if (b.minutesLeft >= 0) snprintf(out + k, n - k, ", ~%d min left", b.minutesLeft);
}
// Device 3/3: demo mode for a meetup table (what it does, and the way back here), and Sleep face down.
void Shell::drawAdminSwitches() {
  stextC(80, 58, "For a table of strangers", C_LTGRAY);
  sbutton(DEV_DEMO, demo_ ? "Demo mode: on" : "Demo mode: off", demo_ ? C_YELLOW : C_LTGRAY, down(in_, DEV_DEMO));
  stextC(80, 89, "A guest, no codes or limits.", C_LTGRAY);
  stextC(80, 98, "Nothing kept between visitors.", C_LTGRAY);
  stextC(80, 107, "Leave: hold battery 5 s.", C_LTGRAY);
  sbutton(DEV_FACE, faceDownOn_ ? "Sleep face down: on" : "Sleep face down: off", faceDownOn_ ? C_SKY : C_LTGRAY, down(in_, DEV_FACE));
}
void Shell::drawSysAdmin() {
  sclear(C_NAVY);
  static_assert(sizeof ADMIN_TITLES / sizeof ADMIN_TITLES[0] == ADMIN_PAGES, "one title per Device page");
  shead(80, 33, ADMIN_TITLES[adminPage_], C_WHITE);
  const ui::Box prev = adminPageArrow(false), next = adminPageArrow(true);
  if (adminPage_ > 0) sbutton(prev, "<", C_SKY, down(in_, prev));
  if (adminPage_ + 1 < ADMIN_PAGES) sbutton(next, ">", C_SKY, down(in_, next));
  if (adminPage_ == DEV_DEMO_PAGE) drawAdminSwitches(); else if (adminPage_) drawAdminPage1(); else drawAdminPage0();
  sback();
}
void Shell::drawAdminPage0() {
  char bat[48]; batteryLine(bat, sizeof bat);
  stextC(80, 46, bat, C_LTGRAY);
  sbutton(DEV_CLOCK, "Clock", C_SKY, down(in_, DEV_CLOCK));
  sbutton(DEV_SOUND, sound_ ? "Sound: on" : "Sound: off", sound_ ? C_SKY : C_LTGRAY, down(in_, DEV_SOUND));
  sbutton(DEV_WARMUP, warmupOn_ ? "Math quiz: on" : "Math quiz: off", warmupOn_ ? C_SKY : C_LTGRAY, down(in_, DEV_WARMUP));
  drawTelemetry();
  sbutton(DEV_ABOUT, "About", C_SKY, down(in_, DEV_ABOUT));
}
void Shell::drawAdminPage1() {
  stextC(80, 46, adminPin_ ? "Grown-up code: on" : "Grown-up code: off", C_LTGRAY);
  sbutton(DEV_CODE, adminPin_ ? "Change code" : "Set grown-up code", C_SKY, down(in_, DEV_CODE));
  if (!demo_) sbutton(DEV_AGAIN, "Set up again", C_SKY, down(in_, DEV_AGAIN));
  if (adminPin_) sbutton(DEV_REMOVE, "Remove code", C_LTGRAY, down(in_, DEV_REMOVE));
}
// "Usage stats": on by default (opt-out); on sends what is played with a board id (from the chip) and per-kid player ids (from a board-kept salt, the slot and name), never a name. While on, the
// board's id shows under it, so its owner can find this board's events.
void Shell::telemetryTap() {
  const bool on = sys_->telemetryStatus().level;
  if (!sys_->setTelemetryLevel(on ? telemetry::OFF : telemetry::PERSONAL)) toast("Could not save");
}
void Shell::drawTelemetry() {
  const TelemetryStatus t = sys_->telemetryStatus();
  sbutton(DEV_STATS, t.level ? "Usage stats: on" : "Usage stats: off", t.level ? C_SKY : C_LTGRAY, down(in_, DEV_STATS));
  if (!t.level || !t.device[0]) return;
  char line[32]; snprintf(line, sizeof line, "ID %s", t.device);
  stextC(80, 123, line, C_LTGRAY);
}
// An Admin switch's one byte in "sys", read back: a failed flash write must not claim the switch changed.
static bool saveByte(shell::Store& st, const char* key, bool on) {
  const uint8_t v = on ? 1 : 0;
  st.save("sys", key, &v, 1);
  uint8_t saved = 2;
  return st.load("sys", key, &saved, 1) == 1 && saved == v;
}
bool Shell::saveSound(bool on) {
  if (!saveByte(*st_, "sound", on)) return false;
  sound_ = on;
  return true;
}
// Sleep face down's byte, in nvs2 (os/nvs_stores.h): nvs has no entries to spare. Missing is on.
bool Shell::saveFaceDown(bool on) {
  const uint8_t v = on ? 1 : 0;
  real_->save("device", "facedown", &v, 1);   // never demo mode's RAM store
  uint8_t saved = 2;
  if (real_->load("device", "facedown", &saved, 1) != 1 || saved != v) return false;
  faceDownOn_ = on;
  return true;
}
// A failed flash write must not claim the code changed.
bool Shell::saveAdminPin(uint16_t code) {
  if (!st_->save("sys", "admin", &code, sizeof code)) return false;
  adminPin_ = code;
  return true;
}
// Adult keypad: 0-9 and erase, four masked digits, automatic submission after the last digit has shown briefly.
// Kept separate from the kids' nine big keys so an admin code can include zero without changing their flow.
static ui::Box adminKey(int k) { return k == 9 ? ui::Box{65, 117, 28, 19} : ui::Box{35 + k % 3 * 30, 54 + k / 3 * 21, 28, 19}; }
static const ui::Box ADMIN_ERASE = {35, 117, 28, 19};
void Shell::updateSysPin() {
  if (ui::back(in_)) { sysPinBack(); return; }
  if (pinLen_ == 4) {   // a key pressed while the fourth dot shows is the next screen's first (the repeat): never lost
    const char next = adminDigit();
    if (!next && (ms_ - pinMs_ < 400 || in_.down)) return;   // a finger down waits: its lift is that key
    submitSysPin();
    if (next && screen_ >= SH_SYS_PIN && screen_ <= SH_SYS_PIN_AGAIN && !adminKeysHeld()) typeDigit(next);
    return;
  }
  if (adminKeysHeld()) return;
  if (ui::clicked(in_, ADMIN_ERASE)) { if (pinLen_) pin_[--pinLen_] = 0; return; }
  if (const char d = adminDigit()) typeDigit(d);
}
// The grown-up's code for a delete reached from a kid's pad goes back to that pad; otherwise the picker, or Admin.
void Shell::sysPinBack() {
  const bool kidPad = screen_ == SH_SYS_PIN && afterAdmin_ == SH_DELETE && prof_.rec[target_].pin;
  resetPin(); firstPin_ = 0;
  go(kidPad ? SH_PIN : screen_ == SH_SYS_PIN ? SH_PICK : wizard_ ? SH_SETUP_CODE : SH_SYS_ADMIN);
}
// A wrong code's shake, or too many wrong tries (pinlock.h), holds the keys: a kid mashing the grown-up code is slowed
// (a tap on a grown-up's row opens it). Choosing a code has no shake: a mismatch starts the pad over.
bool Shell::adminKeysHeld() { return os::before(ms_, pinWrongUntil_) || (screen_ == SH_SYS_PIN && pinWait(shell::ADMIN_LOCK)); }
char Shell::adminDigit() const {   // on release, however long the press
  for (int k = 0; k < 10; k++) if (ui::clicked(in_, adminKey(k))) return k == 9 ? '0' : (char)('1' + k);
  return 0;
}
void Shell::submitSysPin() {
  const uint16_t code = pinCode(pin_); resetPin();
  if (screen_ == SH_SYS_PIN_SET) { firstPin_ = code; go(SH_SYS_PIN_AGAIN); return; }
  if (screen_ == SH_SYS_PIN) {
    if (code == adminPin_) { pinClear(shell::ADMIN_LOCK); adminPassed(); return; }
    pinStrike(shell::ADMIN_LOCK); pinWrongUntil_ = ms_ + 900; toast(pinWait(shell::ADMIN_LOCK) ? "Wrong code" : "Wrong code. Try again."); return;
  }
  if (code != firstPin_) { firstPin_ = 0; go(SH_SYS_PIN_SET); toast("Codes did not match"); return; }
  const bool ok = saveAdminPin(code); firstPin_ = 0;
  if (wizard_ && ok) { setupNext(ST_CODE); return; }   // the last screen says so
  go(wizard_ ? SH_SETUP_CODE : SH_SYS_ADMIN); toast(ok ? "Grown-up code saved" : "Could not save code");
}
void Shell::drawSysPin() {
  sclear(C_NAVY);
  const char* prompt = screen_ == SH_SYS_PIN ? "Grown-up code?" : screen_ == SH_SYS_PIN_SET ? "Choose 4 digits" : "Repeat the code";
  const uint32_t wait = screen_ == SH_SYS_PIN ? pinWait(shell::ADMIN_LOCK) : 0;
  shead(80, 32, os::before(ms_, toastUntil_) ? toast_ : wait ? "Too many tries" : prompt, C_WHITE);
  for (int i = 0; i < 4; i++) {
    const int x = 58 + i * 12;
    sframe(x, 43, 10, 9, os::before(ms_, pinWrongUntil_) ? (uint8_t)C_YELLOW : (uint8_t)C_WHITE);
    if (i < pinLen_) scircle(x + 5, 47, 2, C_WHITE);
  }
  if (wait) {   // the keys come back when the wait is over
    char line[32]; snprintf(line, sizeof line, "Try again in %u s", (unsigned)wait);
    stextC(80, 80, line, C_WHITE); sback(); return;
  }
  for (int k = 0; k < 10; k++) {
    const ui::Box b = adminKey(k); char digit[2] = {k == 9 ? '0' : (char)('1' + k), 0};
    sbutton(b, "", C_WHITE, down(in_, b), 1);
    font::text(adult::FONT32, digit, (b.x + b.w / 2) * 3 - font::textWidth(adult::FONT32, digit) / 2, b.y * 3 + (b.h * 3 - adult::FONT32.lineHeight) / 2 + (down(in_, b) ? 3 : 0), scol(C_DKBROWN));
  }
  sbutton(ADMIN_ERASE, "Del", C_SKY, down(in_, ADMIN_ERASE), 1);
  sback();
}
static const ui::Box CONFIRM_NO = {30, 84, 100, 20}, CONFIRM_YES = {30, 108, 100, 20};
void Shell::updateSysConfirm() {
  if (ui::back(in_) || tapped(in_, CONFIRM_NO)) { go(screen_ == SH_SYS_REMOVE ? SH_SYS_ADMIN : SH_SYS_TIME); return; }
  if (!tapped(in_, CONFIRM_YES)) return;
  if (screen_ == SH_SYS_REMOVE) {
    const bool ok = saveAdminPin(0);
    go(SH_SYS_ADMIN); toast(ok ? "Grown-up code removed" : "Could not remove code");
  } else {
    const bool ok = resetLimits(*st_, prof_);
    go(SH_SYS_TIME); toast(ok ? "Usage reset" : "Reset failed. Retry");
  }
}
void Shell::drawSysConfirm() {
  sclear(C_NAVY);
  const bool remove = screen_ == SH_SYS_REMOVE;
  shead(80, 34, remove ? "Remove grown-up code?" : "Reset everyone's usage?", C_WHITE);
  stextC(80, 49, remove ? "Settings will open" : "Clear daily play and rest", C_LTGRAY);
  stextC(80, 60, remove ? "without a code." : "timers for every profile.", C_LTGRAY);
  if (!remove) stextC(80, 71, "Game progress is kept.", C_LTGRAY);
  sbutton(CONFIRM_NO, "Cancel", C_GREEN, down(in_, CONFIRM_NO));
  sbutton(CONFIRM_YES, remove ? "Remove code" : "Reset usage", C_SKY, down(in_, CONFIRM_YES));
  sback();
}

// A shell sprite at native size: a launcher picture at 2 physical px a pixel (2/3 of a tile's), a face at 3.
static void sicon(const gfx::Sprite& s, int x, int y, int px = 2) {
  for (int r = 0; r < s.h; r++)
    for (int c = 0; c < s.w; c++) if (s.px[r * s.w + c] != C_T) gfx565::rect(x + c * px, y + r * px, px, px, scol(s.px[r * s.w + c]));
}
// ---------------------------------------------------------------- Players: each one's page, where a grown-up changes it
// Rows map through nth(): a deleted profile leaves a stable-id hole. No player's own code is asked here; the system
// menu already checked the grown-up's. Each edit writes one field of the record and reads it back; saves, stars and
// usage are never touched. Name, face, age, a new code and delete are the New screens in edit mode (shell.cpp).
static ui::Box playerRow(int i) { return {30, 46 + i * 22, 100, 20}; }
void Shell::updateSysPlayers() {
  if (ui::back(in_)) { go(SH_SYS_INFO); return; }
  for (int i = 0; i < prof_.count(); i++)
    if (tapped(in_, playerRow(i))) { target_ = prof_.nth(i); go(SH_SYS_PLAYER); return; }
}
void Shell::drawSysPlayers() {
  sclear(C_NAVY);
  shead(80, 33, "Players", C_WHITE);
  if (!prof_.count()) stextC(80, 70, "No players yet", C_LTGRAY);
  for (int i = 0; i < prof_.count(); i++) {
    const Record& r = prof_.rec[prof_.nth(i)]; const ui::Box b = playerRow(i);
    sbutton(b, "", C_SKY, down(in_, b));
    char name[12]; fit(name, sizeof name, r.name, 54);
    const int dy = down(in_, b) ? 1 : 0;
    stext(b.x + 6, b.y + 6 + dy, name, C_DKBROWN);
    stext(b.x + 66, b.y + 6 + dy, r.pin ? "PIN" : "No PIN", C_DKBROWN);
  }
  sback();
}
void Shell::edited(const Record& changed) {
  Record r = prof_.rec[target_];   // only the page's fields: a clock fix may have moved the stamps since the edit opened
  memcpy(r.name, changed.name, sizeof r.name); r.avatar = changed.avatar; r.age = changed.age; r.pin = changed.pin;
  const bool ok = saveChecked(*st_, prof_, target_, r);
  if (ok && changed.pin) pinClear(target_);   // a new code starts with no strikes, even the same code again
  go(SH_SYS_PLAYER);   // the page shows what changed: only a failure says so
  if (!ok) toast("Could not save");
}
void Shell::edit(Screen s) {
  draft_ = prof_.rec[target_];   // the screens write their field into it, as in New
  editing_ = true;   // go() keeps it through the New screens and drops it anywhere else
  if (s == SH_NAME) { snprintf(name_, sizeof name_, "%s", draft_.name); nameLen_ = (int)strlen(name_); namePage_ = (uint8_t)name_[0] >= 0x80 ? 2 : 0; }   // a Ukrainian name opens on its alphabet
  if (s == SH_PIN_SET) resetPin();
  if (s == SH_DELETE) holdTop_ = in_.y >= 80;   // as on the picker: the hold goes to the half the finger was not on
  go(s);
}
// The page: face and name on top, then Name, Face and Age, the PIN line and its buttons, and Delete apart at the bottom.
static const ui::Box P_NAME = {22, 48, 38, 20}, P_FACE = {62, 48, 36, 20}, P_AGE = {100, 48, 38, 20};
static const ui::Box P_PIN_SET = {30, 86, 48, 20}, P_PIN_REMOVE = {82, 86, 48, 20}, P_PIN_ONLY = {30, 86, 100, 20};
static const ui::Box P_DELETE = {44, 116, 72, 20};
void Shell::updateSysPlayer() {
  if (target_ < 0 || !prof_.used[target_] || ui::back(in_)) { go(SH_SYS_PLAYERS); return; }
  const bool pin = prof_.rec[target_].pin;
  if (tapped(in_, P_NAME)) edit(SH_NAME);
  else if (tapped(in_, P_FACE)) edit(SH_AVATAR);
  else if (tapped(in_, P_AGE)) edit(SH_AGE);
  else if (tapped(in_, pin ? P_PIN_SET : P_PIN_ONLY)) edit(SH_PIN_SET);
  else if (pin && tapped(in_, P_PIN_REMOVE)) go(SH_SYS_PLAYER_PIN);
  else if (tapped(in_, P_DELETE) && !deleteLocked()) edit(SH_DELETE);
  else if (tapped(in_, P_DELETE)) toast("First set a code: Device 2/3");
}
static void ageLabel(char* out, size_t n, uint8_t age) {
  if (age == AGE_ADULT) snprintf(out, n, "Adult");
  else if (age == AGE_TEEN) snprintf(out, n, "Teen");
  else if (age) snprintf(out, n, "Age %u", (unsigned)age);
  else snprintf(out, n, "Age ?");
}
void Shell::drawSysPlayer() {
  sclear(C_NAVY);
  const Record& r = prof_.rec[target_];
  const gfx::Sprite& face = SPR_AVATARS[r.avatar % NUM_AVATARS];
  char name[12]; fit(name, sizeof name, r.name, 60);
  const int x = 80 - (face.w + 4 + stextW(name)) / 2;
  sicon(face, x * 3, 25 * 3, 3);
  stext(x + face.w + 4, 31, name, C_YELLOW);
  char age[12]; ageLabel(age, sizeof age, r.age);
  sbutton(P_NAME, "Name", C_SKY, down(in_, P_NAME));
  sbutton(P_FACE, "Face", C_SKY, down(in_, P_FACE));
  sbutton(P_AGE, age, C_SKY, down(in_, P_AGE));
  stextC(80, 74, r.pin ? "PIN: on" : "PIN: off", C_LTGRAY);
  if (r.pin) {
    sbutton(P_PIN_SET, "Change", C_SKY, down(in_, P_PIN_SET));
    sbutton(P_PIN_REMOVE, "Remove", C_SKY, down(in_, P_PIN_REMOVE));
  } else sbutton(P_PIN_ONLY, "Set PIN", C_SKY, down(in_, P_PIN_ONLY));
  sbutton(P_DELETE, "Delete", deleteLocked() ? (uint8_t)C_LTGRAY : (uint8_t)C_PLUM, down(in_, P_DELETE));
  sback();
}
void Shell::updateSysPlayerPin() {
  if (ui::back(in_) || tapped(in_, CONFIRM_NO)) { go(SH_SYS_PLAYER); return; }
  if (!tapped(in_, CONFIRM_YES)) return;
  draft_ = prof_.rec[target_]; draft_.pin = 0;
  edited(draft_);
}
void Shell::drawSysPlayerPin() {
  sclear(C_NAVY);
  shead(80, 34, "Remove PIN?", C_WHITE);
  stextC(80, 48, prof_.rec[target_].name, C_YELLOW);
  stextC(80, 61, "They will play", C_LTGRAY);
  stextC(80, 72, "without a PIN.", C_LTGRAY);
  sbutton(CONFIRM_NO, "Cancel", C_GREEN, down(in_, CONFIRM_NO));
  sbutton(CONFIRM_YES, "Remove PIN", C_SKY, down(in_, CONFIRM_YES));
  sback();
}

// ---------------------------------------------------------------- Games (from Info): the games on this device, 3 a page
// Off hides a game from every kid's launcher (shell::GamesOff); its saves and stars stay for when it is back
// on, and a line under the rows says so. The last game on cannot go off. Each change saves at once and is read back.
static const int GAME_ROWS = 3;
static ui::Box gameRow(int i) { return {22, 30 + i * 23, 116, 21}; }   // the picture's 56 physical rows fit inside
static const ui::Box GAMES_PREV = {32, 122, 22, 18}, GAMES_NEXT = {106, 122, 22, 18};
static int gamePages(int n) { return (n + GAME_ROWS - 1) / GAME_ROWS; }
void Shell::updateSysGames() {
  if (ui::back(in_)) { go(SH_SYS_INFO); return; }
  const int pages = gamePages(nApps_);
  if (gamesPage_ > 0 && tapped(in_, GAMES_PREV)) gamesPage_--;
  if (gamesPage_ + 1 < pages && tapped(in_, GAMES_NEXT)) gamesPage_++;
  for (int i = 0; i < GAME_ROWS; i++) {
    const int k = gamesPage_ * GAME_ROWS + i;
    if (k < nApps_ && tapped(in_, gameRow(i))) { toggleGame(k); return; }
  }
}
void Shell::toggleGame(int k) {
  const uint32_t off = gamesOff_ ^ gameBit(ids_[k]);
  uint32_t addons = 0;   // an add-on is no game: one left on does not keep a game on
  for (int j = 0; j < nApps_; j++) if (apps_[j]->addon()) addons |= gameBit(ids_[j]);
  if (allOff(ids_, nApps_, off | addons)) { toast("Keep one game on"); return; }
  if (!saveGamesOff(*st_, off)) { toast("Could not save"); return; }
  gamesOff_ = off;
}
void Shell::drawSysGames() {
  sclear(C_NAVY);
  const int pages = gamePages(nApps_);
  for (int i = 0; i < GAME_ROWS && gamesPage_ * GAME_ROWS + i < nApps_; i++) {
    const int k = gamesPage_ * GAME_ROWS + i; const ui::Box b = gameRow(i);
    const bool pressed = down(in_, b), on = !(gamesOff_ & gameBit(ids_[k]));
    const int dy = pressed ? 1 : 0, sx = b.x + b.w - 25, sy = b.y + 6 + dy;
    sbutton(b, "", on ? C_WHITE : C_LTGRAY, pressed);
    sicon(apps_[k]->icon(), (b.x + 3) * 3, (b.y + 1 + dy) * 3);   // clear of the row's rounded corner
    char name[16]; fit(name, sizeof name, apps_[k]->name(), sx - 2 - (b.x + 30));
    stext(b.x + 30, b.y + 6 + dy, name, on ? C_NAVY : C_DKGRAY);
    sround(sx, sy, 20, 10, on ? C_GREEN : C_DKGRAY);   // the switch: its knob right on green when on
    scircle(on ? sx + 15 : sx + 5, sy + 5, 4, C_WHITE);
  }
  stextC(80, 102, "Off only hides a game; saves stay.", C_WHITE);
  char label[32]; snprintf(label, sizeof label, pages > 1 ? "Games %d/%d" : "Games", gamesPage_ + 1, pages);
  stextC(80, 125, label, C_LTGRAY);
  if (pages > 1) {
    sbutton(GAMES_PREV, "<", gamesPage_ > 0 ? (uint8_t)C_SKY : (uint8_t)C_DKGRAY, gamesPage_ > 0 && down(in_, GAMES_PREV));
    sbutton(GAMES_NEXT, ">", gamesPage_ + 1 < pages ? (uint8_t)C_SKY : (uint8_t)C_DKGRAY, gamesPage_ + 1 < pages && down(in_, GAMES_NEXT));
  }
  sback();
}

static bool typeInto(const Input& in, TextEntry& t);

// ---------------------------------------------------------------- Screen time: one home for limits, play hours and deliberate exceptions
// Everything on one screen: the master switch, session and daily total stepped in place (saved at once), the play window.
static const ui::Box TIME_SWITCH = {20, 38, 58, 18}, TIME_TEENS = {82, 38, 58, 18}, TIME_WINDOW = {30, 101, 100, 18};
static const ui::Box TIME_RESET = {27, 122, 52, 18}, TIME_ALLOW = {81, 122, 52, 18};
static ui::Box timeStep(int row, bool plus) { return {plus ? 108 : 28, 59 + row * 21, 24, 18}; }
static void friendlyTime(char* out, size_t n, int minute) {
  const int hour = minute / 60;
  if (minute % 60) snprintf(out, n, "%d:%02d %s", hour % 12 ? hour % 12 : 12, minute % 60, hour < 12 ? "AM" : "PM");
  else snprintf(out, n, "%d %s", hour % 12 ? hour % 12 : 12, hour < 12 ? "AM" : "PM");
}
static int limitStep(const Input& in, const ui::Box& box, int value, int delta) {
  const bool tap = tapped(in, box) && !in.longTap, held = in.longPress && in.hit(box.x, box.y, box.w, box.h);   // the hold's +10 alone
  if (!tap && !held) return value;
  int next = value + delta * (held ? 10 : 1);
  return next < 1 ? 1 : next > 1440 ? 1440 : next;
}
static int stepped(const Input& in, int row, int value) {
  return limitStep(in, timeStep(row, true), limitStep(in, timeStep(row, false), value, -1), 1);
}
// The session never passes the daily total: its + stops there (grayed: no toast, it would cover the row), and a daily
// total lowered under it takes the session down.
void Shell::stepLimits() {
  const int session = stepped(in_, 0, limits_.sessionMinutes), daily = stepped(in_, 1, limits_.dailyMinutes);
  const shell::Limits next{(uint16_t)(session < daily ? session : daily), (uint16_t)daily};
  if (next.sessionMinutes == limits_.sessionMinutes && next.dailyMinutes == limits_.dailyMinutes) return;
  if (!saveLimits(*st_, next)) { toast("Could not save limit"); return; }
  limits_ = next;
}
bool Shell::timeButtons() {
  if (tapped(in_, TIME_WINDOW)) { windowDraft_ = window_; go(SH_SYS_WINDOW); return true; }
  if (tapped(in_, TIME_RESET)) { go(SH_SYS_RESET); return true; }
  if (!tapped(in_, TIME_ALLOW)) return false;
  if (allowance_.active(ms_)) { allowance_.stop(); toast("Extra time ended"); }
  else go(SH_SYS_ALLOW);
  return true;
}
// Teens too: screen time holds a teen's profile as well (a grown-up's never). "sys"/"setup", read back.
bool Shell::saveTeens(bool on) {
  shell::Setup next = setup_; next.teens = on ? 1 : 0;
  if (shell::newerSetup(*st_) || !saveSetup(*st_, next)) return false;   // a newer build's answers stay
  setup_ = next; setupSaved_ = true;
  return true;
}
void Shell::updateSysTime() {
  if (ui::back(in_)) { go(SH_SYS_INFO); return; }
  if (tapped(in_, TIME_TEENS)) { if (!saveTeens(!setup_.teens)) toast("Could not save"); return; }
  if (tapped(in_, TIME_SWITCH)) {   // a failed write leaves the switch as it was
    if (saveLimitsOn(*st_, !limitsOn_)) limitsOn_ = !limitsOn_;
    else toast("Could not save");
    return;
  }
  if (limitsOn_ && !timeButtons()) stepLimits();
}
static void stepper(const Input& in, int row, const char* label, unsigned minutes, bool canAdd) {
  const ui::Box minus = timeStep(row, false), plus = timeStep(row, true);
  sbutton(minus, "-", C_SKY, down(in, minus));
  sbutton(plus, "+", canAdd ? (uint8_t)C_SKY : (uint8_t)C_DKGRAY, down(in, plus));
  char value[16]; snprintf(value, sizeof value, "%u min", minutes);
  stextC(80, minus.y, label, C_LTGRAY); stextC(80, minus.y + 9, value, C_WHITE);
}
void Shell::drawSysTime() {
  sclear(C_NAVY); shead(80, 27, "Screen time", C_WHITE);
  sbutton(TIME_SWITCH, limitsOn_ ? "Limits: on" : "Limits: off", limitsOn_ ? C_SKY : C_LTGRAY, down(in_, TIME_SWITCH));
  sbutton(TIME_TEENS, setup_.teens ? "Teens too: on" : "Teens too: off", setup_.teens ? C_SKY : C_LTGRAY, down(in_, TIME_TEENS));
  if (!limitsOn_) {
    stextC(80, 68, "No session, daily or", C_LTGRAY); stextC(80, 79, "play window limits.", C_LTGRAY);
    stextC(80, 96, "Your settings are kept.", C_LTGRAY); sback(); return;
  }
  stepper(in_, 0, "Session", limits_.sessionMinutes, limits_.sessionMinutes < limits_.dailyMinutes);
  stepper(in_, 1, "Daily total", limits_.dailyMinutes, limits_.dailyMinutes < 1440);
  char value[40], start[16], end[16];
  friendlyTime(start, sizeof start, window_.startMinute); friendlyTime(end, sizeof end, window_.endMinute);
  if (window_.enabled) snprintf(value, sizeof value, "Play %s to %s", start, end);
  else snprintf(value, sizeof value, "Play any time");
  sbutton(TIME_WINDOW, value, C_SKY, down(in_, TIME_WINDOW));
  sbutton(TIME_RESET, "Reset usage", C_SKY, down(in_, TIME_RESET));
  if (allowance_.active(ms_)) snprintf(value, sizeof value, "End %lu min", (unsigned long)allowance_.minutesLeft(ms_));
  else snprintf(value, sizeof value, "Allow 30 min");
  sbutton(TIME_ALLOW, value, C_GREEN, down(in_, TIME_ALLOW)); sback();
}
static const ui::Box WINDOW_TOGGLE = {42, 40, 76, 18}, WINDOW_CANCEL = {37, 125, 40, 20}, WINDOW_SAVE = {83, 125, 40, 20};
static ui::Box windowStep(int row, bool plus) { return {plus ? 110 : 26, 70 + row * 32, 24, 20}; }
static uint16_t stepTime(const Input& in, const ui::Box& b, uint16_t value, int sign) {
  if (tapped(in, b) && !in.longTap) return (uint16_t)((value + 1440 + sign * 15) % 1440);   // a hold's lift adds nothing
  if (in.longPress && in.hit(b.x, b.y, b.w, b.h)) return (uint16_t)((value + 1440 + sign * 60) % 1440);
  return value;
}
void Shell::updateSysWindow() {
  if (ui::back(in_) || tapped(in_, WINDOW_CANCEL)) { go(SH_SYS_TIME); return; }
  if (tapped(in_, WINDOW_TOGGLE)) windowDraft_.enabled = !windowDraft_.enabled;
  uint16_t* values[2] = {&windowDraft_.startMinute, &windowDraft_.endMinute};
  for (int i = 0; i < 2; i++) {
    *values[i] = stepTime(in_, windowStep(i, false), *values[i], -1);
    *values[i] = stepTime(in_, windowStep(i, true), *values[i], 1);
  }
  if (!tapped(in_, WINDOW_SAVE)) return;
  if (windowDraft_.startMinute == windowDraft_.endMinute) { toast("Choose different times"); return; }
  if (!savePlayWindow(*st_, windowDraft_)) { toast("Could not save hours"); return; }
  window_ = windowDraft_; windowSet_ = true; go(SH_SYS_TIME); toast("Play window saved");
}
void Shell::drawSysWindow() {
  sclear(C_NAVY); shead(80, 28, "Play window", C_WHITE);
  sbutton(WINDOW_TOGGLE, windowDraft_.enabled ? "Enabled" : "Off: any time", C_SKY, down(in_, WINDOW_TOGGLE));
  for (int i = 0; i < 2; i++) {
    stextC(80, 61 + i * 32, i ? "Until" : "From", C_LTGRAY);
    const ui::Box minus = windowStep(i, false), plus = windowStep(i, true);
    sbutton(minus, "-", C_SKY, down(in_, minus)); sbutton(plus, "+", C_SKY, down(in_, plus));
    char time[16]; friendlyTime(time, sizeof time, i ? windowDraft_.endMinute : windowDraft_.startMinute);
    stextC(80, minus.y + 6, time, C_WHITE);
  }
  sbutton(WINDOW_CANCEL, "Cancel", C_LTGRAY, down(in_, WINDOW_CANCEL)); sbutton(WINDOW_SAVE, "Save", C_GREEN, down(in_, WINDOW_SAVE)); sback();
}
void Shell::updateSysAllowance() {
  if (ui::back(in_) || tapped(in_, CONFIRM_NO)) { go(SH_SYS_TIME); return; }
  if (!tapped(in_, CONFIRM_YES)) return;
  allowance_.start(ms_); go(SH_SYS_TIME); toast("Extra time: 30 minutes");
}
void Shell::drawSysAllowance() {
  sclear(C_NAVY); shead(80, 34, "Allow 30 minutes?", C_WHITE);
  stextC(80, 49, "Ignore limits and play hours", C_LTGRAY);
  stextC(80, 60, "for everyone, temporarily.", C_LTGRAY);
  stextC(80, 71, "Usage still counts.", C_LTGRAY);
  sbutton(CONFIRM_NO, "Cancel", C_LTGRAY, down(in_, CONFIRM_NO));
  sbutton(CONFIRM_YES, "Allow 30 min", C_GREEN, down(in_, CONFIRM_YES)); sback();
}

// ---------------------------------------------------------------- Clock: local IANA zone, automatic detection and ordinary clock sync
static const ui::Box CLOCK_ZONE = {30, 77, 100, 20}, CLOCK_AUTO = {30, 101, 100, 20};
static const ui::Box CLOCK_DETECT = {37, 125, 40, 20}, CLOCK_SYNC = {83, 125, 40, 20};
void Shell::updateSysClock() {
  if (ui::back(in_)) { go(SH_SYS_ADMIN); return; }
  const ClockStatus clock = sys_->clockStatus();
  if (tapped(in_, CLOCK_ZONE)) { zonePage_ = 0; zoneQuery_ = TextEntry{}; go(SH_SYS_ZONE); return; }
  if (tapped(in_, CLOCK_AUTO)) {
    toast(sys_->setTimeZone(clock.zone, !clock.automaticZone) ? "Time zone mode saved" : "Could not save mode"); return;
  }
  if (tapped(in_, CLOCK_DETECT)) {
    if (!clock.automaticZone && !sys_->setTimeZone(clock.zone, true)) { toast("Could not enable auto"); return; }
    if (clock.zoneState != ZONE_LOOKING && !sys_->detectTimeZone()) toast("Wifi busy. Try again");
  }
  if (clock.state != TIME_SYNCING && tapped(in_, CLOCK_SYNC) && !sys_->syncClock()) toast("Wifi busy. Try again");
}
void Shell::drawSysClock() {
  sclear(C_NAVY); shead(80, 28, "Clock", C_WHITE);
  const time_t epoch = now_; struct tm date{}; gmtime_r(&epoch, &date);
  char current[32]; strftime(current, sizeof current, "%b %d, %I:%M %p", &date); stextC(80, 43, current, C_WHITE);
  const ClockStatus clock = sys_->clockStatus();
  static const char* const STATES[] = {"Using device clock", "Syncing with wifi...", "Wifi time synced", "No wifi connection", "Time sync failed"};
  const char* status = clock.zoneState == ZONE_LOOKING ? "Detecting time zone..." : clock.zoneState == ZONE_FAILED ? "Zone lookup failed; saved zone" : STATES[clock.state];
  stextC(80, 55, status, clock.state == TIME_OK && clock.zoneState != ZONE_FAILED ? (uint8_t)C_GREEN : (uint8_t)C_YELLOW);
  stextC(80, 67, "Time zone", C_LTGRAY);
  const timezones::Zone* zone = timezones::find(clock.zone);
  char label[48]; fit(label, sizeof label, zone ? zone->label : clock.zone, 92);
  sbutton(CLOCK_ZONE, label, C_SKY, down(in_, CLOCK_ZONE));
  sbutton(CLOCK_AUTO, clock.automaticZone ? "Automatic: on" : "Automatic: off", C_SKY, down(in_, CLOCK_AUTO));
  if (clock.zoneState != ZONE_LOOKING) sbutton(CLOCK_DETECT, "Detect", C_SKY, down(in_, CLOCK_DETECT));
  if (clock.state != TIME_SYNCING) sbutton(CLOCK_SYNC, "Sync", C_SKY, down(in_, CLOCK_SYNC));
  sback();
}
static const char* const COMMON_ZONES[] = {"America/Los_Angeles", "America/Denver", "America/Chicago", "America/New_York", "Europe/London", "Etc/UTC"};
static const ui::Box ZONE_COMMON = {30, 125, 48, 20}, ZONE_SEARCH = {82, 125, 48, 20};
static ui::Box zoneRow(int i) { return {30, 45 + i * 24, 100, 20}; }
static const ui::Box ZONE_PREV = {26, 24, 20, 18}, ZONE_NEXT = {114, 24, 20, 18};
static int zoneCount(const TextEntry& query) {
  if (!query.len) return (int)(sizeof COMMON_ZONES / sizeof COMMON_ZONES[0]);
  int count = 0; for (int i = 0; i < timezones::count(); i++) count += timezones::matches(i, query.buf);
  return count;
}
static const timezones::Zone* zoneAt(const TextEntry& query, int match) {
  if (!query.len) return timezones::find(COMMON_ZONES[match]);
  for (int i = 0; i < timezones::count(); i++) if (timezones::matches(i, query.buf) && match-- == 0) return &timezones::at(i);
  return nullptr;
}
void Shell::updateSysZone() {
  if (ui::back(in_)) { go(SH_SYS_CLOCK); return; }
  if (tapped(in_, ZONE_COMMON)) { zoneQuery_ = TextEntry{}; zonePage_ = 0; return; }
  if (tapped(in_, ZONE_SEARCH)) { zoneSearch_ = zoneQuery_; go(SH_SYS_ZONE_SEARCH); return; }
  const int count = zoneCount(zoneQuery_), pages = (count + 2) / 3;
  if (zonePage_ > 0 && tapped(in_, ZONE_PREV)) zonePage_--;
  if (zonePage_ + 1 < pages && tapped(in_, ZONE_NEXT)) zonePage_++;
  for (int i = 0; i < 3 && zonePage_ * 3 + i < count; i++) if (tapped(in_, zoneRow(i))) {
    const timezones::Zone* zone = zoneAt(zoneQuery_, zonePage_ * 3 + i);
    if (!zone || !sys_->setTimeZone(zone->id, false)) { toast("Could not save zone"); return; }
    go(SH_SYS_CLOCK); toast("Time zone saved"); return;
  }
}
void Shell::drawSysZone() {
  sclear(C_NAVY); shead(80, 29, "Time zone", C_WHITE);
  const int count = zoneCount(zoneQuery_), pages = (count + 2) / 3;
  for (int i = 0; i < 3 && zonePage_ * 3 + i < count; i++) {
    const timezones::Zone* zone = zoneAt(zoneQuery_, zonePage_ * 3 + i); char label[48];
    fit(label, sizeof label, zone ? zone->label : "Unknown", 92);
    sbutton(zoneRow(i), label, C_SKY, down(in_, zoneRow(i)));
  }
  if (!count) { stextC(80, 65, "No matching zones", C_WHITE); stextC(80, 79, "Try a big city nearby", C_LTGRAY); }
  if (zonePage_ > 0) sbutton(ZONE_PREV, "<", C_SKY, down(in_, ZONE_PREV));
  if (zonePage_ + 1 < pages) sbutton(ZONE_NEXT, ">", C_SKY, down(in_, ZONE_NEXT));
  char page[32]; snprintf(page, sizeof page, "%d / %d", count ? zonePage_ + 1 : 0, pages); stextC(80, 115, page, C_LTGRAY);
  sbutton(ZONE_COMMON, "Common", C_LTGRAY, down(in_, ZONE_COMMON)); sbutton(ZONE_SEARCH, "Search", C_SKY, down(in_, ZONE_SEARCH)); sback();
}
void Shell::updateSysZoneSearch() {
  if (ui::back(in_)) { go(SH_SYS_ZONE); return; }
  if (typeInto(in_, zoneSearch_)) { zoneQuery_ = zoneSearch_; zonePage_ = 0; go(SH_SYS_ZONE); }
}
void Shell::drawSysZoneSearch() {
  sclear(C_NAVY); sfield(zoneSearch_.buf, zoneSearch_, "City or IANA zone");
  drawKeys(zoneSearch_); sback();
}

// ---------------------------------------------------------------- Updates: channel, versions, Check now / Restart now
static ui::Box chanSeg(int c) { return {28 + c * 54, 30, 50, 20}; }
static const ui::Box SYS_BTN = {40, 98, 80, 20};   // Check now, Restart now
static const char* const CHAN_NAMES[2] = {"Stable", "Beta"};
static bool busy(UpdState s) { return s == UP_CHECKING || s == UP_DOWNLOADING; }   // no button: it is already on it
// The channel stays put mid-check and with an image waiting: switching then would show one channel's result as another's.
static bool chanLocked(UpdState s) { return busy(s) || s == UP_READY; }
// A scan or a test join holds the radio: Check now would do nothing until it is done.
static bool radioBusy(System& s) {
  Home found{};
  return s.scanResult(nullptr, 0) < 0 || s.testResult() < 0 || s.lookupResult(found) < 0 || s.clockStatus().state == TIME_SYNCING || s.clockStatus().zoneState == ZONE_LOOKING;
}
void Shell::updateSysUpd() {
  upd_ = sys_->status();
  if (ui::back(in_)) {   // not now: a restart that still waits must not cut a game opened next
    sys_->cancelRestart();
    go(SH_SYS_INFO); return;
  }
  for (int c = 0; c < 2 && !chanLocked(upd_.state); c++)
    if (tapped(in_, chanSeg(c)) && c != sys_->channel()) sys_->setChannel((Channel)c);
  const bool ready = upd_.state == UP_READY;   // Restart now needs no radio; Check now waits for a scan or test to end
  if (upd_.restarting || busy(upd_.state) || (!ready && radioBusy(*sys_)) || !tapped(in_, SYS_BTN)) return;
  if (ready) sys_->restart(); else sys_->checkNow();
  upd_ = sys_->status();
}
// The status line. Two states read differently than their names: IDLE after a boot with a check on record (the daily
// check comes on its own), and CURRENT on a dev build (newer() never offers it anything, so it is not "up to date").
static void statusLine(char* out, size_t n, const UpdStatus& u, const char* running) {
  static const char* const STATE[] = {"Not checked yet", "No wifi", "Checking...", "Up to date", "", "New version ready", "Check failed"};
  static_assert(sizeof STATE / sizeof STATE[0] == UP_COUNT, "one label per UpdState");
  int v[3];
  if (u.restarting) snprintf(out, n, "Restarting in a moment");
  else if (u.state == UP_DOWNLOADING) snprintf(out, n, "Downloading %u%%", (unsigned)u.pct);
  else if ((u.state == UP_IDLE || u.state == UP_CURRENT) && !parseVersion(releaseBase(running), v)) snprintf(out, n, "Dev build: no updates");
  else if (u.state == UP_IDLE && u.lastCheck) snprintf(out, n, "Checks once a day");   // a dev build never does
  else snprintf(out, n, "%s", (size_t)u.state < sizeof STATE / sizeof STATE[0] ? STATE[u.state] : "");
}
void Shell::drawSysUpd() {
  sclear(C_NAVY);
  const Channel ch = sys_->channel();
  const bool locked = chanLocked(upd_.state);
  for (int c = 0; c < 2; c++) {
    ui::Box b = chanSeg(c);
    uint8_t col = c == ch ? C_GREEN : locked ? C_DKGRAY : C_LTGRAY;   // dimmed: not a choice right now
    sbutton(b, CHAN_NAMES[c], col, !locked && down(in_, b));
  }
  char when[24]; ago(when, sizeof when, now_, upd_.lastCheck);
  row(58, "Running", info_.version);
  row(67, "Newest", upd_.available[0] ? upd_.available : "?");
  row(76, "Checked", when);
  char st[24]; statusLine(st, sizeof st, upd_, info_.version);
  const bool radio = !busy(upd_.state) && upd_.state != UP_READY && radioBusy(*sys_);
  stextC(80, 87, radio ? "Wifi setup busy" : st, C_YELLOW);
  if (!radio && !upd_.restarting) drawSysAction();
  sback();
}
void Shell::drawSysAction() {   // the bar while downloading, else the button that fits the state
  if (upd_.state == UP_DOWNLOADING) {
    sframe(30, 102, 100, 10, C_WHITE);
    srect(31, 103, (upd_.pct > 100 ? 100 : upd_.pct) * 98 / 100, 8, C_GREEN);
  }
  if (busy(upd_.state)) return;
  bool ready = upd_.state == UP_READY;
  sbutton(SYS_BTN, ready ? "Restart now" : "Check now", ready ? (uint8_t)C_GREEN : (uint8_t)C_SKY, down(in_, SYS_BTN));
}

// ---------------------------------------------------------------- Wifi: the networks a scan found, 4 a page
// In the wizard (shell/setup.cpp) the same list says what wifi is for: three rows under that line, and Not now in
// Rescan's place, between the page arrows.
static const int NET_ROWS = 4, SETUP_ROWS = 3;
static ui::Box netRow(int i, bool setup) { return setup ? ui::Box{22, 52 + i * 21, 116, 19} : ui::Box{22, 30 + i * 20, 116, 18}; }
static const ui::Box NET_PREV = {28, 114, 22, 18}, RESCAN = {54, 114, 52, 18}, NET_NEXT = {110, 114, 22, 18};
static const ui::Box SETUP_PREV = {30, 120, 22, 18}, NOT_NOW = {56, 120, 48, 20}, SETUP_NEXT = {108, 120, 22, 18};
struct NetLayout { int rows, y; ui::Box prev, next; const char* busyTail; const char* refusedTail; };
static NetLayout netLayout(bool setup) {   // the wizard has no Rescan: Not now goes on
  static const char* const LATER = "or set it in Settings later";
  return setup ? NetLayout{SETUP_ROWS, 76, SETUP_PREV, SETUP_NEXT, LATER, LATER}
               : NetLayout{NET_ROWS, 60, NET_PREV, NET_NEXT, "it looks again after.", "it looks again soon."};
}
// A scan refused because one from before still runs (Back, then on again) is that one: its list is this one's.
void Shell::scan() {
  nNets_ = -1;
  if (sys_->startScan()) { scanRefused_ = false; return; }
  scanRefused_ = sys_->scanResult(nets_, MAX_NETWORKS) >= 0;
  if (scanRefused_) nNets_ = 0;
}
void Shell::wifiDone() { if (wizard_) setupNext(ST_WIFI); else go(SH_SYS_INFO); }
void Shell::pollScan() {
  upd_ = sys_->status();
  if (scanRefused_) scan();   // the radio busy with another job: look once it is free
  if (nNets_ < 0) nNets_ = sys_->scanResult(nets_, MAX_NETWORKS);
}
void Shell::updateSysWifi() {
  pollScan();
  if (ui::back(in_)) { if (wizard_) setupBack(ST_WIFI); else go(SH_SYS_INFO); return; }
  if (wizard_ && tapped(in_, NOT_NOW)) { setupNext(ST_WIFI); return; }
  const NetLayout l = netLayout(wizard_);
  const int pages = (nNets_ + l.rows - 1) / l.rows;
  if (!wizard_ && nNets_ >= 0 && tapped(in_, RESCAN)) { netPage_ = 0; scan(); return; }
  if (pages > 1 && netPage_ > 0 && tapped(in_, l.prev)) netPage_--;
  if (pages > 1 && netPage_ + 1 < pages && tapped(in_, l.next)) netPage_++;
  pickNet(l.rows);
}
void Shell::pickNet(int rows) {   // a network's row tapped: its password, or a join for an open one
  for (int i = 0; i < rows; i++) {
    const int k = netPage_ * rows + i;
    if (k >= nNets_ || !tapped(in_, netRow(i, wizard_))) continue;
    pick_ = nets_[k];
    pass_ = TextEntry{}; passShown_ = false;
    if (pick_.secured) go(SH_SYS_PASS); else join();
    return;
  }
}
static void bars(int x, int y, int rssi) {   // 1-3 bars: under -75 dBm, under -60, the rest
  const int on = rssi >= -60 ? 3 : rssi >= -75 ? 2 : 1;
  for (int b = 0; b < 3; b++) srect(x + b * 3, y + 4 - 2 * b, 2, 3 + 2 * b, b < on ? (uint8_t)C_NAVY : (uint8_t)C_LTGRAY);
}
void Shell::drawNetRow(int i, const Network& n) {
  const ui::Box b = netRow(i, wizard_);
  const bool pressed = down(in_, b);
  const int dy = pressed ? 1 : 0;
  sbutton(b, "", C_WHITE, pressed);
  bars(b.x + 5, b.y + 6 + dy, n.rssi);
  char name[40]; fit(name, sizeof name, n.ssid, b.w - 31);
  stext(b.x + 16, b.y + 6 + dy, name, C_NAVY);
  if (n.secured) {
    const int x = (b.x + b.w - 10) * 3, y = (b.y + 5 + dy) * 3;
    gfx565::roundRect({x + 3, y, 12, 17}, 6, scol(C_NAVY));
    gfx565::roundRect({x + 6, y + 3, 6, 11}, 3, scol(C_WHITE));
    gfx565::roundRect({x, y + 10, 18, 15}, 3, scol(C_NAVY));
  }
}
void Shell::drawNetStatus(int y) {   // the scan's state where its rows would be, when there are none to show yet
  const NetLayout l = netLayout(wizard_);
  if (nNets_ < 0) stextC(80, y + 6, "Looking for wifi...", C_WHITE);
  else if (scanRefused_ && busy(upd_.state)) { stextC(80, y, "Busy with an update,", C_WHITE); stextC(80, y + 10, l.busyTail, C_WHITE); }
  else if (scanRefused_) { stextC(80, y, "Wifi is busy,", C_WHITE); stextC(80, y + 10, l.refusedTail, C_WHITE); }
  else if (!nNets_) stextC(80, y + 6, "No wifi found", C_WHITE);
}
void Shell::drawSysWifi() {
  sclear(C_NAVY);
  const NetLayout l = netLayout(wizard_);
  const int pages = (nNets_ + l.rows - 1) / l.rows;
  if (wizard_) { shead(80, 27, "Connect to Wi-Fi", C_WHITE); stextC(80, 40, "For new games and the right time.", C_LTGRAY); }
  drawNetStatus(l.y);
  for (int i = 0; i < l.rows && netPage_ * l.rows + i < nNets_; i++) drawNetRow(i, nets_[netPage_ * l.rows + i]);
  if (pages > 1) {
    sbutton(l.prev, "<", netPage_ > 0 ? (uint8_t)C_SKY : (uint8_t)C_DKGRAY, netPage_ > 0 && down(in_, l.prev));
    sbutton(l.next, ">", netPage_ + 1 < pages ? (uint8_t)C_SKY : (uint8_t)C_DKGRAY, netPage_ + 1 < pages && down(in_, l.next));
    char pg[24]; snprintf(pg, sizeof pg, "%d/%d", netPage_ + 1, pages);
    if (!wizard_) stextC(80, 138, pg, C_LTGRAY);
  }
  if (wizard_) sbutton(NOT_NOW, "Not now", C_LTGRAY, down(in_, NOT_NOW));
  else sbutton(RESCAN, "Rescan", nNets_ < 0 ? (uint8_t)C_DKGRAY : (uint8_t)C_SKY, nNets_ >= 0 && down(in_, RESCAN));
  sback();
}

// ---------------------------------------------------------------- the keyboard: full QWERTY shaped to the glass
// A user decision of 2026-10-18: full QWERTY for grown-ups, keys of 12x18 (4 x 6 mm, under the menu's 18 px floor:
// tools/playtest.py KEYBOARDS). Every tap goes to the nearest key (the 2 px gaps belong to their neighbours), and the
// key under the finger shows big above it. Rows of 10, 9, then shift + 7 + backspace, then page, space and OK; the
// widest row sits low, where the glass is widest. The 26 character keys type the page's characters (TK_SHIFT..TK_OK).
static const char* const PAGES[3] = {"qwertyuiopasdfghjklzxcvbnm", "1234567890-/:;()$&@\".,?!'#", "[]{}%^*+=_\\|~<>`"};
static const char* const NEXT_PAGE[3] = {"123", "#+=", "abc"};
// Character keys: rows from y 48, 20 apart, keys 12 wide every 14. The controls, in TK_SHIFT..TK_OK order: shift and
// backspace flank the third row, page, space and OK are the fourth.
static const ui::Box CONTROL_KEYS[TK_COUNT - TK_CHARS] = {
  {11, 88, 19, 18}, {21, 108, 26, 18}, {49, 108, 58, 18}, {130, 88, 19, 18}, {109, 108, 30, 18}};
static ui::Box textKeyBox(int key) {
  static const int N[3] = {10, 9, 7}, X0[3] = {11, 18, 32};
  if (key >= TK_CHARS) return CONTROL_KEYS[key - TK_CHARS];
  int r = 0;
  while (key >= N[r]) key -= N[r++];
  return {X0[r] + key * 14, 48 + r * 20, 12, 18};
}
static bool live(const TextEntry& t, int k) { return k >= TK_CHARS || textChar(t, k); }   // drawn and typing
// The key a finger at (x, y) means: the one whose box, grown by half a gap, holds it; -1 off the keyboard.
static int textKeyAt(int x, int y) {
  for (int k = 0; k < TK_COUNT; k++) {
    const ui::Box b = textKeyBox(k);
    if (x >= b.x - 1 && x < b.x + b.w + 1 && y >= b.y - 1 && y < b.y + b.h + 1) return k;
  }
  return -1;
}
char shell::textChar(const TextEntry& t, int key) {
  if (key < 0 || key >= TK_CHARS) return 0;
  const char* p = PAGES[t.page % 3];
  if (key >= (int)strlen(p)) return 0;
  return t.upper && p[key] >= 'a' && p[key] <= 'z' ? (char)(p[key] - 32) : p[key];
}
bool shell::textKey(TextEntry& t, int key) {
  char c = key == TK_SPACE ? ' ' : textChar(t, key);
  if (c && t.len < TEXT_MAX) { t.buf[t.len++] = c; t.buf[t.len] = 0; }
  if (key == TK_SHIFT) t.upper = !t.upper;
  if (key == TK_PAGE) t.page = (uint8_t)((t.page + 1) % 3);
  if (key == TK_DEL && t.len > 0) t.buf[--t.len] = 0;
  return key == TK_OK && t.len > 0;
}
// One frame of typing into t: true when OK was tapped with something typed.
static bool typeInto(const Input& in, TextEntry& t) {
  for (int k = 0; k < TK_COUNT; k++) {
    const ui::Box b = textKeyBox(k);
    if (live(t, k)) UiAudit::add(b.x, b.y, b.w, b.h);   // what tapped() would log, for the nearest-key rule
  }
  // The key under the finger when it lifts (the one the preview showed), however long it was held, for a press that
  // began on the keyboard: on 4 mm keys a finger often rolls onto the next one.
  if (!in.released || textKeyAt(in.downX, in.downY) < 0) return false;
  const int k = textKeyAt(in.x, in.y);
  return k >= 0 && textKey(t, k);   // an empty slot types nothing; OK needs something typed
}
static const ui::Box SHOW_BTN = {55, 130, 50, 18};   // under the keyboard, where no tap reaches a key
void Shell::updateSysPass() {
  if (ui::back(in_)) { pass_ = TextEntry{}; go(SH_SYS_WIFI); return; }
  if (tapped(in_, SHOW_BTN)) passShown_ = !passShown_;
  if (typeInto(in_, pass_)) join();
}
// The keys, and the one under the finger big above it (a finger hides the key it presses).
void Shell::drawKeys(const TextEntry& t) {
  const int held = in_.down ? textKeyAt(in_.x, in_.y) : -1;
  for (int k = 0; k < TK_CHARS; k++) {
    const char c[2] = {textChar(t, k), 0};
    if (live(t, k)) sbutton(textKeyBox(k), c, C_WHITE, k == held, 1);
  }
  const char* const labels[5] = {"Aa", NEXT_PAGE[t.page % 3], "space", "<", "OK"};
  const uint8_t cols[5] = {t.upper ? (uint8_t)C_YELLOW : (uint8_t)C_LTGRAY, C_SKY, C_WHITE, C_LTGRAY,
                           t.len ? (uint8_t)C_GREEN : (uint8_t)C_LTGRAY};
  for (int k = TK_CHARS; k < TK_COUNT; k++) sbutton(textKeyBox(k), labels[k - TK_CHARS], cols[k - TK_CHARS], k == held, 1);
  if (held < 0 || held >= TK_CHARS || !live(t, held)) return;
  const ui::Box b = textKeyBox(held);
  const char c[2] = {textChar(t, held), 0};
  const int keyCenter = b.x + b.w / 2;
  const int previewCenter = keyCenter < 40 ? 40 : keyCenter > 120 ? 120 : keyCenter;
  // Edge keys sit where the glass is wide; their raised preview must move inward to the narrower upper chord.
  spanel({previewCenter - 12, b.y - 27, 24, 24}, C_WHITE, C_DKBROWN);
  font::text(adult::FONT32, c, previewCenter * 3 - font::textWidth(adult::FONT32, c) / 2, (b.y - 22) * 3, scol(C_NAVY));
}
void Shell::drawSysPass() {
  sclear(C_NAVY);
  char shown[TEXT_MAX + 1]; snprintf(shown, sizeof shown, "%s", pass_.buf);
  if (!passShown_) for (int i = 0; i + 1 < pass_.len; i++) shown[i] = '*';   // masked, but the last letter typed
  sfield(shown, pass_, "Password");
  drawKeys(pass_);
  sbutton(SHOW_BTN, passShown_ ? "Hide" : "Show", C_LTGRAY, down(in_, SHOW_BTN));
  sback();
}

// ---------------------------------------------------------------- joining: a test with the new password, then saved
// The test comes first, so a mistyped password never replaces a network that works; Save anyway keeps it regardless
// (a board set up away from that wifi). While the radio is busy (an update, a scan, an earlier test the grown-up backed
// out of) it waits, then tests. A save that fails (NVS) says so and can be tried again.
enum : int8_t { WAITING = -2, JOINING = -1, JOIN_FAILED = 0, JOINED = 1, SAVE_FAILED = 2 };
static const ui::Box JOIN_OK = {50, 98, 60, 20}, JOIN_RETRY = {14, 98, 60, 20}, JOIN_SAVE = {78, 98, 68, 20};
void Shell::join() { join_ = WAITING; go(SH_SYS_JOIN); }
bool Shell::save() { return sys_->saveWifi(pick_.ssid, pick_.secured ? pass_.buf : ""); }
void Shell::saved() {   // Save anyway, or Try again after a failed save
  if (!save()) { join_ = SAVE_FAILED; return; }
  pass_ = TextEntry{};
  wifiDone();
}
void Shell::pollJoin() {
  if (join_ == WAITING && sys_->startTest(pick_.ssid, pick_.secured ? pass_.buf : "")) join_ = JOINING;
  else if (join_ == JOINING && (join_ = (int8_t)sys_->testResult()) == JOINED && !save()) join_ = SAVE_FAILED;
}
void Shell::updateSysJoin() {
  upd_ = sys_->status();
  pollJoin();
  if (ui::back(in_)) {
    if (join_ == JOINED) { pass_ = TextEntry{}; wifiDone(); } else go(pick_.secured ? SH_SYS_PASS : SH_SYS_WIFI);
    return;
  }
  if (join_ == JOINED && tapped(in_, JOIN_OK)) { pass_ = TextEntry{}; wifiDone(); return; }
  if (join_ == SAVE_FAILED && tapped(in_, JOIN_OK)) { saved(); return; }
  if (join_ != JOIN_FAILED) return;
  if (tapped(in_, JOIN_SAVE)) saved();
  else if (tapped(in_, JOIN_RETRY)) { if (pick_.secured) go(SH_SYS_PASS); else join(); }
}
void Shell::drawSysJoin() {
  sclear(C_NAVY);
  char name[40]; fit(name, sizeof name, pick_.ssid, 120);
  static const char* const HEAD[] = {"Could not connect to", "Connected to", "Could not save"};
  static const char* const TAIL[] = {"Wrong password or no signal", "Saved", "Nothing was changed"};
  if (join_ < 0) {
    static const char* const DOTS[] = {".", "..", "..."};
    const bool updating = join_ == WAITING && busy(upd_.state);
    stextC(80, 48, updating ? "Waiting for the update" : "Connecting to", C_LTGRAY);
    stextC(80, 60, name, C_WHITE); stextC(80, 72, DOTS[ms_ / 400 % 3], C_WHITE);
  } else {
    stextC(80, 48, HEAD[join_], C_LTGRAY); stextC(80, 60, name, C_WHITE);
    stextC(80, 74, TAIL[join_], join_ == JOINED ? (uint8_t)C_GREEN : (uint8_t)C_YELLOW);
  }
  if (join_ == JOINED) sbutton(JOIN_OK, "OK", C_GREEN, down(in_, JOIN_OK));
  if (join_ == SAVE_FAILED) sbutton(JOIN_OK, "Try again", C_SKY, down(in_, JOIN_OK));
  if (join_ == JOIN_FAILED) {
    sbutton(JOIN_RETRY, "Try again", C_SKY, down(in_, JOIN_RETRY));
    sbutton(JOIN_SAVE, "Save anyway", C_LTGRAY, down(in_, JOIN_SAVE));
  }
  sback();
}

// ---------------------------------------------------------------- Home: where the radar centers, from a street address
// Home shows what is set; Set address types one on the keyboard (shown in full, not masked: an address is not a
// secret), OK looks it up (a radio job: it waits while another runs), and the place found is saved only after Yes.
enum : int8_t { L_WAITING = -2, L_LOOKING = -1, L_NONE = 0, L_FOUND = 1, L_SAVE_FAILED = 2 };
static const ui::Box SET_BTN = {40, 104, 80, 20}, FIND_YES = {26, 104, 52, 20}, FIND_NO = {82, 104, 52, 20};
static const ui::Box FIND_RETRY = {50, 104, 60, 20};
// s word-wrapped into up to `lines` centered rows of at most room px from y; returns the y after the last row.
static int wrapC(int y, const char* s, int room, int lines, uint8_t c) {
  char line[64];
  while (*s && lines-- > 0) {
    int n = 0, cut = 0;
    while (s[n] && n < 63) {
      memcpy(line, s, (size_t)n + 1); line[n + 1] = 0;
      if (stextW(line) > room) break;
      n++;
      if (!s[n] || s[n] == ' ') cut = n;
    }
    if (!cut || !lines) cut = n;   // one long word, or the last row: cut where it stops fitting
    memcpy(line, s, (size_t)cut); line[cut] = 0;
    stextC(80, y, line, c);
    y += ROW;
    s += cut;
    while (*s == ' ') s++;
  }
  return y;
}
void Shell::updateSysHome() {
  if (ui::back(in_)) { go(SH_SYS_INFO); return; }
  if (tapped(in_, SET_BTN)) { addr_ = TextEntry{}; go(SH_SYS_ADDR); }
}
void Shell::drawSysHome() {
  sclear(C_NAVY);
  stextC(80, 30, "The radar centers on", C_LTGRAY);
  Home h;
  if (sys_->home(h)) {
    const int y = wrapC(44, h.name[0] ? h.name : "a place with no name", 120, 3, C_WHITE);
    char at[32]; snprintf(at, sizeof at, "%.3f, %.3f", h.lat, h.lon);
    stextC(80, y + 3, at, C_LTGRAY);
  } else {
    stextC(80, 50, "nothing yet", C_YELLOW);
  }
  sbutton(SET_BTN, "Set address", C_SKY, down(in_, SET_BTN));
  sback();
}
void Shell::updateSysAddr() {
  if (ui::back(in_)) { addr_ = TextEntry{}; go(SH_SYS_HOME); return; }
  if (typeInto(in_, addr_)) { look_ = L_WAITING; go(SH_SYS_FIND); }
}
void Shell::drawSysAddr() {
  sclear(C_NAVY);
  sfield(addr_.buf, addr_, "Street, city");
  drawKeys(addr_);
  sback();
}
void Shell::pollLook() {
  if (look_ == L_WAITING && sys_->startLookup(addr_.buf)) look_ = L_LOOKING;
  else if (look_ == L_LOOKING) look_ = (int8_t)sys_->lookupResult(found_);
}
void Shell::updateSysFind() {
  upd_ = sys_->status();
  pollLook();
  if (ui::back(in_)) { go(SH_SYS_ADDR); return; }   // the typing is kept
  if (look_ == L_FOUND && tapped(in_, FIND_YES)) {
    if (sys_->saveHome(found_)) { addr_ = TextEntry{}; go(SH_SYS_HOME); } else look_ = L_SAVE_FAILED;
  } else if (look_ == L_FOUND && tapped(in_, FIND_NO)) go(SH_SYS_ADDR);
  else if ((look_ == L_NONE || look_ == L_SAVE_FAILED) && tapped(in_, FIND_RETRY)) {
    if (look_ == L_NONE) go(SH_SYS_ADDR); else if (sys_->saveHome(found_)) go(SH_SYS_HOME);
  }
}
void Shell::drawSysFind() {
  sclear(C_NAVY);
  static const char* const DOTS[] = {".", "..", "..."};
  if (look_ < 0) {
    stextC(80, 48, look_ == L_WAITING && busy(upd_.state) ? "Waiting for the update" : "Looking up", C_LTGRAY);
    wrapC(60, addr_.buf, 120, 2, C_WHITE);
    stextC(80, 82, DOTS[ms_ / 400 % 3], C_WHITE);
  } else if (look_ == L_FOUND) {
    stextC(80, 30, "Is this home?", C_LTGRAY);
    wrapC(44, found_.name, 120, 4, C_WHITE);
    sbutton(FIND_YES, "Yes", C_GREEN, down(in_, FIND_YES));
    sbutton(FIND_NO, "No", C_LTGRAY, down(in_, FIND_NO));
  } else {
    stextC(80, 48, look_ == L_NONE ? "Could not find that address" : "Could not save", C_YELLOW);
    wrapC(62, look_ == L_NONE ? "Check the spelling, or add the city" : "Nothing was changed", 120, 2, C_LTGRAY);
    sbutton(FIND_RETRY, "Try again", C_SKY, down(in_, FIND_RETRY));
  }
  sback();
}

void Shell::drawSysToast() {
  const font::Box box = {&adult::FONT24, 360, 80, 5, font::Align::CENTER};
  const int h = font::textHeight(adult::FONT24, toast_, box.w, box.spacing);
  const int y = 210 - h / 2;
  gfx565::roundRect({48, y - 12, 384, h + 24}, 12, scol(C_DKBROWN));
  gfx565::roundRect({51, y - 9, 378, h + 18}, 9, scol(C_WHITE));
  font::textBox(box, toast_, 60, y, scol(C_DKBROWN));
}
