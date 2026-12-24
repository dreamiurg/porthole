// Demo mode: a switch on Device 3/3 for a meetup table, where strangers pick the board up and play. While it is on:
// - one guest, "Guest", age 8, made in RAM (shell/demo.h): no picker, no codes, no screen time, no Kid news, no Math
//   quiz, and nothing a guest does touches the kids' profiles or saves; a reboot, the switch off or the attract loop
//   starting forgets it all, so the next stranger starts every game from its beginning;
// - the launcher's first page holds six games a grown-up recognises at a glance (Rally, Star Fighter, Rimshot, Tangle,
//   Tilt FC, Marble Kick), Pets Club and Invisible Life lead the second, then every other game switched on, and last
//   the ones slower to pick up at a demo table (Radar, Sand Jar, Times Cards, Kingdom, Toy Town), a page at a time
//   behind the usual arrows; no back arrow or sun;
// - "What is this?" in the header row, in place of the profile, opens three cards, one idea each (what it is, why it
//   is different, the QR code to make one): a tap for the next, the orange button back to the games, and a card left
//   alone goes back by itself;
// - a QR key sits at the bottom of the launcher, every poster and the first two cards: one tap from anywhere but a
//   game to the code a phone can read. The code closes by its back button or by
//   itself, never by a tap on it;
// - nobody touching it for ATTRACT_LAUNCHER_MS on the launcher, or ATTRACT_GAME_MS in a game, starts the attract
//   loop: the brand card, then each game's poster, round and round, with no text to read (a device on a shop stand).
//   A tap on a poster opens that game, anywhere else the launcher, and so does picking the board up;
// - the screen stays lit (keepLit(): the firmware never dims or sleeps it by itself; the top strip's battery held 1 s
//   sleeps it, as on the picker), so a wireless update waits for the switch off: set the channel and check for
//   updates before a demo;
// - telemetry calls the player "demo", so a meetup's plays never mix with the kids'.
// The grown-up's way out: hold the top strip 5 s (the picker's Admin gesture; on a poster too, where the battery and
// its ring show only while held), the admin code if one is set, and
// Device 3/3 opens with the switch. The pictures are made by tools/showcase_art.py.
#include <stdio.h>
#include <string.h>
#include "canvas.h"
#include "installed.h"
#include "packed_image.h"
#include "shell.h"
#include "telemetry_queue.h"

namespace {
using PackedImage = packed565::Image;
#include "generated/showcase.inc"

// The demo launcher's games by store, in order; POSTERS (tools/showcase_art.py) holds one per game, in this order.
// The first page is six games a grown-up recognises at a glance; Pets Club and Invisible Life lead the second.
constexpr const char* DEMO_GAMES[] = {"racing",     "starfighter", "rimshot", "tangle",
                                      "tiltfc",     "marblekick",  "crago",   "invlife"};
// The demo launcher's last games, in order: slower to pick up at a demo table. No posters.
constexpr const char* DEMO_LAST[] = {"radar", "sandjar", "timescards", "kingdom", "toytown"};
constexpr int GAMES = sizeof DEMO_GAMES / sizeof DEMO_GAMES[0], LAST = sizeof DEMO_LAST / sizeof DEMO_LAST[0];
constexpr int CARD_COUNT = sizeof CARDS / sizeof CARDS[0];
constexpr int QR_CARD = CARD_COUNT - 1;   // the last card is the code
static_assert(sizeof POSTERS / sizeof POSTERS[0] == GAMES, "one poster per demo game, in DEMO_GAMES order");
// a game a stranger put down: longer than a whole Rally race (about 2 min), whose gentle steering may never count as a
// move (ActivityTracker::MOVE_MG) and whose touches are few
constexpr uint32_t ATTRACT_LAUNCHER_MS = 40000, ATTRACT_GAME_MS = 180000;
constexpr uint32_t POSTER_MS = 8000;                    // long enough to see the game and read three words
constexpr uint32_t CARD_MS = 30000, QR_MS = 60000;      // a card nobody taps; the code, while a phone finds it
}  // namespace

// The app behind demo pick i, or -1 when it is not in the image (a test's app array) or a grown-up switched it off.
int Shell::demoPick(int i) const {
  int all[MAX_APPS]; const int m = shell::enabledGames(ids_, nApps_, gamesOff_, all);
  for (int j = 0; j < m; j++) if (!strcmp(apps_[all[j]]->store(), DEMO_GAMES[i])) return all[j];
  return -1;
}
// A game's place in the demo launcher: a pick by its order, then every other game, then the slow starters by theirs.
static int demoRank(const char* store) {
  for (int i = 0; i < GAMES; i++) if (!strcmp(store, DEMO_GAMES[i])) return i;
  for (int i = 0; i < LAST; i++) if (!strcmp(store, DEMO_LAST[i])) return GAMES + 1 + i;
  return GAMES;
}
int Shell::games(int* on) const {
  int all[MAX_APPS]; const int m = shell::enabledGames(ids_, nApps_, gamesOff_, all);   // every one a grown-up left on
  int n = 0;
  for (int i = 0; i < m; i++) {   // the games: in the launcher's order, or by demo rank (a stable insertion)
    if (apps_[all[i]]->addon()) continue;
    const int r = demo_ ? demoRank(apps_[all[i]]->store()) : 0;
    int j = n++;
    for (; demo_ && j > 0 && demoRank(apps_[on[j - 1]]->store()) > r; j--) on[j] = on[j - 1];
    on[j] = all[i];
  }
  for (int i = 0; i < m && !demo_; i++) if (apps_[all[i]]->addon()) on[n++] = all[i];   // then the Workshop, never in demo
  return n;
}
launcher::Pages Shell::pages(const int* on, int n) const {
  int addons = 0;
  while (addons < n && apps_[on[n - 1 - addons]]->addon()) addons++;
  return {n - addons, addons};
}

