// Windup's self-check: every level proven (its par program wins and fits its slots, and no program is shorter; no world 2 level can be done without a repeat in the slots it opens, nor levels 17 to 23 without a jump at all), the
// program's edits, the repeats, the jump, the save, and the game played through its own taps: every level won, a miss that
// leaves the robot where it stopped, STEP, progress after a restart, what a partial repaint leaves on the glass.
// Run: make test
#include "host/check.h"
#include <stdio.h>
#include <string.h>
#include <deque>
#include <set>
#include <string>
#include "games/windup/game.h"
#include "gfx565.h"

using namespace windup;
static int checks = 0;

static Step play(const Board& b, const Program& p, int* lit = nullptr) {   // a whole run: how it ended
  Run r(b, p);
  for (int i = 0; i < 100000; i++) {
    const Step s = r.step();
    if (lit && s != Step::DONE) (*lit)++;
    if (s == Step::WON || s == Step::BUMPED || s == Step::DONE) return s;
  }
  CHECK(!"a run that never ends");
  return Step::DONE;
}
constexpr int NEVER = 999;
static int shortest(const Board& b) {   // the fewest tiles with no repeat and no jump, by breadth
  std::deque<std::pair<Robot, int>> q = {{b.start, 0}};
  std::set<int> seen;
  while (!q.empty()) {
    const auto [r, n] = q.front(); q.pop_front();
    for (const uint8_t t : {FORWARD, LEFT, RIGHT}) {
      Board from = b; from.start = r;
      Program one; one.add(t, 1);
      Run run(from, one);
      const Step s = run.step();
      if (s == Step::WON) return n + 1;
      const Robot& to = run.robot();
      if (s == Step::MOVED && seen.insert(to.y * 100 + to.x * 10 + to.dir).second) q.push_back({to, n + 1});
    }
  }
  return NEVER;   // no program at all: a repeat only does more of the same
}
static int everyProgram(int level) {   // all its tray can fill its slots with: in world 2 none wins with no repeat, nor from FIRST_ALL on with no "all again"
  const Board b(level);
  uint8_t tray[TILES];
  int kinds = 0;
  for (uint8_t t = 0; t < TILES; t++) if (taught(level, t)) tray[kinds++] = t;
  int wins = 0, fewest = 0, plain = 0;
  for (int n = 1; n <= (level < FIRST_JUMP ? LEVELS[level].slots : par(level)); n++) {
    long codes = 1;
    for (int i = 0; i < n; i++) codes *= kinds;
    for (long code = 0; code < codes; code++) {
      Program p; p.n = n;
      bool repeat = false, all = false, jump = false;
      long c = code;
      for (int i = 0; i < n; i++, c /= kinds) { p.t[i] = tray[c % kinds]; repeat |= isRepeat(p.t[i]); all |= isAll(p.t[i]); jump |= p.t[i] == JUMP; }
      if (play(b, p) != Step::WON) continue;
      if (level < FIRST_JUMP) CHECK(level < FIRST_ALL ? repeat : all);
      else plain += jump ? 0 : 1;
      if (!wins++) fewest = n;
    }
  }
  printf("level %2d: %d programs win, the shortest %d tiles, %d of them with no jump\n", level + 1, wins, fewest, plain);
  return fewest;
}
static void levels() {
  for (int i = 0; i < N_LEVELS; i++) {
    const Board b(i);
    const Program p = Program::from(LEVELS[i].par);
    const int par = windup::par(i), plain = shortest(b);
    printf("level %2d: %d slots, par %d, %d with no repeat or jump\n", i + 1, LEVELS[i].slots, par, plain);
    CHECK(p.n == par && par <= LEVELS[i].slots && LEVELS[i].slots <= SLOTS);
    CHECK(play(b, p) == Step::WON);
    CHECK(!b.block(b.start.x, b.start.y) && !b.block(b.starX, b.starY));
    if (i < WORLD_LEVELS) { CHECK(par == plain); continue; }
    CHECK(plain > LEVELS[i].slots);
    if (i >= FIRST_JUMP && i != 23) CHECK(plain == NEVER);   // all but 24: only a jump gets there
    CHECK(everyProgram(i) == par);
  }
}

