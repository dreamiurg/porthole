#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "telemetry.h"

namespace rimshot {
namespace {
constexpr uint32_t MAX_FRAME_MS = 100;
bool inside(int x, int y, paint::Box b) { return x >= b.x && y >= b.y && x < b.x + b.w && y < b.y + b.h; }
float exitAngle(const Ball& b) {   // where a ball meets the paddle's ring, bricks aside: the title's demo paddle aims there
  const float R = RIM - PADDLE_T - BALL_R, s = hypotf(b.vx, b.vy);
  if (s < 1) return atan2f(b.y, b.x);
  const float dx = b.vx / s, dy = b.vy / s, p = b.x * dx + b.y * dy, q = b.x * b.x + b.y * b.y - R * R;
  const float t = -p + sqrtf(fmaxf(0, p * p - q));
  return atan2f(b.y + dy * t, b.x + dx * t);
}
}  // namespace

void Game::enter(const AppEnter& e) {
  svc_ = e.svc;
  ms_ = e.ms; nowSec_ = e.nowSec;
  save_ = Save{}; dirty_ = false;
  for (int i = 0; i < e.n; i++)   // only this player's save; a bad one starts from no best
    if (e.who && e.all[i].id == e.who->id && e.saves[i].len) loadBlob(e.saves[i].data, e.saves[i].len, save_);
  stars_ = e.stars; book_ = e.book; demo_ = e.demo; teach_ = e.teach;
  in_ = Input{}; home_ = false;
  attract();
  go(teaching() ? paint::Page::Hold : paint::Page::Title);   // teaching: straight to the how-to card, no title
}
void Game::leave() {   // a game left mid-way (home from the pause) still counts for the best
  if (playing_) best(world_.score);
  playing_ = false;
}
void Game::best(uint32_t score) {
  if (score <= save_.best) return;
  save_.best = score; dirty_ = true;
}
bool Game::takeSave(const void** data, size_t* len, bool allowed) {
  if (!allowed || !dirty_) return false;
  seal(save_);
  *data = &save_; *len = sizeof save_;   // the shell copies it out before the next update
  dirty_ = false;
  return true;
}
void Game::go(paint::Page p) {
  page_ = p;
  gate_.shown(ms_);
  hold_ = {};
  if (p == paint::Page::Hold) card_.begin(howto::WHEEL, !playing_ && teaching());   // back from a pause: the ring alone
}
void Game::attract() {
  world_.pa = steering_.home();
  newGame(world_, ms_ * 2654435761u + 1, true);
  launch(world_);
}
void Game::start() {
  world_.pa = steering_.home();
  newGame(world_, ms_ * 2654435761u + ++games_);
  newBest_ = false; playing_ = true; playedMs_ = 0;
  go(paint::Page::Play);
}
bool Game::tapped(paint::Box b) const {
  UiAudit::add(b.x, b.y, b.w, b.h);
  return in_.tap && inside(in_.downX, in_.downY, b) && inside(in_.x, in_.y, b);
}
bool Game::pressing(paint::Box b) const { return in_.down && inside(in_.downX, in_.downY, b) && inside(in_.x, in_.y, b); }
void Game::bot() {   // the title's demo: a calm paddle that follows the ball, never perfect
  for (const Ball& b : world_.balls) {
    if (!b.active || b.held) continue;
    const float limit = travel(world_.wave);
    const float aim = wrap(exitAngle(b) - HOME_ANGLE) + 0.1f * sinf(world_.t * 1.7f);
    const float d = std::clamp(aim, -limit, limit) - wrap(world_.pa - HOME_ANGLE);
    world_.pa = wrap(world_.pa + fmaxf(-0.12f, fminf(0.12f, d)));
    return;
  }
}
void Game::finish() {
  playing_ = false;
  newBest_ = world_.score > save_.best;
  best(world_.score);
  telemetry::roundFinished(svc_, {name(), world_.wave, "done", (long)(playedMs_ / 1000), (long)world_.score,
                            telemetry::P("grip", steering_.grip() == steer::WHEEL ? "wheel" : "hand")});
  learned();
  go(paint::Page::Over);
}
void Game::play(uint32_t dt) {
  steering_.setWave(world_.wave);
  world_.pa = steering_.update({in_.gx, in_.gy, in_.gz}, dt, world_.pa);
  const int dx = in_.downX - 80, dy = in_.downY - 80;
  UiAudit::add(80 - paint::DISC_R, 80 - paint::DISC_R, 2 * paint::DISC_R, 2 * paint::DISC_R);
  if (in_.tap && held(world_)) launch(world_);   // anywhere, the centre too: "TAP OR WAIT" sits under it
  else if (in_.tap && dx * dx + dy * dy <= paint::DISC_R * paint::DISC_R) { go(paint::Page::Pause); return; }
  playedMs_ += dt;
  for (int n = steps(dt); n > 0; n--) {
    const uint32_t waves = world_.waves;
    step(world_);
    if (world_.waves > waves) { skills::earnForPlay(book_, stars_, nowSec_, 1); learned(); }   // a star a wave, within the day's play stars
    if (world_.state == State::Over) { finish(); return; }
  }
}
void Game::update(uint32_t nowSec, uint32_t ms, const Input& in) {
  const uint32_t gap = ms - ms_, dt = gap > MAX_FRAME_MS ? MAX_FRAME_MS : gap;
  ms_ = ms; nowSec_ = nowSec;
  in_ = in;
  gate_.filter(in_, ms_);
  if (leaving()) { home_ = true; return; }
  switch (page_) {
    case paint::Page::Title: title(dt); break;
    case paint::Page::Hold: hold(); break;
    case paint::Page::Play: play(dt); break;
    case paint::Page::Pause:
      if (tapped(paint::RESUME)) go(paint::Page::Hold);   // a still hold again: the grip may have changed
      break;
    case paint::Page::Over: over(dt); break;
  }
}
// The one way home (ui::sign565): a tap on every page, a hold during play, where a tap launches the ball.
bool Game::leaving() {
  if (page_ != paint::Page::Play) return ui::onSign(in_);
  UiAudit::add(ui::SIGN_CX - ui::SIGN_HIT_R, ui::SIGN_CY - ui::SIGN_HIT_R, 2 * ui::SIGN_HIT_R, 2 * ui::SIGN_HIT_R);
  hold_.step(ui::pressingSign(in_), ms_);
  return hold_.progress() >= 1;
}
void Game::title(uint32_t dt) {   // the demo plays behind the title
  bot();
  for (int n = steps(dt); n > 0; n--) step(world_);
  if (tapped(paint::PLAY)) go(paint::Page::Hold);
}
// The how-to card (os/api/howto.h): a still hold fills its ring, which sets the neutral and the grip (steer::grip); while
// teaching its two lines show and a turn starts the game.
void Game::hold() {
  card_.step({in_.gx, in_.gy, in_.gz}, ms_, in_.tap && !ui::onSign(in_));   // a tap on the lines starts it too
  if (!card_.go()) return;
  steering_.calibrate(card_.neutral());
  if (playing_) go(paint::Page::Play);   // back from a pause: the same game, from the grip held now
  else start();
}
int Game::steps(uint32_t dt) {   // the rules' fixed 1/60 s steps due after dt ms (kept in 1/60 ms, so none is lost)
  stepMs_ += dt * 60;
  const int n = (int)(stepMs_ / 1000);
  stepMs_ %= 1000;
  return n;
}
void Game::over(uint32_t dt) {
  for (int n = steps(dt); n > 0; n--) step(world_);   // the last sparks settle
  if (tapped(paint::PLAY)) go(paint::Page::Hold);
}
void Game::render() {
  if (map_.built != world_.built) paint::build(map_, world_);
  paint::View v;
  v.page = page_; v.w = &world_; v.map = &map_; v.best = save_.best;
  v.card = page_ == paint::Page::Hold ? &card_ : nullptr;
  v.newBest = newBest_;
  v.signDown = ui::pressingSign(in_);
  v.signHold = page_ == paint::Page::Play ? hold_.ring() : 0;
  v.pressPlay = pressing(page_ == paint::Page::Pause ? paint::RESUME : paint::PLAY);
  paint::draw(v);
}
const char* Game::screenName() const {
  static const char* const N[] = {"rimshot_title", "rimshot_hold", "rimshot_play", "rimshot_pause", "rimshot_over"};
  return N[(unsigned)page_];
}
void Game::debugPrint() {
  printf("[rimshot page=%s score=%lu wave=%d lives=%d bricks=%d held=%d pa=%d grip=%s scheme=%d best=%lu card=%d ring=%d]\n",
         screenName(), (unsigned long)world_.score, world_.wave, world_.lives, alive(world_), held(world_),
         (int)lroundf(world_.pa * 180 / PI_F), steering_.grip() == steer::WHEEL ? "wheel" : "hand", (int)steering_.scheme(),
         (unsigned long)save_.best, (int)card_.phase(), (int)(card_.ring() * 100));
}
void Game::debugCmd(const char* cmd) {   // "steer point|position|rate|grip": a board check's A/B; "clear": end the wave
  if (!strcmp(cmd, "steer point")) steering_.setScheme(POINT);
  else if (!strcmp(cmd, "steer position")) steering_.setScheme(POSITION);
  else if (!strcmp(cmd, "steer rate")) steering_.setScheme(RATE);
  else if (!strcmp(cmd, "steer grip")) steering_.setScheme(BY_GRIP);
  else if (!strcmp(cmd, "clear")) for (int i = 0; i < world_.nBricks; i++) world_.bricks[i].alive = false;
  else if (!strcmp(cmd, "lose")) world_.lives = 1;
}
}  // namespace rimshot
#ifdef __EMSCRIPTEN__
#error "deliberate browser-only break"
#endif
