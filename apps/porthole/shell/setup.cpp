// The first-run wizard (a user decision of 2026-12-09; design: docs/specs/2026-12-09-first-run-setup/design.md): a fresh
// board asks the grown-up who plays, Wi-Fi, their own name, how long kids may play and a code for Settings, then says
// where Settings is. Each step that does not apply is passed over, forwards and back:
//   who    always; the root, no back (like the picker)
//   Wi-Fi  with a System: sysmenu.cpp's network list, its Not now going on
//   name   Just me, Me and my kids: the kids' name keyboard; OK makes the grown-up's profile (Adult, a free face, no
//          code), so no face, age or code screens. Skipped while a grown-up's profile is there (Set up again)
//   time   Me and my kids, My kids: 30 minutes, 1 hour or No limit, with the play window off
//   code   only after a limit: the grown-up code (sysmenu.cpp's pad), or Not now
//   done   "sys"/"setup" is saved here; Start playing, or Add a kid (the kids' own New, not behind the code)
// Set up again (Device 2/2) runs it from who, keeping every profile and save. Drawn in the grown-ups' look (sysui.h).
#include <math.h>
#include "shell.h"
#include "shell_sprites.h"
#include "sysui.h"
#include "telemetry.h"

using namespace gfx;
using namespace sysui;

void Shell::setupStart() { wizard_ = true; go(SH_SETUP_WHO); }
static bool adultHere(const shell::Profiles& p) {
  for (int id = 0; id < MAX_PROFILES; id++) if (p.used[id] && p.rec[id].age >= shell::AGE_ADULT) return true;
  return false;
}
bool Shell::setupHas(SetupStep s) const {
  switch (s) {
    case ST_WIFI: return sys_ != nullptr;
    case ST_NAME: return setup_.who != shell::WHO_KIDS && !adultHere(prof_) && prof_.firstFree() >= 0;
    case ST_TIME: return setup_.who != shell::WHO_ME;
    case ST_CODE: return setup_.who != shell::WHO_ME && limitsOn_;
    default: return true;
  }
}
void Shell::setupGo(SetupStep s) {
  switch (s) {
    case ST_WHO: go(SH_SETUP_WHO); break;
    case ST_WIFI: netPage_ = 0; scan(); go(SH_SYS_WIFI); break;
    case ST_NAME: startNew(); break;
    case ST_TIME: go(SH_SETUP_TIME); break;
    case ST_CODE: go(SH_SETUP_CODE); break;
    default: finishSetup(); break;
  }
}
void Shell::setupNext(SetupStep from) {
  int s = from + 1;
  while (s < ST_DONE && !setupHas((SetupStep)s)) s++;
  setupGo((SetupStep)s);
}
void Shell::setupBack(SetupStep from) {
  int s = from - 1;
  while (s > ST_WHO && !setupHas((SetupStep)s)) s--;
  setupGo((SetupStep)s);
}
// The grown-up's own profile: the name typed, Adult, the first face nobody has, no code.
void Shell::makeAdult() {
  draft_.age = shell::AGE_ADULT; draft_.avatar = 0;
  for (int f = 0; f < NUM_AVATARS; f++) {
    bool taken = false;
    for (int id = 0; id < MAX_PROFILES; id++) taken |= prof_.used[id] && prof_.rec[id].avatar % NUM_AVATARS == f;
    if (!taken) { draft_.avatar = (uint8_t)f; break; }
  }
  if (makeProfile(0) < 0) { toast("Could not save"); return; }
  setupNext(ST_NAME);
}
// The answers are kept once the grown-up sees the last screen: a board switched off before then asks again.
void Shell::finishSetup() {
  setupSaved_ = shell::saveSetup(*st_, setup_) || setupSaved_;
  if (sys_) sys_->info(info_);
  telemetry::emit("setup_finished", {telemetry::P("who", (long)setup_.who), telemetry::P("wifi", (long)(sys_ && info_.wifiSaved))});
  go(SH_SETUP_DONE);
}

// ---------------------------------------------------------------- who will play
static ui::Box whoButton(int i) { return {28, 44 + i * 28, 104, 24}; }
static const char* const WHO[shell::WHO_COUNT] = {"Just me", "Me and my kids", "My kids"};
void Shell::updateSetupWho() {
  for (int i = 0; i < shell::WHO_COUNT; i++)
    if (tapped(in_, whoButton(i))) { setup_.who = (uint8_t)i; setupNext(ST_WHO); return; }
}
void Shell::drawSetupWho() {
  sclear(C_NAVY); shead(80, 27, "Hi! Who will play?", C_WHITE);
  for (int i = 0; i < shell::WHO_COUNT; i++) sbutton(whoButton(i), WHO[i], C_SKY, down(in_, whoButton(i)));
  stextC(80, 131, "Add players any time.", C_LTGRAY);
}

