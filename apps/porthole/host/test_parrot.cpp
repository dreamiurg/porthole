// Self-check for Pets Club's parrot (games/pets-club/parrot.h, parrot_words.h): the save and its loader, the learning
// rule (three different days), the spacing, Find it's picks, lines it may say, seeds, and every word and line drawn in
// the 8x8 font's glyphs and inside a bubble.
// Run: make test
#include "host/check.h"
#include <initializer_list>
#include <stdio.h>
#include <string.h>
#include "games/pets-club/parrot.h"
#include "host/fixtures/parrot_save_v1.h"
#include "api/font8x8_uk.h"
#include "gfx.h"
#include "save.h"
#include "utf8.h"

using namespace parrot;
static int checks = 0;
static const uint32_t DAY0 = 20000u * 86400u + 12 * 3600u;   // noon on a local day far from 0

static void saveRoundTrip() {
  Save p{}; eggCame(p, DAY0); hatch(p); setName(p, "Kiwi");
  p.hits[3] = 2; p.lastDay[3] = 77; p.seeded = 1u << 6;
  seal(p);
  Save q{};
  CHECK(load(&p, sizeof p, q) && !strcmp(q.name, "Kiwi") && q.hits[3] == 2 && q.lastDay[3] == 77 && q.seeded == p.seeded);
  CHECK(!load(&p, sizeof p - 4, q));                    // cut short
  Save bad = p; bad.hits[0] ^= 1; CHECK(!load(&bad, sizeof bad, q));   // crc
  Save junk = p; junk.hits[5] = 200; junk.look = 9; seal(junk);
  CHECK(load(&junk, sizeof junk, q) && q.hits[5] == 15 && q.look == CHICK);   // made safe to index with
  Save newer = p; newer.version = VERSION + 1; seal(newer);
  newer.version = VERSION + 1; os::save::seal(&newer, sizeof newer, MAGIC, VERSION + 1);
  CHECK(!load(&newer, sizeof newer, q));                // a newer build's: not ours to read
}

// A record from before version 2 opens with everything it had, and is whole again once this build has written it.
static void fromVersion1() {
  static_assert(sizeof PARROT_SAVE_V1 == SAVE_V1_SIZE);
  Save p{}; CHECK(load(PARROT_SAVE_V1, sizeof PARROT_SAVE_V1, p));
  hits(p, V1_WORDS) = 2; lastDay(p, V1_WORDS) = 20100; hits(p, MAX_WORDS - 1) = 3; lastDay(p, MAX_WORDS - 1) = 20101;
  seal(p);
  Save q{}; CHECK(p.version == 2 && load(&p, sizeof p, q));
  CHECK(!memcmp((const uint8_t*)&q + 8, PARROT_SAVE_V1 + 8, SAVE_V1_SIZE - 8 - sizeof q.crc));   // name, look, seeds, words
  for (int w = 0; w < V1_WORDS; w++) CHECK(hits(q, w) == w % 6 && lastDay(q, w) == (w % 6 ? 20000 + w + 1 + 3 * (w % 6 - 1) : 0));
  for (int w = V1_WORDS + 1; w < MAX_WORDS - 1; w++) CHECK(!hits(q, w) && !lastDay(q, w));   // room for more: all new
  CHECK(hits(q, V1_WORDS) == 2 && lastDay(q, V1_WORDS) == 20100 && hits(q, MAX_WORDS - 1) == 3 && lastDay(q, MAX_WORDS - 1) == 20101);
}
static void version2AtTheOldSize() {
  uint8_t cut[SAVE_V1_SIZE]; memcpy(cut, PARROT_SAVE_V1, sizeof cut); os::save::seal(cut, sizeof cut, MAGIC, 2);
  Save q{}; CHECK(!load(cut, sizeof cut, q));
}

