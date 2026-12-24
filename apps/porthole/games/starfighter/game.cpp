#include "game.h"
#include <stdio.h>
#include <string.h>
#include "render.h"
#include "telemetry.h"

namespace starfighter {
namespace {
bool hit(const Input& in, const paint::Box& b) { return in.hit(b.x, b.y, b.w, b.h); }
bool tapped(const Input& in, const paint::Box& b) { return hit(in, b) && in.tap; }
}  // namespace
const gfx::Sprite& Game::icon() const { return paint::icon(); }

void Game::enter(const AppEnter& e) {
  svc_ = e.svc;
  paint::open(svc_);
  now_ = e.nowSec; rawMs_ = e.ms; seed_ = e.ms; ms_ = runNo_ = 0;
  daylight_ = e.daylight; home_ = false; in_ = {}; neutral_ = {0, 1000, 0};
  restart(run_, seed_);
  demo_ = e.demo; teach_ = e.teach;
  go(teaching() ? Screen::Calibrate : Screen::Title);   // teaching: no title page, the how-to card first
}
void Game::leave() { paint::release(); }
void Game::go(Screen screen) {
  screen_ = screen;
  if (screen == Screen::Calibrate) card_.begin(howto::WHEEL, teaching(), true);
  transition();
}
void Game::transition() {
  gate_.shown(ms_); hold_ = {}; taps_ = stepMs_ = 0; pageMs_ = ms_;
}
void Game::startRun(bool teach) {
  restart(run_, seed_ + ++runNo_, teach);
  bank_ = 0;
  go(Screen::Flight);
}
bool Game::terminal() const { return screen_ == Screen::Flight && !playing(run_.stage); }
bool Game::leaving() {
  if (screen_ != Screen::Flight || terminal()) return ui::onSign(in_);
  UiAudit::add(ui::SIGN_CX - ui::SIGN_HIT_R, ui::SIGN_CY - ui::SIGN_HIT_R, 2 * ui::SIGN_HIT_R, 2 * ui::SIGN_HIT_R);
  hold_.step(ui::pressingSign(in_), ms_);
  return hold_.progress() >= 1;
}
void Game::update(uint32_t nowSec, uint32_t ms, const Input& in) {
  const int32_t elapsed = (int32_t)(ms - rawMs_);
  const uint32_t dt = elapsed <= 0 ? 0 : (uint32_t)elapsed > MAX_FRAME_MS ? MAX_FRAME_MS : (uint32_t)elapsed;
  rawMs_ = ms; now_ = nowSec; ms_ += dt; in_ = in;
  gate_.filter(in_, ms_);
  if (in_.pressed) pressMs_ = ms_;
  if (leaving()) { home_ = true; return; }
  switch (screen_) {
    case Screen::Title: if (tapped(in_, paint::MAIN)) go(Screen::Calibrate); break;
    case Screen::Calibrate: updateCalibrate(); break;
    case Screen::Brief: if (tapped(in_, paint::MAIN)) startRun(false); break;
    case Screen::Flight: updateFlight(dt); break;
  }
}
// The how-to card (os/api/howto.h): only an upright grip fills its ring (a flat board cannot bank), then the card's two
// lines and a turn starts the run from the grip the ring settled on. Taught already: a full ring goes to the brief.
void Game::updateCalibrate() {
  const tilt::Grav gravity = {in_.gx, in_.gy, in_.gz};
  card_.step(gravity, ms_, in_.tap && !ui::onSign(in_));
  if (!card_.go()) return;
  neutral_ = card_.neutral();
  if (!controls::upright(neutral_)) go(Screen::Calibrate);   // an average that leaned flat: hold it again
  else if (teaching()) startRun(true);
  else go(Screen::Brief);
}
void Game::updateFlight(uint32_t dt) {
  if (terminal()) {
    if (tapped(in_, paint::MAIN) && pressMs_ - pageMs_ >= END_READY_MS) go(Screen::Calibrate);
    return;
  }
  const float target = controls::bank({in_.gx, in_.gy, in_.gz}, neutral_);
  taps_ += in_.tap && !in_.longTap ? 1 : 0;   // a quick tap fires; a hand resting on the glass during play does not
  stepMs_ += dt;
  const Stage before = run_.stage;
  while (stepMs_ >= STEP_MS) {
    stepMs_ -= STEP_MS;
    bank_ += (target - bank_) * (STEP_MS / (100.0f + STEP_MS));
    step(run_, bank_, taps_ > 0);
    if (taps_) --taps_;
    if (run_.stage != before) { transition(); break; }
  }
  if (!playing(before) || playing(run_.stage)) return;
  telemetry::Round round = {name(), 0, run_.stage == Stage::Victory ? "won" : "lost", (long)(run_.ms / 1000), (long)run_.score,
                            telemetry::P("stage", stageName(before))};   // stage: how far the run got before it ended
  round.teach = run_.teach;
  telemetry::roundFinished(svc_, round);
  if (teach_) teach_->done();   // a mission to its end, won or not: the card goes to the ring alone
}
void Game::render() {
  const paint::Page pages[] = {paint::Page::Title, paint::Page::Calibrate, paint::Page::Brief, paint::Page::Flight};
  const paint::View view = {pages[(int)screen_], &run_, ms_, bank_, (uint16_t)(hold_.ring() * 1000), &card_,
                            ui::pressingSign(in_), endReady()};
  paint::draw(view);
}
const char* Game::screenName() const {
  static const char* const N[] = {"sf_title", "sf_calibrate", "sf_brief", "sf_squadron", "sf_waveclear", "sf_entry",
                            "sf_trench", "sf_target", "sf_torpedo", "sf_explosion", "sf_victory", "sf_defeat"};
  return N[screen_ == Screen::Flight ? 3 + (int)run_.stage : (int)screen_];
}
void Game::debugPrint() {
  printf("[starfighter screen=%s stage=%s lives=%u score=%u wave=%u volleys=%u x=%d bank=%d invulnerable=%u targetPasses=%u clock=%u teach=%d]\n",
         screenName(), stageName(run_.stage), run_.lives, (unsigned)run_.score, run_.wave + 1, (unsigned)run_.volleys,
         (int)lroundf(run_.player.x), (int)lroundf(bank_ * 1000), (unsigned)run_.player.invulnerableMs,
         (unsigned)run_.targetPasses, (unsigned)run_.ms, (int)run_.teach);
  printf("neutralX=%d neutralY=%d neutralZ=%d card=%d ring=%d\n", neutral_.x, neutral_.y, neutral_.z, (int)card_.phase(),
         (int)(card_.ring() * 100));
  printf("targetX=%d aligned=%d\n", (int)lroundf(run_.targetX), aligned(run_));
}
void Game::debugStage(Stage stage) {
  if (controls::upright({in_.gx, in_.gy, in_.gz})) neutral_ = {in_.gx, in_.gy, in_.gz};
  startRun(false);
  restart(run_, 1);
  run_.stage = stage;
  if (stage == Stage::Defeat) run_.lives = 0;
}
void Game::debugCmd(const char* cmd) {
  if (!strcmp(cmd, "title")) { go(Screen::Title); return; }
  if (!strcmp(cmd, "calibrate")) { go(Screen::Calibrate); return; }
  if (!strcmp(cmd, "brief")) { go(Screen::Brief); return; }
  if (!strcmp(cmd, "start")) { debugStage(Stage::Squadron); return; }
  if (!strcmp(cmd, "lastwave")) { debugStage(Stage::WaveClear); run_.wave = WAVES - 1; return; }
  if (!strcmp(cmd, "trench-end")) { debugStage(Stage::Trench); run_.stageMs = TRENCH_MS - 100; return; }
  if (!strcmp(cmd, "hit")) {
    if (run_.lives > 0 && !run_.player.invulnerableMs) {
      --run_.lives; run_.player.invulnerableMs = INVULNERABLE_MS;
      if (!run_.lives) { run_.stage = Stage::Defeat; transition(); }
    }
    return;
  }
  const char* commands[] = {"squadron", "waveclear", "entry", "trench", "target", "torpedo", "explosion", "victory", "defeat"};
  for (unsigned i = 0; i < sizeof commands / sizeof commands[0]; ++i)
    if (!strcmp(cmd, commands[i])) { debugStage((Stage)i); return; }
}
}  // namespace starfighter
