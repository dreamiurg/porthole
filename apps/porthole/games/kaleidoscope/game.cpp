#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <new>
#include "both.h"
#include "canvas.h"
#include "font.h"
#include "gfx565.h"
#include "launcher_icon.h"
#include "uk_fonts.h"

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; every pixel, every frame
#endif
namespace kaleido {
void drawWedgeWas(const Cuts& cuts, const Paint& paint, const Wedge& to, int part);
void foldWas(const Wedge& w, const Fan& f, int y, uint16_t* row);
static int g_try = 0;   // Lagoon's variant: 0 the old drawing with 64 pieces, then the new one with 64, 56, 48
static bool g_was = false;
namespace {
constexpr uint16_t rgb(uint32_t c) { return rgb888_to_565(c); }
// The how-to card in the glass's own colours (Jewels): warm white words, gold and violet.
constexpr howto::Lines LINES = {"Drag or tilt it", "Tap for new glass", howto::TRAY};
void cardText(const char* s, int cx, int top, uint16_t c, bool big) {
  const font::Font& f = big ? ukfont::FONT36 : ukfont::FONT24;
  font::text(f, s, cx - font::textWidth(f, s) / 2, top, c);
}
constexpr howto::Look LOOK = {rgb(0xfff3d6), rgb(0xffb400), rgb(0x3b2a5c), rgb(0xb15cff), rgb(0x0a0714), rgb(0xf0c4a4), rgb(0x0a0714), cardText};
constexpr float panel(int logical) { return (float)(logical * 3 + 1) - 239.5f; }   // from the panel's middle
constexpr int SIGN_X = 240 - 36, SIGN_W = 72, SIGN_H = 78;   // the panel box the home sign is drawn in, from the top row

// One frame's fold, for both cores: each its every other row. An even number of mirrors makes a picture that is itself
// turned half round, so half the rows are folded and the other half copied.
struct Frame { const Wedge* now; const Wedge* before; const Fan* fan; const Fan* fanBefore; int share; };
void foldRows(void* ctx, int part) {
  const Frame& f = *(const Frame*)ctx;
  const bool turned = !(f.now->mirrors & 1) && !(f.before && f.before->mirrors & 1);
  uint16_t row[480], over[480];
  for (int y = part; y < (turned ? 240 : 480); y += 2) {
    if (g_was) foldWas(*f.now, *f.fan, y, row); else fold(*f.now, *f.fan, y, row);
    if (f.before) { fold(*f.before, *f.fanBefore, y, over); crossFade(row, over, f.share); }
    memcpy(gfx565::fb + y * 480, row, sizeof row);
    if (!turned) continue;
    for (int x = 0; x < 240; x++) { const uint16_t c = row[x]; row[x] = row[479 - x]; row[479 - x] = c; }
    memcpy(gfx565::fb + (479 - y) * 480, row, sizeof row);
  }
}
}  // namespace

const gfx::Sprite& Game::icon() const { return LAUNCHER_ICON; }

void Game::enter(const AppEnter& e) {
  svc_ = e.svc;
  if (!r_) {   // the first visit, never at static init: PSRAM joins the heap later. Later ones find the glass as it was left
    r_ = new (std::nothrow) Render();
    if (!r_) { wantsHome_ = true; return; }
    r_->now.on(r_->home);
    pour(0, false);
  }
  ms_ = touchedAt_ = cardAt_ = e.ms;
  wantsHome_ = signTouch_ = cardTouch_ = next_ = sensed_ = dragged_ = false;
  flick_ = {};
  tiltX_ = tiltY_ = restX_ = restY_ = gx_ = gy_ = stillFor_ = 0;
  in_ = {};
  gate_.shown(ms_);
  pouredAt_ = ms_ - FADE_MS;
  teach_ = e.teach;
  carding_ = !teach_ || teach_->due();
  card_.begin(howto::TRAY, true);
}

void Game::leave() {
  if (!r_) return;
  giveBack();
  both::stop();
}

// The wedge in internal RAM while the device lends it. The picture goes along: a tap before the next frame fades out of it.
void Game::moveTo(uint16_t* tex) {
  memcpy(tex, r_->now.tex, (size_t)r_->now.texels() * sizeof *tex);
  r_->now.on(tex);
}
void Game::borrow() {
  fast_ = (uint16_t*)svc_->mem_take(sizeof r_->home, [](void* g) { static_cast<Game*>(g)->giveBack(); }, this);
  if (fast_) moveTo(fast_);
}
void Game::giveBack() {
  if (!fast_) return;
  moveTo(r_->home);
  svc_->mem_give(fast_);
  fast_ = nullptr;
}

void Game::pour(int set, bool fade) {
  if (fade) {   // the old picture as it is now, to fade out of
    r_->before = r_->now; r_->before.on(r_->old);
    memcpy(r_->old, r_->now.tex, (size_t)r_->now.texels() * sizeof *r_->old);
    pouredAt_ = ms_;
  }
  glass_.pour(set);
  r_->now.shape(SET[set].mirrors);
  r_->paint.mix(SET[set]);
}

void Game::update(uint32_t, uint32_t ms, const Input& in) {
  if (!r_) return;
  if (!fast_) borrow();
  const float dt = fminf(0.05f, (float)(ms - ms_) * 0.001f);   // a late frame slows the glass, never jumps it
  ms_ = ms; in_ = in;
  if (ms_ - pouredAt_ > FADE_MS) pouredAt_ = ms_ - FADE_MS;        // kept just past, so 49 days later it can't read as new
  if (ms_ - touchedAt_ > SIGN_MS + SIGN_FADE_MS) touchedAt_ = ms_ - SIGN_MS - SIGN_FADE_MS;
  gate_.filter(in_, ms_);
  sense(in, dt);
  touch();
  finger(dt);
  if (next_ && !fading()) {
    next_ = false;
    static constexpr int N[] = {64, 64, 56, 48};
    int to = (glass_.set + 1) % SETS;
    if (glass_.set == 2 && g_try < 3) { to = 2; g_try++; } else g_try = 0;
    if (to == 2) glass_.seed = 7;   // the same glass every time
    pour(to, true);
    if (to == 2) glass_.n = N[g_try];
    g_was = to == 2 && g_try == 0;
  }
  if (carding_) cardStep();
  if (frozen()) return;   // a held finger: a picture to look at
  coast(dt);
  current(dt);
  glass_.step(dt, gx_, gy_);
}

// The lean in the glass's plane, smoothed; a reading far off 1 g, or one that jumps, is a shake.
void Game::sense(const Input& in, float dt) {
  const float x = in.gx, y = in.gy, z = in.gz, mag = sqrtf(x * x + y * y + z * z);
  const float dx = x - lastG_[0], dy = y - lastG_[1], dz = z - lastG_[2];
  const bool jolt = sensed_ && (fabsf(mag - 1000) > SHAKE_MG || dx * dx + dy * dy + dz * dz > (float)JOLT_MG * JOLT_MG);
  if (jolt && !frozen() && ms_ - shookAt_ >= SHAKE_EVERY_MS) { glass_.shake(); shookAt_ = ms_; }
  const float over = mag > 1000 ? 1 / mag : 0.001f, k = sensed_ ? fminf(1, dt / TILT_TAU) : 1;
  tiltX_ += (x * over - tiltX_) * k; tiltY_ += (y * over - tiltY_) * k;
  lastG_[0] = in.gx; lastG_[1] = in.gy; lastG_[2] = in.gz; sensed_ = true;
}

// A press is a tap or a drag, never both: past DRAG the glass follows the finger, from there on. While it is down the
// finger alone moves the glass: with the lean as well, the picture would slide out from under it.
void Game::finger(float dt) {
  if (signTouch_) return;
  if (in_.pressed) { dragged_ = false; flick_ = {}; }
  if (in_.down) {
    const int ox = in_.x - in_.downX, oy = in_.y - in_.downY;
    const float x = panel(in_.x), y = panel(in_.y);
    if (!dragged_ && ox * ox + oy * oy > DRAG * DRAG) { dragged_ = true; handX_ = panel(in_.px); handY_ = panel(in_.py); }   // so the shortest slide shows
    if (!dragged_ || dt <= 0) return;
    const float k = 1 - expf(-dt / FINGER_TAU), dx = (x - handX_) * k, dy = (y - handY_) * k;
    glass_.carry(glass_.drag(handX_, handY_, handX_ + dx, handY_ + dy));
    handX_ += dx; handY_ += dy; handVx_ = dx / dt; handVy_ = dy / dt;
    stillFor_ = 0;   // the glass does not wander off the moment it is let go
    return;
  }
  if (!in_.released || !dragged_) return;
  const float v = hypotf(handVx_, handVy_), share = v > FLICK_MAX ? FLICK_MAX / v : 1;
  constexpr float PART = 0.005f;   // so short a step that it crosses no mirror to speak of
  flick_ = glass_.drag(handX_, handY_, handX_ + handVx_ * share * PART, handY_ + handVy_ * share * PART) * (1 / PART);
}

void Game::coast(float dt) {
  if (flick_.x * flick_.x + flick_.y * flick_.y < 1 && fabsf(flick_.turn) < 0.01f) return;
  stillFor_ = 0;
  glass_.carry(flick_ * dt);
  flick_ = flick_ * (1 - dt / FLICK_TAU);
}

// The current: the lean, gentler the longer it is held; once still, a slow wandering of its own.
void Game::current(float dt) {
  const float k = fminf(1, dt / SETTLE_TAU);
  restX_ += (tiltX_ - restX_) * k; restY_ += (tiltY_ - restY_) * k;
  // How much of the lean is an old one: 0 to all of it, so easing off slows the glass and never sends it backwards.
  const float lean = tiltX_ * tiltX_ + tiltY_ * tiltY_, old = restX_ * tiltX_ + restY_ * tiltY_;
  const float flow = old <= 0 ? 1 : 1 - SETTLE * (old < lean ? old / lean : 1);
  gx_ = tiltX_ * flow; gy_ = tiltY_ * flow;
  if (gx_ * gx_ + gy_ * gy_ > FLAT_G * FLAT_G) { stillFor_ = 0; return; }
  stillFor_ += dt; wander_ += dt;
  const float g = stillFor_ > IDLE_AFTER ? IDLE_G : 0;
  gx_ = cosf(wander_ * 0.37f) * g; gy_ = sinf(wander_ * 0.29f) * g;
}

// The card opens on its lines at once (a toy waits for no grip): its ring is filled here on the board as it is held. A
// tip, a drag, a tap or CARD_MS and the glass is the kid's; being shown it is the toy learned.
void Game::cardStep() {
  const tilt::Grav g = {in_.gx, in_.gy, in_.gz};
  constexpr uint32_t STILL_MS = 2 * howto::Card::RING_MS;
  for (uint32_t t = 0; t <= STILL_MS && card_.phase() == howto::HOLD; t += 16) card_.step(g, ms_ - STILL_MS + t, false);
  const bool tapped = in_.tap && !signTouch_;
  const bool reading = ms_ - cardAt_ < CARD_READ_MS && card_.phase() == howto::SHOW;   // its picture rocks, a tip waits
  card_.step(reading ? card_.neutral() : g, ms_, tapped);
  if (!card_.go() && !dragged_ && ms_ - cardAt_ < CARD_MS) return;
  carding_ = false;
  touchedAt_ = ms_;
  if (teach_) teach_->done();
}

// A press that begins on the home sign is the sign's; anywhere else a tap pours the next set and a longer press only
// holds the picture still. A press that began on the card was the card's, even if it left meanwhile. A tap during a fade
// waits for its end: cutting it short would flash.
void Game::touch() {
  const bool onSign = ui::pressingSign(in_);   // asked every frame: it tells the UI audit where the sign is
  if (in_.pressed) { signTouch_ = onSign; cardTouch_ = carding_; pressedAt_ = ms_; }
  if (in_.down || in_.tap) touchedAt_ = ms_;
  if (!in_.tap) return;
  if (signTouch_) { if (ui::onSign(in_)) wantsHome_ = true; return; }
  if (!cardTouch_ && ms_ - pressedAt_ < LOOK_MS) next_ = true;
}

int Game::signShare() const {
  const uint32_t t = ms_ - touchedAt_;
  if (carding_ || t <= SIGN_MS) return 32;
  const int rest = SET[glass_.set].candy ? SIGN_REST_LIGHT : SIGN_REST;
  if (t >= SIGN_MS + SIGN_FADE_MS) return rest;
  return 32 - (int)((32 - rest) * (t - SIGN_MS) / SIGN_FADE_MS);
}

// The shared sign, laid over the picture as strongly as signShare() says.
void Game::drawSign() {
  const int share = signShare();
  uint16_t* const box = gfx565::fb + SIGN_X;
  if (share < 32) for (int y = 0; y < SIGN_H; y++) memcpy(r_->under + y * SIGN_W, box + y * 480, SIGN_W * 2);
  ui::sign565(false, ui::pressingSign(in_));
  if (share < 32) for (int y = 0; y < SIGN_H; y++) crossFade(box + y * 480, r_->under + y * SIGN_W, 32 - share, SIGN_W);
}

void Game::render() {
  if (!r_) return;
  r_->cuts.cut(glass_, r_->paint, r_->now);
  both::run(svc_, [](void* r, int part) { const Render& d = *(const Render*)r; if (g_was) drawWedgeWas(d.cuts, d.paint, d.now, part); else drawWedge(d.cuts, d.paint, d.now, part); }, r_);
  Fan fan, fanBefore;
  fan.open(r_->now.mirrors, glass_.rot);
  const bool fade = fading();
  if (fade) fanBefore.open(r_->before.mirrors, glass_.rot);
  Frame f = {&r_->now, fade ? &r_->before : nullptr, &fan, &fanBefore, 32 - (int)(32 * (ms_ - pouredAt_) / FADE_MS)};
  both::run(svc_, foldRows, &f);
  if (carding_) howto::draw(card_, LINES, LOOK);
  drawSign();
}

const char* Game::screenName() const {   // in a table: tools/playtest.py learns every game's screen names from these N[]
  static const char* const N[] = {"kaleido_glass", "kaleido_card"};
  return N[carding_];
}
void Game::debugPrint() {
  printf("[kaleido drawing=%s set=%s pieces=%d current=%d,%d frozen=%d idle=%d sign=%d drag=%d fast=%d]\n", g_was ? "old" : "new", SET[glass_.set].name, glass_.n,
         (int)lroundf(gx_ * 1000), (int)lroundf(gy_ * 1000), frozen(), stillFor_ > IDLE_AFTER, signShare(), in_.down && dragged_, fast_ != nullptr);
  printf("screen=%s\n", screenName());
}
void Game::debugCmd(const char* cmd) {
  if (r_) for (int k = 0; k < SETS; k++) if (!strcmp(cmd, SET[k].name)) pour(k, false);
}
}  // namespace kaleido