static void learning() {
  Save p{}; eggCame(p, DAY0); hatch(p);
  CHECK(!right(p, W_CAT, DAY0) && p.hits[W_CAT] == 1);
  CHECK(!right(p, W_CAT, DAY0 + 3600) && p.hits[W_CAT] == 1);   // the same day counts once
  CHECK(!right(p, W_CAT, DAY0 + 86400) && p.hits[W_CAT] == 2);
  CHECK(right(p, W_CAT, DAY0 + 5 * 86400) && learned(p, W_CAT) && learnedCount(p) == 1);   // the third day: learned
  CHECK(!right(p, W_CAT, DAY0 + 9 * 86400) && learned(p, W_CAT));   // stays learned
  CHECK(lookOf(p) == CHICK);
  for (int w = 0; w < YOUNG_WORDS; w++) for (int d = 0; d < LEARN_DAYS; d++) right(p, w, DAY0 + (uint32_t)(20 + d) * 86400);
  CHECK(learnedCount(p) >= YOUNG_WORDS && lookOf(p) == YOUNG);
  // the clock set back: a word is not stuck waiting on a day the clock once ran ahead to
  Save c{}; eggCame(c, DAY0); hatch(c); right(c, W_DOG, DAY0 + 30 * 86400);
  const uint16_t back = (uint16_t)os::dayOf(DAY0);
  CHECK(due(c, W_DOG, back));
  CHECK(right(c, W_DOG, DAY0) || c.hits[W_DOG] == 2);   // another day, earlier, still counts
}

static void spacing() {
  Save p{}; eggCame(p, DAY0); hatch(p);
  const uint16_t d0 = (uint16_t)os::dayOf(DAY0);
  CHECK(!due(p, W_CAT, d0));                     // never right: new, not due
  right(p, W_CAT, DAY0);
  CHECK(!due(p, W_CAT, d0) && due(p, W_CAT, (uint16_t)(d0 + 1)));
  right(p, W_CAT, DAY0 + 86400);
  CHECK(!due(p, W_CAT, (uint16_t)(d0 + 2)) && due(p, W_CAT, (uint16_t)(d0 + 3)));
}

static void rounds() {
  Save p{}; eggCame(p, DAY0); hatch(p);
  const uint16_t d0 = (uint16_t)os::dayOf(DAY0);
  for (uint32_t r = 1; r < 200; r++) {
    int8_t out[ROUND]; pickRound(p, d0, r, out, ROUND);
    int fresh = 0;
    for (int i = 0; i < ROUND; i++) {
      CHECK(out[i] >= 0 && out[i] < NUM_WORDS && WORDS[out[i]].theme != TH_COMMAND);
      for (int j = 0; j < i; j++) CHECK(out[i] != out[j]);
      fresh += !hits(p, out[i]);
    }
    CHECK(fresh == ROUND);   // all new at first: there is nothing else
  }
  right(p, W_FROG, DAY0 - 86400); right(p, W_DUCK, DAY0 - 86400);   // two due today
  int8_t out[ROUND]; pickRound(p, d0, 7, out, ROUND);
  CHECK((out[0] == W_FROG || out[0] == W_DUCK) && (out[1] == W_FROG || out[1] == W_DUCK));   // due ones first
  for (int i = 2; i < 5; i++) CHECK(!hits(p, out[i]));   // then three new
  for (int d = 0; d < LEARN_DAYS; d++) for (int w : {W_CAT, W_MOUSE, W_FISH}) right(p, w, DAY0 + (uint32_t)(d - 10) * 86400);
  pickRound(p, d0, 9, out, ROUND);
  int fresh = 0; for (int i = 0; i < ROUND; i++) fresh += !hits(p, out[i]);
  CHECK(fresh >= 1 && fresh <= 3);   // five due first, then new ones; never more than three new
}

// A kid who knows all of the first 48 words: Find it brings new ones, and they are learned like any other.
static void pastTheFirstPack() {
  Save p{}; CHECK(load(PARROT_SAVE_V1, sizeof PARROT_SAVE_V1, p));
  for (int w = 0; w < V1_WORDS; w++) { hits(p, w) = LEARN_DAYS; lastDay(p, w) = (uint16_t)os::dayOf(DAY0); }
  int8_t out[ROUND]; pickRound(p, (uint16_t)os::dayOf(DAY0), 5, out, ROUND);
  for (int i = 0; i < 3; i++) CHECK(out[i] >= V1_WORDS && out[i] < NUM_WORDS);
  for (int d = 0; d < LEARN_DAYS; d++) for (int w : {W_HAT, W_FOX, W_RABBIT}) CHECK(right(p, w, DAY0 + (uint32_t)d * 86400) == (d == LEARN_DAYS - 1));
  CHECK(learnedCount(p) == V1_WORDS + 3 && lineKnown(p, NUM_LINES - 1) && giveSeed(p, NUM_LINES - 1, 20500));
  seal(p); Save q{};
  CHECK(load(&p, sizeof p, q) && learnedCount(q) == V1_WORDS + 3 && q.seeded >> (NUM_LINES - 1) & 1);
}

