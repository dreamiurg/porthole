#include "parrot.h"
#include <string.h>
#include "os/save.h"   // not "save.h": a game may have its own
#include "utf8.h"

namespace parrot {
void seal(Save& p) { os::save::seal(&p, sizeof p, MAGIC, VERSION); }

bool load(const void* data, size_t n, Save& out) {
  os::save::Head h;
  if (!os::save::mine(data, n, MAGIC, VERSION, &h) || n != sizeof(Save)) return false;
  memcpy(&out, data, sizeof out);
  out.hatched = out.hatched ? 1 : 0;
  if (out.look >= LOOKS || out.look < CHICK) out.look = CHICK;   // a hatched parrot is at least a chick
  out.name[NAME_BYTES - 1] = 0;
  if (!out.eggDay) out.hatched = 0;
  for (int w = 0; w < MAX_WORDS; w++) if (out.hits[w] > 15) out.hits[w] = 15;
  if (out.seedsToday > SEEDS_A_DAY) out.seedsToday = SEEDS_A_DAY;
  return true;
}

int learnedCount(const Save& p) {
  int n = 0;
  for (int w = 0; w < NUM_WORDS; w++) n += learned(p, w);
  return n;
}
int learningCount(const Save& p) {
  int n = 0;
  for (int w = 0; w < NUM_WORDS; w++) n += p.hits[w] && !learned(p, w);
  return n;
}
void grow(Save& p) {
  const Look l = lookFor(learnedCount(p));
  if (p.hatched && l > p.look) p.look = l;
}
bool right(Save& p, int w, uint32_t now) {
  const uint16_t d = today(now);
  if (w < 0 || w >= NUM_WORDS || (p.lastDay[w] && !os::newDay(d, p.lastDay[w]))) return false;
  const bool was = learned(p, w);
  if (p.hits[w] < 15) p.hits[w]++;
  p.lastDay[w] = d;
  p.lang = LANG_UK;
  grow(p);
  return !was && learned(p, w);
}
// Days a word rests after its n-th right day before it is due again.
static constexpr uint8_t DUE_DAYS[] = {0, 1, 2, 4, 7, 14, 30};
bool due(const Save& p, int w, uint16_t today) {
  if (!p.hits[w]) return false;
  if (today < p.lastDay[w]) return true;   // the clock went back: never wait on a day it once ran ahead to
  const int h = p.hits[w] < (int)sizeof DUE_DAYS ? p.hits[w] : (int)sizeof DUE_DAYS - 1;
  return today - p.lastDay[w] >= DUE_DAYS[h];
}
static uint32_t next(uint32_t& r) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
void pickRound(const Save& p, uint16_t today, uint32_t r, int8_t* out, int n) {
  if (!r) r = 0x9E3779B9;
  int8_t order[NUM_WORDS]; int m = 0;
  for (int w = 0; w < NUM_WORDS; w++) if (WORDS[w].theme != TH_COMMAND) order[m++] = (int8_t)w;
  for (int i = m - 1; i > 0; i--) { const int j = (int)(next(r) % (uint32_t)(i + 1)); int8_t t = order[i]; order[i] = order[j]; order[j] = t; }
  int k = 0, fresh = 0;
  auto take = [&](auto want) { for (int i = 0; i < m && k < n; i++) if (order[i] >= 0 && want(order[i])) { out[k++] = order[i]; order[i] = -1; } };
  take([&](int w) { return due(p, w, today); });
  take([&](int w) { return !p.hits[w] && fresh++ < 3; });
  take([&](int w) { return p.hits[w] && !learned(p, w); });   // still being learned
  take([&](int w) { return p.hits[w] != 0; });                // learned, for practice
  take([](int) { return true; });                             // a short pack: more new ones
}
bool lineKnown(const Save& p, int line) {
  for (int8_t w : LINES[line].need) if (w >= 0 && !learned(p, w)) return false;
  return true;
}
int pickLine(const Save& p, uint32_t r) {
  int total = 0;
  for (int l = FREE_LINES; l < NUM_LINES; l++) if (lineKnown(p, l)) total += (p.seeded >> l & 1) ? 3 : 1;
  if (!total) return -1;
  int at = (int)(r % (uint32_t)total);
  for (int l = FREE_LINES; l < NUM_LINES; l++) {
    if (!lineKnown(p, l)) continue;
    at -= (p.seeded >> l & 1) ? 3 : 1;
    if (at < 0) return l;
  }
  return -1;
}
bool giveSeed(Save& p, int line, uint16_t today) {
  if (seedsLeft(p, today) <= 0) return false;
  if (p.seedDay != today) { p.seedDay = today; p.seedsToday = 0; }
  p.seedsToday++;
  if (line >= 0 && line < NUM_LINES) p.seeded |= 1u << line;
  return true;
}

void eggCame(Save& p, uint32_t now) {
  memset(&p, 0, sizeof p);
  p.eggDay = today(now);   // never 0, "no egg": a clock never set still gets its egg
  p.look = CHICK;
}
void hatch(Save& p) { p.hatched = 1; if (p.look < CHICK) p.look = CHICK; }
void setName(Save& p, const char* name) { utf8::copy(p.name, sizeof p.name, name); }
}  // namespace parrot
