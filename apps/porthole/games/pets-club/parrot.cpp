#include "parrot.h"
#include <stdio.h>
#include <string.h>
#include <save.h>   // not "save.h": a game may have its own
#include "utf8.h"

namespace parrot {
void seal(Save& p) { os::save::seal(&p, sizeof p, MAGIC, VERSION); }

bool load(const void* data, size_t n, Save& out) {
  os::save::Head h;
  if (!os::save::mine(data, n, MAGIC, VERSION, &h) || n != (h.version == 1 ? SAVE_V1_SIZE : sizeof(Save))) return false;
  memset(&out, 0, sizeof out);
  memcpy(&out, data, n - sizeof out.crc);   // an older one: the words it had no room for are new
  out.hatched = out.hatched ? 1 : 0;
  if (out.look >= LOOKS || out.look < CHICK) out.look = CHICK;   // a hatched parrot is at least a chick
  out.name[NAME_BYTES - 1] = 0;
  if (!out.eggDay) out.hatched = 0;
  for (int w = 0; w < MAX_WORDS; w++) if (hits(out, w) > 15) hits(out, w) = 15;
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
  for (int w = 0; w < NUM_WORDS; w++) n += hits(p, w) && !learned(p, w);
  return n;
}
int firstToLearn(const Save& p) {
  int command = 0;
  for (int w = NUM_WORDS - 1; w >= 0; w--) if (!learned(p, w) && WORDS[w].theme == TH_COMMAND) command = w;
  for (int w = 0; w < NUM_WORDS; w++) if (!learned(p, w) && WORDS[w].theme != TH_COMMAND) return w;
  return command;
}
void grow(Save& p) {
  const Look l = lookFor(learnedCount(p));
  if (p.hatched && l > p.look) p.look = l;
}
bool right(Save& p, int w, uint32_t now) {
  const uint16_t d = today(now);
  if (w < 0 || w >= NUM_WORDS || !counts(p, w, d)) return false;
  const bool was = learned(p, w);
  if (hits(p, w) < 15) hits(p, w)++;
  lastDay(p, w) = d;
  p.lang = LANG_UK;
  grow(p);
  return !was && learned(p, w);
}
// Days a word rests after its n-th right day before it is due again.
static constexpr uint8_t DUE_DAYS[] = {0, 1, 2, 4, 7, 14, 30};
bool due(const Save& p, int w, uint16_t today) {
  if (!hits(p, w)) return false;
  if (today < lastDay(p, w)) return true;   // the clock went back: never wait on a day it once ran ahead to
  const int h = hits(p, w) < (int)sizeof DUE_DAYS ? hits(p, w) : (int)sizeof DUE_DAYS - 1;
  return today - lastDay(p, w) >= DUE_DAYS[h];
}
bool moreTomorrow(const Save& p, uint16_t today) {
  bool some = false;
  for (int w = 0; w < NUM_WORDS; w++) {
    if (WORDS[w].theme == TH_COMMAND || learned(p, w)) continue;
    if (counts(p, w, today)) return false;
    some = true;
  }
  return some;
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
  take([&](int w) { return !hits(p, w) && fresh++ < 3; });
  take([&](int w) { return counts(p, w, today) && hits(p, w) && !learned(p, w); });   // still being learned
  take([&](int w) { return counts(p, w, today) && hits(p, w); });                      // learned, for practice
  take([&](int w) { return counts(p, w, today); });                                    // more new ones
  take([](int) { return true; });                                                      // right today already
}
void pickOthers(int w, uint32_t a, uint32_t b, int8_t out[2]) {
  for (int k = 0; k < 2; k++) {
    int8_t pool[8]; int m = 0;
    for (int o = 0; o < NUM_WORDS; o++) {
      if (o == w || WORDS[o].theme != WORDS[w].theme || (k && o == out[0])) continue;
      pool[m++] = (int8_t)o;
    }
    out[k] = pool[(k ? b : a) % (uint32_t)m];
  }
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
char slotOf(int pattern, int i) {
  for (const char* c = PATTERNS[pattern - 1]; *c; c++) if (*c == '{' && i-- == 0) return c[1];
  return 0;
}
bool slotTakes(char slot, int w) {
  const Theme t = WORDS[w].theme;
  switch (slot) {
    case 'A': return w == W_DOG || (w != W_PARROT && (t == TH_ANIMAL || t == TH_ANIMAL2));
    case 'F': return t == TH_FOOD;
    case 'C': return t == TH_CLOTHES;
    case 'B': return t == TH_BODY;
    case 'O': return t == TH_OUTSIDE;
    case 'T': return t == TH_THING || (t == TH_ROOM && w != W_DOG);
    case 'G': return t == TH_GOING;
  }
  return false;
}
static int fill(const Save& p, char slot, uint32_t r) {   // a learned word for the slot; -1 none
  int8_t pool[NUM_WORDS]; int m = 0;
  for (int w = 0; w < NUM_WORDS; w++) if (learned(p, w) && slotTakes(slot, w)) pool[m++] = (int8_t)w;
  return m ? pool[r % (uint32_t)m] : -1;
}
bool makeLine(const Save& p, uint32_t r, uint64_t& said, Made& out) {
  if (!r) r = 0x9E3779B9;
  uint8_t can[NUM_PATTERNS]; int all = 0, left = 0;   // those not said yet first
  for (int i = 1; i <= NUM_PATTERNS; i++) {
    bool ok = true;
    for (int s = 0; const char k = slotOf(i, s); s++) ok &= fill(p, k, 0) >= 0;
    if (!ok) continue;
    can[all++] = (uint8_t)i;
    if (!(said & saidBit({(uint8_t)i, {0, 0}}))) { can[all - 1] = can[left]; can[left++] = (uint8_t)i; }
  }
  if (!all) return false;
  if (!left) { said = 0; left = all; }
  out = {can[next(r) % (uint32_t)left], {0, 0}};
  for (int s = 0; const char k = slotOf(out.pattern, s); s++) out.word[s] = (uint8_t)fill(p, k, next(r));
  return true;
}
void madeText(const Made& m, bool english, char* out, size_t n) {
  size_t at = 0; int s = 0;
  auto put = [&](const char* t) { at += (size_t)snprintf(out + at, n - at, "%s", t); if (at >= n) at = n - 1; };
  out[0] = 0;
  for (const char* c = PATTERNS[m.pattern - 1]; *c; c++) {
    if (*c != '{') { const char one[2] = {*c, 0}; put(one); continue; }
    const Word& w = WORDS[m.word[s++]];
    const bool a = at >= 2 && out[at - 1] == ' ' && (out[at - 2] == 'a' || out[at - 2] == 'A') && (at == 2 || out[at - 3] == ' ');
    if (english && a && strchr("aeiou", w.en[0])) { at--; put("n "); }
    put(english ? w.en : w.uk);
    c += 2;   // past the slot's letter and brace
  }
}
void keep(Save& p, const Made& m) {
  int at = 0;
  while (at < KEPT - 1 && memcmp(&p.kept[at], &m, sizeof m)) at++;
  memmove(&p.kept[1], &p.kept[0], (size_t)at * sizeof m);
  p.kept[0] = m;
}
static bool known(const Made& m) {   // whole, and of this build's patterns and words
  if (!m.pattern || m.pattern > NUM_PATTERNS) return false;
  for (int s = 0; const char k = slotOf(m.pattern, s); s++) if (m.word[s] >= NUM_WORDS || !slotTakes(k, m.word[s])) return false;
  return true;
}
bool pickKept(const Save& p, uint32_t r, Made& out) {
  uint32_t n = 0;
  for (const Made& m : p.kept) n += known(m);
  if (!n) return false;
  r %= n;
  for (const Made& m : p.kept) if (known(m) && r-- == 0) { out = m; return true; }
  return false;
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