// Find it's three pictures: one theme, all different.
static void picturesBeside() {
  for (int w = 0; w < NUM_WORDS; w++) for (uint32_t a = 0; a < 8; a++) for (uint32_t b = 0; b < 8; b++) {
    if (WORDS[w].theme == TH_COMMAND) continue;
    int8_t o[2]; pickOthers(w, a, b, o);
    CHECK(o[0] != w && o[1] != w && o[0] != o[1] && WORDS[o[0]].theme == WORDS[w].theme && WORDS[o[1]].theme == WORDS[w].theme);
  }
}

// Playing again the same day: a round has a word already right today only once no other is left, and "More tomorrow!"
// stands from the moment every word still to learn was right today.
static void roundsInADay() {
  Save p{}; eggCame(p, DAY0); hatch(p);
  const uint16_t d0 = (uint16_t)os::dayOf(DAY0);
  int words = 0; for (const Word& w : WORDS) words += w.theme != TH_COMMAND;
  for (int w = 0; w < 5; w++) for (int d = 1; d <= LEARN_DAYS; d++) right(p, w, DAY0 - (uint32_t)d * 86400);   // learned
  int left = words;
  for (uint32_t r = 1; left > 0; r++) {
    int8_t out[ROUND]; pickRound(p, d0, r, out, ROUND);
    int again = 0; for (int8_t w : out) again += !counts(p, w, d0);
    CHECK(again == (left < ROUND ? ROUND - left : 0));
    for (int8_t w : out) { left -= counts(p, w, d0); right(p, w, DAY0); }
    if (left == 0) CHECK(moreTomorrow(p, d0) && !moreTomorrow(p, (uint16_t)(d0 + 1)));
  }
  // still being learned before learned, both before right today
  Save q{}; eggCame(q, DAY0); hatch(q);
  for (int w = 0; w < NUM_WORDS; w++) { hits(q, w) = LEARN_DAYS; lastDay(q, w) = d0; }
  CHECK(!moreTomorrow(q, d0));   // all learned: nothing is waiting
  hits(q, W_CAT) = 2; lastDay(q, W_CAT) = (uint16_t)(d0 - 1);   // not due for a day
  lastDay(q, W_FROG) = (uint16_t)(d0 - 1);
  int8_t out[ROUND]; pickRound(q, d0, 3, out, ROUND);
  CHECK(out[0] == W_CAT && out[1] == W_FROG && !moreTomorrow(q, d0));
  right(q, W_CAT, DAY0); CHECK(!moreTomorrow(q, d0));   // that was its last day
  hits(q, W_CAT) = 1; CHECK(moreTomorrow(q, d0) && !moreTomorrow(q, (uint16_t)(d0 - 5)));   // the clock set back: it counts again
}
static void firstWordToLearn() {
  Save p{}; CHECK(firstToLearn(p) == 0);
  for (int w = 0; w < NUM_WORDS; w++) hits(p, w) = LEARN_DAYS;
  CHECK(firstToLearn(p) == 0);
  const int command = commandWord(0);
  hits(p, command) = 0; CHECK(firstToLearn(p) == command);
  hits(p, W_FROG) = 1; CHECK(firstToLearn(p) == W_FROG);   // commands wait for the dog's tricks
}

static void linesAndSeeds() {
  Save p{}; eggCame(p, DAY0); hatch(p);
  CHECK(pickLine(p, 5) == -1);   // nothing learned: no line
  for (int d = 0; d < LEARN_DAYS; d++) { right(p, W_RED, DAY0 + d * 86400u); right(p, W_BALL, DAY0 + d * 86400u); }
  for (int r = 0; r < 50; r++) { const int l = pickLine(p, (uint32_t)r); CHECK(l >= FREE_LINES && lineKnown(p, l)); }
  const uint16_t d0 = (uint16_t)os::dayOf(DAY0);
  for (int i = 0; i < SEEDS_A_DAY; i++) CHECK(giveSeed(p, 5, d0));
  CHECK(!giveSeed(p, 5, d0) && seedsLeft(p, d0) == 0 && seedsLeft(p, (uint16_t)(d0 + 1)) == SEEDS_A_DAY);
  CHECK(p.seeded & (1u << 5));
}

