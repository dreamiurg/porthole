#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "launcher_icon.h"
#include "telemetry.h"

namespace windup {
namespace {
constexpr uint32_t MAX_FRAME_MS = 100;
bool clicked(const Input& in, paint::Spot s) { return ui::clicked(in, s.x, s.y, paint::HIT); }
}  // namespace

const gfx::Sprite& Game::icon() const { return LAUNCHER_ICON; }

void Game::enter(const AppEnter& e) {
  ms_ = e.ms;
  save_ = Save{}; dirty_ = false;
  for (int i = 0; i < e.n; i++)   // only this player's save; a bad one starts from the first level
    if (e.who && e.all[i].id == e.who->id && e.saves[i].len) loadBlob(e.saves[i].data, e.saves[i].len, save_);
  teach_ = e.teach;
  in_ = Input{}; home_ = open_ = chime_ = chiming_ = false;
  prog_ = {}; level_ = 0; close();
  for (Draft& d : drafts_) d = {};
  frames_.reset();
  if (e.demo || !teach_ || teach_->due()) {   // straight to play: the how-to card over the level last opened
    open(save_.last);
    card_ = paint::Card::HowTo;
  } else {
    map(save_.last / WORLD_LEVELS);
  }
}
bool Game::takeSave(const void** data, size_t* len, bool allowed) {
  if (!allowed || !dirty_) return false;
  seal(save_);
  *data = &save_; *len = sizeof save_;   // the shell copies it out before the next update
  dirty_ = false;
  return true;
}
bool Game::soundOn(uint32_t ms) {
  static const uint16_t CHIME[] = {20, 40, 20, 40, 40};   // on, off, on, off, on: short, the buzzer is harsh
  if (chime_) { chime_ = false; chimeAt_ = ms; }   // by this clock: update()'s stops under the shell's cards
  else if (!chiming_) return false;
  chiming_ = true;
  uint32_t t = ms - chimeAt_;
  for (int i = 0; i < 5; i++) { if (t < CHIME[i]) return i % 2 == 0; t -= CHIME[i]; }
  return chiming_ = false;
}

void Game::report(const char* result) {
  telemetry::emit("windup_level", {telemetry::P("level", (long)level_ + 1), telemetry::P("result", result),
                                   telemetry::P("tiles", (long)prog_.n), telemetry::P("par", (long)par(level_)),
                                   telemetry::P("runs", (long)runs_), telemetry::P("secs", (long)((ms_ - levelAt_) / 1000))});
}
void Game::left() {   // gone from a level tried and not solved
  if (open_ && (runs_ || !(prog_ == startRow(level_)))) report("left");
  if (open_) keep();
  open_ = false;
}
void Game::keep() { drafts_[level_] = {prog_, gaps_, next_}; }
void Game::map(int world) {
  left();
  page_ = paint::Page::Map; card_ = paint::Card::None;
  world_ = world; locked_ = -1;
  gate_.shown(ms_);
}
void Game::ending() {
  page_ = paint::Page::Ending;
  gate_.shown(ms_);
}
void Game::open(int level) {
  left();
  const Draft& d = drafts_[level];
  prog_ = d.prog; gaps_ = d.gaps; next_ = d.next; locked_ = -1;
  if (!prog_.n) { prog_ = startRow(level); close(); }
  level_ = level; world_ = level / WORLD_LEVELS;
  board_ = Board(level);
  runs_ = 0; levelAt_ = touchAt_ = ms_; stopAt_ = ms_ - DOUBLE_TAP_MS; open_ = true; tapped_ = -1; changed();
  if (save_.last != level) { save_.last = (uint8_t)level; dirty_ = true; }
  card_ = paint::Card::None;
  build();
}
void Game::build() {
  page_ = paint::Page::Build;
  gate_.shown(ms_);   // the tray comes up where STOP was
  lit_ = cross_ = -1; nudge_ = false;
  run_ = Run(board_, prog_);
}

// ---- a run
void Game::wind() {
  page_ = paint::Page::Run;
  run_ = Run(board_, prog_);
  runs_++;
  fast_ = false; changed(); close();
  path_[0] = {board_.start.x, board_.start.y}; pathN_ = 1;
  handFrom_ = 0; ticks_ = 0;
  light();
}
void Game::light() {   // the next tile: what it does is known now, and shown over its turn
  was_ = run_.robot();
  lit_ = run_.tile();
  ticks_++;
  count(isLoop(prog_.t[lit_]) ? lit_ : run_.loop());   // this round's, through the whole turn
  step_ = run_.step();
  phase(step_ == Step::BUMPED ? Phase::Bump : Phase::Tick);
}
void Game::back() {   // a round done: the hand sweeps back to the loop's tile
  lit_ = run_.loop();
  phase(Phase::Back);
}
void Game::count(int loop) {
  loop_ = loop;
  round_ = loop < 0 ? 0 : times(prog_.t[loop]) - run_.left(loop) + 1;
}
void Game::walked() {   // the square just reached: its edge on the trail, and the way back
  const Robot& r = run_.robot();
  if (r.x == was_.x && r.y == was_.y) return;
  trail_ |= 1ull << paint::trailBit(was_.x, was_.y, was_.dir);
  for (int i = 0; i < pathN_; i++) if (path_[i].x == r.x && path_[i].y == r.y) { pathN_ = i + 1; return; }
  path_[pathN_++] = {r.x, r.y};
}
void Game::ticked() {   // the tile's turn is over
  walked();
  if (step_ == Step::WON) return won();
  handFrom_ = paint::slotDeg(lit_);
  if (run_.tile() >= prog_.n) phase(Phase::Look);
  else if (run_.tile() <= lit_) back();
  else light();
}
void Game::run(uint32_t dt) {
  t_ += fast_ ? 2 * dt : dt;
  switch (phase_) {
    case Phase::Tick:
      if (t_ < (step_ == Step::LOOPED ? LOOP_TICK_MS : TICK_MS)) return;
      return ticked();
    case Phase::Back:
      if (t_ >= BACK_MS) count(lit_);
      if (t_ < BACK_MS + BACK_HOLD_MS) return;
      handFrom_ = paint::slotDeg(lit_);
      return light();
    case Phase::Bump:
    case Phase::Look:
      if (t_ < (phase_ == Phase::Bump ? BUMP_MS : LOOK_MS)) return;
      bumped_ = phase_ == Phase::Bump;
      report(bumped_ ? "bumped" : "short");
      return phase(Phase::Roll);
    case Phase::Roll:
      if (t_ < ROLL_MS) return;
      glow_ = lit_;   // where it went wrong keeps a glow until the program changes
      build();
      return;
  }
}
void Game::won() {
  page_ = paint::Page::Win;
  winAt_ = ms_;
  chime_ = true;
  open_ = false; drafts_[level_] = {};
  const bool key = earnsKey(prog_, level_);
  if (!hasBit(save_.solved, level_) || (key && !hasBit(save_.keys, level_))) dirty_ = true;
  setBit(save_.solved, level_);
  if (key) setBit(save_.keys, level_);
  report("solved");
  telemetry::roundFinished({name(), level_ + 1, "won", (long)((ms_ - levelAt_) / 1000), (long)prog_.n, telemetry::P("par", (long)par(level_))});
  if (teach_) teach_->done();
  gate_.shown(ms_);
}

// ---- taps
void Game::mapTaps() {
  for (int i = 0; i < WORLD_LEVELS; i++) {
    const int n = world_ * WORLD_LEVELS + i;
    if (!clicked(in_, paint::BADGE[i])) continue;
    if (levelOpen(save_, n)) return open(n);
    locked_ = n; lockedAt_ = ms_;
    return;
  }
  if (clicked(in_, paint::FACE)) {   // the robot: on to the level to play next
    for (int i = 0, n = world_ * WORLD_LEVELS; i < N_LEVELS; i++, n = (n + 1) % N_LEVELS)   // from this world on, then round
      if (levelOpen(save_, n) && !hasBit(save_.solved, n)) return open(n);
    return open(save_.last);   // all solved
  }
  if (world_ > 0 && clicked(in_, paint::PREV)) return map(world_ - 1);
  if (!paint::nextPage(save_, world_) || !clicked(in_, paint::NEXT_WORLD)) return;
  if (world_ + 1 < N_WORLDS) map(world_ + 1); else ending();
}
void Game::tapSlot(int i) {   // no tile moves under the finger: one taken out leaves its place open, an empty slot takes the next tile
  if (i == tapped_ && ms_ - gapAt_ < DOUBLE_TAP_MS) return;
  const int k = tileAt(gaps_, i);
  if (gapAt(gaps_, i)) { next_ = i; return; }
  if (k >= prog_.n) { next_ = afterLast(gaps_, prog_.n); return; }
  if (!isLoop(prog_.t[k])) return takeOut(i);
  prog_.count(k);
  changed();
  cross_ = i; crossAt_ = ms_;   // a tap on the count never loses the loop: its cross does
}
void Game::takeOut(int i) {
  prog_.remove(tileAt(gaps_, i));
  changed();
  tapped_ = i; gapAt_ = ms_;
  gaps_ |= 1u << i;
  gaps_ &= (1u << afterLast(gaps_, prog_.n)) - 1;   // none after the last tile
  next_ = firstOpen(gaps_, prog_.n);
}
void Game::drop(uint8_t tile) {   // from the tray, into the next place
  const int to = tileAt(gaps_, next_), slots = LEVELS[level_].slots;
  if (!prog_.takes(to, tile, slots)) return;
  prog_.insert(to, tile, slots);
  const bool end = !gapAt(gaps_, next_);
  gaps_ &= ~(1u << next_);
  next_ = end && next_ + 1 < slots ? next_ + 1 : firstOpen(gaps_, prog_.n);
  changed(); nudge_ = false; tapped_ = -1;
}
void Game::close() { gaps_ = 0; next_ = prog_.n; }
bool Game::asking() const {   // an empty rim: WIND UP was tapped, or the kid is looking for what to do
  return nudge_ || (page_ == paint::Page::Build && !prog_.n && ms_ - touchAt_ > IDLE_HINT_MS && ms_ / 600 % 2);
}
void Game::buildTaps() {
  const int cross = cross_;
  if (in_.released) cross_ = -1;   // any other tap puts it away
  for (int i = 0; i < LEVELS[level_].slots; i++) if (clicked(in_, paint::SLOT[i])) return tapSlot(i);
  for (int i = 0; i < paint::TRAY && pressAt_ - stopAt_ >= DOUBLE_TAP_MS; i++) {   // an arrow stands where STOP was
    if (paint::trayShown(level_, i) && clicked(in_, paint::TRAY_AT[i])) return drop(paint::TRAY_TILE[i]);
  }
  if (cross >= 0 && ui::clicked(in_, paint::CROSS[cross].hit)) return takeOut(cross);   // last: its box's corners reach under the edges of slots and arrows
  if (!ui::clicked(in_, paint::GO)) return;
  if (prog_.n) return wind();
  nudge_ = true; nudgeAt_ = ms_;   // nothing to run: the tray lights up
}
void Game::runTaps(uint32_t dt) {
  if (ui::clicked(in_, paint::STOP)) { stopAt_ = ms_; return build(); }   // back at the start at once, the program kept
  if (mark() && ui::clicked(in_, paint::BOARD)) fast_ = !fast_;   // not before the mark is there to say so: kids poke the robot
  run(dt);
}
void Game::winTaps() {
  if (dancing()) return;
  if (clicked(in_, paint::AGAIN)) { keep(); return open(level_); }   // the program that solved it is there to better
  if (!ui::clicked(in_, paint::GO)) return;
  if (level_ + 1 == N_LEVELS) ending();
  else if (levelOpen(save_, level_ + 1)) open(level_ + 1);
  else map(world_);
}
void Game::hintsOver() {
  if (nudge_ && ms_ - nudgeAt_ >= NUDGE_MS) nudge_ = false;
  if (cross_ >= 0 && ms_ - crossAt_ >= CROSS_MS && !in_.down && !in_.released) cross_ = -1;   // not under a finger
  if (locked_ >= 0 && ms_ - lockedAt_ >= paint::POINT_MS) locked_ = -1;
}
void Game::update(uint32_t, uint32_t ms, const Input& in) {
  const uint32_t gap = ms - ms_, dt = gap > MAX_FRAME_MS ? MAX_FRAME_MS : gap;
  ms_ = ms;
  in_ = in;
  gate_.filter(in_, ms_);
  if (in.pressed) pressAt_ = ms_;
  if (in.down) touchAt_ = ms_;
  if (ui::onSign(in_)) { if (page_ == paint::Page::Map) home_ = true; else map(world_); return; }
  hintsOver();
  if (card_ != paint::Card::None) {
    if (in_.tap) { card_ = paint::Card::None; gate_.shown(ms_); }
    return;
  }
  switch (page_) {
    case paint::Page::Map: mapTaps(); break;
    case paint::Page::Build: buildTaps(); break;
    case paint::Page::Run:
      runTaps(dt);
      break;
    case paint::Page::Win: winTaps(); break;
    case paint::Page::Ending: break;   // the sign goes back to the map
  }
}

// ---- the picture
float Game::ease(uint32_t from, uint32_t to) const {   // 0..1 over [from, to) of the phase, slow at both ends
  if (t_ >= to) return 1;
  if (t_ <= from) return 0;
  const float f = (float)(t_ - from) / (to - from);
  return f * f * (3 - 2 * f);
}
float Game::handDeg() const {
  const float to = paint::slotDeg(lit_ < 0 ? 0 : lit_);
  return handFrom_ + (to - handFrom_) * ease(0, handMs());
}
int Game::pointed() const {   // the first loop to change: its slot until it is x4, on the level that teaches it
  if (page_ != paint::Page::Build || card_ != paint::Card::None || level_ != FIRST_COUNT || hasBit(save_.solved, level_)) return -1;
  for (int i = 0; i < prog_.n; i++) if (isLoop(prog_.t[i]) && prog_.t[i] != LOOP4) return seat(gaps_, i);
  return -1;
}
paint::Pose Game::pose() const {
  const Robot& r = run_.robot();
  paint::Pose p = {(float)r.x, (float)r.y, r.dir * 90.0f};
  if (dancing()) p.deg += 720.0f * winMs() / paint::DANCE_MS;
  if (page_ != paint::Page::Run || phase_ == Phase::Back) return p;
  if (phase_ == Phase::Tick) {
    const float f = ease(HAND_MS, TICK_MS - REST_MS);
    const int turn = ((r.dir - was_.dir + 5) & 3) - 1;   // -1, 0 or 1 quarter
    return {was_.x + (r.x - was_.x) * f, was_.y + (r.y - was_.y) * f, (was_.dir + turn * f) * 90};
  }
  if (phase_ == Phase::Bump) {   // into it, back, and a shake of the head
    constexpr uint32_t HIT = HAND_MS + 180, OFF = HIT + 150;
    const float push = t_ < HIT ? ease(HAND_MS, HIT) : 1 - ease(HIT, OFF);
    p.x += DX[r.dir] * push * 0.3f; p.y += DY[r.dir] * push * 0.3f;
    if (t_ > OFF) p.deg += 14 * sinf((t_ - OFF) * 0.045f);
  } else if (phase_ == Phase::Look) {   // to one side, then the other: where is it?
    p.deg += 35 * sinf(t_ * 6.2832f / LOOK_MS);
  } else {   // rolls back the way it came
    const float at = (pathN_ - 1) * (1 - ease(0, ROLL_MS));
    const int i = (int)at, j = i + 1 < pathN_ ? i + 1 : i;
    p.x = path_[i].x + (path_[j].x - path_[i].x) * (at - i); p.y = path_[i].y + (path_[j].y - path_[i].y) * (at - i);
    const int turn = ((board_.start.dir - r.dir + 5) & 3) - 1;
    p.deg += turn * 90 * ease(0, ROLL_MS);
  }
  return p;
}
void Game::render() {
  paint::View v;
  v.page = page_; v.card = card_; v.ms = ms_; v.level = level_; v.save = &save_; v.world = world_;
  v.board = &board_; v.prog = &prog_; v.robot = pose(); v.trail = trail_; v.glow = glow_; v.gaps = gaps_; v.next = next_; v.bumped = bumped_; v.nudge = asking();
  v.mark = mark(); v.fast = fast_;
  v.locked = locked_; v.lockedMs = ms_ - lockedAt_;
  if (locked_ >= 0) v.hand = paint::badgeDeg(toSolve(save_, world_) % WORLD_LEVELS);
  const bool dance = dancing();
  if (page_ == paint::Page::Run || dance) {
    v.hand = handDeg();
    if (dance || t_ >= handMs()) v.lit = lit_;
    if (loop_ >= 0) { v.round = round_; v.rounds = times(prog_.t[loop_]); }
    if (phase_ == Phase::Back) v.band = lit_;
  }
  v.in = &in_;
  v.winMs = winMs();
  v.point = pointed();
  v.cross = cross_;
  canvas::Mover m[paint::MOVERS];
  const int n = paint::movers(v, m);
  frames_.render(m, n, paint::look(v), [&] { paint::draw(v); });
}
const char* Game::screenName() const {
  static const char* const CARDS[] = {"", "windup_card"};
  if (card_ != paint::Card::None) return CARDS[(unsigned)card_];
  static const char* const N[] = {"windup_map", "windup_build", "windup_run", "windup_win", "windup_ending"};
  return N[(unsigned)page_];
}
void Game::debugPrint() {
  char p[SLOTS + 1] = {};
  for (int i = 0; i < prog_.n; i++) p[i] = LETTERS[prog_.t[i]];
  const Robot& r = run_.robot();
  int solved = 0, keys = 0;
  for (int i = 0; i < N_LEVELS; i++) { solved += hasBit(save_.solved, i); keys += hasBit(save_.keys, i); }
  printf("[windup page=%s level=%d world=%d prog=%s tiles=%d slots=%d lit=%d round=%d glow=%d cross=%d trail=%d gaps=%d next=%d robot=%d%d%d runs=%d fast=%d locked=%d solved=%d keys=%d]\n",
         screenName(), level_ + 1, world_ + 1, prog_.n ? p : "-", prog_.n, LEVELS[level_].slots, lit_, page_ == paint::Page::Run ? round_ : 0, glow_, cross_, __builtin_popcountll(trail_), gaps_, next_,
         r.x, r.y, r.dir, runs_, fast_, locked_ + 1, solved, keys);
}
void Game::debugCmd(const char* cmd) {
  int n;
  if (sscanf(cmd, "level %d", &n) == 1 && n >= 1 && n <= N_LEVELS) open(n - 1);
  else if (!strcmp(cmd, "par") && page_ == paint::Page::Build) { prog_ = Program::from(LEVELS[level_].par); changed(); close(); }
}
}  // namespace windup