static void edits() {
  Program p;
  CHECK(p.add(FORWARD, 3) && p.add(LEFT, 3) && p.add(AGAIN2, 3) && !p.add(RIGHT, 3) && p.n == 3);   // full at the open slots
  for (const uint8_t t : {AGAIN3, AGAIN4, AGAIN2, AGAIN3}) { p.count(2); CHECK(p.t[2] == t && p.n == 3); }   // round and round
  Program all = Program::from("FX");
  for (const uint8_t t : {ALL3, ALL4, ALL2}) { all.count(1); CHECK(all.t[1] == t); }
  p.remove(0); CHECK(p.n == 2 && p.t[0] == LEFT && p.t[1] == AGAIN3);   // the rest slide back
  p.remove(5); p.remove(-1); CHECK(p.n == 2);
}
static void inserts() {
  Program p = Program::from("FLR");
  CHECK(p.insert(1, FORWARD, 4) && p.t[0] == FORWARD && p.t[1] == FORWARD && p.t[2] == LEFT && p.t[3] == RIGHT);
  CHECK(!p.insert(0, FORWARD, 4) && p.n == 4);
}
static void covers() {   // what each repeat repeats, and the one at work on a tile
  Program p = Program::from("F2RFLX");
  CHECK(p.from(1) == 0 && p.from(5) == 0 && p.within(0) == 1 && p.within(1) == 1 && p.within(2) == 5 && p.within(5) == 5);
  p = Program::from("2XF3L");   // nothing before the first two: they do nothing
  CHECK(p.from(0) == -1 && p.from(1) == -1 && p.from(3) == 2 && p.within(0) == -1 && p.within(2) == 3 && p.within(4) == -1);
  p = Program::from("FR22");    // again after an again: the same tile, more times
  CHECK(p.from(2) == 1 && p.from(3) == 1);
}
static std::string moves(const char* program) {   // the plain tiles a program comes to, as they are done
  const Program p = Program::from(program);
  Run r(Board(1), p);   // straight up the middle, four squares
  std::string s;
  for (int i = 0; i < 1000; i++) {
    const int at = r.tile();
    const Step did = r.step();
    if (did == Step::DONE) return s;
    CHECK(did != Step::BUMPED);
    if (did != Step::LOOPED) s += LETTERS[p.t[at]];
    if (did == Step::WON) return s;
  }
  CHECK(!"a program that never ends");
  return s;
}static void repeats() {
  CHECK(moves("F4") == "FFFF" && moves("FR2L") == "FRRL" && moves("FRXL") == "FRFRL" && moves("F2RX") == "FFRFFR");
  CHECK(moves("L22") == "LLLL" && moves("LRXY") == "LRLRLRLRLRLR" && moves("LRX2") == "LRLRLRLR");
  CHECK(moves("2LX") == "LL" && moves("X4L") == "L" && moves("234XYZ234").empty());   // nothing before it: nothing to do
  const Board b(1);
  Run r(b, Program::from("L3"));
  CHECK(r.pass(1) == 1);
  r.step(); r.step(); CHECK(r.tile() == 0 && r.pass(1) == 2 && !r.over());   // back to the tile, the second time round
  r.step(); r.step(); CHECK(r.pass(1) == 3);
  r.step(); CHECK(r.tile() == 1 && r.over());   // the repeat still to light, nothing left to move
  r.step(); CHECK(r.step() == Step::DONE);
  Run wall(b, Program::from("RFFF"));
  wall.step(); wall.step(); wall.step();
  CHECK(wall.step() == Step::BUMPED && wall.robot().x == 4 && wall.tile() == 3);   // stays put, its tile lit
}
static void jumps() {   // two squares in one command, over a block or none; onto a block or off the board is a bump
  CHECK(moves("J2") == "JJ" && moves("JLRX").substr(0, 4) == "JLRJ");
  const Board b(16);   // 17: a fence across the middle
  Run r(b, Program::from("JFJJ"));
  CHECK(r.step() == Step::BUMPED && r.robot().y == 4 && r.tile() == 0);   // onto the fence
  Run far(b, Program::from("FJRJJ"));
  CHECK(far.step() == Step::MOVED && far.step() == Step::MOVED && far.robot().y == 1 && far.tile() == 2);
  far.step();
  CHECK(far.step() == Step::MOVED && far.robot().x == 4 && far.step() == Step::BUMPED && far.robot().x == 4);   // over the edge
  Run edge(b, Program::from("RFJ"));
  edge.step(); edge.step();
  CHECK(edge.step() == Step::BUMPED && edge.robot().x == 3);   // floor between, nothing to land on
  Board over = b; over.starY = 2; over.blocks = 0;
  CHECK(play(over, Program::from("FJ")) == Step::DONE);   // over the star is not on it
}
static void olderSave() {   // sixteen solved before there were more
  Save older{};
  for (int i = 0; i < 16; i++) setBit(older.solved, i);
  CHECK(levelOpen(older, 16) && !levelOpen(older, 17) && toSolve(older, 2) == 16 && !finished(older));
}
static void saves() {
  Save s{};
  CHECK(levelOpen(s, 0) && !levelOpen(s, 1) && !worldOpen(s, 1) && !levelOpen(s, 8));
  for (int i = 0; i < 5; i++) setBit(s.solved, i);
  CHECK(levelOpen(s, 5) && !levelOpen(s, 6) && !levelOpen(s, 8));
  setBit(s.solved, 5);
  CHECK(worldOpen(s, 1) && levelOpen(s, 8) && !levelOpen(s, 9));   // six of eight open the next world
  CHECK(!worldOpen(s, 2) && !levelOpen(s, 16));
  s.last = 8; seal(s);
  Save back{};
  CHECK(loadBlob(&s, sizeof s, back) && back.last == 8 && solvedIn(back, 0) == 6);
  CHECK(!loadBlob(&s, sizeof s - 1, back));
  s.last = 40; seal(s);
  CHECK(loadBlob(&s, sizeof s, back) && back.last == 0);   // a level this build does not have
}