// Every word, command and line in the 8x8 font's glyphs, and a bubble's two lines wide enough for it (parrot_screen.cpp
// wraps at spaces to 120 px).
static bool drawable(const char* s) {
  for (const uint8_t* c = (const uint8_t*)s; *c; c++) {
    if (*c < 0x80) { if (*c < 32 || *c > 126) return false; continue; }
    const uint32_t u = ((uint32_t)(c[0] & 0x1F) << 6) | (c[1] & 0x3F); c++;
    bool ok = false; for (uint16_t k : gfx::UK_CODES) ok |= k == u;
    if (!ok) return false;
  }
  return true;
}
static bool fits(const char* s) {
  if (gfx::textWidth(s) <= 120) return true;
  const char* sp = strchr(s, ' ');
  for (; sp; sp = strchr(sp + 1, ' ')) {
    char a[64]; snprintf(a, sizeof a, "%.*s", (int)(sp - s), s);
    if (gfx::textWidth(a) <= 120 && gfx::textWidth(sp + 1) <= 120) return true;
  }
  return false;
}
static void content() {
  for (int w = 0; w < NUM_WORDS; w++) {
    CHECK(drawable(WORDS[w].uk) && drawable(WORDS[w].en));
    char two[96]; snprintf(two, sizeof two, "%s! %s!", WORDS[w].uk, WORDS[w].uk); CHECK(fits(two));   // the chick says it twice
    char flip[96]; snprintf(flip, sizeof flip, "%s = %s", WORDS[w].uk, WORDS[w].en); CHECK(fits(flip));
    char one[48]; snprintf(one, sizeof one, "%s!", WORDS[w].uk);   // Find it's narrower bubble: a line each when said twice
    char cap[3] = {one[0], one[1], 0}; utf8::upper(cap); memcpy(one, cap, 2);   // as it is said
    CHECK(WORDS[w].theme == TH_COMMAND || gfx::textWidth(one) <= 92);
    CHECK(gfx::textWidth(WORDS[w].uk) <= 96);   // the words list and a Tell the dog tile
  }
  for (int l = 0; l < NUM_LINES; l++) CHECK(drawable(LINES[l].uk) && fits(LINES[l].uk) && fits(LINES[l].en));
  CHECK(fits("Привіт, WWWWWWWW!"));   // the widest name after hello
}