// Swaps the storage and starts over: on, a fresh guest on the launcher; off, the kids' own profiles (the caller is
// on Admin and stays there). Nothing carries over either way.
void Shell::enterMode(bool demo) {
  demo_ = demo; st_ = demo ? &demoStore_ : real_;
  telemetry::player("");
  telemetry::emit("demo_mode", {telemetry::P("on", (long)demo)});
  startOver();
}
// The store read afresh, no game open: the kids' profiles, or in demo mode a new guest who has played nothing (the
// attract loop calls it too, so every stranger starts every game from its beginning).
void Shell::startOver() {
  demoStore_.clear();
  shell::loadAll(*st_, prof_);
  active_ = target_ = -1; page_ = 0; app_ = nullptr; warm_ = due_ = false; owed_ = 0;
  for (bool& o : opened_) o = false;
  if (!demo_) return;
  memset(&draft_, 0, sizeof draft_);
  snprintf(draft_.name, sizeof draft_.name, "Guest"); draft_.age = 8;
  const char* stores[MAX_STORES]; const int n = appStores(stores);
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
// The sim's `dbg demo`: Device 3/3's switch, from anywhere but a game.
void Shell::debugDemo(const char* cmd) {
  if (screen_ == SH_APP) return;
  if (!strcmp(cmd, "demo")) saveDemo(!demo_);
}
bool Shell::attractDue(bool inGame) const {
  return demo_ && !slept_ && activity_.idleMs(ms_) >= (inGame ? ATTRACT_GAME_MS : ATTRACT_LAUNCHER_MS);
}

// ---------------------------------------------------------------- the attract loop and the cards
// Attract (showAuto_): picture 0 is the brand card, then a poster a demo game. Cards: "What is this?", QR_CARD last.
void Shell::startShow(bool attract, bool qr) {
  showAuto_ = attract; show_ = qr ? QR_CARD : 0; showMs_ = ms_;
  if (attract) { startOver(); telemetry::emit("demo_attract"); }   // the next stranger: the picks, every game new
  go(SH_SHOW);
}
void Shell::updateShow() {
  const bool code = !showAuto_ && show_ == QR_CARD;
  if (!code && in_.tapIn(QR_BTN.x, QR_BTN.y, QR_BTN.w, QR_BTN.h)) { startShow(false, true); return; }
  if (showAuto_) { updateAttract(); return; }
  if (ui::back(in_)) { go(SH_LAUNCHER); return; }   // baked into the card where the shell draws it
  // The code stays under a finger that steadies the board for a phone: only the back button or time closes it.
  if (in_.tap && !code) { show_++; showMs_ = ms_; gate_.shown(ms_); return; }
  if (in_.down) showMs_ = ms_;   // a card being touched is not a card left alone
  if (ms_ - showMs_ < (code ? QR_MS : CARD_MS)) return;
  if (attractDue(false)) startShow(true); else go(SH_LAUNCHER);   // straight on, not a flash of the launcher
}
void Shell::updateAttract() {
  // The top strip works over a poster as on the launcher: held 1 s and let go, sleep; held 5 s, the way to Admin.
  if (askSleep()) return;
  if (titleHeld()) { askAdmin(SH_SYS_ADMIN); return; }
  if (in_.tap && pressedTitle()) return;   // a strip hold let go early opens no game
  if (in_.tap) {   // a poster: that game; the brand card: the games
    const int k = show_ ? demoPick(show_ - 1) : -1;
    if (k >= 0) openIdx(k); else go(SH_LAUNCHER);
    return;
  }
  if (in_.down) { showMs_ = ms_; return; }   // a poster stays under a finger, so the tap opens the game it pressed
  if (activity_.idleMs(ms_) == 0) { go(SH_LAUNCHER); return; }   // picked up: a move this frame
  if (ms_ - showMs_ < POSTER_MS) return;
  showMs_ = ms_;
  do show_ = (uint8_t)((show_ + 1) % (1 + GAMES)); while (show_ && demoPick(show_ - 1) < 0);   // no poster for a game that is off
}
// TODO: draw the back button and the QR key over the picture with sysmenu.cpp's native helpers (sback, sround; file-
// static today) instead of baking them in tools/showcase_art.py: press feedback, and one glyph instead of two.
void Shell::drawShow() {
  const PackedImage& pic = !showAuto_ ? *CARDS[show_ < CARD_COUNT ? show_ : 0] : show_ ? *POSTERS[(show_ - 1) % GAMES] : BRAND;
  canvas::clip(canvas::FULL);
  if (!packed565::draw(pic, 0, 0, 1)) gfx565::clear(0);   // a broken picture: black, the loop goes on
  if (!showAuto_ || !titleMs_) return;
  // A grown-up holding the strip over a poster sees the launcher's battery and ring, so the hold shows it is working.
  constexpr int X = 40, Y = 4, W = 80, H = 24;
  gfx::rect(X, Y, W, H, C_SKY); drawBattery();
  for (int y = Y; y < Y + H; y++)
    for (int x = X; x < X + W; x++) gfx565::rect(x * 3, y * 3, 3, 3, rgb888_to_565(PALETTE_RGB[gfx::fb[y * gfx::W + x]]));
}
void Shell::debugShow() const {
  const bool show = screen_ == SH_SHOW;
  printf("[demo demo=%d attract=%d pic=%d]\n", demo_ ? 1 : 0, show && showAuto_ ? 1 : 0, show ? show_ : -1);
  lan::Radio* const air = lan::radio();   // whether a game has the radio started
  printf("[together radio_on=%d]\n", air && air->state() != lan::S_OFF ? 1 : 0);
}
