#include "news.h"
#include <string.h>
#include "news_entries.h"

namespace shell {
bool newsCurrent(const NewsEntry& e, uint32_t nowSec) {
  return !e.gone && (nowSec < NEWS_CLOCK_SET || e.day + NEWS_DAYS >= nowSec / 86400);
}
static bool before(const NewsEntry* e, int a, int b) {   // a goes on the card above b
  return e[a].size != e[b].size ? e[a].size > e[b].size : a > b;
}
int newsLines(const NewsEntry* e, int n, const NewsSince& since, int* out, int max) {
  constexpr int GROUPS = 16;   // more than the launcher's games, plus the launcher's own news
  int best[GROUPS], games = 0;   // each game's line: its biggest entry, the newest of equals
  for (int i = since.after; i < n; i++) {
    if (!since.ok[i] || !newsCurrent(e[i], since.nowSec)) continue;
    int g = 0;
    while (g < games && strcmp(e[best[g]].store, e[i].store)) g++;
    if (g == games) { if (games < GROUPS) best[games++] = i; }
    else if (e[i].size >= e[best[g]].size) best[g] = i;
  }
  for (int a = 1; a < games; a++)
    for (int b = a; b > 0 && before(e, best[b], best[b - 1]); b--) { const int t = best[b]; best[b] = best[b - 1]; best[b - 1] = t; }
  const int m = games < max ? games : max;
  for (int k = 0; k < m; k++) out[k] = best[k];
  return m;
}

static uint64_t cleared(const Record& r, bool spot) {
  uint64_t bits = spot ? r.newsSpots : r.newsTiles;
  for (int k = 0; k < 3; k++) bits |= (uint64_t)r.newsHi[spot][k] << (16 * (k + 1));
  return bits;
}
static void setCleared(Record& r, bool spot, uint64_t bits) {
  (spot ? r.newsSpots : r.newsTiles) = (uint16_t)bits;
  for (int k = 0; k < 3; k++) r.newsHi[spot][k] = (uint16_t)(bits >> (16 * (k + 1)));
}
static void forgetCleared(Record& r) { setCleared(r, false, 0); setCleared(r, true, 0); }
static uint16_t newest() { return (uint16_t)NEWS_COUNT; }
void KidNews::save() { saveRecord(*st_, *p_, id_); }
void KidNews::fresh() {
  Record& r = p_->rec[id_];
  r.newsSeen = newest(); r.newsFrom = (uint16_t)(newest() + 1); forgetCleared(r); save();
}
void KidNews::forget() { Record& r = p_->rec[id_]; r.newsSeen = r.newsFrom = 0; forgetCleared(r); save(); }
void KidNews::showed() { if (rec().newsSeen != newest()) { p_->rec[id_].newsSeen = newest(); save(); } }
bool newsDone(const Record& r, int number, bool spot) {
  const int at = number - r.newsFrom;
  return at < 0 || (at < NEWS_WINDOW && (cleared(r, spot) >> at & 1));
}
// shortcut: NEWS_WINDOW entries; a dot not cleared falls out (done) once that many newer ones are marked. Fine while
// NEWS_DAYS of news.toml hold fewer; widen in a new record version if it gets busier.
void newsMark(Record& r, int number, bool spot) {
  const int by = number - (NEWS_WINDOW - 1) - r.newsFrom;
  if (by > 0) {
    setCleared(r, false, by >= NEWS_WINDOW ? 0 : cleared(r, false) >> by);
    setCleared(r, true, by >= NEWS_WINDOW ? 0 : cleared(r, true) >> by);
    r.newsFrom = (uint16_t)(r.newsFrom + by);
  }
  setCleared(r, spot, cleared(r, spot) | (uint64_t)1 << (number - r.newsFrom));
}
void KidNews::open(const char* store, uint32_t nowSec, bool shown) {
  store_ = store; now_ = nowSec;
  if (!shown) return;   // a card comes first (shell/warmup.cpp): the dot stays until the game is seen
  bool changed = false;
  for (int i = 0; i < NEWS_COUNT; i++)
    if (!strcmp(NEWS[i].store, store) && newsCurrent(NEWS[i], nowSec) && !newsDone(rec(), i + 1, false)) { newsMark(p_->rec[id_], i + 1, false); changed = true; }
  if (changed) save();   // no flash write for a game with nothing new
}
bool KidNews::tileDot(const char* store, uint32_t nowSec) const {
  for (int i = 0; i < NEWS_COUNT; i++) if (!strcmp(NEWS[i].store, store) && newsCurrent(NEWS[i], nowSec) && !newsDone(rec(), i + 1, false)) return true;
  return false;
}
bool KidNews::isNew(const char* spot) const {
  for (int i = 0; i < NEWS_COUNT; i++)
    if (!strcmp(NEWS[i].store, store_) && !strcmp(NEWS[i].spot, spot) && newsCurrent(NEWS[i], now_) && !newsDone(rec(), i + 1, true)) return true;
  return false;
}
void KidNews::seen(const char* spot) {
  bool changed = false;
  for (int i = 0; i < NEWS_COUNT; i++)
    if (!strcmp(NEWS[i].store, store_) && !strcmp(NEWS[i].spot, spot) && !newsDone(rec(), i + 1, true)) { newsMark(p_->rec[id_], i + 1, true); changed = true; }
  if (changed) save();
}
}  // namespace shell