// ---- the game, through its taps
struct Taught final : Teach { bool is = true; bool due() const override { return is; } void done() override { is = false; } };
struct Kid {
  Game g;
  Taught teach;
  Save kept{};
  bool have = false;
  uint32_t ms = 1000;
  InputTracker finger;
  int chimes = 0;
  bool on = false;
  uint16_t part[gfx565::W * gfx565::H], other[gfx565::W * gfx565::H];
  void enter() {
    Profile p{1, "Pim", 0, 7, 0};
    SaveSlot s{have ? &kept : nullptr, have ? sizeof kept : 0};
    AppEnter e{&p, &p, &s, 1, 1790000000u, ms, false, nullptr};
    e.teach = &teach;
    g.enter(e);
    wait(600);
  }
  void frame(Input in = Input{}) {
    g.update(1790000000u, ms, in);
    gfx565::target(ms / 40 % 2 ? part : other);
    g.render();
    for (uint32_t t = ms; t < ms + 40; t++) { const bool now = g.soundOn(t); chimes += now && !on; on = now; }
    const void* d; size_t n;
    if (g.takeSave(&d, &n, true)) { CHECK(n == sizeof kept); memcpy(&kept, d, n); have = true; }
    ms += 40;
  }
  void wait(uint32_t t) { for (uint32_t i = 0; i < t; i += 40) frame(); }
  void tap(int x, int y, uint32_t held = 40) {
    for (uint32_t t = 0; t < held; t += 40) frame(finger.step(true, x, y, ms));
    frame(finger.step(false, x, y, ms));
  }
  void tap(paint::Spot s) { tap(s.x, s.y); }
  void tap(const ui::Box& b, uint32_t held = 40) { tap(b.x + b.w / 2, b.y + b.h / 2, held); }
  bool at(const char* s) const { return !strcmp(g.screenName(), s); }
  bool until(const char* s, uint32_t most = 60000) { for (uint32_t t = 0; t < most && !at(s); t += 40) frame(); return at(s); }
  void go(int level) {   // by way of the map, a level of the world open
    tap(ui::SIGN_CX, ui::SIGN_CY); wait(600); tap(paint::BADGE[level % WORLD_LEVELS]); wait(600);
    CHECK(at("windup_build"));
  }
  void lay(const char* tiles, int n = 0) {   // each from the tray, the first into slot n, a repeat tapped up to its count
    for (const char* c = tiles; *c; c++, n++) {
      const uint8_t t = Program::from(std::string(1, *c).c_str()).t[0];
      const uint8_t first = isAll(t) ? (uint8_t)ALL2 : isRepeat(t) ? (uint8_t)AGAIN2 : t;
      for (int i = 0; i < paint::TRAY; i++) if (paint::TRAY_TILE[i] == first) tap(paint::TRAY_AT[i]);
      for (int k = first; k < t; k++) tap(paint::SLOT[n]);
    }
  }
  void openAt(int level) {   // the ones before it solved
    teach.is = false; have = true;
    for (int i = 0; i < level; i++) setBit(kept.solved, i);
    kept.last = (uint8_t)level; seal(kept);
    enter(); tap(paint::BADGE[level % WORLD_LEVELS]); wait(600);
  }
  bool stands(int x, int y, int lit) const { return g.robot().x == x && g.robot().y == y && g.lit() == lit; }
  void step() { tap(paint::STEP); whole(); wait(700); whole(); wait(900); whole(); }
  void whole() {   // the frame a partial repaint left is the frame drawn whole
    static uint16_t shot[gfx565::W * gfx565::H];
    frame();
    memcpy(shot, gfx565::fb, sizeof shot);
    canvas::overdrawn()++;
    gfx565::target(gfx565::fb);
    g.render();
    CHECK(!memcmp(shot, gfx565::fb, sizeof shot));
  }
};
static std::string prog(const Kid& k) {
  std::string s;
  for (int i = 0; i < k.g.program().n; i++) s += LETTERS[k.g.program().t[i]];
  return s;
}
static void firstVisit(Kid& k) {
  k.enter();
  CHECK(k.at("windup_card"));   // a first visit: no map, the how-to card over level 1
  k.tap(80, 134); k.wait(600);
  CHECK(k.at("windup_build"));
  k.tap(paint::GO); k.whole(); CHECK(k.at("windup_build"));   // nothing to run: the tray asks
  k.wait(1200); k.whole();
  // ends away from the star: the robot stays there, the program too; then one tile swapped where it is
  k.lay("RFF"); k.tap(paint::GO); k.wait(120); k.tap(paint::GO);   // a double tap does not stop it
  CHECK(k.at("windup_run"));
  k.wait(1000); k.whole();
  CHECK(k.until("windup_build")); k.wait(600); k.whole(); CHECK(k.stands(4, 3, 2));
  k.tap(paint::SLOT[0]); k.whole(); k.wait(600); CHECK(k.stands(2, 3, -1));   // a change puts it back
  k.lay("R"); k.tap(paint::SLOT[0]); k.tap(paint::SLOT[0]); k.whole();   // R out, its place kept open through a double tap
  CHECK(prog(k) == "FF");
  k.lay("L"); CHECK(prog(k) == "LFF");
  k.tap(paint::SLOT[1]); k.wait(700); k.tap(paint::SLOT[1]); k.lay("R"); CHECK(prog(k) == "LRF");   // its place tapped again: still there
  k.tap(paint::SLOT[0]); k.tap(paint::GO); k.wait(200); k.tap(paint::STOP); CHECK(k.at("windup_build")); k.wait(600);
  k.lay("F"); CHECK(prog(k) == "RFF");   // closed by the run
  for (const int i : {1, 2}) k.tap(paint::SLOT[i]);
  CHECK(prog(k) == "R");
  k.tap(paint::SLOT[0]); CHECK(prog(k).empty());
  k.wait(7000); k.whole();   // nobody there: the tray asks
  CHECK(k.teach.is && !hasBit(k.kept.solved, 0));
}
static void swaps(Kid& k) {   // two places open, the second by a double tap: that tile only, and no other moves
  k.lay("FLRF"); k.tap(paint::SLOT[0]); k.tap(paint::SLOT[2]); k.tap(paint::SLOT[2]);
  CHECK(prog(k) == "LF"); k.whole();
  k.lay("R"); CHECK(prog(k) == "RLF"); k.lay("F"); CHECK(prog(k) == "RLFF");   // both places filled, the first first
  k.lay("L"); CHECK(prog(k) == "RLFFL");
  for (const int s : {1, 3, 4}) k.tap(paint::SLOT[s]);
  k.lay("R"); k.lay("R"); CHECK(prog(k) == "RRFR");   // no place kept after the last tile
  k.tap(paint::SLOT[1]); k.tap(paint::SLOT[2]); k.wait(700);   // R _ _ R: the kid says which place is next
  k.tap(paint::SLOT[2]); k.lay("F"); CHECK(prog(k) == "RFR");
  k.tap(paint::SLOT[5]); k.lay("FL"); CHECK(prog(k) == "RFRFL"); k.whole();   // or the end, and it stays there
  k.lay("L"); CHECK(prog(k) == "RLFRFL");
  for (const int s : {5, 3, 1, 2, 4, 0}) k.tap(paint::SLOT[s]);
  CHECK(prog(k).empty());
  k.wait(700); k.tap(paint::SLOT[5]);
}
static void everyLevel(Kid& k) {
  for (int i = 0; i < N_LEVELS; i++) {
    CHECK(k.at("windup_build"));
    if (i == 3) swaps(k);
    if (i == 5) { k.lay("FFFF"); k.tap(paint::GO); CHECK(k.until("windup_build")); k.wait(600); for (int n = 4; n--;) k.tap(paint::SLOT[n]); }   // into the block
    CHECK(prog(k).empty());   // nothing laid for the kid
    k.whole();
    for (int t = 0; t < paint::TRAY; t++) if (!paint::trayShown(i, t)) k.tap(paint::TRAY_AT[t]);   // no tile there yet
    CHECK(prog(k).empty());
    k.lay(LEVELS[i].par);
    CHECK(prog(k) == LEVELS[i].par);
    k.tap(paint::GO); k.wait(200);
    if (i % 2) k.tap(paint::BOARD);   // no mark yet on a first run: nothing
    while (k.at("windup_run")) k.whole();
    CHECK(k.until("windup_win"));
    k.wait(400); k.whole(); k.wait(1500); k.whole();
    CHECK(hasBit(k.kept.solved, i) && hasBit(k.kept.keys, i) && k.chimes == 3 * (i + 1));
    k.tap(paint::NEXT); k.wait(600);
  }
}
static void game() {
  static Kid k;
  firstVisit(k);
  everyLevel(k);
  CHECK(k.at("windup_ending") && !k.teach.is);   // after the last level
  k.whole(); k.wait(400); k.whole();
  k.tap(ui::SIGN_CX, ui::SIGN_CY); k.wait(600);
  CHECK(k.at("windup_map") && !k.g.wantsHome());
  k.whole();
  k.tap(paint::NEXT_WORLD); k.wait(600); CHECK(k.at("windup_ending"));   // and again from the map
  k.g.leave();
  k.enter();   // a restart: the map, all solved
  CHECK(k.at("windup_map") && solvedIn(k.kept, 0) == 8 && solvedIn(k.kept, 1) == 8 && solvedIn(k.kept, 2) == 8);
  for (int i = 1; i < N_WORLDS; i++) { k.tap(paint::PREV); k.wait(600); }
  k.tap(paint::BADGE[0]); k.wait(600);
  CHECK(k.at("windup_build"));
  k.lay("LRF"); k.tap(paint::GO); k.wait(3000);   // more tiles than par, away from the star: the key is kept
  CHECK(hasBit(k.kept.keys, 0));
  k.tap(ui::SIGN_CX, ui::SIGN_CY); k.wait(600);
  CHECK(k.at("windup_map") && !k.g.wantsHome());
  k.tap(ui::SIGN_CX, ui::SIGN_CY);
  CHECK(k.g.wantsHome());
}
static void keyless() {   // solved with a tile to spare: the star, no key
  static Kid k;
  k.enter(); k.tap(80, 134); k.wait(600);
  k.lay("FFF"); k.tap(paint::GO);
  CHECK(k.until("windup_win"));
  k.wait(2000);
  CHECK(hasBit(k.kept.solved, 0) && !hasBit(k.kept.keys, 0));
  k.tap(paint::AGAIN); k.wait(600);
  CHECK(k.at("windup_build"));   // the program is still there: one tile out earns the key
  k.tap(paint::SLOT[2]); k.tap(paint::GO);
  CHECK(k.until("windup_win"));
  k.wait(80);
  CHECK(hasBit(k.kept.keys, 0));
}

