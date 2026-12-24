#include "rules.h"
#include <string.h>

namespace windup {
bool Program::insert(int i, uint8_t tile, int open) {
  if (n >= open) return false;
  for (int k = n++; k > i; k--) t[k] = t[k - 1];
  t[i] = tile;
  return true;
}
void Program::count(int i) { t[i] = (uint8_t)(times(t[i]) == 4 ? t[i] - 2 : t[i] + 1); }
void Program::remove(int i) {
  if (i < 0 || i >= n) return;
  for (n--; i < n; i++) t[i] = t[i + 1];
}
int Program::from(int i) const {
  if (!isRepeat(t[i])) return -1;
  int first = -1, last = -1;   // an "again" after a repeat repeats what that one did: its tile, or all
  for (int k = 0; k < i; k++) {
    if (isAll(t[k])) last = first;
    else if (!isRepeat(t[k])) { last = k; if (first < 0) first = k; }
  }
  return isAll(t[i]) ? first : last;
}
int Program::within(int i, int k) const {
  for (k = k > i ? k : i; k < n; k++) if (from(k) >= 0 && from(k) <= i) return k;
  return -1;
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

Step Run::step() {
  if (pc_ >= p_.n) return Step::DONE;
  const uint8_t t = p_.t[pc_];
  if (isRepeat(t)) {
    const int from = p_.from(pc_);
    if (from >= 0 && ++passes_[pc_] < times(t)) { pc_ = from; return Step::LOOPED; }
    passes_[pc_++] = 0;   // done: afresh when an outer one comes round
    return Step::LOOPED;
  }
  Step out = Step::MOVED;
  if (t == LEFT || t == RIGHT) r_.dir = (uint8_t)((r_.dir + (t == RIGHT ? 1 : 3)) & 3);
  else {
    const int far = t == JUMP ? 2 : 1;   // a jump goes over whatever is between: only where it lands counts
    const int x = r_.x + far * DX[r_.dir], y = r_.y + far * DY[r_.dir];
    if (b_.block(x, y)) return Step::BUMPED;
    r_.x = (int8_t)x; r_.y = (int8_t)y;
    if (b_.star(r_)) out = Step::WON;
  }
  pc_++;
  return out;
}
void Run::recount(int i) {
  if (pc_ > i) { passes_[i] = (uint8_t)(times(p_.t[i]) - 1); pc_ = p_.from(i); }
  else if (passes_[i] >= times(p_.t[i])) { passes_[i] = 0; pc_ = i + 1; }
}
bool Run::over() const {
  Run r = *this;
  Step s;
  while ((s = r.step()) == Step::LOOPED) {}
  return s == Step::DONE;
}
}  // namespace windup
