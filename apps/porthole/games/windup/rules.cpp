#include "rules.h"
#include <string.h>

namespace windup {
bool Program::insert(int i, uint8_t tile, int open) {
  if (n >= open) return false;
  for (int k = n++; k > i; k--) t[k] = t[k - 1];
  t[i] = tile;
  return true;
}
void Program::count(int i) { t[i] = t[i] == LOOP4 ? (uint8_t)LOOP2 : (uint8_t)(t[i] + 1); }
void Program::remove(int i) {
  if (i < 0 || i >= n) return;
  for (n--; i < n; i++) t[i] = t[i + 1];
}
int Program::closer(int i) const {
  int depth = 0;
  for (int k = i + 1; k < n; k++) {
    if (isLoop(t[k])) depth++;
    else if (t[k] == END && depth-- == 0) return k;
  }
  return n;
}
int Program::openLoops(int i) const {
  int open = 0;
  for (int k = 0; k < i; k++) if (isLoop(t[k])) open++; else if (t[k] == END && open) open--;
  return open;
}
Program Program::from(const char* par) {
  Program p;
  for (; *par; par++) if (const char* c = strchr(LETTERS, *par)) p.add((uint8_t)(c - LETTERS), SLOTS);
  return p;
}

Board::Board(int level) {
  const char* m = LEVELS[level].map;
  for (int i = 0; i < GRID * GRID; i++) {
    const int8_t x = (int8_t)(i % GRID), y = (int8_t)(i / GRID);
    if (m[i] == '#') blocks |= 1u << i;
    else if (m[i] == '*') { starX = x; starY = y; }
    else if (m[i] != '.') start = {x, y, (uint8_t)(strchr("^>v<", m[i]) - "^>v<")};
  }
}

void Run::again(int after) {
  Frame& f = stack_[depth_ - 1];
  if (--f.left) { pc_ = f.from; return; }
  depth_--;
  pc_ = after;
}
Step Run::step() {
  if (pc_ >= p_.n) return Step::DONE;
  const uint8_t t = p_.t[pc_];
  Step out = Step::LOOPED;
  if (isLoop(t)) {
    stack_[depth_++] = {(uint8_t)(pc_ + 1), (uint8_t)times(t)};
    pc_++;
  } else if (t == END) {
    if (depth_) again(pc_ + 1); else pc_++;   // an end with no loop (its loop was taken out) does nothing
  } else {
    if (t != FORWARD) { r_.dir = (uint8_t)((r_.dir + (t == RIGHT ? 1 : 3)) & 3); out = Step::MOVED; }
    else if (b_.block(r_.x + DX[r_.dir], r_.y + DY[r_.dir])) return Step::BUMPED;
    else { r_.x = (int8_t)(r_.x + DX[r_.dir]); r_.y = (int8_t)(r_.y + DY[r_.dir]); out = b_.star(r_) ? Step::WON : Step::MOVED; }
    pc_++;
  }
  while (pc_ >= p_.n && depth_) again(p_.n);   // the end of the program ends every loop left open
  return out;
}
int Run::left(int i) const {
  for (int d = 0; d < depth_; d++) if (stack_[d].from == i + 1) return stack_[d].left;
  return times(p_.t[i]);
}
}  // namespace windup
