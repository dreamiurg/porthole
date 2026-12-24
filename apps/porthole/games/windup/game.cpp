#include "game.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "launcher_icon.h"
#include "telemetry.h"

namespace windup {
namespace {
constexpr uint32_t MAX_FRAME_MS = 100;
float height(float squares) { return squares * (2 - squares); }   // of a jump, this far into it
template <class A, class B> bool twoOff(const A& a, const B& b) { return abs(a.x - b.x) + abs(a.y - b.y) == 2; }   // a jump, not a walk
bool clicked(const Input& in, paint::Spot s) { return ui::clicked(in, s.x, s.y, paint::HIT); }
}  // namespace

const gfx::Sprite& Game::icon() const { return LAUNCHER_ICON; }

void Game::enter(const AppEnter& e) {
  svc_ = e.svc;
  ms_ = e.ms;
  save_ = Save{}; dirty_ = false;
  for (int i = 0; i < e.n; i++)   // only this player's save; a bad one starts from the first level
    if (e.who && e.all[i].id == e.who->id && e.saves[i].len) loadBlob(e.saves[i].data, e.saves[i].len, save_);
  teach_ = e.teach;
  in_ = Input{}; home_ = open_ = chime_ = chiming_ = stepped_ = false;
  prog_ = {}; level_ = 0; close(); fresh();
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
  telemetry::emit(svc_, "windup_level", {telemetry::P("level", (long)level_ + 1), telemetry::P("result", result),
                                         telemetry::P("tiles", (long)prog_.n), telemetry::P("par", (long)par(level_)),
                                         telemetry::P("runs", (long)runs_), telemetry::P("secs", (long)((ms_ - levelAt_) / 1000))});
}
void Game::left() {   // gone from a level tried and not solved
  if (open_ && (runs_ || prog_.n)) report("left");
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
  level_ = level; world_ = level / WORLD_LEVELS;
  board_ = Board(level);
  runs_ = 0; levelAt_ = touchAt_ = ms_; stopAt_ = ms_ - DOUBLE_TAP_MS; open_ = true; tapped_ = -1; missed_ = false; fresh();
  if (save_.last != level) { save_.last = (uint8_t)level; dirty_ = true; }
  card_ = paint::Card::None;
  build();
}
void Game::build() {
  page_ = paint::Page::Build;
  gate_.shown(ms_);   // the tray comes up where STOP was
  cross_ = -1; nudge_ = false;
}
void Game::fresh() {   // the robot at the start, nothing run
  run_ = Run(board_, prog_);
  lit_ = loop_ = -1; round_ = 0; trail_ = hops_ = 0; handFrom_ = paint::slotDeg(0);
  path_[0] = {board_.start.x, board_.start.y}; pathN_ = 1;
  phase(Phase::Rest);
}
void Game::rewind(bool go) {   // back to the start, the way it came; then the program from its first tile, or nothing
  go_ = go;
  if (phase_ == Phase::Roll) return;
  if (phase_ == Phase::Tick) walked();
  const Robot& r = run_.robot();
  if (pathN_ > 1 || r.dir != board_.start.dir) {
    lit_ = loop_ = -1; trail_ = hops_ = 0;
    return phase(Phase::Roll);
  }
  fresh();
  if (go) light();
}

// ---- a run
void Game::wind() {   // all that is left, on from where the robot stands; from the start once it is over
  page_ = paint::Page::Run;
  runs_++;
  one_ = fast_ = false; close(); ticks_ = 0;
  if ((phase_ == Phase::Tick || phase_ == Phase::Back) && !run_.over()) return;   // a STEP under way: on from that
  if (phase_ == Phase::Rest && !over()) light(); else rewind(true);
}
void Game::stepOne() {   // the next command, and stop; never back to the start: one that bumped bumps again, and with none left it asks for a tile
  const bool hurried = phase_ != Phase::Rest;
  stepped_ = true;
  if ((phase_ != Phase::Rest || over()) && ms_ - stepAt_ < STEP_AGAIN_MS) return;
  stepAt_ = ms_;
  while (phase_ != Phase::Rest && page_ == paint::Page::Build) next();
  if (page_ != paint::Page::Build) return;   // that one reached the star
  if (run_.over()) ask();
  if (one_ && hurried && over()) return;       // or missed: to be looked at first
  one_ = true;
  light();
}
void Game::stop() {   // it finishes the square it is on, and STEP goes on from there
  stopAt_ = ms_;
  one_ = true; go_ = false;
  build();
  if (phase_ == Phase::Back || (phase_ == Phase::Tick && step_ == Step::LOOPED)) phase(Phase::Rest);
}
void Game::light() {   // the next tile: what it does is known now, and shown over its turn
  if (run_.tile() >= prog_.n) return phase(Phase::Look);   // no tile left
  was_ = run_.robot();
  if (lit_ >= 0) handFrom_ = paint::slotDeg(slotOf(lit_));
  lit_ = run_.tile();
  if (next_ < slotOf(lit_)) next_ = openAhead();   // the hand has gone past it
  ticks_++;
  rounds();
  step_ = run_.step();
  phase(step_ == Step::BUMPED ? Phase::Bump : Phase::Tick);
}
void Game::rounds() {   // the repeat at work on the lit tile, and which time round
  loop_ = prog_.within(lit_);
  round_ = loop_ < 0 ? 0 : run_.pass(loop_);
}
void Game::back() {   // once more: the hand sweeps back to the first tile repeated
  handFrom_ = paint::slotDeg(slotOf(lit_));
  lit_ = run_.tile();
  phase(Phase::Back);
}
void Game::walked() {   // the square just reached: its edge on the trail, and the way back
  const Robot& r = run_.robot();
  if (r.x == was_.x && r.y == was_.y) return;
  if (twoOff(r, was_)) hops_ |= 1ull << paint::hopBit(was_.x, was_.y, was_.dir);
  else trail_ |= 1ull << paint::trailBit(was_.x, was_.y, was_.dir);
  for (int i = 0; i < pathN_; i++) if (path_[i].x == r.x && path_[i].y == r.y) { pathN_ = i + 1; return; }
  path_[pathN_++] = {r.x, r.y};
}
void Game::ticked() {   // the tile's turn is over
  walked();
  if (step_ == Step::WON) return won();
  if (one_ && step_ == Step::MOVED && !run_.over()) return phase(Phase::Rest);
  if (run_.tile() <= lit_) back();
  else light();
}
void Game::missed() {   // it stays there, to be looked at
  missed_ = true;
  phase(Phase::Rest);
}
uint32_t Game::phaseMs() const {   // how long this one lasts
  switch (phase_) {
    case Phase::Tick: return step_ == Step::LOOPED ? LOOP_TICK_MS : TICK_MS;
    case Phase::Back: return BACK_MS;
    case Phase::Bump: return bumpedMs() + BUMP_MS - BUMPED_MS;
    case Phase::Look: return LOOK_MS;
    case Phase::Roll: return ROLL_MS;
    case Phase::Rest: break;
  }
  return UINT32_MAX;
}
void Game::run(uint32_t dt) {
  t_ += fast_ && page_ == paint::Page::Run ? 2 * dt : dt;
  if (page_ == paint::Page::Run && (phase_ == Phase::Look || (phase_ == Phase::Bump && t_ >= bumpedMs()))) {
    report(phase_ == Phase::Bump ? "bumped" : "short");
    page_ = paint::Page::Build;   // while it still shakes its head: a tap to mend the program must not wait for that
    cross_ = -1; stopAt_ = ms_;   // the tray alone waits, for a finger on its way to STOP
  }
  if (t_ >= phaseMs()) next();
}
void Game::next() {   // the phase is over
  switch (phase_) {
    case Phase::Tick: return ticked();
    case Phase::Back: return light();
    case Phase::Bump:
    case Phase::Look: return missed();
    case Phase::Roll:
      fresh();
      if (go_) light();
      return;
    case Phase::Rest: return;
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
  telemetry::roundFinished(svc_, {name(), level_ + 1, "won", (long)((ms_ - levelAt_) / 1000), (long)prog_.n, telemetry::P("par", (long)par(level_))});
  if (teach_) teach_->done();
  gate_.shownAlone(ms_, paint::NEXT, PRIZE_MS);   // it comes up where STEP is, maybe under a finger still tapping that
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
  if (!isRepeat(prog_.t[k])) return takeOut(i);
  prog_.count(k);
  edited(k, times(prog_.t[k]));
  cross_ = i; crossAt_ = ms_;   // a tap on the count never loses the tile: its cross does
}
bool Game::been(int tile, int goes) const {   // has the run been through it, so that this change is to what the robot did?
  if (tile < lit_) return true;
  const bool on = tile == lit_ && step_ != Step::BUMPED;   // one that bumped is still to do
  if (on && (goes == 1 || (goes == 2 && run_.tile() > lit_))) return true;   // a repeat that is done: any other count is a go more
  for (int i = tile; i < SLOTS; i++)   // a repeat that sent the hand back is behind it too, unless its new count has a go left
    if (run_.pass(i) > (i == tile ? goes + on : 1)) return true;
  return false;
}
void Game::unbumped() {   // the tile that bumped is another now: the hand is back at the one before it, the last that did something
  if (--lit_ < 0) return fresh();
  step_ = Step::MOVED;
  loop_ = -1; round_ = 0;
  if (!isRepeat(prog_.t[lit_])) rounds();
  phase(Phase::Rest);
}
void Game::edited(int tile, int goes) {   // one laid, taken out or counted: the robot stays, unless it has been there
  if (lit_ < 0 || been(tile, goes)) return rewind(false);
  const bool ended = run_.over();
  run_.change(prog_);
  if (tile == lit_ && step_ == Step::BUMPED) return unbumped();
  if (tile == lit_ && prog_.from(tile) >= 0) run_.recount(tile);
  if (phase_ != Phase::Back && !isRepeat(prog_.t[lit_])) rounds();
  if (ended && !run_.over() && (phase_ == Phase::Look || (phase_ == Phase::Tick && step_ == Step::LOOPED))) phase(Phase::Rest);   // it can go on, when asked
}
void Game::takeOut(int i) {
  const int k = tileAt(gaps_, i);
  prog_.remove(k);
  edited(k);
  tapped_ = i; gapAt_ = ms_;
  gaps_ |= 1u << i;
  gaps_ &= (1u << afterLast(gaps_, prog_.n)) - 1;   // none after the last tile
  next_ = openAhead();
}
void Game::drop(uint8_t tile) {   // from the tray, into the next place
  const int to = tileAt(gaps_, next_), slots = LEVELS[level_].slots;
  if (!prog_.insert(to, tile, slots)) return;
  const bool end = !gapAt(gaps_, next_);
  gaps_ &= ~(1u << next_);
  edited(to);
  next_ = end && next_ + 1 < slots ? next_ + 1 : openAhead();
  nudge_ = false; tapped_ = -1;
}
void Game::close() { gaps_ = 0; next_ = prog_.n; }
void Game::ask() { nudge_ = true; nudgeAt_ = ms_; }   // for a tile: the tray lights up
bool Game::asking() const {   // an empty rim: WIND UP was tapped, or the kid is looking for what to do
  return nudge_ || (page_ == paint::Page::Build && !prog_.n && ms_ - touchAt_ > IDLE_HINT_MS && ms_ / 600 % 2);
}
bool Game::trayTaps(bool reset) {   // on what stands where STOP and the mark were
  for (int i = 0; i < paint::TRAY; i++) {
    if (paint::trayShown(level_, i) && clicked(in_, paint::TRAY_AT[i])) return drop(paint::TRAY_TILE[i]), true;
  }
  if (!reset || !ui::clicked(in_, paint::RESET) || ms_ - gapAt_ < DOUBLE_TAP_MS) return false;   // not a cross's second tap
  rewind(false);
  next_ = openAhead();   // all of them are, again
  return true;
}
void Game::buildTaps() {
  if (landing()) return;
  const int cross = cross_;
  const bool reset = canReset();   // before a tap puts away the cross in its place
  if (in_.released) cross_ = -1;   // any other tap puts it away
  for (int i = 0; i < LEVELS[level_].slots; i++) if (clicked(in_, paint::SLOT[i])) return tapSlot(i);
  if (!os::before(pressAt_, stopAt_ + DOUBLE_TAP_MS) && trayTaps(reset)) return;   // else meant for STOP or the fast-forward mark, where an arrow and RESET stand now
  const bool step = ui::clicked(in_, paint::STEP);
  if (!step && !ui::clicked(in_, paint::GO)) {
    if (cross >= 0 && ui::clicked(in_, paint::CROSS[cross].hit)) takeOut(cross);   // last: its box's corners reach under the edges of slots, arrows and buttons
    return;
  }
  if (prog_.n) return step ? stepOne() : wind();
  ask();   // nothing to run
}
void Game::runTaps(uint32_t dt) {
  if (ui::clicked(in_, paint::STOP)) return stop();
  if (mark() && ui::clicked(in_, paint::BOARD)) fast_ = !fast_;   // not before the mark is there to say so: kids poke the robot
  run(dt);
}
void Game::winTaps() {
  if (winMs() < paint::DANCE_MS + PRIZE_MS) return;
  if (gate_.closed && gate_.under.w && winMs() >= PRIZE_LONG_MS) gate_.shown(winAt_);
  if (clicked(in_, paint::AGAIN)) { keep(); return open(level_); }   // the program that solved it is there to better
  if (!ui::clicked(in_, paint::NEXT)) return;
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
    case paint::Page::Build:
      buildTaps();
      if (page_ == paint::Page::Build) run(dt);   // a STEP, or back to the start
      break;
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
  const float to = lit_ < 0 ? handFrom_ : paint::slotDeg(slotOf(lit_));
  return handFrom_ + (to - handFrom_) * ease(0, handMs());
}
void Game::bumping(paint::Pose& p) const {   // into it, back, and a shake of the head
  const Robot& r = run_.robot();
  const uint32_t hit = HAND_MS + 180 + (leaping() ? LEAP_MS / 2 : 0), off = bumpedMs();
  const int nx = r.x + DX[r.dir], ny = r.y + DY[r.dir];
  const bool over = leaping() && nx >= 0 && ny >= 0 && nx < GRID && ny < GRID;   // it gets as far as what is where it would land
  const float push = (t_ < hit ? ease(HAND_MS, hit) : 1 - ease(hit, off)) * (over ? 1.3f : 0.3f);
  p.x += DX[r.dir] * push; p.y += DY[r.dir] * push;
  if (leaping()) p.up = height(push);
  if (t_ > off) p.deg += 14 * sinf((t_ - off) * 0.045f);
}
void Game::rolling(paint::Pose& p) const {   // back the way it came
  const float at = (pathN_ - 1) * (1 - ease(0, ROLL_MS));
  const int i = (int)at, j = i + 1 < pathN_ ? i + 1 : i;
  p.x = path_[i].x + (path_[j].x - path_[i].x) * (at - i); p.y = path_[i].y + (path_[j].y - path_[i].y) * (at - i);
  if (twoOff(path_[i], path_[j])) p.up = height(2 * (at - i));   // back over it too
  const int turn = ((board_.start.dir - run_.robot().dir + 5) & 3) - 1;
  p.deg += turn * 90 * ease(0, ROLL_MS);
}
paint::Pose Game::pose() const {
  const Robot& r = run_.robot();
  paint::Pose p = {(float)r.x, (float)r.y, r.dir * 90.0f};
  if (dancing()) p.deg += 720.0f * winMs() / paint::DANCE_MS;
  if (page_ == paint::Page::Win || phase_ == Phase::Rest || phase_ == Phase::Back) return p;
  if (phase_ == Phase::Tick) {
    const float f = ease(HAND_MS, TICK_MS - REST_MS);
    const int turn = ((r.dir - was_.dir + 5) & 3) - 1;   // -1, 0 or 1 quarter
    return {was_.x + (r.x - was_.x) * f, was_.y + (r.y - was_.y) * f, (was_.dir + turn * f) * 90, leaping() ? height(2 * f) : 0};
  }
  if (phase_ == Phase::Bump) bumping(p);
  else if (phase_ == Phase::Look) p.deg += 35 * sinf(t_ * 6.2832f / LOOK_MS);   // to one side, then the other: where is it?
  else rolling(p);
  return p;
}
void Game::playing(paint::View& v) const {   // the hand, the tile it is on, the repeat at work
  if (lit_ >= 0) v.hand = handDeg();
  if (page_ != paint::Page::Win && phase_ == Phase::Rest) v.glow = slotOf(lit_);
  else if (t_ >= handMs()) v.lit = slotOf(lit_);
  if (loop_ >= 0 && cross_ < 0) { v.round = round_; v.loop = loop_; }
  if (phase_ == Phase::Back) v.band = loop_;
}
void Game::render() {
  paint::View v;
  v.page = page_; v.card = card_; v.ms = ms_; v.level = level_; v.save = &save_; v.world = world_;
  v.board = &board_; v.prog = &prog_; v.robot = pose(); v.trail = trail_; v.hops = hops_; v.gaps = gaps_; v.next = next_; v.bumped = over() && step_ == Step::BUMPED; v.nudge = asking();
  v.mark = mark(); v.fast = fast_; v.reset = canReset();
  v.askStep = page_ == paint::Page::Build && prog_.n && phase_ == Phase::Rest && !over() && missed_ && !stepped_ && ms_ / 500 % 2;
  v.locked = locked_; v.lockedMs = ms_ - lockedAt_;
  if (locked_ >= 0) v.hand = paint::badgeDeg(toSolve(save_, world_) % WORLD_LEVELS);
  const bool dance = dancing();
  v.moving = dance || phase_ != Phase::Rest;
  if (page_ == paint::Page::Run || page_ == paint::Page::Build || dance) playing(v);
  v.in = &in_;
  v.winMs = winMs();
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
         screenName(), level_ + 1, world_ + 1, prog_.n ? p : "-", prog_.n, LEVELS[level_].slots, lit_, round_, over() ? slotOf(lit_) : -1, cross_, __builtin_popcountll(trail_) + __builtin_popcountll(hops_), gaps_, next_,
         r.x, r.y, r.dir, runs_, fast_, locked_ + 1, solved, keys);
}
void Game::debugCmd(const char* cmd) {
  int n;
  if (sscanf(cmd, "level %d", &n) == 1 && n >= 1 && n <= N_LEVELS) open(n - 1);
  else if (!strcmp(cmd, "par") && page_ == paint::Page::Build) { prog_ = Program::from(LEVELS[level_].par); close(); fresh(); }
}
}  // namespace windup
