#include "game.h"
#include <stdio.h>
#include "telemetry.h"

namespace pumpkin {
namespace {
constexpr ui::Box ACTION = {40, 119, 80, 24}, GHOST = {22, 30, 24, 24};
bool inside(int x, int y, ui::Box b) {
  return x >= b.x && y >= b.y && x < b.x + b.w && y < b.y + b.h;
}
bool tapped(const Input& in, ui::Box b) {
  UiAudit::add(b.x, b.y, b.w, b.h);
  return in.tap && inside(in.downX, in.downY, b) && inside(in.x, in.y, b);
}
}  // namespace
void Game::enter(const AppEnter& e) {
  svc_ = e.svc;
  ms_ = e.ms;
  animationMs_ = 0;
  in_ = Input{};
  round_ = Round{};
  neutral_ = {0, 0, -1000};
  home_ = false;
  teach_ = e.teach;
  go(!teach_ || teach_->due() ? Page::Calibrate : Page::Intro);   // teaching (and demo): no title page
}
void Game::go(Page page) {
  page_ = page;
  pageMs_ = stepMs_ = 0;
  holding_ = ghostPending_ = false;
  refuseMs_ = 0;
  hold_ = ui::Hold{};
  gate_.shown(ms_);
  if (page == Page::Calibrate) card_.begin(howto::TRAY, !teach_ || teach_->due());
}
void Game::start() {
  round_ = newRound(ms_ * 2654435761u + ++plays_);  // a fresh layout and Grandma every round
  go(Page::Play);
}
bool Game::action() const { return tapped(in_, ACTION); }
// The shell's home sign at 12 o'clock: a hold during play (a hand on the case may brush it), a tap elsewhere.
bool Game::leaving() {
  constexpr int R = ui::SIGN_HIT_R;
  in_.hit(ui::SIGN_CX - R, ui::SIGN_CY - R, 2 * R, 2 * R);   // for the UI audit
  hold_.step(page_ == Page::Play && ui::pressingSign(in_), ms_);
  return page_ == Page::Play ? hold_.progress() >= 1 : ui::onSign(in_);
}
// The how-to card (os/api/howto.h): held still the ring fills; teaching, the two lines, and a tip starts the round from
// the grip the ring settled on. Taught, a full ring starts it.
void Game::calibrate() {
  card_.step({in_.gx, in_.gy, in_.gz}, ms_, in_.tap && !ui::onSign(in_));   // a tap on the lines starts it too
  if (card_.go()) {
    neutral_ = card_.neutral();
    start();
    if (!fingerDown_) gate_.closed = false;   // no finger on the glass as it starts: a press right after counts
  }
}
void Game::sign(uint32_t dt, float roll) {
  // Hidden while a finger that touched the sign stays down, wherever it drifts (a 6-year-old presses 1-3 s, double
  // taps when worried, and slides a resting thumb on). One resting since before the round is hidden by gate_.
  // A slide-on arms only where it can hide at once: a finger crossing the sign in the open must not hide later.
  const bool on = in_.hit(ACTION.x, ACTION.y, ACTION.w, ACTION.h) && in_.down, near = cover(round_) >= 0;
  holding_ = in_.down && (holding_ || (on && (near || inside(in_.downX, in_.downY, ACTION))));
  // "No" from the frame a finger reaches the sign where it can't hide and for as long as it stays there or an armed
  // hold lasts, drifted off or not (a 6-year-old who stopped short with his finger down believed he was hiding, kid
  // playtest 4, m1), unless the hold is armed and the pumpkin really rolls into cover within 0.5 s (a slide-on isn't
  // armed in the open, so it always gets the "no"). Lifted, it lingers REFUSE_MS, so a quick tap still shows it.
  const bool no = (on || holding_) && round_.hidden < 0 && !near && !(holding_ && arriving(round_, roll, 500) >= 0);
  refuseMs_ = no ? REFUSE_MS : refuseMs_ > dt ? refuseMs_ - dt : 0;
}
void Game::play(uint32_t dt) {
  stepMs_ += dt;
  const tilt::Vec tilt = tilt::from({in_.gx, in_.gy, in_.gz}, neutral_);
  sign(dt, tilt.x);
  ghostPending_ = ghostPending_ || (!round_.ghostUsed && tapped(in_, GHOST));
  while (stepMs_ >= STEP_MS && !round_.caught && !round_.won) {
    step(round_, tilt.x, holding_, ghostPending_);
    ghostPending_ = false;
    stepMs_ -= STEP_MS;
  }
  if (round_.caught || round_.won) {   // score: the candies picked up
    telemetry::roundFinished(svc_, {name(), 0, round_.won ? "won" : "lost", (long)(round_.elapsed / 1000), round_.got});
    if (teach_) teach_->done();   // a round played to its end: the card goes to the ring alone
  }
  if (round_.caught) go(Page::Catch);
  else if (round_.won) go(Page::Won);
}
void Game::update(uint32_t, uint32_t ms, const Input& in) {
  const uint32_t gap = ms - ms_;
  const uint32_t dt = gap > MAX_FRAME_MS ? MAX_FRAME_MS : gap;
  ms_ = ms;
  pageMs_ += dt;
  animationMs_ += dt;
  in_ = in;
  fingerDown_ = in.down;
  gate_.filter(in_, ms_);
  if (leaving()) { home_ = true; return; }
  switch (page_) {
    case Page::Intro: if (action()) go(Page::Calibrate); break;
    case Page::Calibrate: calibrate(); break;
    case Page::Play: play(dt); break;
    case Page::Catch: if (pageMs_ >= 600) go(Page::Icing); break;
    case Page::Icing: if (pageMs_ >= 1600) go(Page::Lost); break;
    case Page::Lost: case Page::Won: if (action()) start(); break;
  }
}
void Game::render() {
  View v;
  v.page = page_;
  v.x = round_.x; v.velocity = round_.velocity;
  v.hidden = round_.hidden; v.nearby = nearby(round_); v.cover = cover(round_); v.coverDir = coverDir(round_);
  v.pageMs = pageMs_; v.animationMs = animationMs_;
  v.beamX = beamX(round_);
  v.searching = searching(round_); v.warning = warning(round_);
  v.card = page_ == Page::Calibrate ? &card_ : nullptr;
  v.homeDown = ui::pressingSign(in_);
  v.exposure = (float)round_.exposure / CATCH_MS;
  v.homeHold = hold_.ring();
  for (int i = 0; i < CANDIES; i++) v.candy[i] = round_.candy[i];
  v.got = round_.got; v.sinceCandy = round_.sinceCandy; v.doorOpen = doorOpen(round_);
  v.checking = checking(round_); v.shiver = covered(round_); v.phew = round_.phew > 0;
  v.ghostReady = !round_.ghostUsed; v.refused = refuseMs_ > 0;
  // Play-only cues: a round won mid-crash must not freeze the crash on Won. SHH! waits 300 ms so a brief bump
  // doesn't flash it.
  const bool play = page_ == Page::Play;
  v.distract = play ? round_.distract : 0;
  v.rustling = play && round_.rustle >= 300; v.heard = play && round_.heard >= 0;
  v.startle = play ? round_.startle : 0; v.scared = play && named(round_);
  v.quip = (uint8_t)(round_.seed % QUIPS);
  paint::draw(v);
}
const char* Game::screenName() const {
  static const char* const N[] = {"pumpkin_intro", "pumpkin_calibrate", "pumpkin_play", "pumpkin_catch",
                                "pumpkin_icing", "pumpkin_lost", "pumpkin_won"};
  return N[(unsigned)page_];
}
void Game::debugPrint() {
  printf("[pumpkin x=%d hidden=%d elapsed=%u exposure=%u card=%d ring=%d elbows=%d]\n", (int)round_.x,
         round_.hidden, (unsigned)round_.elapsed, (unsigned)round_.exposure, (int)card_.phase(), (int)(card_.ring() * 100),
         (int)card_.elbows());
  printf("got=%u door=%d phase=%d move=%d checking=%d phew=%d\n", (unsigned)round_.got, doorOpen(round_),
         (int)round_.phase, (int)round_.move, checking(round_), round_.phew > 0);
  printf("ghost=%d distract=%d heard=%d rustle=%d startle=%d refused=%d scared=%d\n", round_.ghostUsed,
         round_.distract > 0, round_.heard, round_.rustle > 0, round_.startle > 0, refuseMs_ > 0, named(round_));
  printf("neutralX=%d neutralY=%d neutralZ=%d\n", neutral_.x, neutral_.y, neutral_.z);
  printf("screen=%s\n", screenName());
}
}  // namespace pumpkin