// ---------------------------------------------------------------- screen time: a daily total, with short breaks
static ui::Box timeButton(int i) { return {30, 54 + i * 27, 100, 22}; }
static const char* const TIMES[3] = {"30 minutes", "1 hour", "No limit"};
// Saves the limits (sessions of 15 minutes) or switches them off, and the play window off either way: the hours never
// keep a new family from playing. A write that does not land says so and stays.
void Shell::pickTime(int i) {
  const bool on = i < 2;
  bool ok = saveLimitsOn(*st_, on);
  if (ok) limitsOn_ = on;
  const shell::Limits l{15, (uint16_t)(i ? 60 : 30)};
  if (on && (ok = ok && saveLimits(*st_, l))) limits_ = l;
  shell::PlayWindow w = window_; w.enabled = 0;
  if (ok && (ok = savePlayWindow(*st_, w))) { window_ = w; windowSet_ = true; }
  if (ok) setupNext(ST_TIME); else toast("Could not save");
}
void Shell::updateSetupTime() {
  if (ui::back(in_)) { setupBack(ST_TIME); return; }
  for (int i = 0; i < 3; i++) if (tapped(in_, timeButton(i))) { pickTime(i); return; }
}
void Shell::drawSetupTime() {
  sclear(C_NAVY); shead(80, 27, "Screen time", C_WHITE);
  stextC(80, 40, "How long can kids play a day?", C_WHITE);
  for (int i = 0; i < 3; i++) sbutton(timeButton(i), TIMES[i], C_SKY, down(in_, timeButton(i)));
  stextC(80, 137, "With short breaks.", C_LTGRAY);
  sback();
}

// ---------------------------------------------------------------- lock Settings: the grown-up code, or not now
static const ui::Box CODE_SET = {30, 74, 100, 22}, CODE_LATER = {42, 102, 76, 20};
void Shell::updateSetupCode() {
  if (ui::back(in_)) { setupBack(ST_CODE); return; }
  if (tapped(in_, CODE_SET)) { resetPin(); firstPin_ = 0; go(SH_SYS_PIN_SET); return; }
  if (tapped(in_, CODE_LATER)) setupNext(ST_CODE);
}
void Shell::drawSetupCode() {
  sclear(C_NAVY); shead(80, 27, "Lock Settings?", C_WHITE);
  stextC(80, 44, "A 4-digit code keeps kids", C_WHITE);
  stextC(80, 54, "from changing screen time.", C_WHITE);
  sbutton(CODE_SET, "Set a code", C_GREEN, down(in_, CODE_SET));
  sbutton(CODE_LATER, "Not now", C_LTGRAY, down(in_, CODE_LATER));
  sback();
}

// ---------------------------------------------------------------- done: where Settings is, and the first step
static const ui::Box DONE_GO = {36, 112, 88, 22};
void Shell::updateSetupDone() {
  if (!tapped(in_, DONE_GO)) return;
  wizard_ = false;
  if (setup_.who == shell::WHO_ME) {   // the grown-up's own launcher
    for (int id = 0; id < MAX_PROFILES; id++) if (prof_.used[id] && prof_.rec[id].age >= shell::AGE_ADULT) { select(id); return; }
    go(SH_PICK); return;
  }
  if (prof_.firstFree() < 0) go(SH_PICK); else startNew();   // the kids' own New: name, face, age, code
}
// A gear like the picker's: eight square teeth around a ring, a hole in the middle (native px).
static void bigGear(int cx, int cy, int r, uint8_t col) {
  for (int k = 0; k < 8; k++) {
    const float a = (float)k * 0.785398f, ca = cosf(a), sa = sinf(a), t = (float)r * 0.28f;
    const float px = (float)cx + (float)r * 0.95f * ca, py = (float)cy + (float)r * 0.95f * sa;
    const int tooth[8] = {(int)(px + t * (ca - sa)), (int)(py + t * (sa + ca)), (int)(px + t * (-ca - sa)), (int)(py + t * (-sa + ca)),
                          (int)(px + t * (-ca + sa)), (int)(py + t * (-sa - ca)), (int)(px + t * (ca + sa)), (int)(py + t * (sa - ca))};
    canvas::poly(tooth, 4, scol(col));
  }
  gfx565::circle(cx, cy, r * 4 / 5, scol(col));
  gfx565::circle(cx, cy, r / 3, scol(C_NAVY));
}
void Shell::drawSetupDone() {
  sclear(C_NAVY); shead(80, 27, "You're all set!", C_WHITE);
  bigGear(240, 186, 39, C_SKY);
  const bool me = setup_.who == shell::WHO_ME;
  stextC(80, 84, me ? "Settings live here, on the" : "Settings: the gear on Who's", C_WHITE);
  stextC(80, 94, me ? "Who's playing screen." : adminPin_ ? "playing. Your code opens it." : "playing. Hold it 5 s to open.", C_WHITE);
  sbutton(DONE_GO, me ? "Start playing" : "Add a kid", C_GREEN, down(in_, DONE_GO));
}

// ---------------------------------------------------------------- Set up again? (Device 2/2)
static const ui::Box AGAIN_NO = {30, 84, 100, 20}, AGAIN_YES = {30, 108, 100, 20};
void Shell::updateSysSetupAgain() {
  if (ui::back(in_) || tapped(in_, AGAIN_NO)) { go(SH_SYS_ADMIN); return; }
  if (tapped(in_, AGAIN_YES)) setupStart();
}
void Shell::drawSysSetupAgain() {
  sclear(C_NAVY); shead(80, 34, "Set up again?", C_WHITE);
  stextC(80, 49, "Wi-Fi, who plays and screen time,", C_LTGRAY);
  stextC(80, 60, "one more time.", C_LTGRAY);
  stextC(80, 71, "Players, saves and games stay.", C_LTGRAY);
  sbutton(AGAIN_NO, "Cancel", C_GREEN, down(in_, AGAIN_NO));
  sbutton(AGAIN_YES, "Set up again", C_SKY, down(in_, AGAIN_YES));
  sback();
}
