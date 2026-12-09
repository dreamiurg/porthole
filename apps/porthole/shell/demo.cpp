// Demo mode: a switch on Admin 3/3 for a meetup table, where strangers pick the board up and play. While it is on:
// - one guest, "Guest", age 8, made in RAM (shell/demo.h): no picker, no codes, no screen time, no Kid news, no Math
//   quiz, and nothing a guest does touches the kids' profiles or saves; a reboot or the switch off forgets it all;
// - the launcher holds six games, the ones that hook a stranger fastest (Rally, Star Fighter, Tilt FC and Pets Club
//   first, the owner's pick of 2026-12-06), with "Pick a game!" in place of the profile and no back arrow;
// - "How it's made" under the games opens six slides on how Porthole is built (tap for the next one);
// - nobody touching it for ATTRACT_LAUNCHER_MS on the launcher, or ATTRACT_GAME_MS in a game, starts the attract
//   loop: each game's poster, then a slide, and so on. A tap on a poster opens that game, anywhere else the launcher;
// - the screen stays lit (keepLit(): the firmware never dims or sleeps it), so a wireless update waits for the switch
//   off: set the channel and check for updates before a demo;
// - telemetry calls the player "demo", so a meetup's plays never mix with the kids'.
// The grown-up's way out: hold the top strip 5 s (the picker's Admin gesture), the admin code if one is set, and
// Admin 3/3 opens with the switch. The pictures are made by tools/showcase_art.py.
#include <stdio.h>
#include <string.h>
#include "canvas.h"
#include "packed_image.h"
#include "shell.h"
#include "telemetry.h"

namespace {
using PackedImage = packed565::Image;
#include "generated/showcase.inc"

// The demo launcher's games by store, in order; POSTERS (tools/showcase_art.py) holds one per game, in this order.
constexpr const char* DEMO_GAMES[] = {"racing", "starfighter", "tiltfc", "crago", "marblekick", "invlife"};
constexpr int GAMES = sizeof DEMO_GAMES / sizeof DEMO_GAMES[0], SLIDE_COUNT = sizeof SLIDES / sizeof SLIDES[0];
static_assert(sizeof POSTERS / sizeof POSTERS[0] == GAMES, "one poster per demo game, in DEMO_GAMES order");
// a game a stranger put down: longer than a whole Rally race (about 2 min), whose gentle steering may never count as a
// move (ActivityTracker::MOVE_MG) and whose touches are few
constexpr uint32_t ATTRACT_LAUNCHER_MS = 40000, ATTRACT_GAME_MS = 180000;
constexpr uint32_t POSTER_MS = 5000, SLIDE_MS = 9000;   // a slide has a few lines to read
}  // namespace

int Shell::games(int* on) const {
  if (!demo_) return shell::enabledGames(ids_, nApps_, gamesOff_, on);
  int n = 0;   // a demo game missing from the image (a test's app array) is skipped
  for (const char* store : DEMO_GAMES)
    for (int k = 0; k < nApps_; k++) if (!strcmp(apps_[k]->store(), store)) on[n++] = k;
  return n;
}

// Swaps the storage and starts over: on, a fresh guest on the launcher; off, the kids' own profiles (the caller is
// on Admin and stays there). Nothing carries over either way.
void Shell::enterMode(bool demo) {
  demo_ = demo; demoStore_.clear(); st_ = demo ? &demoStore_ : real_;
  shell::loadAll(*st_, prof_);
  active_ = target_ = -1; page_ = 0; app_ = nullptr; warm_ = due_ = false;
  for (bool& o : opened_) o = false;
  telemetry::player("");
  telemetry::emit("demo_mode", {telemetry::P("on", (long)demo)});
  if (!demo) return;
  memset(&draft_, 0, sizeof draft_);
  snprintf(draft_.name, sizeof draft_.name, "Guest"); draft_.age = 8;
  const char* stores[MAX_APPS]; const int n = appStores(stores);
  const int id = shell::create(*st_, prof_, draft_, stores, n);
  news_.load(*st_, prof_, id); news_.fresh();
  select(id);
}
// Read back, like the sound: a failed flash write must not claim the mode changed.
bool Shell::saveDemo(bool on) {
  const uint8_t v = on ? 1 : 0;
  real_->save("sys", "demo", &v, 1);
  uint8_t saved = 2;
  if (real_->load("sys", "demo", &saved, 1) != 1 || saved != v) return false;
  enterMode(on);
  return true;
}
// The sim's `dbg demo`: Admin 3/3's switch, from anywhere but a game.
void Shell::debugDemo(const char* cmd) { if (!strcmp(cmd, "demo") && screen_ != SH_APP) saveDemo(!demo_); }
bool Shell::attractDue(bool inGame) const {
  return demo_ && activity_.idleMs(ms_) >= (inGame ? ATTRACT_GAME_MS : ATTRACT_LAUNCHER_MS);
}

// ---------------------------------------------------------------- the attract loop and "How it's made"
// Attract: poster 1, slide 1, poster 2, slide 2... round and round. The slides alone (the launcher's button): one
// after another, a tap or SLIDE_MS for the next, back to the launcher after the last.
void Shell::startShow(bool attract) {
  showAuto_ = attract; show_ = 0; showMs_ = ms_;
  if (attract) telemetry::emit("demo_attract");
  go(SH_SHOW);
}
void Shell::updateShow() {
  const bool poster = showAuto_ && show_ % 2 == 0;
  const int count = showAuto_ ? 2 * GAMES : SLIDE_COUNT;
  if (in_.tap) {
    if (poster) {   // "Tap to play": that game
      for (int k = 0; k < nApps_; k++) if (!strcmp(apps_[k]->store(), DEMO_GAMES[show_ / 2])) { openIdx(k); return; }
    }
    if (showAuto_ || show_ + 1 >= count) { go(SH_LAUNCHER); return; }
    show_++; showMs_ = ms_; gate_.shown(ms_);
    return;
  }
  if (ms_ - showMs_ < (poster ? POSTER_MS : SLIDE_MS)) return;
  showMs_ = ms_;
  if (!showAuto_ && show_ + 1 >= count) { go(SH_LAUNCHER); return; }
  show_ = (uint8_t)((show_ + 1) % count);
}
void Shell::drawShow() {
  const PackedImage& pic = showAuto_ ? (show_ % 2 ? *SLIDES[show_ / 2 % SLIDE_COUNT] : *POSTERS[show_ / 2]) : *SLIDES[show_];
  canvas::clip(canvas::FULL);
  if (!packed565::draw(pic, 0, 0, 1)) gfx565::clear(0);   // a broken picture: black, the loop goes on
}