static void lockedLevel() {   // a tap on it plays nothing: it wiggles and the hand points; what is drawn goes away again
  static Kid k;
  k.teach.is = false; k.have = true;
  setBit(k.kept.solved, 0); seal(k.kept);
  CHECK(toSolve(k.kept, 0) == 1 && toSolve(k.kept, 1) == 8 && !finished(k.kept));
  k.enter(); k.whole();
  static uint16_t calm[gfx565::W * gfx565::H];
  while (k.ms / 120 % 6) k.frame();   // the breathing badge at the same size, before and after
  k.frame(); memcpy(calm, gfx565::fb, sizeof calm);
  k.tap(paint::BADGE[4]);
  for (int i = 0; i < 20; i++) k.whole();
  CHECK(k.at("windup_map") && memcmp(calm, gfx565::fb, sizeof calm));
  k.wait(paint::POINT_MS);
  while (k.ms / 120 % 6) k.frame();
  k.frame(); CHECK(!memcmp(calm, gfx565::fb, sizeof calm));
  k.tap(paint::NEXT_WORLD); k.wait(600); CHECK(k.at("windup_map"));   // nothing there yet
  k.tap(paint::BADGE[1]); k.wait(600); k.frame(); memcpy(calm, gfx565::fb, sizeof calm);
  k.tap(ui::SIGN_CX, ui::SIGN_CY); k.wait(600);
  k.tap(paint::BADGE[4]); k.wait(80); k.tap(paint::BADGE[1]); k.wait(600);   // straight to the level pointed at: no hand left there
  CHECK(k.at("windup_build")); k.frame(); CHECK(!memcmp(calm, gfx565::fb, sizeof calm));
}
static void drafts() {   // a level left half built is as it was, its open places too, until the game closes
  static Kid k;
  k.teach.is = false; k.have = true;
  for (int i = 0; i < 4; i++) setBit(k.kept.solved, i);
  seal(k.kept);
  k.enter(); k.tap(paint::BADGE[4]); k.wait(600);
  k.lay("FRFF"); k.tap(paint::SLOT[1]);
  k.go(3); CHECK(prog(k).empty());
  k.lay("FFRFF"); k.tap(paint::GO); CHECK(k.until("windup_win")); k.wait(2000);
  k.tap(paint::NEXT); k.wait(600);   // to the level left
  CHECK(prog(k) == "FFF"); k.whole();
  k.lay("L"); CHECK(prog(k) == "FLFF");   // into the place left open
  k.go(3); CHECK(prog(k).empty());   // solved: a fresh rim
  k.lay("FFRFF"); k.tap(paint::GO); CHECK(k.until("windup_win")); k.wait(2000);
  k.go(3); CHECK(prog(k).empty());   // the same level at once: fresh too
  k.g.leave(); k.enter(); k.tap(paint::BADGE[4]); k.wait(600);
  CHECK(prog(k).empty());
}
static void crosses() {   // a repeat's count goes round and never takes it out; its cross does, for a while after a tap on it
  static Kid k;
  constexpr int SEVEN = 21;   // a level with seven slots and both repeats
  k.openAt(SEVEN);
  CHECK(LEVELS[SEVEN].slots == paint::REPEAT_SLOTS);
  k.lay("2X2X2X2"); k.lay("X"); CHECK(prog(k) == "2X2X2X2"); k.whole();
  for (int i = 0; i < paint::REPEAT_SLOTS; i++) {
    const ui::Box& b = paint::CROSS[i].hit;
    std::string want = "2X2X2X2";
    for (const char c : std::string(i % 2 ? "YZXYZ" : "34234")) { k.tap(paint::SLOT[i]); want[i] = c; CHECK(prog(k) == want); k.whole(); }
    k.wait(CROSS_MS + 80); k.whole(); k.tap(b); CHECK(prog(k) == want);   // gone by itself: nothing there to tap
    k.tap(paint::SLOT[i]); k.tap(80, 58); k.tap(b); CHECK((int)prog(k).size() == 7);   // any other tap puts it away
    k.tap(paint::SLOT[i]); k.tap(b); CHECK((int)prog(k).size() == 6); k.whole();
    k.tap(b); CHECK((int)prog(k).size() == 6);   // a double tap takes one
    k.wait(700); k.lay(i % 2 ? "X" : "2"); CHECK(prog(k) == "2X2X2X2");   // back in its own place
  }
  k.tap(paint::SLOT[1]); k.tap(126, 70); CHECK(prog(k) == "2Y2X2X2");   // the tray tile's edge, over the cross's corner: the tray's
  k.tap(paint::SLOT[0]); k.tap(paint::SLOT[5]); k.tap(paint::CROSS[0].hit); CHECK((int)prog(k).size() == 7);   // one cross at a time
  k.wait(700); k.tap(paint::SLOT[5]); k.tap(47, 112); CHECK((int)prog(k).size() == 7 && k.at("windup_run"));   // WIND UP's edge, over a cross's: WIND UP's
}
static void trails() {   // the walk of a run that did not win stays till the program changes or runs again
  static Kid k;
  k.teach.is = false;
  k.enter(); k.tap(paint::BADGE[0]); k.wait(600);
  static uint16_t clean[gfx565::W * gfx565::H];
  auto shot = [&] { k.frame(); k.whole(); return !memcmp(clean, gfx565::fb, sizeof clean); };
  auto run = [&] { k.tap(paint::GO); CHECK(k.until("windup_build")); k.wait(600); };
  k.lay("RF"); k.frame(); memcpy(clean, gfx565::fb, sizeof clean);
  run(); k.tap(paint::SLOT[1]); k.wait(700); k.lay("F"); CHECK(shot());   // the same program laid again: no trail, no ring, the robot at the start
  run(); CHECK(!shot());
  k.go(0); CHECK(shot());   // away and back
  k.tap(paint::GO); k.wait(2 * TICK_MS); k.tap(paint::STOP); k.wait(600); CHECK(!shot());   // stopped by hand: its walk so far
}
static void sweeps() {   // once more: the hand goes back to the first tile repeated a little each frame
  static Kid k;
  k.openAt(FIRST_AGAIN);
  k.lay("F4"); k.tap(paint::GO);
  const uint32_t from = k.ms;
  while (k.at("windup_run")) k.whole();
  CHECK(k.at("windup_win") && k.ms - from + 100 >= 4 * TICK_MS + 3 * (LOOP_TICK_MS + BACK_MS));
}
static void steps() {   // STEP: one command and stop, again the next; never back to the start
  static Kid k;
  k.teach.is = false; k.have = true;
  for (int i = 0; i < N_LEVELS; i++) if (i != 3) setBit(k.kept.solved, i);
  k.kept.last = 3; seal(k.kept);
  k.enter(); k.tap(paint::BADGE[3]); k.wait(600);
  k.tap(paint::STEP); CHECK(k.at("windup_build")); k.wait(1200);   // nothing to run: the tray asks, as for WIND UP
  k.lay("FFLF");   // the turn is the wrong way: into the wall
  k.step(); CHECK(k.at("windup_build") && k.stands(0, 3, 0));
  k.wait(3000); CHECK(k.stands(0, 3, 0));   // and waits
  k.tap(paint::STEP); k.tap(paint::STEP); k.wait(1200); CHECK(k.stands(0, 2, 1));   // a double tap is one step
  k.step(); CHECK(k.stands(0, 2, 2) && k.g.robot().dir == 3);
  k.step(); CHECK(k.stands(0, 2, 3)); k.wait(2000); k.whole(); CHECK(k.stands(0, 2, 3));   // bumped, and stays there
  k.step(); k.wait(1000); CHECK(k.stands(0, 2, 3));   // the same tile again: the same bump, never back to the start
  k.tap(paint::RESET); k.wait(700); k.step(); CHECK(k.stands(0, 3, 0));
  k.tap(paint::STEP); k.wait(700); k.tap(paint::STEP); k.wait(1200); CHECK(k.stands(0, 2, 2));   // not waited for: both are done
  k.tap(paint::STEP); k.wait(700); k.tap(paint::STEP); k.wait(1200); CHECK(k.stands(0, 2, 3));   // but never past a miss
  k.tap(paint::GO); CHECK(k.at("windup_run")); k.wait(ROLL_MS + 400); CHECK(k.g.lit() == 0);   // WIND UP is always the whole program
  CHECK(k.until("windup_build") && k.stands(0, 2, 3));
  k.wait(600); k.tap(paint::GO); CHECK(k.at("windup_run") && k.until("windup_build") && k.stands(0, 2, 3)); k.wait(600);   // after a miss too
  k.tap(paint::SLOT[2]); k.wait(700); CHECK(k.stands(0, 4, -1)); k.whole();   // a change: at the start, nothing lit
  k.lay("R"); k.step(); CHECK(k.stands(0, 3, 0));
  k.lay("F"); k.wait(700); CHECK(prog(k) == "FFRFF" && k.stands(0, 3, 0));   // laid ahead of the hand: it stays
  k.tap(paint::RESET); k.whole(); k.wait(700); CHECK(prog(k) == "FFRFF" && k.stands(0, 4, -1)); k.whole();
  k.tap(paint::GO); k.wait(TICK_MS + 300); k.tap(paint::STOP); k.wait(1200); k.whole();   // stopped on the second: it finishes its square
  CHECK(k.at("windup_build") && k.stands(0, 2, 1));
  k.step(); CHECK(k.stands(0, 2, 2)); k.step();   // and goes on from there
  k.tap(paint::STEP); k.wait(200); k.tap(paint::SLOT[0]); k.wait(1200);   // to the star, which a tap on the way does not lose
  CHECK(k.at("windup_win") && hasBit(k.kept.keys, 3));
}
static void staysPut() {   // an edit ahead of the hand leaves the robot, one at it or behind sends it back
  static Kid k;
  k.openAt(7);
  k.tap(paint::RESET); CHECK(k.stands(0, 4, -1));   // not there yet
  k.lay("FRFL");
  auto four = [&] { for (int i = 0; i < 4; i++) k.step(); CHECK(k.stands(1, 3, 3)); };
  four(); k.wait(1000);   // it has looked round
  k.lay("F"); k.whole(); CHECK(k.stands(1, 3, 3)); k.wait(1000); CHECK(k.stands(1, 3, 3));
  k.step(); CHECK(k.stands(1, 2, 4));   // tile five, on from there
  k.lay("F"); CHECK(k.stands(1, 2, 4));   // laid while it still looks round
  k.tap(paint::SLOT[5]); k.wait(700); CHECK(prog(k) == "FRFLF" && k.stands(1, 2, 4));   // and out again
  k.lay("F"); k.tap(paint::SLOT[1]); k.wait(700); k.whole(); CHECK(k.stands(0, 4, -1));   // tile two: back
  k.lay("R"); four(); k.lay("F"); CHECK(k.stands(1, 3, 3));
  k.tap(paint::SLOT[3]); k.wait(700); CHECK(k.stands(0, 4, -1));   // the hand's own tile
  k.lay("L"); four();
  k.tap(paint::RESET); k.wait(100); k.whole(); k.wait(700); k.whole(); CHECK(prog(k) == "FRFLFFF" && k.stands(0, 4, -1));
  k.tap(paint::GO); k.wait(3 * TICK_MS + 300); k.tap(paint::STOP); k.wait(1200); CHECK(k.stands(1, 3, 3));
  k.tap(paint::GO); k.wait(300); CHECK(k.at("windup_run") && k.stands(1, 2, 4));   // WIND UP: on from where it stands
  CHECK(k.until("windup_build")); k.wait(1200); CHECK(k.stands(1, 0, 6));
  k.lay("LF"); k.tap(paint::GO); CHECK(k.until("windup_win") && hasBit(k.kept.keys, 7));   // the last tile laid at the end of a run: on to the star
}
static void bumpMends() {   // the tile that bumped has done nothing yet: changed, the robot stays, and STEP does the new one from there
  static Kid k;
  k.openAt(3);
  k.lay("FFLFF"); for (int i = 0; i < 4; i++) k.step();
  k.wait(1000); CHECK(k.stands(0, 2, 3));
  k.tap(paint::SLOT[3]); k.wait(700); k.whole(); CHECK(prog(k) == "FFLF" && k.stands(0, 2, 2) && k.g.robot().dir == 3);
  k.lay("R"); CHECK(prog(k) == "FFLRF" && k.stands(0, 2, 2)); k.wait(700);
  k.step(); CHECK(k.stands(0, 2, 3) && k.g.robot().dir == 0);
  k.tap(paint::SLOT[2]); k.wait(700); k.whole(); CHECK(k.stands(0, 4, -1));   // one it has done: home
  for (const int i : {4, 3, 1, 0}) { k.tap(paint::SLOT[i]); k.wait(700); }
  k.lay("LF"); k.step(); k.tap(paint::STEP); k.wait(300); k.tap(paint::SLOT[1]); k.wait(700); k.whole();   // taken out while it still bumps
  CHECK(prog(k) == "L" && k.stands(0, 4, 0) && k.g.robot().dir == 3);
  k.tap(paint::SLOT[0]); k.wait(700);
  k.lay("LF"); k.tap(paint::GO); CHECK(k.until("windup_build")); k.wait(1200); CHECK(k.stands(0, 4, 1));   // WIND UP into the wall too
  k.tap(paint::SLOT[1]); k.wait(700); k.lay("R"); k.step(); CHECK(k.stands(0, 4, 1) && k.g.robot().dir == 0);
  k.step(); k.wait(1000); CHECK(k.stands(0, 4, 1) && k.g.robot().dir == 0);   // none left: it stays and asks
  k.lay("F"); k.step(); CHECK(k.stands(0, 3, 2));
  k.wait(1000); k.tap(paint::GO); k.wait(ROLL_MS + 300); CHECK(k.at("windup_run") && k.g.lit() == 0);   // WIND UP with none left: from the start
}
static void mashed() {   // STEP tapped fast through a win: the prize stays till the finger rests
  static Kid k;
  k.teach.is = false;
  k.enter(); k.tap(paint::BADGE[0]); k.wait(600);
  k.lay("FF");
  while (!k.at("windup_win")) { k.tap(95, 112); k.wait(k.ms % 2 ? 160 : 560); }   // where STEP and NEXT overlap
  for (int i = 0; i < 9; i++) { k.tap(95, 112); k.wait(i % 2 ? 160 : 560); CHECK(k.at("windup_win")); }
  k.wait(paint::DANCE_MS + PRIZE_MS); k.tap(95, 112); k.wait(600);
  CHECK(k.at("windup_build") && k.kept.last == 1);
}
static void impatient() {   // NEXT tapped and tapped: the prize has been there long enough by then
  static Kid k;
  k.teach.is = false;
  k.enter(); k.tap(paint::BADGE[0]); k.wait(600);
  k.lay("FF"); k.tap(paint::GO); CHECK(k.until("windup_win"));
  const uint32_t from = k.ms;
  while (k.at("windup_win") && k.ms - from < 8000) { k.tap(95, 112); k.wait(250); }
  CHECK(k.at("windup_build") && k.kept.last == 1 && k.ms - from >= PRIZE_LONG_MS && !k.g.program().n);
}
static void laidAhead() {   // a place left open behind the hand is not the next one: a tile there would send the robot home
  static Kid k;
  k.openAt(3);
  k.lay("FFLFF"); k.tap(paint::SLOT[1]); k.wait(700);
  for (int i = 0; i < 3; i++) k.step();
  k.wait(1000); CHECK(k.stands(0, 3, 2));   // F, L, and the wall
  k.tap(paint::SLOT[3]); k.wait(700); k.lay("R"); CHECK(prog(k) == "FLRF" && k.stands(0, 3, 1));
  k.tap(paint::SLOT[1]); k.lay("R"); CHECK(prog(k) == "FRLRF"); k.wait(700); CHECK(k.stands(0, 4, -1));   // tapped, it is
  k.tap(paint::SLOT[1]); k.wait(700); k.step(); k.step(); k.tap(paint::RESET); k.wait(700);
  k.lay("R"); CHECK(prog(k) == "FRLRF");   // home: the first open one again
  while ((int)prog(k).size() < LEVELS[3].slots) k.lay("L");
  k.tap(paint::SLOT[1]); k.wait(700); k.step(); k.step();
  k.lay("F"); CHECK(prog(k).substr(0, 4) == "FFLR");   // the rim is full past the hand: only the one behind is left
}
static void staysInARepeat() {   // a repeat laid right after the hand's tile: the passes left; one that has sent it back is behind it
  static Kid k;
  k.openAt(13);
  k.lay("F"); k.step(); CHECK(k.stands(0, 3, 0) && !k.g.round());
  k.lay("2"); k.whole(); CHECK(k.stands(0, 3, 0) && k.g.round() == 1);
  k.tap(paint::SLOT[1]); k.whole(); CHECK(prog(k) == "F3" && k.stands(0, 3, 0));
  k.lay("R"); k.step(); CHECK(prog(k) == "F3R");
  CHECK(k.stands(0, 2, 0) && k.g.round() == 2);   // as far as it goes: a block
  k.lay("X"); CHECK(k.stands(0, 2, 0) && k.g.round() == 2);
  k.tap(paint::SLOT[1]); CHECK(prog(k) == "F4RX" && k.stands(0, 2, 0));   // twice of three, or of four
  k.tap(paint::SLOT[1]); CHECK(prog(k) == "F2RX" && k.stands(0, 2, 0) && k.g.round() == 2);   // or of two
  k.step(); CHECK(k.stands(0, 2, 2)); k.step(); CHECK(k.stands(1, 2, 0) && k.g.round() == 1);   // turned; all again, the second time
  k.lay("L"); CHECK(k.stands(1, 2, 0));
  k.tap(paint::SLOT[2]); k.wait(700); CHECK(prog(k) == "F2XL" && k.stands(0, 4, -1));   // ahead of the hand, but it was there the first time
  k.lay("R"); k.step(); k.step(); CHECK(k.stands(0, 2, 0));
  k.tap(paint::SLOT[1]); k.tap(paint::CROSS[1].hit); k.wait(100); k.tap(paint::CROSS[1].hit); k.wait(700);
  CHECK(prog(k) == "FRXL" && k.stands(0, 4, -1));   // the repeat that sent it back
}
static void crossOnReset() {   // a repeat's cross stands where RESET was; and a repeat that is done stays lit
  static Kid k;
  k.openAt(13);
  k.lay("F2RXL");
  k.tap(paint::SLOT[1]); k.tap(paint::CROSS[1].hit); k.wait(700);
  k.step(); k.lay("2"); CHECK(prog(k) == "F2RXL" && k.stands(0, 3, 0));   // laid again in its place, right after the hand
  k.tap(paint::SLOT[1]); k.whole(); k.tap(paint::RESET); k.whole();   // its cross stands where RESET was
  CHECK(prog(k) == "FRXL" && k.stands(0, 3, 0));
  k.tap(paint::RESET); CHECK(k.stands(0, 3, 0));   // the same tap again
  k.wait(700); k.tap(paint::RESET); k.wait(700); CHECK(prog(k) == "FRXL" && k.stands(0, 4, -1));
  for (const int s : {4, 3, 2}) { k.tap(paint::SLOT[s]); if (s == 3) k.tap(paint::CROSS[3].hit); }   // F alone, then again
  k.lay("2"); k.step(); k.tap(paint::STEP); k.wait(LOOP_TICK_MS + BACK_MS + TICK_MS + 100); CHECK(prog(k) == "F2" && k.stands(0, 2, 1));   // the repeat, done, is lit
  k.lay("R"); k.wait(3000); CHECK(k.stands(0, 2, 1) && k.g.robot().dir == 0);   // nothing runs unasked
  k.step(); CHECK(k.stands(0, 2, 2) && k.g.robot().dir == 1);
}
static bool onItsWay(Kid& k) {   // would the program on the rim have brought the robot here, with the hand on this tile?
  Run run(Board(21), k.g.program());
  for (int n = 0; n < 5000; n++) {
    const int lit = run.tile();
    auto here = [&] { return k.stands(run.robot().x, run.robot().y, lit) && k.g.robot().dir == run.robot().dir; };
    if (n && here()) return true;   // stopped as the hand came back to it
    const Step s = run.step();
    if (s == Step::DONE) return false;
    if (here()) return true;
    if (s == Step::BUMPED) return false;
  }
  return false;
}
static void poke(Kid& k, uint32_t seed) {   // any control, one of them
  const int r = seed >> 16 & 15, at = (seed >> 24) % 7;
  if (r < 5) return k.tap(paint::STEP);
  if (r < 10) return k.tap(paint::TRAY_AT[(seed >> 24) % paint::TRAY]);
  if (r < 14) return k.tap(paint::SLOT[at]);
  if (r < 15) return k.tap(paint::CROSS[at].hit);
  k.tap(paint::GO); k.wait(seed >> 24 << 4); k.tap(paint::STOP);
}
static void neverAdrift() {   // whatever is changed on the way, the robot is where the program on the rim would have brought it
  static Kid k;
  k.openAt(21);
  uint32_t seed = 7;
  int away = 0;
  for (int i = 0; i < 400; i++) {
    seed = seed * 1664525 + 1013904223;
    poke(k, seed);
    if (seed >> 20 & 1) continue;   // the next one while it is still at it
    k.wait(2600);
    if (!k.at("windup_build")) { k.until("windup_build", 20000); if (!k.at("windup_build")) k.go(21); k.wait(1200); }
    if (k.g.lit() < 0) { CHECK(k.stands(0, 4, -1)); continue; }
    CHECK(onItsWay(k)); away++;
  }
  CHECK(away > 40);
}
static void leaps() {   // on the glass: a jump is one STEP, its walk one arc, a jump into something a bump like any other
  static Kid k;
  k.openAt(FIRST_JUMP);
  k.lay("J"); k.step(); k.wait(600); k.whole(); CHECK(k.stands(2, 4, 0));   // onto the fence
  k.tap(paint::SLOT[0]); k.wait(700);
  k.lay("FJR"); k.step(); CHECK(k.stands(2, 3, 0)); k.step(); CHECK(k.stands(2, 1, 1)); k.step(); CHECK(k.stands(2, 1, 2));
  k.tap(paint::GO); for (int i = 0; i < 160; i++) k.whole();   // back over the fence, and again; every frame as drawn whole
  CHECK(k.until("windup_build")); k.wait(1000); CHECK(k.stands(2, 1, 2));
  k.tap(paint::SLOT[2]); k.wait(700); CHECK(k.stands(2, 4, -1));
  k.lay("J"); k.tap(paint::GO);   // off the top
  while (k.at("windup_run")) k.whole();
  for (int i = 0; i < 20; i++) k.whole();
  CHECK(k.stands(2, 1, 2) && !hasBit(k.kept.solved, FIRST_JUMP));
}
static void mendedAtOnce() {   // after a miss, a tap while the robot still looks round counts; one meant for STOP lays nothing
  static Kid k;
  k.teach.is = false;
  k.enter(); k.tap(paint::BADGE[0]); k.wait(600);
  k.lay("RF"); k.tap(paint::GO); CHECK(k.until("windup_build")); k.wait(120);
  k.tap(paint::SLOT[0]); CHECK(prog(k) == "F"); k.whole(); k.wait(600); CHECK(k.stands(2, 3, -1));
  k.tap(paint::GO); CHECK(k.until("windup_build")); k.tap(paint::STOP); CHECK(prog(k) == "F");
  k.wait(700); k.tap(paint::GO); CHECK(k.until("windup_build")); k.tap(110, 62); CHECK(k.stands(2, 2, 0));   // nor does one meant for the mark reset it
  k.wait(1200); k.tap(paint::RESET); k.wait(700); CHECK(k.stands(2, 3, -1));
  k.lay("F"); k.tap(paint::STEP); k.wait(700); k.tap(paint::SLOT[1]); k.tap(paint::GO); k.wait(ROLL_MS + 200);   // WIND UP while the last tile is still at it
  CHECK(k.at("windup_run") && k.stands(2, 2, 0)); CHECK(k.until("windup_build"));
}
static void stepsAgain() {
  static Kid k;
  k.openAt(FIRST_AGAIN);
  k.lay("F3");   // each time round is a step, the counter with it; one short
  for (int i = 0; i < 3; i++) { k.step(); CHECK(k.g.robot().y == 3 - i && k.g.round() == i + 1); }
  k.wait(2000); k.whole(); CHECK(k.g.lit() == 1);   // the last one done, the repeat lights and it looks round
  k.tap(paint::SLOT[1]); k.wait(700); CHECK(prog(k) == "F4" && k.stands(2, 1, 1));   // one go more: it waits to do it
  k.tap(paint::SLOT[1]); k.wait(700); CHECK(prog(k) == "F2" && k.stands(2, 4, -1) && !k.g.round());   // fewer than it has done: at the start
  k.step(); k.step(); k.wait(2000);
  for (const char* p : {"F3", "F4", "F2", "F3", "F4", "F2"}) { k.tap(paint::SLOT[1]); k.wait(700); CHECK(prog(k) == p && k.stands(2, 2, 1)); }   // round to what it did
  k.step(); k.wait(1000); CHECK(k.stands(2, 2, 1)); k.tap(paint::RESET); k.wait(700);
  k.step(); k.step(); k.wait(2000); k.tap(paint::SLOT[1]); k.step();   // and does that one
  CHECK(prog(k) == "F3" && k.stands(2, 1, 1) && k.g.round() == 3);
  k.tap(paint::RESET); k.wait(700);
  k.tap(paint::GO); k.wait(TICK_MS + 200); k.tap(paint::STOP); k.wait(600);   // stopped on the repeat itself
  k.tap(paint::SLOT[1]); k.wait(700); CHECK(prog(k) == "F4" && k.stands(2, 3, 1));
  k.tap(paint::STEP); k.wait(1200); CHECK(k.g.robot().y == 2 && k.g.round() == 2);
  k.go(FIRST_AGAIN); CHECK(k.stands(2, 4, -1) && prog(k) == "F4");   // away and back: at the start
}static void fastForward() {   // the mark comes up with the second run of a level, and a tap on it is a tap on the board
  static Kid k;
  k.teach.is = false;
  k.enter(); k.tap(paint::BADGE[0]); k.wait(600);
  k.lay("LLL");
  auto run = [&](bool tap) {   // how long it takes
    k.tap(paint::GO); k.wait(200);
    if (tap) k.tap(110, 66);
    const uint32_t from = k.ms;
    while (k.at("windup_run")) k.whole();
    const uint32_t took = k.ms - from;
    k.wait(600);
    return took;
  };
  const uint32_t plain = run(true);   // a poke at the robot on the first run does not hurry it
  CHECK(run(true) < plain * 2 / 3);
  k.tap(paint::GO); k.wait(200); k.tap(110, 66); k.tap(110, 66);   // and one more is back to the slow pace
  const uint32_t from = k.ms;
  while (k.at("windup_run")) k.frame();
  CHECK(k.ms - from > plain * 2 / 3);
  k.wait(600); k.tap(paint::SLOT[2]); CHECK(prog(k) == "LL");
  k.tap(paint::GO); k.wait(200); k.tap(paint::STOP); k.wait(400); k.tap(paint::STOP); CHECK(prog(k) == "LL");   // a second tap on STOP lays nothing
  k.tap(paint::GO); k.wait(200); k.tap(paint::STOP); k.wait(500);   // nor does a slow one, pressed soon and lifted late
  k.tap(paint::STOP, 400); CHECK(prog(k) == "LL");
  k.wait(600); k.tap(paint::TRAY_AT[2]); CHECK(prog(k) == "LLF");
}
static void robotWay() {   // the map's robot: the next level to play, an earlier world's too; with none left, the last one played
  static Kid k;
  k.teach.is = false; k.have = true;
  for (int i = 0; i < N_LEVELS; i++) if (i != 6 && i != 7) setBit(k.kept.solved, i);
  k.kept.last = N_LEVELS - 1; seal(k.kept);
  k.enter(); CHECK(k.at("windup_map"));
  k.tap(paint::FACE); k.wait(600);
  CHECK(k.at("windup_build") && k.kept.last == 6);
  k.g.leave();
  setBit(k.kept.solved, 6); setBit(k.kept.solved, 7); seal(k.kept);
  k.enter(); k.tap(paint::FACE); k.wait(600);
  CHECK(k.at("windup_build") && k.kept.last == 6);
}

int main() {
  levels();
  edits();
  inserts();
  covers();
  repeats();
  jumps();
  saves();
  olderSave();
  game();
  keyless();
  lockedLevel();
  drafts();
  crosses();
  trails();
  sweeps();
  steps();
  stepsAgain();
  staysPut();
  bumpMends();
  staysInARepeat();
  crossOnReset();
  mashed();
  impatient();
  laidAhead();
  neverAdrift();
  leaps();
  mendedAtOnce();
  fastForward();
  robotWay();
  printf("test_windup: %d checks passed\n", checks);
}
