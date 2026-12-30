// The parrot: a second character in the kid's room, one per kid, kept apart from the dog's Save in its own namespace
// ("parrot", key s<profile id>) in the second store (os/nvs_stores.h), handed over as Pets Club's App::sideStore.
// Pure logic, no rendering: host/test_parrot.cpp exercises it.
//
// The egg comes as a day's gift (instead of that day's parcel) and hatches on any later day; the kid names the chick.
// The parrot has no needs and never goes backward: `look` is the highest look reached and only ever grows. It stays
// when an old dog moves to the farm (nothing here belongs to the dog).
//
// The layout is append-only like every save (apps/porthole/AGENTS.md, hard constraint 4): a new field goes before
// `crc`, VERSION goes up, and load() keeps reading every older size.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "day.h"
#include "parrot_patterns.h"
#include "parrot_words.h"

namespace parrot {
// The looks, in the order the parrot grows through them. Later looks append (the stage table stays open-ended).
enum Look : uint8_t { EGG = 0, CHICK, YOUNG, CHATTERBOX, LOOKS };
// The poses every hatched look has, in sprite order (games/pets-club/tools/art.py).
enum Pose : uint8_t { IDLE = 0, TALK, FLAP, TILT, SLEEP, POSES };

constexpr uint32_t MAGIC = 0x52524150;   // "PARR"
constexpr uint16_t VERSION = 2;          // 2: room for MAX_WORDS words. `kept` needed no 3: its bytes were always zero,
                                         // and an older build then still opens the save after a rollback
constexpr size_t SAVE_V1_SIZE = 196;
constexpr int V1_WORDS = 48;             // the words version 1 kept; the rest are in the *More arrays
constexpr int NAME_BYTES = 12;           // the same as Save::petName: a name is UTF-8, up to 8 letters (ui::NAME_LEN)
constexpr const char* STORE = "parrot";
constexpr int KEPT = 4;                  // the made-up lines the save keeps

// A line the Chatterbox made up: PATTERNS[pattern - 1] with these words in its slots. pattern 0: none.
struct Made { uint8_t pattern, word[2]; };

struct Save {
  uint32_t magic;
  uint16_t version, size;
  uint16_t eggDay;            // the local day the egg came (os::dayOf); 0: no egg yet
  uint8_t hatched;            // 0: still an egg
  uint8_t look;               // the highest Look reached; never lower (a build that lacks it shows a chick till then)
  char name[NAME_BYTES];      // "" until the kid names the chick
  uint8_t hits[V1_WORDS];     // per word: the days it was picked right (capped at 15); LEARN_DAYS = learned
  uint16_t lastDay[V1_WORDS];    // per word: the local day it was last picked right; 0 never
  uint32_t seeded;            // a bit per line (LINES) the kid gave a seed for: it comes back more often
  uint16_t seedDay;           // the local day seedsToday counts
  uint8_t seedsToday;
  uint8_t lang;               // the pack (LANG_UK); 0 before any word
  uint16_t greetDay;          // the local day the parrot last said good morning
  Made kept[KEPT];            // the last made-up lines that got a seed, the newest first; zero in an older save
  uint8_t reserved[2];        // zero
  uint8_t hitsMore[MAX_WORDS - V1_WORDS];       // v2: hits and lastDay of word V1_WORDS on; read both by hits()
  uint16_t lastDayMore[MAX_WORDS - V1_WORDS];   // and lastDay() below
  uint32_t crc;
};
static_assert(offsetof(Save, kept) == 178 && sizeof(Made) == 3, "the kept lines are where 14 reserved bytes were");
static_assert(offsetof(Save, hitsMore) == SAVE_V1_SIZE - 4 && sizeof(Save) == 340, "parrot::Save is append-only");

inline uint8_t& hits(Save& p, int w) { return w < V1_WORDS ? p.hits[w] : p.hitsMore[w - V1_WORDS]; }
inline uint8_t hits(const Save& p, int w) { return w < V1_WORDS ? p.hits[w] : p.hitsMore[w - V1_WORDS]; }
inline uint16_t& lastDay(Save& p, int w) { return w < V1_WORDS ? p.lastDay[w] : p.lastDayMore[w - V1_WORDS]; }
inline uint16_t lastDay(const Save& p, int w) { return w < V1_WORDS ? p.lastDay[w] : p.lastDayMore[w - V1_WORDS]; }

constexpr int LEARN_DAYS = 3;     // right on this many different days: learned
constexpr int YOUNG_WORDS = 10;   // learned words for the Young look
constexpr int CHATTERBOX_WORDS = 50;   // and for the Chatterbox, which makes up lines
constexpr int SEEDS_A_DAY = 5;
constexpr int ROUND = 6;          // words in a Find it round

void seal(Save& p);
// A whole parrot save of a version this build reads, its fields made safe to index the art with. False: none.
bool load(const void* data, size_t n, Save& out);

inline bool hasEgg(const Save& p) { return p.eggDay != 0; }
// The egg comes with the day's gift (the kid has none yet); it hatches on any later day.
inline bool eggDue(const Save& p) { return !hasEgg(p); }
void eggCame(Save& p, uint32_t now);
// The local day as the parrot keeps it: day 0 (a clock never set) is 1, since 0 in the record means "never".
inline uint16_t today(uint32_t now) { const uint16_t d = (uint16_t)os::dayOf(now); return d ? d : 1; }
inline bool hatchDue(const Save& p, uint32_t now) { return hasEgg(p) && !p.hatched && os::newDay(today(now), p.eggDay); }
void hatch(Save& p);
inline bool named(const Save& p) { return p.name[0] != 0; }
void setName(Save& p, const char* name);
inline Look lookOf(const Save& p) { return !p.hatched ? EGG : (Look)p.look; }
inline Look lookFor(int learnedWords) { return learnedWords >= CHATTERBOX_WORDS ? CHATTERBOX : learnedWords >= YOUNG_WORDS ? YOUNG : CHICK; }

// Words (parrot_words.h) are learned by play: a word counts as learned once the kid has picked it right (Find it, Tell
// the dog) on LEARN_DAYS different days. A word got right comes back after a spacing that grows with each right day
// (DUE_DAYS), like Times Cards' boxes; nothing is ever taken away. The parrot grows by learned words.
inline bool learned(const Save& p, int w) { return hits(p, w) >= LEARN_DAYS; }
int learnedCount(const Save& p);
int learningCount(const Save& p);   // got right on some day, not learned yet
int firstToLearn(const Save& p);    // the first word not learned yet, a dog command only after the rest; 0: none
void grow(Save& p);                 // the look its learned words earn, once hatched; never smaller
// The kid picked word w right. Counts once a day; true when that made the word learned. Grows the look.
bool right(Save& p, int w, uint32_t now);
// A word got right before whose spacing is over (or the clock went back past its day).
bool due(const Save& p, int w, uint16_t today);
// A right pick of w counts today: it was not picked right yet.
inline bool counts(const Save& p, int w, uint16_t today) { return !lastDay(p, w) || os::newDay(today, lastDay(p, w)); }
// Find it has taught all it can today: words are on their way, and none left to learn counts before tomorrow.
bool moreTomorrow(const Save& p, uint16_t today);
// Find it's words, never a dog command: those due, up to three new ones, then the others that count today (still being
// learned, learned, more new ones), and only then those already right today. `r` seeds the order.
// Fills out[0..n) with distinct word ids.
void pickRound(const Save& p, uint16_t today, uint32_t r, int8_t* out, int n);
// The two pictures beside word w's: others of its theme, picked by a and b.
void pickOthers(int w, uint32_t a, uint32_t b, int8_t out[2]);
// A line the parrot may say now: every word it needs learned.
bool lineKnown(const Save& p, int line);
// A line to say, a seeded one three times as likely; FREE_LINES' greetings are left to their moments, so with no
// learned line it is -1.
int pickLine(const Save& p, uint32_t r);
// The kind of word the pattern's i-th slot takes (parrot_patterns.h), 0 past its last; pattern counts from 1.
char slotOf(int pattern, int i);
bool slotTakes(char slot, int w);
// A pattern whose slots this kid has learned words for, then its words, all by chance. `said` has a bit per pattern said
// (saidBit()): none comes again until all that can be filled were, and then it starts over. False: not one can be filled.
bool makeLine(const Save& p, uint32_t r, uint64_t& said, Made& out);
inline uint64_t saidBit(const Made& m) { return 1ull << (m.pattern - 1); }
// The line with its words in Ukrainian, or all in English.
void madeText(const Made& m, bool english, char* out, size_t n);
// A seed keeps the line: it goes first, and the oldest of KEPT others goes.
void keep(Save& p, const Made& m);
bool pickKept(const Save& p, uint32_t r, Made& out);   // one of them; false: none this build knows
inline int seedsLeft(const Save& p, uint16_t today) { return p.seedDay == today ? SEEDS_A_DAY - p.seedsToday : SEEDS_A_DAY; }
// A seed after a line: false when today's are gone.
bool giveSeed(Save& p, int line, uint16_t today);
// The morning greeting, once a local day.
inline bool greetDue(const Save& p, uint16_t today) { return p.greetDay != today; }
// Sleeps with the dog; with no dog (it moved to the farm) by the clock's night, unless the kid picked daylight.
inline bool asleep(bool dogAsleep, bool hasDog, bool night) { return hasDog ? dogAsleep : night; }
}  // namespace parrot
