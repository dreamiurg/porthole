// The first-run wizard (a user decision of 2026-12-09; design: docs/specs/2026-12-09-first-run-setup/design.md): a fresh
// board asks the grown-up who plays, Wi-Fi, their own name, how long kids may play and a code for Settings, then says
// where Settings is. Each step that does not apply is passed over, forwards and back:
//   who    always; the root, no back (like the picker)
//   Wi-Fi  with a System: sysmenu.cpp's network list, its Not now going on
//   name   Just me, Me and my kids: the kids' name keyboard; OK makes the grown-up's profile (Adult, a free face, no
//          code), so no face, age or code screens. Skipped while a grown-up's profile is there (Set up again)
//   time   Me and my kids, My kids: 30 minutes, 1 hour or No limit, with the play window off
//   code   only after a limit and while no code is set: the grown-up code (sysmenu.cpp's pad), or Not now
//   done   "sys"/"setup" is saved here (its button retries a failed write). With no profiles, Choose crew opens
//          the picker with Settings and New. After making an adult, Add a kid starts New with the grown-up present.
// Set up again (Device 2/3) runs it from who, keeping every profile and save. Drawn in the grown-ups' look (sysui.h).
#include <math.h>
#include "shell.h"
#include "shell_sprites.h"
#include "sysui.h"
#include "telemetry_queue.h"

using namespace gfx;
using namespace sysui;

