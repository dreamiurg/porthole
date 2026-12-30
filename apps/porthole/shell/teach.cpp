#include "teach.h"
#include <string.h>
#include "crc32.h"
#include "day.h"
#include "news.h"

namespace shell {
uint16_t teachTag(const char* store) {
  const uint16_t t = (uint16_t)(os::crc32(store, strlen(store)) & 0x7fff);
  return t ? t : 1;
}

void KidTeach::open(Store& st, int id, Lesson game, uint32_t nowSec, bool demo) {
  ns_ = game.gameId > TeachSave::ROWS ? TEACH_MORE : TEACH_NS;
  st_ = &st; id_ = id; demo_ = demo; due_ = true; row_ = -1;
  save_ = {};
  if (demo) return;   // every visitor is new
  TeachSave s;
  const size_t n = loadRetry(st, ns_, key('s', id), &s, sizeof s);
  if (st.failed()) { st_ = nullptr; return; }   // unreadable: teach, and never write over what may be there
  if (n == sizeof s && s.version == TeachSave::VERSION) save_ = s;
  row_ = rowFor(teachTag(game.store));
  if (row_ >= 0) mark(nowSec);   // a full save teaches every time: never a kid left untaught
}
int KidTeach::rowFor(uint16_t tag) {
  for (int i = 0; i < TeachSave::ROWS; i++)
    if ((save_.rows[i].tag & ~TeachSave::DONE) == tag) return i;
  for (int i = 0; i < TeachSave::ROWS; i++)
    if (!save_.rows[i].tag) { save_.rows[i] = {tag, 0}; return i; }
  return -1;
}
void KidTeach::mark(uint32_t nowSec) {
  TeachRow& r = save_.rows[row_];
  const bool clock = nowSec >= NEWS_CLOCK_SET;   // a clock never set says nothing about time away
  const uint16_t today = clock ? (uint16_t)os::dayOf(nowSec) : 0;
  const bool away = clock && r.day && today >= r.day && (uint32_t)(today - r.day) >= AWAY_DAYS;
  due_ = !(r.tag & TeachSave::DONE) || away;
  if (away) r.tag &= ~TeachSave::DONE;   // taught again until the next finished round
  const bool changed = away || (clock && r.day != today);
  if (clock) r.day = today;
  if (changed) write();
}
void KidTeach::done() {
  due_ = false;
  if (demo_ || row_ < 0 || (save_.rows[row_].tag & TeachSave::DONE)) return;
  save_.rows[row_].tag |= TeachSave::DONE;
  write();
}
void KidTeach::write() {
  if (st_ && id_ >= 0) st_->save(ns_, key('s', id_), &save_, sizeof save_);   // a failed write only teaches again
}
}  // namespace shell
