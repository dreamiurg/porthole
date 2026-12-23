// Windup's self-check: every level proven (its par program wins and fits its slots; world 1's par is the shortest there
// is; no world 2 level can be done without a loop in the slots it opens), the program's edits, loops and stray loop
// ends, the save, and the game played through its own taps: every level won, a bump that keeps the program, progress
// after a restart, what a partial repaint leaves on the glass. Run: make test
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
static int shortest(const Board& b) {   // the fewest tiles with no loop, by breadth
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
  return 999;
}
static void everyProgram(int level) {   // all that fit a world 2 level's slots: none wins with no loop
  const Board b(level);
  int wins = 0, fewest = 0;
  for (int n = 1; n <= LEVELS[level].slots; n++) {
    long all = 1;
    for (int i = 0; i < n; i++) all *= END + 1;
    for (long code = 0; code < all; code++) {
      Program p; p.n = n;
      bool loop = false;
      long c = code;
      for (int i = 0; i < n; i++, c /= END + 1) { p.t[i] = (uint8_t)(c % (END + 1)); loop |= isLoop(p.t[i]); }
      if (play(b, p) != Step::WON) continue;
      CHECK(loop);
      if (!wins++) fewest = n;
    }
  }
  printf("level %2d: %d programs win, the shortest %d tiles\n", level + 1, wins, fewest);
  CHECK(wins && fewest <= par(level));
}
static void levels() {
  for (int i = 0; i < N_LEVELS; i++) {
    const Board b(i);
    const Program p = Program::from(LEVELS[i].par);
    const int par = windup::par(i), plain = shortest(b);
    printf("level %2d: %d slots, par %d, %d without a loop\n", i + 1, LEVELS[i].slots, par, plain);
    CHECK(p.n == par && par <= LEVELS[i].slots && LEVELS[i].slots <= SLOTS);
    CHECK(play(b, p) == Step::WON);
    CHECK(!b.block(b.start.x, b.start.y) && !b.block(b.starX, b.starY));
    if (i < WORLD_LEVELS) CHECK(par == plain); else { CHECK(plain > LEVELS[i].slots); everyProgram(i); }
  }
  for (const char* p : {"4FRFL", "4RFLF"}) CHECK(play(Board(FIRST_END), Program::from(p)) == Step::BUMPED);   // the level before's stairs
}

