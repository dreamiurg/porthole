#include "game.h"
#include <stdio.h>
#include <string.h>
#include "telemetry.h"

namespace tangle {
namespace {
const bool BOTS[MAX_PLAYERS] = {false, false, false, false};
const bool SOLO[MAX_PLAYERS] = {true, false, false, false};   // solo you are player 0, the bots the rest
}  // namespace

void Game::enter(const AppEnter& e) {
  rawMs_ = e.ms; ms_ = 0; seed_ = e.ms | 1; home_ = false; in_ = {};
  demo_ = e.demo;
  you_ = 0; together_ = on_ = false;
  radio_ = demo_ ? nullptr : lan::radio();   // Race together off: nullptr, and the radio is never touched
  party_.begin(radio_, together::GAME);
  party_.setCheck(together::valid);
  if (e.who) party_.setMe(e.who->name, e.who->avatar);
  paint::forget();
  if (demo_) startMatch();   // demo mode: straight into a match
  else go(Screen::Title);
}
void Game::leave() {
  endTogether();
  if (on_) { party_.open(false); radio_->stop(); on_ = false; }
  paint::release();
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
  if (together_) { hostRound(); return; }
  start(round_, seed_++, SOLO);
  freshRound();
}
void Game::freshRound() {
  roundNo_++; rounds_++; steer_ = 0; noHopMs_ = exitTapMs_ = 0; skip_ = scored_ = again_ = false;
  stick_.arm();
  go(Screen::Count);
}
bool Game::leaving() {
  if (inRound()) {   // a hand on the case may brush the glass: a hold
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
  togetherTick();
  switch (screen_) {
    case Screen::Title: updateTitle(dt); break;
    case Screen::Count: updateCount(); break;
    case Screen::Play: updatePlay(dt); break;
    case Screen::Over: updateOver(); break;
    case Screen::Win: updateWin(); break;
    case Screen::Lobby: updateLobby(); break;
  }
}
// The title plays a round of four bots behind its words, over and over.
void Game::updateTitle(uint32_t dt) {
  if (in_.tap && inside(in_, paint::playBox(radio_ != nullptr))) { startMatch(); return; }
  if (radio_ && in_.tap && inside(in_, paint::TOGETHER)) { openLobby(); return; }
  const float none[MAX_PLAYERS] = {};
  const bool no[MAX_PLAYERS] = {};
  for (stepMs_ += dt; stepMs_ >= STEP_MS; stepMs_ -= STEP_MS) step(round_, none, no);
  if (over(round_) && ms_ - pageMs_ > 1000) { start(round_, seed_++, BOTS); roundNo_++; pageMs_ = ms_; }
}
// 3, 2, 1: the way the board is held now is straight ahead. A board never held still starts once COUNT_MAX_MS is up.
void Game::updateCount() {
  const uint32_t t = ms_ - pageMs_;
  if (t + NEUTRAL_FROM_END_MS < COUNT_MS) { stick_.arm(); return; }   // straight ahead is how it is held at GO, not before
  // Together every board goes at COUNT_MS, held still or not: the trails start together, so their clocks agree.
  if (t >= (together_ ? COUNT_MS : COUNT_MAX_MS) || (t >= COUNT_MS && stick_.steady())) { stick_.settle(); go(Screen::Play); }
}
void Game::updatePlay(uint32_t dt) {
  if (in_.pressed && inside(in_, paint::EXIT)) exitTapMs_ = ms_;   // the home sign needs a hold here: say so
  else if (in_.pressed && !round_.p[you_].alive) skip_ = !together_;   // out: a tap plays the rest of the round at SKIP_FORWARD
  else if (in_.pressed) {   // a hop on the press, anywhere but the home sign
    if (round_.p[you_].hopped) noHopMs_ = ms_; else taps_++;
  }
  steer_ = stick_.steer(round_.p[you_].a);
  // Out, the bots finish quick; together the round's time is everyone's, so it runs on as it is.
  const int speed = round_.p[you_].alive || together_ ? 1 : skip_ ? SKIP_FORWARD : FAST_FORWARD;
  stepMs_ += dt * speed;
  matchMs_ += dt;
  if (stepMs_ > MAX_STEPS * STEP_MS) stepMs_ = MAX_STEPS * STEP_MS;   // a long frame never outruns the ink ring
  while (stepMs_ >= STEP_MS && !over(round_)) {
    stepMs_ -= STEP_MS;
    float steer[MAX_PLAYERS] = {};
    bool hop[MAX_PLAYERS] = {};
    steer[you_] = steer_; hop[you_] = taps_ > 0;
    if (taps_) taps_--;
    step(round_, steer, hop);
  }
  if (over(round_)) endRound();
}
static_assert(MAX_STEPS < INK_RING, "a frame must not outrun the ink ring");
void Game::endRound() {
  if ((!together_ || party_.amHost()) && !scored_) addPoints();   // a guest's score row is the host's word; a new host may hold it already
  go(Screen::Over);
}
void Game::addPoints() {
  for (int i = 0; i < MAX_PLAYERS; i++) { const int s = score_[i] + points(round_, i); score_[i] = (uint8_t)(s > 99 ? 99 : s); }
  scored_ = true;
}
int Game::leader() const { return tangle::leader(score_); }
void Game::updateOver() {
  if (ms_ - pageMs_ < OVER_MS) return;
  if (together_ && !party_.amHost()) return;   // the host moves everyone on
  if (!scored_) addPoints();   // host now, and the one before never scored this round
  const int best = leader();
  if (best < 0 || score_[best] < WIN_POINTS) { newRound(); return; }   // a tie at the top plays on
  win();
}
// Solo, AGAIN is a new match. Together the party stays: the host's AGAIN starts the next match for every board still
// in it; a guest's waits for the host's (and a guest that becomes host, its own starts it).
void Game::updateWin() {
  if (in_.tap && inside(in_, paint::MAIN)) {
    if (!together_) { startMatch(); return; }
    again_ = true;
  }
  if (again_ && party_.amHost()) startMatch();
}
void Game::win() {
  const int best = leader();
  const telemetry::Prop more[2] = {telemetry::P("together", 1L), telemetry::P("boards", (long)boards_)};
  telemetry::roundFinished({name(), 0, best == you_ ? "won" : "lost", (long)(matchMs_ / 1000), (long)score_[you_],
                            telemetry::P("rounds", (long)rounds_), !together_,   // together: no warm-up, nobody waits
                            together_ ? more : nullptr, together_ ? 2 : 0});
  go(Screen::Win);
}
void Game::render() { paint::draw(view()); }
paint::View Game::view() const {
  paint::View v;
  static const paint::Page PAGES[] = {paint::Page::Title, paint::Page::Count, paint::Page::Play, paint::Page::Over,
                                      paint::Page::Win, paint::Page::Lobby};
  v.page = PAGES[(int)screen_];
  v.round = &round_; v.roundNo = roundNo_; v.score = score_;
  v.you = screen_ == Screen::Title ? -1 : you_;
  v.radio = radio_ != nullptr; v.together = together_;
  v.ms = ms_;
  const uint32_t t = ms_ - pageMs_;
  v.countLeftMs = t >= COUNT_MS ? 0 : COUNT_MS - t;
  v.pageMs = t;
  v.holding = stick_.holding();
  v.exitHold = hold_.progress();
  v.fast = !round_.p[you_].alive;
  v.firstRound = rounds_ == 1;
  v.hopLeft = !round_.p[you_].hopped;
  v.noHop = noHopMs_ && ms_ - noHopMs_ < HINT_MS;
  v.holdHome = exitTapMs_ && ms_ - exitTapMs_ < HINT_MS && hold_.progress() == 0;
  v.matchWinner = leader();
  const bool buttons = screen_ == Screen::Title || screen_ == Screen::Win || screen_ == Screen::Lobby;
  v.pressedMain = again_ || (buttons && ui::pressing(in_, screen_ == Screen::Title ? paint::playBox(radio_ != nullptr) : paint::MAIN));
  v.pressedTogether = screen_ == Screen::Title && radio_ && ui::pressing(in_, paint::TOGETHER);
  if (screen_ == Screen::Lobby) lobbyView(v);
  if (together_) partyView(v);
  return v;
}
const char* Game::screenName() const {
  static const char* const N[] = {"tangle_title", "tangle_count", "tangle_play", "tangle_over", "tangle_win", "tangle_lobby"};
  return N[(int)screen_];
}
void Game::debugPrint() {
  const Player& p = round_.p[you_];
  printf("[tangle screen=%s round=%u ms=%u alive=%d score=%u,%u,%u,%u you_alive=%d you_x=%d you_y=%d steer=%d hopped=%d wall=%d "
         "seat=%d joint=%d party_host=%d]\n",
         screenName(), (unsigned)rounds_, (unsigned)round_.ms, alive(round_), score_[0], score_[1], score_[2], score_[3],
         (int)p.alive, (int)p.x, (int)p.y, (int)lroundf(steer_ * 1000), (int)p.hopped, (int)wall(round_), you_,
         (int)together_, (int)party_.amHost());
  const tilt::Grav n = stick_.neutral();
  printf("neutralX=%d neutralY=%d neutralZ=%d grip=%s holding=%d\n", n.x, n.y, n.z,
         stick_.grip() == steer::WHEEL ? "wheel" : "hand", (int)(stick_.holding() * 100));
}
void Game::debugCmd(const char* cmd) {
  if (!strcmp(cmd, "title")) { go(Screen::Title); return; }
  if (!strcmp(cmd, "play")) { startMatch(); return; }
  if (!strcmp(cmd, "out")) { round_.p[you_].alive = false; return; }   // you crash now
  if (together_) return;   // the rest would start a match of this board's own
  if (!strcmp(cmd, "win")) { startMatch(); score_[you_] = WIN_POINTS - 1; return; }   // a point from the match
  if (!strcmp(cmd, "lose")) { startMatch(); score_[1] = WIN_POINTS - 1; return; }
  if (!strcmp(cmd, "won")) { startMatch(); score_[you_] = WIN_POINTS + 1; score_[2] = 7; go(Screen::Win); return; }   // the match page
  if (!strcmp(cmd, "wall")) { round_.ms = WALL_AT_MS + 5000; return; }   // the wall closing
}
}  // namespace tangle