void Shell::setupStart() {
  undo_ = {setup_, limitsOn_, windowSet_, limits_, window_, setupSaved_};
  wizard_ = true; setupFirst_ = ST_WHO; go(SH_SETUP_WHO);
}
// A Just me board's first kid (shell.cpp finishCreate): screen time is asked now that kids play, and the code after
// it, as for Me and my kids.
void Shell::setupKid() {
  setup_.who = shell::WHO_FAMILY; wizard_ = true; setupFirst_ = ST_TIME; go(SH_SETUP_TIME);
}
// Back out of Set up again at its first screen: the answers, limits and hours as they were, on the glass and stored.
void Shell::setupUndo() {
  setup_ = undo_.setup;
  if (limitsOn_ != undo_.limitsOn && shell::saveLimitsOn(*st_, undo_.limitsOn)) limitsOn_ = undo_.limitsOn;
  if (memcmp(&limits_, &undo_.limits, sizeof limits_) && shell::saveLimits(*st_, undo_.limits)) limits_ = undo_.limits;
  if (!memcmp(&window_, &undo_.window, sizeof window_) && windowSet_ == undo_.windowSet) return;
  if (!undo_.windowSet) st_->erase("sys", "window");
  if (!undo_.windowSet || shell::savePlayWindow(*st_, undo_.window)) { window_ = undo_.window; windowSet_ = undo_.windowSet; }
}
int Shell::adultId() const {   // the first grown-up's profile, or -1
  for (int id = 0; id < MAX_PROFILES; id++) if (prof_.used[id] && prof_.rec[id].age >= shell::AGE_ADULT) return id;
  return -1;
}
bool Shell::setupHas(SetupStep s) const {
  switch (s) {
    case ST_WIFI: return sys_ != nullptr;
    case ST_NAME: return setup_.who != shell::WHO_KIDS && adultId() < 0 && prof_.firstFree() >= 0;
    case ST_TIME: return setup_.who != shell::WHO_ME;
    case ST_CODE: return setup_.who != shell::WHO_ME && limitsOn_ && !adminPin_;   // a code already set stays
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
  while (s > setupFirst_ && !setupHas((SetupStep)s)) s--;
  setupGo((SetupStep)s);
}
// The grown-up's own profile: the name typed, Adult, the first face nobody has, no code. The answers are stored first,
// so a board switched off after this is the board answered (a Just me board still asks at its first kid), never one
// from before the wizard.
void Shell::makeAdult() {
  draft_.age = shell::AGE_ADULT; draft_.avatar = 0;
  for (int f = 0; f < NUM_AVATARS; f++) if (!faceTaken(f)) { draft_.avatar = (uint8_t)f; break; }
  if (!setupHoursOff() || !setupStored() || makeProfile(0) < 0) { toast("Could not save"); return; }
  setupNext(ST_NAME);
}
// The answers on the glass are stored (Just me's hours off too), written only if they differ.
bool Shell::setupStored() {
  shell::Setup s;
  const bool same = shell::loadSetup(*st_, s) && !memcmp(&s, &setup_, sizeof s);
  const bool ok = (setup_.who != shell::WHO_ME || setupHoursOff()) && (same || shell::saveSetup(*st_, setup_));
  setupSaved_ |= ok;
  return ok;
}
// The answers are kept once the grown-up sees the last screen (or makes their own profile): a board switched off
// before either asks again. A write
// that does not land says so here, and the button tries it again.
void Shell::finishSetup() {
  if (sys_) sys_->info(info_);
  telemetry::emit("setup_finished", {telemetry::P("who", (long)setup_.who), telemetry::P("wifi", (long)(sys_ && info_.wifiSaved))});
  go(SH_SETUP_DONE);
  if (!setupStored()) toast("Could not save");
}

// ---------------------------------------------------------------- who will play
static ui::Box whoButton(int i) { return {28, 44 + i * 28, 104, 24}; }
static const char* const WHO[shell::WHO_COUNT] = {"Just me", "Me and my kids", "My kids"};
void Shell::updateSetupWho() {   // run again from Device 2/3, back leaves the saved answers as they were
  if (undo_.rerun && ui::back(in_)) { setupUndo(); go(SH_SYS_ADMIN); return; }
  for (int i = 0; i < shell::WHO_COUNT; i++)
    if (tapped(in_, whoButton(i))) { setup_.who = (uint8_t)i; setupNext(ST_WHO); return; }
}
void Shell::drawSetupWho() {
  sclear(C_NAVY); shead(80, 27, "Hi! Who will play?", C_WHITE);
  for (int i = 0; i < shell::WHO_COUNT; i++) sbutton(whoButton(i), WHO[i], C_SKY, down(in_, whoButton(i)));
  stextC(80, 131, "Add players any time.", C_LTGRAY);
  if (undo_.rerun) sback();
}

// ---------------------------------------------------------------- screen time: a daily total, with short breaks
static ui::Box timeButton(int i) { return {30, 54 + i * 27, 100, 22}; }
static const char* const TIMES[3] = {"30 minutes", "1 hour", "No limit"};
// Saves the limits (sessions of 15 minutes) or switches them off, and the play window off either way: the hours never
// keep a new family from playing. A write that does not land says so and stays.
// The play window is never a new family's default: off from the wizard's first write (the grown-up's profile, the
// time asked, or Just me's last screen), so a wizard cut short by a reboot leaves no hours nobody chose.
bool Shell::setupHoursOff() {
  if (windowSet_ && !window_.enabled) return true;   // already off and stored
  shell::PlayWindow w = window_; w.enabled = 0;
  if (!savePlayWindow(*st_, w)) return false;
  window_ = w; windowSet_ = true; return true;
}
void Shell::pickTime(int i) {
  const bool on = i < 2;
  bool ok = saveLimitsOn(*st_, on);
  if (ok) limitsOn_ = on;
  const shell::Limits l{15, (uint16_t)(i ? 60 : 30)};
  if (on && (ok = ok && saveLimits(*st_, l))) limits_ = l;
  if (ok && setupHoursOff()) setupNext(ST_TIME); else toast("Could not save");
}
void Shell::updateSetupTime() {
  if (ui::back(in_)) {
    if (setupFirst_ < ST_TIME) setupBack(ST_TIME);
    else { setup_.who = shell::WHO_ME; wizard_ = false; go(SH_PICK); }   // a first kid's: the kid stays, limits as they were
    return;
  }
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
  if (ui::back(in_)) { setupBack(ST_DONE); return; }
  if (!tapped(in_, DONE_GO)) return;
  if (!setupStored()) { toast("Could not save"); return; }
  wizard_ = false;
  if (setup_.who == shell::WHO_ME) { const int id = adultId(); if (id >= 0) select(id); else go(SH_PICK); return; }   // the grown-up's own launcher
  if (!prof_.count() || kidsHere() || prof_.firstFree() < 0) { go(SH_PICK); return; }
  startNew();   // the kids' own New, the grown-up still here: name, face, age, code (no kid yet, so Teen and Adult show)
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
  sclear(C_NAVY); shead(80, 27, "You're all set!", C_WHITE); sback();
  bigGear(240, 186, 39, C_SKY);
  const bool me = setup_.who == shell::WHO_ME, kids = kidsHere();
  const bool firstKid = !adminPin_ && !me && !kids;
  stextC(80, 84, firstKid ? "Tap the gear for Settings." : "The gear opens Settings.", C_WHITE);
  stextC(80, 94, adminPin_ ? "Tap and enter your code." : firstKid ? "With kids, hold 5 seconds." : kids ? "Hold it for 5 seconds." : "Tap to open.", C_WHITE);
  sbutton(DONE_GO, me || kids ? "Start playing" : prof_.count() ? "Add a kid" : "Choose crew", C_GREEN, down(in_, DONE_GO));
}

// ---------------------------------------------------------------- Set up again? (Device 2/3)
static const ui::Box AGAIN_NO = {30, 84, 100, 20}, AGAIN_YES = {30, 108, 100, 20};
void Shell::updateSysSetupAgain() {
  if (ui::back(in_) || tapped(in_, AGAIN_NO)) { go(SH_SYS_ADMIN); return; }
  if (tapped(in_, AGAIN_YES)) setupStart();
}
void Shell::drawSysSetupAgain() {
  sclear(C_NAVY); shead(80, 30, "Set up again?", C_WHITE);
  stextC(80, 43, "Wi-Fi, who plays and screen", C_LTGRAY);
  stextC(80, 53, "time, one more time. Your new", C_LTGRAY);
  stextC(80, 63, "answers replace screen time and", C_LTGRAY);
  stextC(80, 73, "play hours. Players and saves stay.", C_LTGRAY);
  sbutton(AGAIN_NO, "Cancel", C_GREEN, down(in_, AGAIN_NO));
  sbutton(AGAIN_YES, "Set up again", C_SKY, down(in_, AGAIN_YES));
  sback();
}

// ---------------------------------------------------------------- the saves would not open (Store::shut)
// In place of the picker and the wizard, until a boot opens the store. Nothing here erases or repairs: the way out is a
// computer (the site's #saves help; its installer copies the saves first and never erases them).
void Shell::drawShut() {
  sclear(C_NAVY); shead(80, 30, "Saves are kept safe", C_WHITE);
  stextC(80, 49, "But they won't open, so nobody", C_LTGRAY);
  stextC(80, 59, "can play yet. Nothing is erased.", C_LTGRAY);
  stextC(80, 77, "This Porthole needs a grown-up", C_WHITE);
  stextC(80, 87, "with a computer and USB cable.", C_WHITE);
  stextC(80, 103, "On the computer, go to:", C_WHITE);
  stextC(80, 115, "porthole.games/#saves", C_YELLOW);
}