static void laid() {   // the first loop levels' own rows: one that wins, one a count short, one to fill, one to go on from
  CHECK(play(Board(FIRST_LOOP), Program::from(LEVELS[FIRST_LOOP].laid)) == Step::WON);
  CHECK(play(Board(FIRST_COUNT), Program::from(LEVELS[FIRST_COUNT].laid)) == Step::DONE);
  for (const Level& l : LEVELS) CHECK((int)strlen(l.laid) <= l.slots);
}
static void edits() {
  Program p;
  CHECK(p.add(FORWARD, 3) && p.add(LEFT, 3) && p.add(LOOP2, 3) && !p.add(RIGHT, 3) && p.n == 3);   // full at the open slots
  for (const uint8_t t : {LOOP3, LOOP4, LOOP2, LOOP3}) { p.count(2); CHECK(p.t[2] == t && p.n == 3); }   // round and round
  p.remove(0); CHECK(p.n == 2 && p.t[0] == LEFT && p.t[1] == LOOP3);   // the rest slide back
  p.remove(5); p.remove(-1); CHECK(p.n == 2);
}
static void inserts() {
  Program p = Program::from("FLR");
  CHECK(p.insert(1, FORWARD, 4) && p.t[0] == FORWARD && p.t[1] == FORWARD && p.t[2] == LEFT && p.t[3] == RIGHT);
  CHECK(!p.insert(0, FORWARD, 4) && p.n == 4);
  p = Program::from("34FER");
  CHECK(p.closer(1) == 3 && p.closer(0) == 5 && p.openLoops(p.n) == 1 && p.openLoops(2) == 2);
  p = Program::from("FE2F");
  CHECK(p.openLoops(p.n) == 1 && p.closer(2) == 4);   // a stray end ends nothing after it
}
static void loops() {
  const Board b(1);   // straight up the middle, four squares
  int lit = 0;
  CHECK(play(b, Program::from("2FER"), &lit) == Step::DONE && lit == 1 + 2 * 2 + 1);   // the end lights every round
  CHECK(play(b, Program::from("4F")) == Step::WON);
  CHECK(play(b, Program::from("22F")) == Step::WON);      // both run to the end of the program
  CHECK(play(b, Program::from("EFFFF")) == Step::WON);    // an end with no loop does nothing
  CHECK(play(b, Program::from("444444444")) == Step::DONE);   // nothing in them: it still ends
  Run r(b, Program::from("3F"));
  CHECK(r.left(0) == 3);
  r.step(); CHECK(r.left(0) == 3 && r.tile() == 1 && r.loop() == 0);
  r.step(); CHECK(r.left(0) == 2 && r.tile() == 1);        // the count ticks down as the hand jumps back
  r.step(); CHECK(r.left(0) == 1);
  CHECK(r.step() == Step::DONE || r.tile() == 2);
  Run wall(b, Program::from("RFFF"));
  wall.step(); wall.step(); wall.step();
  CHECK(wall.step() == Step::BUMPED && wall.robot().x == 4 && wall.tile() == 3);   // stays put, its tile lit
}
static void saves() {
  Save s{};
  CHECK(levelOpen(s, 0) && !levelOpen(s, 1) && !worldOpen(s, 1) && !levelOpen(s, 8));
  for (int i = 0; i < 5; i++) setBit(s.solved, i);
  CHECK(levelOpen(s, 5) && !levelOpen(s, 6) && !levelOpen(s, 8));
  setBit(s.solved, 5);
  CHECK(worldOpen(s, 1) && levelOpen(s, 8) && !levelOpen(s, 9));   // six of eight open the next world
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
  void lay(const char* tiles, int n = 0) {   // each from the tray, the first into slot n, a loop tapped up to its count
    for (const char* c = tiles; *c; c++, n++) {
      const uint8_t t = Program::from(std::string(1, *c).c_str()).t[0];
      for (int i = 0; i < paint::TRAY; i++) if (paint::TRAY_TILE[i] == (isLoop(t) ? (uint8_t)LOOP2 : t)) tap(paint::TRAY_AT[i]);
      for (int k = LOOP2; isLoop(t) && k < t; k++) tap(paint::SLOT[n]);
    }
  }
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
  // ends away from the star: back at the start, the program kept; then one tile swapped where it is
  k.lay("RFF"); k.tap(paint::GO); k.wait(120); k.tap(paint::GO);   // a double tap does not stop it
  CHECK(k.at("windup_run"));
  k.wait(1000); k.whole();
  CHECK(k.until("windup_build")); k.wait(600); k.whole();
  k.tap(paint::SLOT[0]); k.tap(paint::SLOT[0]); k.whole();   // R out, its place kept open through a double tap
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
    CHECK(prog(k) == LEVELS[i].laid);
    k.whole();
    if (i == FIRST_COUNT) { k.tap(paint::SLOT[1]); k.whole(); k.tap(paint::SLOT[1]); k.whole(); }   // x2 to x4
    else if (i != FIRST_LOOP) k.lay(LEVELS[i].par + strlen(LEVELS[i].laid), (int)strlen(LEVELS[i].laid));
    CHECK(prog(k) == LEVELS[i].par);
    k.tap(paint::GO); k.wait(200);
    if (i % 2) k.tap(paint::BOARD);   // no mark yet on a first run: nothing
    while (k.at("windup_run")) k.whole();
    CHECK(k.until("windup_win"));
    k.wait(400); k.whole(); k.wait(1500); k.whole();
    CHECK(hasBit(k.kept.solved, i) && hasBit(k.kept.keys, i) && k.chimes == 3 * (i + 1));
    k.tap(paint::GO); k.wait(600);   // NEXT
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
  CHECK(k.at("windup_map") && solvedIn(k.kept, 0) == 8 && solvedIn(k.kept, 1) == 8);
  k.tap(paint::PREV); k.wait(600); k.tap(paint::BADGE[0]); k.wait(600);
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
  k.tap(paint::GO); k.wait(600);   // NEXT, to the level left
  CHECK(prog(k) == "FFF"); k.whole();
  k.lay("L"); CHECK(prog(k) == "FLFF");   // into the place left open
  k.go(3); CHECK(prog(k).empty());   // solved: a fresh rim
  k.lay("FFRFF"); k.tap(paint::GO); CHECK(k.until("windup_win")); k.wait(2000);
  k.go(3); CHECK(prog(k).empty());   // the same level at once: fresh too
  k.g.leave(); k.enter(); k.tap(paint::BADGE[4]); k.wait(600);
  CHECK(prog(k).empty());
}
static void laidRows() {   // there until the level is solved, and never over a row of the kid's own
  static Kid k;
  k.teach.is = false; k.have = true;
  for (int i = 0; i < FIRST_COUNT; i++) setBit(k.kept.solved, i);
  seal(k.kept);
  k.enter(); k.tap(paint::NEXT_WORLD); k.wait(600); k.tap(paint::BADGE[FIRST_COUNT % WORLD_LEVELS]); k.wait(600);
  CHECK(prog(k) == "R2F");
  k.tap(paint::SLOT[1]); k.tap(paint::SLOT[2]); CHECK(prog(k) == "R3");   // ordinary tiles
  k.go(FIRST_LOOP); CHECK(prog(k).empty());   // solved: a fresh rim
  k.go(FIRST_COUNT); CHECK(prog(k) == "R3");
  k.tap(paint::SLOT[0]); k.tap(paint::SLOT[1]); k.tap(paint::CROSS[1].hit); CHECK(prog(k).empty());
  k.go(FIRST_LOOP); k.go(FIRST_COUNT); CHECK(prog(k) == "R2F");   // nothing of the kid's left on it
}
static void crosses() {   // a loop's count goes round and never takes it out; its cross does, for a while after a tap on it
  static Kid k;
  k.teach.is = false; k.have = true;
  for (int i = 0; i < FIRST_END; i++) setBit(k.kept.solved, i);
  k.kept.last = FIRST_END - 1; seal(k.kept);
  k.enter(); k.tap(paint::BADGE[(FIRST_END - 1) % WORLD_LEVELS]); k.wait(600);
  k.lay("22222"); k.lay("2"); CHECK(prog(k) == "222222");
  for (int i = 0; i < paint::LOOP_SLOTS; i++) {   // every slot a loop level opens
    const ui::Box& b = paint::CROSS[i].hit;
    std::string want = "222222";
    for (const char c : {'3', '4', '2', '3', '4'}) { k.tap(paint::SLOT[i]); want[i] = c; CHECK(prog(k) == want); k.whole(); }
    k.wait(CROSS_MS + 80); k.whole(); k.tap(b); CHECK(prog(k) == want);   // gone by itself: nothing there to tap
    k.tap(paint::SLOT[i]); k.tap(80, 58); k.tap(b); CHECK((int)prog(k).size() == 6);   // any other tap puts it away
    k.tap(paint::SLOT[i]); k.tap(b); CHECK((int)prog(k).size() == 5); k.whole();
    k.tap(b); CHECK((int)prog(k).size() == 5);   // a double tap takes one
    k.wait(700); k.lay("2"); CHECK(prog(k) == "222222");   // back in its own place
  }
  k.tap(paint::SLOT[2]); k.tap(112, 106); CHECK(prog(k) == "223222");   // the turn arrow's edge, over the cross's corner: the arrow's
  k.tap(paint::SLOT[0]); k.tap(paint::SLOT[5]); k.tap(paint::CROSS[0].hit); CHECK((int)prog(k).size() == 6);   // one cross at a time
}
static void trails() {   // the walk of a run that did not win stays till the program changes or runs again
  static Kid k;
  k.teach.is = false;
  k.enter(); k.tap(paint::BADGE[0]); k.wait(600);
  static uint16_t clean[gfx565::W * gfx565::H];
  auto shot = [&] { k.frame(); k.whole(); return !memcmp(clean, gfx565::fb, sizeof clean); };
  auto run = [&] { k.tap(paint::GO); CHECK(k.until("windup_build")); k.wait(600); };
  k.lay("RF"); k.frame(); memcpy(clean, gfx565::fb, sizeof clean);
  run(); k.tap(paint::SLOT[1]); k.wait(700); k.lay("F"); CHECK(shot());   // the same program laid again: no trail, no glow
  run(); CHECK(!shot());
  k.go(0); CHECK(shot());   // away and back
  k.tap(paint::GO); k.wait(2 * TICK_MS); k.tap(paint::STOP); k.wait(600); CHECK(!shot());   // stopped by hand: its walk so far
}
static void sweeps() {   // a round done, the hand goes back to the loop's tile a little each frame
  static Kid k;
  k.teach.is = false; k.have = true;
  for (int i = 0; i < FIRST_LOOP; i++) setBit(k.kept.solved, i);
  k.kept.last = FIRST_LOOP; seal(k.kept);
  k.enter(); k.tap(paint::BADGE[0]); k.wait(600);
  auto run = [&] { k.tap(paint::GO); const uint32_t from = k.ms; while (k.at("windup_run")) k.whole(); return k.ms - from; };
  const uint32_t first = run();
  CHECK(first >= LOOP_TICK_MS + 4 * TICK_MS + 3 * (BACK_MS + BACK_HOLD_MS));
  k.wait(2000); k.tap(paint::AGAIN); k.wait(600);
  CHECK(prog(k) == "4F" && run() + 100 >= first);
}
static void fastForward() {   // the mark comes up with the second run of a level, and a tap on it is a tap on the board
  static Kid k;
  k.teach.is = false;
  k.enter(); k.tap(paint::BADGE[0]); k.wait(600);
  k.lay("LLL");
  auto run = [&](bool tap) {   // how long it takes
    k.tap(paint::GO); k.wait(200);
    if (tap) k.tap(112, 76);
    const uint32_t from = k.ms;
    while (k.at("windup_run")) k.whole();
    k.wait(600);
    return k.ms - from;
  };
  const uint32_t plain = run(true);   // a poke at the robot on the first run does not hurry it
  CHECK(run(true) < plain * 2 / 3);
  k.tap(paint::GO); k.wait(200); k.tap(112, 76); k.tap(112, 76);   // and one more is back to the slow pace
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
  laid();
  edits();
  inserts();
  loops();
  saves();
  game();
  keyless();
  lockedLevel();
  drafts();
  laidRows();
  crosses();
  trails();
  sweeps();
  fastForward();
  robotWay();
  printf("test_windup: %d checks passed\n", checks);
}