// Every pattern with every pair of words its slots take, in Ukrainian and in English: whole, drawable, and nearly always
// two lines of the bubble (the screen draws the others again).
static bool twoLines(const char* t) { char ln[3][40]; return gfx::wrap(t, 120, ln, 3) <= 2; }
static void madeLine(const Made& m, int& all, int& longOnes) {
  bool whole = true;
  for (bool english : {false, true}) {
    char t[96]; madeText(m, english, t, sizeof t);
    CHECK(drawable(t) && strlen(t) < sizeof t - 1 && !strchr(t, '{') && !strchr(t, '}') && !strstr(t, "  "));
    for (int s = 0; slotOf(m.pattern, s); s++) CHECK(strstr(t, english ? WORDS[m.word[s]].en : WORDS[m.word[s]].uk));
    for (const char* bad : {" a a", " a e", " a i", " a o", " a u"}) CHECK(!english || !strstr(t, bad));
    whole &= twoLines(t);
  }
  all++; longOnes += !whole;
}
static void everyPair(int i, int& all, int& longOnes) {
  const char k0 = slotOf(i, 0), k1 = slotOf(i, 1);
  CHECK(k0 && k0 != k1 && (!k1 || !slotOf(i, 2)));   // one or two slots, of different kinds
  for (int a = 0; a < NUM_WORDS; a++) for (int b = 0; b < (k1 ? NUM_WORDS : 1); b++)
    if (slotTakes(k0, a) && (!k1 || slotTakes(k1, b))) madeLine({(uint8_t)i, {(uint8_t)a, (uint8_t)b}}, all, longOnes);
}
static void everyMadeLine() {
  int all = 0, longOnes = 0;
  for (int i = 1; i <= NUM_PATTERNS; i++) everyPair(i, all, longOnes);
  CHECK(all > 5000 && longOnes * 10 < all);
  for (int w = 0; w < NUM_WORDS; w++) {   // a word fits one kind of slot; the parrot, colours, numbers and commands none
    int n = 0; for (char k : {'A', 'F', 'C', 'B', 'O', 'T', 'G'}) n += slotTakes(k, w);
    const Theme t = WORDS[w].theme;
    CHECK(n == (w != W_PARROT && t != TH_COMMAND && t != TH_COLOR && t != TH_NUMBER));
  }
  char t[96]; madeText({17, {W_COW, W_UMBRELLA}}, true, t, sizeof t); CHECK(!strcmp(t, "The cow gave me an umbrella. Why?"));
  madeText({17, {W_COW, W_UMBRELLA}}, false, t, sizeof t); CHECK(!strcmp(t, "The корова gave me a парасолька. Why?"));
}
// Made only from learned words, and no pattern again before every other that can be filled.
static int fillable(const Save& p) {   // the patterns said before one comes again
  uint64_t said = 0; Made m{}; int n = 0;
  for (uint32_t r = 1; makeLine(p, r, said, m); r++, n++) {
    if (said & saidBit(m)) return -1;
    if (!said && n) return n;
    said |= saidBit(m);
  }
  return 0;
}
static void makingLines() {
  Save p{}; eggCame(p, DAY0); hatch(p);
  uint64_t said = 0; Made m{};
  CHECK(!makeLine(p, 1, said, m) && !fillable(p));   // nothing learned
  for (int w : {W_COW, W_CHEESE, W_RED, W_PARROT}) hits(p, w) = LEARN_DAYS;
  for (uint32_t r = 0; r < 300; r++) {
    CHECK(makeLine(p, r, said, m) && !(said & saidBit(m)));
    for (int s = 0; slotOf(m.pattern, s); s++) CHECK(m.word[s] == W_COW || m.word[s] == W_CHEESE);
    said |= saidBit(m);
  }
  const int few = fillable(p);
  for (int w = 0; w < NUM_WORDS; w++) hits(p, w) = LEARN_DAYS;
  CHECK(few > 0 && few < NUM_PATTERNS && fillable(p) == NUM_PATTERNS);
}
static void keptLines() {
  Save p{}; CHECK(load(PARROT_SAVE_V1, sizeof PARROT_SAVE_V1, p));
  Made m{}; CHECK(!pickKept(p, 0, m));   // an older save has none
  Save z{}, v2{}; eggCame(z, DAY0); seal(z); CHECK(load(&z, sizeof z, v2) && !pickKept(v2, 0, m));   // nor one of version 2 with the bytes still zero
  for (uint8_t i = 1; i <= KEPT + 1; i++) keep(p, {i, {W_COW, W_HAT}});
  CHECK(p.kept[0].pattern == KEPT + 1 && p.kept[KEPT - 1].pattern == 2);   // the oldest went
  keep(p, {3, {W_COW, W_HAT}});
  CHECK(p.kept[0].pattern == 3 && p.kept[1].pattern == 5 && p.kept[2].pattern == 4 && p.kept[3].pattern == 2);   // kept once
  seal(p); Save q{}; CHECK(load(&p, sizeof p, q) && !memcmp(p.kept, q.kept, sizeof p.kept) && !memcmp(p.hits, q.hits, sizeof p.hits));
  q.kept[0] = {200, {W_COW, W_HAT}}; q.kept[1] = {1, {W_COW, 95}}; q.kept[2] = {1, {200, W_HAT}};   // not this build's: never said
  for (uint32_t r = 0; r < 20; r++) CHECK(pickKept(q, r, m) && m.pattern == 2);
}
static void growingUp() {
  Save p{}; eggCame(p, DAY0); hatch(p);
  for (int w = 0; w < CHATTERBOX_WORDS - 1; w++) hits(p, w) = LEARN_DAYS;
  grow(p); CHECK(lookOf(p) == YOUNG);
  hits(p, W_FOX) = LEARN_DAYS - 1; lastDay(p, W_FOX) = 1;
  CHECK(right(p, W_FOX, DAY0) && lookOf(p) == CHATTERBOX);   // the 50th
}

static void clockNeverSet() {   // day 0 is kept as day 1: one day, not a new one each time
  Save p{}; eggCame(p, 100);
  CHECK(!hatchDue(p, 200) && hatchDue(p, 2 * 86400));
  hatch(p);
  right(p, W_CAT, 100); right(p, W_CAT, 300); right(p, W_CAT, 500);
  CHECK(p.hits[W_CAT] == 1 && !learned(p, W_CAT));
}

int main() {
  clockNeverSet();
  saveRoundTrip(); fromVersion1(); version2AtTheOldSize(); learning(); spacing(); rounds(); pastTheFirstPack(); roundsInADay(); picturesBeside(); firstWordToLearn(); linesAndSeeds(); content();
  everyMadeLine(); makingLines(); keptLines(); growingUp();
  printf("test_parrot: %d checks passed\n", checks);
  return 0;
}
