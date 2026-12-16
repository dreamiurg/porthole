#include "game.h"
#include <stdio.h>
#include <string.h>
#include "telemetry.h"

namespace tangle {
namespace {
const bool BOTS[MAX_PLAYERS] = {false, false, false, false};
const bool SOLO[MAX_PLAYERS] = {true, false, false, false};   // you are player 0, the bots the rest
constexpr int YOU = 0;
bool inside(const Input& i, const ui::Box& b) { return i.hit(b.x, b.y, b.w, b.h); }
}  // namespace

void Game::enter(const AppEnter& e) {
  rawMs_ = e.ms; ms_ = 0; seed_ = e.ms | 1; home_ = false; in_ = {};
  demo_ = e.demo;
  paint::forget();
  if (demo_) startMatch();   // demo mode: straight into a match
  else go(Screen::Title);
}
void Game::go(Screen s) {
  screen_ = s; pageMs_ = ms_; stepMs_ = taps_ = 0; hold_ = {};
  gate_.shown(ms_);
  if (s == Screen::Title) { start(round_, seed_++, BOTS); roundNo_++; }
}
void Game::startMatch() {
  memset(score_, 0, sizeof score_);
  rounds_ = matchMs_ = 0;
  newRound();
}
void Game::newRound() {
  start(round_, seed_++, SOLO);
  roundNo_++; rounds_++; steer_ = 0; noHopMs_ = exitTapMs_ = 0; skip_ = false;
  stick_.arm();
  go(Screen::Count);
}
bool Game::leaving() {
  if (screen_ == Screen::Count || screen_ == Screen::Play) {   // a hand on the case may brush the glass: a hold
    hold_.step(ui::pressing(in_, paint::EXIT), ms_);
    return hold_.progress() >= 1;
  }
  return in_.tap && inside(in_, paint::EXIT);
}
void Game::update(uint32_t, uint32_t ms, const Input& in) {
  const int32_t elapsed = (int32_t)(ms - rawMs_);
  const uint32_t dt = elapsed <= 0 ? 0 : (uint32_t)elapsed > MAX_FRAME_MS ? MAX_FRAME_MS : (uint32_t)elapsed;
  rawMs_ = ms; ms_ += dt; in_ = in;
  gate_.filter(in_, ms_);
  stick_.feed({in.gx, in.gy, in.gz}, ms_, dt);
  if (leaving()) { home_ = true; return; }
  switch (screen_) {
    case Screen::Title: updateTitle(dt); break;
    case Screen::Count: updateCount(); break;
    case Screen::Play: updatePlay(dt); break;
    case Screen::Over: updateOver(); break;
    case Screen::Win:
      if (in_.tap && inside(in_, paint::MAIN)) startMatch();
      break;
  }
}
// The title plays a round of four bots behind its words, over and over.
void Game::updateTitle(uint32_t dt) {
  if (in_.tap && inside(in_, paint::MAIN)) { startMatch(); return; }
  const float none[MAX_PLAYERS] = {};
  const bool no[MAX_PLAYERS] = {};
  for (stepMs_ += dt; stepMs_ >= STEP_MS; stepMs_ -= STEP_MS) step(round_, none, no);
  if (over(round_) && ms_ - pageMs_ > 1000) { start(round_, seed_++, BOTS); roundNo_++; pageMs_ = ms_; }
}
// 3, 2, 1: the way the board is held now is straight ahead. A board never held still starts once COUNT_MAX_MS is up.
void Game::updateCount() {
  const uint32_t t = ms_ - pageMs_;
  if (t + NEUTRAL_FROM_END_MS < COUNT_MS) { stick_.arm(); return; }   // straight ahead is how it is held at GO, not before
  if (t >= COUNT_MAX_MS || (t >= COUNT_MS && stick_.steady())) { stick_.settle(); go(Screen::Play); }
}
void Game::updatePlay(uint32_t dt) {
  if (in_.pressed && inside(in_, paint::EXIT)) exitTapMs_ = ms_;   // the home sign needs a hold here: say so
  else if (in_.pressed && !round_.p[YOU].alive) skip_ = true;   // out: a tap plays the rest of the round at SKIP_FORWARD
  else if (in_.pressed) {   // a hop on the press, anywhere but the home sign
    if (round_.p[YOU].hopped) noHopMs_ = ms_; else taps_++;
  }
  steer_ = stick_.steer(round_.p[YOU].a);
  const int speed = round_.p[YOU].alive ? 1 : skip_ ? SKIP_FORWARD : FAST_FORWARD;   // out: the bots finish quick
  stepMs_ += dt * speed;
  matchMs_ += dt;
  if (stepMs_ > MAX_STEPS * STEP_MS) stepMs_ = MAX_STEPS * STEP_MS;   // a long frame never outruns the ink ring
  while (stepMs_ >= STEP_MS && !over(round_)) {
    stepMs_ -= STEP_MS;
    float steer[MAX_PLAYERS] = {steer_};
    bool hop[MAX_PLAYERS] = {taps_ > 0};
    if (taps_) taps_--;
    step(round_, steer, hop);
  }
  if (over(round_)) endRound();
}
static_assert(MAX_STEPS < INK_RING, "a frame must not outrun the ink ring");
void Game::endRound() {
  for (int i = 0; i < MAX_PLAYERS; i++) { const int s = score_[i] + points(round_, i); score_[i] = (uint8_t)(s > 99 ? 99 : s); }
  go(Screen::Over);
}
int Game::leader() const {   // the one player with the most points, -1 on a tie
  int best = 0, ties = 0;
  for (int i = 1; i < MAX_PLAYERS; i++) {
    if (score_[i] > score_[best]) { best = i; ties = 0; }
    else if (score_[i] == score_[best]) ties++;
  }
  return ties ? -1 : best;
}
void Game::updateOver() {
  if (ms_ - pageMs_ < OVER_MS) return;
  const int best = leader();
  if (best < 0 || score_[best] < WIN_POINTS) { newRound(); return; }   // a tie at the top plays on
  telemetry::roundFinished({name(), 0, best == YOU ? "won" : "lost", (long)(matchMs_ / 1000), (long)score_[YOU],
                            telemetry::P("rounds", (long)rounds_)});
  go(Screen::Win);
}
void Game::render() {
  paint::View v;
  static const paint::Page PAGES[] = {paint::Page::Title, paint::Page::Count, paint::Page::Play, paint::Page::Over, paint::Page::Win};
  v.page = PAGES[(int)screen_];
  v.round = &round_; v.roundNo = roundNo_; v.score = score_;
  v.you = screen_ == Screen::Title ? -1 : YOU;
  v.ms = ms_;
  const uint32_t t = ms_ - pageMs_;
  v.countLeftMs = t >= COUNT_MS ? 0 : COUNT_MS - t;
  v.pageMs = t;
  v.holding = stick_.holding();
  v.exitHold = hold_.progress();
  v.fast = !round_.p[YOU].alive;
  v.firstRound = rounds_ == 1;
  v.hopLeft = !round_.p[YOU].hopped;
  v.noHop = noHopMs_ && ms_ - noHopMs_ < HINT_MS;
  v.holdHome = exitTapMs_ && ms_ - exitTapMs_ < HINT_MS && hold_.progress() == 0;
  v.matchWinner = leader();
  v.pressedMain = (screen_ == Screen::Title || screen_ == Screen::Win) && ui::pressing(in_, paint::MAIN);
  paint::draw(v);
}
const char* Game::screenName() const {
  static const char* const N[] = {"tangle_title", "tangle_count", "tangle_play", "tangle_over", "tangle_win"};
  return N[(int)screen_];
}
void Game::debugPrint() {
  const Player& p = round_.p[YOU];
  printf("[tangle screen=%s round=%u ms=%u alive=%d score=%u,%u,%u,%u you_alive=%d you_x=%d you_y=%d steer=%d hopped=%d wall=%d]\n",
         screenName(), (unsigned)rounds_, (unsigned)round_.ms, alive(round_), score_[0], score_[1], score_[2], score_[3],
         (int)p.alive, (int)p.x, (int)p.y, (int)lroundf(steer_ * 1000), (int)p.hopped, (int)wall(round_));
  const tilt::Grav n = stick_.neutral();
  printf("neutralX=%d neutralY=%d neutralZ=%d grip=%s holding=%d\n", n.x, n.y, n.z,
         stick_.grip() == steer::WHEEL ? "wheel" : "hand", (int)(stick_.holding() * 100));
}
void Game::debugCmd(const char* cmd) {
  if (!strcmp(cmd, "title")) { go(Screen::Title); return; }
  if (!strcmp(cmd, "play")) { startMatch(); return; }
  if (!strcmp(cmd, "out")) { round_.p[YOU].alive = false; return; }   // you crash now
  if (!strcmp(cmd, "win")) { startMatch(); score_[YOU] = WIN_POINTS - 1; return; }   // a point from the match
  if (!strcmp(cmd, "lose")) { startMatch(); score_[1] = WIN_POINTS - 1; return; }
  if (!strcmp(cmd, "won")) { startMatch(); score_[YOU] = WIN_POINTS + 1; score_[2] = 7; go(Screen::Win); return; }   // the match page
  if (!strcmp(cmd, "wall")) { round_.ms = WALL_AT_MS + 5000; return; }   // the wall closing
}
}  // namespace tangle
