// Self-check for the pet simulation. Run: make test
// One pup's life, in order: each step starts from the state the previous one left.
#include "host/check.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "games/pets-club/pet.h"
#include "games/pets-club/content.h"
#include "games/pets-club/game.h"
#include "games/pets-club/books.h"
#include "games/pets-club/puzzles.h"
#include "games/pets-club/sprites.h"

static const uint32_t day0 = 1790000000u - (1790000000u % 86400u) + 10 * 3600;  // 10:00

static void decayAndGrowth(Save& s) {
  pet::adopt(s, day0, "Sam", "Biscuit");
  assert(pet::valid(s));
  assert(s.food == 70 && s.streak == 1);

  // 3 hours online awake: food -12, fun -9, energy -15
  uint32_t ev = pet::simulate(s, day0 + 3 * 3600, true);
  assert(s.food == 58); assert(s.fun == 71); assert(s.energy == 75); (void)ev;

  // Offline for 3 days: decay capped at 12h and floored; nights put the dog to sleep and restore energy
  pet::simulate(s, day0 + 3 * 86400, false);
  assert(s.food >= pet::FLOOR_FOOD && s.food <= 58);
  assert(s.fun >= pet::FLOOR_FUN);
  assert(s.energy >= 75);
  assert(pet::ageDays(s, day0 + 3 * 86400) == 3 && pet::stageFor(s, day0 + 3 * 86400) == STAGE_PUPPY);
  assert(pet::stageFor(s, day0 + 4 * 86400) == STAGE_DOG);
  assert(pet::stageFor(s, day0 + 10 * 86400) == STAGE_GROWN);
  assert(pet::ageDays(s, day0 - 3 * 86400) == 0);   // a clock set to before the adoption: day 1, not "day -2"
}

static void feeding(Save& s, uint32_t t) {
  // Feeding: kibble +35, capped at 100, refused when full
  s.asleep = 0; s.food = 50; int d = 0;
  assert(pet::feed(s, t, FOOD_KIBBLE, &d) && s.food == 85 && d == 35);
  assert(pet::feed(s, t, FOOD_KIBBLE, &d) && s.food == 100);
  assert(!pet::feed(s, t, FOOD_KIBBLE, &d));
  // treats capped at 3/day
  s.food = 10; assert(pet::feed(s, t, FOOD_COOKIE, &d)); assert(pet::feed(s, t, FOOD_COOKIE, &d)); assert(pet::feed(s, t, FOOD_COOKIE, &d));
  assert(!pet::feed(s, t, FOOD_COOKIE, &d));

  // Poop shows up after a meal, cleaning reschedules
  pet::simulate(s, t + 3 * 3600, true);
  assert(s.poop == 1);
  assert(pet::cleanPoop(s, t + 3 * 3600) && s.poop == 0 && s.nextPoopAt > t + 3 * 3600 + pet::POOP_MIN_SEC - 1);
}

static void bondAndTricks(Save& s, uint32_t t) {
  // Bond daily cap
  s.bond = 0; s.bondToday = 0; s.bondDay = 0;
  for (int i = 0; i < 50; i++) pet::addBond(s, t, 10);
  assert(s.bond == pet::BOND_DAILY_CAP);
  assert(pet::hearts(s) == 1);

  // Tricks: one lesson per day, 3 lessons to learn
  assert(pet::trickAvailable(s, 0) && !pet::trickLearned(s, 0));
  pet::trickLessonPassed(s, t, 0); assert(pet::trickLessonToday(s, t, 0));
  pet::trickLessonPassed(s, t + 86400, 0); pet::trickLessonPassed(s, t + 2 * 86400, 0);
  assert(pet::trickLearned(s, 0));
  assert(!pet::trickAvailable(s, 7));
}

static void giftsStreakReading(Save& s, uint32_t t) {
  // Gifts: one per calendar day; treats, a hat on every third (books are all on the shelf, none comes as a gift)
  uint32_t g0 = t + 86400; s.lastGiftDay = (uint16_t)pet::dayIndex(g0) - 1;
  assert(pet::giftReady(s, g0));
  pet::Gift g = pet::openGift(s, g0); assert(g.kind == pet::GIFT_TREATS);
  assert(!pet::giftReady(s, g0));
  g = pet::openGift(s, g0 + 86400); assert(g.kind == pet::GIFT_TREATS);
  g = pet::openGift(s, g0 + 2 * 86400); assert(g.kind == pet::GIFT_HAT && (s.hatsMask & (1u << g.index)));

  // Streak: consecutive days increment, a gap resets
  s.streak = 1; s.lastPlayDay = (uint16_t)pet::dayIndex(t);
  pet::touchDay(s, t + 86400); assert(s.streak == 2);
  pet::touchDay(s, t + 86400 + 100); assert(s.streak == 2);
  pet::touchDay(s, t + 4 * 86400); assert(s.streak == 1);

  // Reading
  int before = s.booksRead; pet::bookFinished(s, t, true, true); pet::bookFinished(s, t, false, false);
  assert(s.booksRead == before + 1 && (s.stickersMask & (1u << ST_FIRST_STORY)));

  // Save integrity
  pet::seal(s); assert(pet::valid(s)); s.food ^= 1; assert(!pet::valid(s)); s.food ^= 1; pet::seal(s);
}

static_assert(sizeof(Save::wallNames[0]) == sizeof(Save::petName), "a wall frame holds the whole pet name");

// An older blob: the first n - 4 bytes of s under its version, with a good CRC.
static void oldBlob(uint8_t* out, const Save& s, size_t n, uint16_t ver) {
  memcpy(out, &s, n - 4);
  uint16_t size = (uint16_t)n; memcpy(out + 4, &ver, 2); memcpy(out + 6, &size, 2);
  uint32_t crc = pet::crc32(out, n - 4); memcpy(out + n - 4, &crc, 4);
}

// v1 blob (140 bytes, version 1) migrates: old fields keep their values, new fields are zero, age unknown
static void saveV1(const Save& s) {
  uint8_t v1[SAVE_V1_SIZE]; oldBlob(v1, s, sizeof v1, 2);
  Save m; assert(!pet::loadBlob(v1, sizeof v1, m));                // 140 bytes claiming v2: rejected, even with a good CRC
  oldBlob(v1, s, sizeof v1, 1);
  assert(pet::loadBlob(v1, sizeof v1, m));
  assert(pet::valid(m) && m.version == SAVE_VERSION && m.size == sizeof(Save));
  assert(!strcmp(m.petName, "Biscuit") && m.booksRead == s.booksRead && m.bond == s.bond && m.hasDog == 1);
  assert(m.kidAge == 0 && m.pin == 0 && m.restUntil == 0);
  v1[20] ^= 1; assert(!pet::loadBlob(v1, sizeof v1, m));          // corrupted v1 rejected
  assert(pet::loadBlob(&s, sizeof s, m) && m.streak == s.streak);   // current-version round trip
  assert(!pet::loadBlob(&s, 17, m));
}

// v2 blob (156 bytes, version 2) migrates: it still has its dog, a Golden pup, and an empty wall
static void saveV2Migrates(const Save& s) {
  uint8_t v2[SAVE_V2_SIZE]; oldBlob(v2, s, sizeof v2, 2);
  Save m; assert(pet::loadBlob(v2, sizeof v2, m));
  assert(pet::valid(m) && m.version == SAVE_VERSION && m.size == sizeof(Save));
  assert(m.breed == 0 && m.hasDog == 1 && m.wallCount == 0 && m.dogsRaised == 0 && m.streak == s.streak);
  assert(!strcmp(m.petName, s.petName) && m.kidAge == s.kidAge && m.playSec == s.playSec);
  v2[20] ^= 1; assert(!pet::loadBlob(v2, sizeof v2, m));          // corrupted v2 rejected
  oldBlob(v2, s, sizeof v2, 3); assert(!pet::loadBlob(v2, sizeof v2, m));   // a v2 size must say v2, even with a good CRC
}

// v3 blob (212 bytes, before puzzles and little reads) migrates: the farm's own fields stay as they were (an empty
// room stays empty), puzzles and reads start from the kid's age with nothing to review.
static void saveV3Migrates(Save s) {
  s.hasDog = 0; s.wallCount = 2; s.breed = 4;
  uint8_t v3[SAVE_V3_SIZE]; oldBlob(v3, s, sizeof v3, 3);
  Save m; assert(pet::loadBlob(v3, sizeof v3, m));
  assert(pet::valid(m) && m.version == SAVE_VERSION && m.size == sizeof(Save));
  assert(m.hasDog == 0 && m.wallCount == 2 && m.breed == 4 && !strcmp(m.petName, s.petName) && m.hatsMask == s.hatsMask);
  assert(!m.puzzleLevels[0] && !m.puzzleReviewCount && !m.readLevel && !m.readsRight && !m.puzzlesRight && !m.puzzleReviews[0].due);
  v3[30] ^= 1; assert(!pet::loadBlob(v3, sizeof v3, m));          // corrupted v3 rejected
  oldBlob(v3, s, sizeof v3, 2); assert(!pet::loadBlob(v3, sizeof v3, m));   // a v3 size must say v3
  Save bad = s; bad.hasDog = 1; pet::seal(bad);                    // damaged v5 bytes are made safe once, on load
  bad.readLevel = 77; bad.readStreak = 9; bad.puzzleReviewCount = 200; pet::seal(bad);
  assert(pet::loadBlob(&bad, sizeof bad, m) && m.readLevel == pet::READ_LEVELS && m.readStreak == 0 && m.puzzleReviewCount == PUZZLE_REVIEWS);
}

// v4 blob (288 bytes, before the two bookshelves) migrates: every field keeps its value, the old 32-bit mask of
// English books read becomes the first bits of booksEn (same indices), no Ukrainian book is read.
static void saveV4Migrates(Save s) {
  s.booksDoneMask = 0x80000005u; s.readLevel = 3; s.puzzleReviewCount = 1; s.puzzleReviews[0].due = 77;
  uint8_t v4[SAVE_V4_SIZE]; oldBlob(v4, s, sizeof v4, 4);
  Save m; assert(pet::loadBlob(v4, sizeof v4, m));
  assert(pet::valid(m) && m.version == SAVE_VERSION && m.size == sizeof(Save) && m.readLevel == 3 && m.puzzleReviews[0].due == 77);
  assert(m.booksEn[0] == 0x05 && m.booksEn[1] == 0 && m.booksEn[2] == 0 && m.booksEn[3] == 0x80 && !m.booksEn[4]);
  for (uint8_t b : m.booksUk) assert(!b);
  for (uint8_t b : m.reserved4) assert(!b);
  v4[30] ^= 1; assert(!pet::loadBlob(v4, sizeof v4, m));          // corrupted v4 rejected
  oldBlob(v4, s, sizeof v4, 3); assert(!pet::loadBlob(v4, sizeof v4, m));   // a v4 size must say v4
}

// The shop lives in bytes that were reserved in v4 and always zero: an older v4 save has nothing bought and wears the
// Red Collar; a collar past COLLARS loads as the Red one.
static void shopFieldsStartEmpty(Save s) {
  assert(!s.collar && !s.collarsOwned && !s.lastBuyDay && !s.lastBuyItem);
  Save m, bad = s; bad.collar = 200; pet::seal(bad);
  assert(pet::loadBlob(&bad, sizeof bad, m) && m.collar == 0);
}

// Every collar is a real recolor with a name and a price; the Red one is free and the locked ones name real stickers.
static void collarTable() {
  assert(COLLARS[0].price == 0 && COLLARS[0].band == C_RED && COLLARS[0].tag == C_GOLD && COLLARS[0].needs < 0);
  for (int i = 1; i < NUM_COLLARS; i++) {
    assert(COLLARS[i].name && COLLARS[i].price > 0 && shopPrice(COLLARS[i].price) >= 1 && COLLARS[i].needs < NUM_STICKERS);
    assert(COLLARS[i].band != C_RED || COLLARS[i].band2 != C_RED);   // each looks different from the free one
  }
  assert(shopPrice(0) == 0 && shopPrice(3) >= 1);
}

static void shelterPupStartsFresh(Save& s, uint32_t now) {
  pet::adoptFromShelter(s, now, 3, "Choco");
  assert(pet::valid(s) && s.hasDog == 1 && s.breed == 3 && !strcmp(s.petName, "Choco"));
  assert(s.trickProgress[0] == 0 && s.bond == 0 && s.asleep == 0 && s.stage == STAGE_PUPPY && pet::ageDays(s, now) == 0);
  assert(s.hat == 0);   // the old dog's hat stays with the old dog
  assert(s.food == 70 && s.fun == 80 && s.energy == 90 && s.clean == 100);
  assert(s.stickersMask == 0x5 && s.hatsMask == 3 && s.wallCount == 1 && s.dogsRaised == 1);
}

// Right after retire, before any shelter pup: the empty room is calm (no sleep, mess or want), and the dog's own
// fields, its hat too, wait in the save for Bring back.
static void retiredRoomIsCalm(const Save& s) {
  assert(s.asleep == 0 && s.poop == 0 && s.dirty == 0 && s.want == WANT_NONE && s.hat == 2);
  assert(!strcmp(s.petName, "Connor") && s.bond == 900 && s.trickProgress[0] == 3 && s.stage == STAGE_GROWN);
}

// The farm: the dog moves on, the kid keeps everything they earned, the next pup starts fresh.
static void retireKeepsKidProgress() {
  Save s; pet::adopt(s, day0, "Sam", "Connor");
  s.stickersMask = 0x5; s.hatsMask = 3; s.hat = 2; s.booksRead = 7; s.trickProgress[0] = 3; s.bond = 900; s.asleep = 1;
  s.poop = 1; s.dirty = 1; s.want = WANT_SLEEP; s.stage = STAGE_GROWN;
  const uint32_t now = day0 + 31 * 86400;
  assert(!pet::canRetire(s, day0 + 29 * 86400) && pet::canRetire(s, day0 + 30 * 86400) && pet::canRetire(s, now));
  pet::retire(s, now);
  assert(pet::valid(s) && !pet::canRetire(s, now + 60 * 86400));
  assert(s.stickersMask == 0x5 && s.hatsMask == 3 && s.booksRead == 7 && s.streak == 1 && !strcmp(s.kidName, "Sam"));
  assert(s.hasDog == 0 && s.wallCount == 1 && !strcmp(s.wallNames[0], "Connor") && s.dogsRaised == 1);
  retiredRoomIsCalm(s);
  shelterPupStartsFresh(s, now);
}
// Bring back undoes retire until a pup is adopted: the same dog (name, breed, age, tricks, bond, stats) and the wall
// as it was; the empty room's days are not time away. Only a full wall differs: the oldest frame retire took down
// stays down.
static Save dogWithWall(int frames) {   // frames shelter dogs on the wall, then Rex the Corgi at home with a past
  Save s; pet::adopt(s, day0, "Sam", "A");
  const char* names[] = {"A", "B", "C", "D"};
  for (int i = 0; i < frames; i++) { if (i) pet::adoptFromShelter(s, day0, (uint8_t)i, names[i]); pet::retire(s, day0); }
  pet::adoptFromShelter(s, day0, 5, "Rex");
  s.stage = STAGE_GROWN; s.bond = 640; s.trickProgress[2] = 3; s.trickLastDay[2] = 7; s.food = 55; s.fun = 33; s.energy = 41;
  s.clean = 62; s.hat = 1; pet::seal(s);
  return s;
}
static void sameDog(const Save& a, const Save& b) {
  assert(!strcmp(a.petName, b.petName) && a.breed == b.breed && a.adoptedAt == b.adoptedAt && a.stage == b.stage);
  assert(a.bond == b.bond && !memcmp(a.trickProgress, b.trickProgress, sizeof a.trickProgress));
  assert(!memcmp(a.trickLastDay, b.trickLastDay, sizeof a.trickLastDay));
  assert(a.food == b.food && a.fun == b.fun && a.energy == b.energy && a.clean == b.clean);
}
static void bringBackRestores() {
  const uint32_t t = day0 + 40 * 86400, later = t + 3 * 86400;
  Save s = dogWithWall(2); const Save before = s;
  assert(!pet::canBringBack(s) && !pet::bringBack(s, t));   // a dog at home: nothing to bring back
  pet::retire(s, t);
  assert(pet::canBringBack(s) && s.wallCount == 3 && s.dogsRaised == 3);
  Save m; assert(pet::loadBlob(&s, sizeof s, m) && !memcmp(&m, &s, sizeof m));   // a restart keeps the empty room whole
  assert(pet::simulate(m, later, false) == pet::EV_NONE);
  assert(pet::bringBack(m, later) && pet::valid(m) && m.hasDog == 1 && m.lastSeen == later && m.hat == 1);
  sameDog(m, before); assert(pet::ageDays(m, later) == pet::ageDays(before, later));
  assert(m.wallCount == before.wallCount && m.dogsRaised == before.dogsRaised);
  assert(!memcmp(m.wallNames, before.wallNames, sizeof m.wallNames) && !memcmp(m.wallBreeds, before.wallBreeds, sizeof m.wallBreeds));
  assert(m.nextPoopAt > later && !(pet::simulate(m, later + 60, true) & pet::EV_POOPED) && m.food >= 54 && m.poop == 0);
  assert(!pet::bringBack(m, later));   // once
}
static void adoptionEndsBringBack() {
  Save m = dogWithWall(1); pet::retire(m, day0); pet::adoptFromShelter(m, day0, 3, "Choco");
  assert(!pet::canBringBack(m) && !pet::bringBack(m, day0) && !strcmp(m.petName, "Choco") && m.bond == 0);
}
// A pup adopted the same day the old dog used up its cookies and pats gets its own: a treat, and bond from a pat.
static void shelterPupGetsTodaysCare() {
  const uint32_t t = day0 + 31 * 86400; int d = 0;
  Save s; pet::adopt(s, day0, "Sam", "Connor"); pet::touchDay(s, t);
  s.food = 10; for (int i = 0; i < 3; i++) assert(pet::feed(s, t, FOOD_COOKIE, &d));
  for (int i = 0; i < 20; i++) assert(pet::petDog(s, t));
  assert(!pet::feed(s, t, FOOD_COOKIE, &d) && s.petsToday == 20);
  pet::retire(s, t); pet::adoptFromShelter(s, t, 3, "Choco");
  s.food = 10; assert(pet::feed(s, t, FOOD_COOKIE, &d));
  const uint16_t bond = s.bond; assert(pet::petDog(s, t) && s.bond == bond + 1);
}
// A full wall: retire took the oldest frame (A) down to hang Rex, and Bring back does not hang it again.
static void bringBackOntoFullWall() {
  Save f = dogWithWall(WALL_SLOTS); pet::retire(f, day0);
  assert(f.wallCount == WALL_SLOTS && !strcmp(f.wallNames[0], "B") && !strcmp(f.wallNames[3], "Rex"));
  assert(pet::bringBack(f, day0) && f.wallCount == WALL_SLOTS - 1 && f.dogsRaised == WALL_SLOTS);
  for (int i = 0; i < WALL_SLOTS - 1; i++) assert(f.wallBreeds[i] == i + 1);
  assert(!strcmp(f.wallNames[0], "B") && !strcmp(f.wallNames[2], "D") && f.wallNames[3][0] == 0 && !strcmp(f.petName, "Rex"));
}
// The clock ran ahead (a wrong date) when a gift was opened, then was put right: today's gift still comes.
static void giftAfterClockSetBack() {
  Save s; pet::adopt(s, day0, "Sam", "Rex");
  pet::openGift(s, day0 + 400 * 86400);
  assert(!pet::giftReady(s, day0 + 400 * 86400) && pet::giftReady(s, day0 + 86400));
  pet::openGift(s, day0 + 86400); assert(!pet::giftReady(s, day0 + 86400) && pet::giftReady(s, day0 + 2 * 86400));
}

// The wall keeps the last four dogs, oldest first; dogsRaised counts them all.
static void wallRollsAtFour() {
  Save s; pet::adopt(s, day0, "Sam", "A");
  const char* names[] = {"A", "B", "C", "D", "E"};
  for (int i = 0; i < 5; i++) {
    if (i) pet::adoptFromShelter(s, day0, (uint8_t)i, names[i]);
    pet::retire(s, day0);
  }
  pet::retire(s, day0);   // no dog: nothing to put on the wall
  assert(s.wallCount == WALL_SLOTS && s.dogsRaised == 5);
  for (int i = 0; i < WALL_SLOTS; i++) assert(!strcmp(s.wallNames[i], names[i + 1]) && s.wallBreeds[i] == i + 1);
}

// An empty room (dog on the farm, no pup yet) stands still: nothing grows, decays or poops.
static void simulateEmptyRoom() {
  Save s; pet::adopt(s, day0, "Sam", "Connor"); pet::retire(s, day0);
  const Save before = s;
  const uint32_t later = day0 + 7 * 86400;
  assert(pet::simulate(s, later, false) == pet::EV_NONE);
  assert(s.lastSeen == later && s.stage == before.stage && s.poop == 0);
  assert(s.food == before.food && s.fun == before.fun && s.energy == before.energy && s.clean == before.clean);
}

static void breedSurvivesRoundTrip() {
  Save s; pet::adopt(s, day0, "Sam", "Connor"); pet::retire(s, day0); pet::adoptFromShelter(s, day0, 5, "Waffles");
  Save m; assert(pet::loadBlob(&s, sizeof s, m));
  assert(m.breed == 5 && m.hasDog == 1 && m.wallCount == 1 && !strcmp(m.wallNames[0], "Connor") && m.dogsRaised == 1);
  pet::retire(s, day0); assert(pet::loadBlob(&s, sizeof s, m) && m.hasDog == 0 && m.wallBreeds[1] == 5);
}

// A crc-valid v3 blob with bytes past the art and the wall loads safe: every reader indexes with them unchecked.
static void corruptFieldsLoadSafe() {
  Save s; pet::adopt(s, day0, "Sam", "Rex");
  s.breed = 200; s.wallBreeds[2] = 99; s.wallCount = 9; s.hasDog = 7; s.hat = NUM_HATS; s.stage = 9; pet::seal(s);
  Save m; assert(pet::loadBlob(&s, sizeof s, m) && pet::valid(m));
  assert(m.breed == 0 && m.wallBreeds[2] == 0 && m.wallCount == WALL_SLOTS && m.hasDog == 1);
  assert(m.hat == 0 && m.stage == STAGE_GROWN);   // SPR_HATS and the stats card's stage names
}

// The clock is set back to before the dog grew: it stays grown, with no second "grew up" card.
static void clockSetBackKeepsStage() {
  Save s; pet::adopt(s, day0, "Sam", "Rex");
  assert((pet::simulate(s, day0 + 5 * 86400, false) & pet::EV_STAGE_UP) && s.stage == STAGE_DOG);
  pet::simulate(s, day0 + 86400, false);   // the first tick after the correction only moves lastSeen back
  assert(!(pet::simulate(s, day0 + 86400 + 60, true) & pet::EV_STAGE_UP) && s.stage == STAGE_DOG);
  assert(!(pet::simulate(s, day0 + 5 * 86400, false) & pet::EV_STAGE_UP) && s.stage == STAGE_DOG);
  assert((pet::simulate(s, day0 + 10 * 86400, false) & pet::EV_STAGE_UP) && s.stage == STAGE_GROWN);
}

// No game punishes absence: the mess made while away takes the dog's coat down to the floor, never under it; with the
// kid there it costs the full 15. And after a clock set back the mess is as old as now, not days old.
static void awayMessKeepsTheFloor() {
  Save s; pet::adopt(s, day0, "Sam", "Rex");
  s.clean = 25; s.nextPoopAt = day0 + 3600;
  pet::simulate(s, day0 + 7 * 86400, false);
  assert(s.poop == 1 && s.clean == pet::FLOOR_CLEAN);
  Save here; pet::adopt(here, day0, "Sam", "Rex");
  here.clean = 25; here.nextPoopAt = day0;
  assert((pet::simulate(here, day0 + 120, true) & pet::EV_POOPED) && here.clean == 10);
  pet::simulate(here, day0 - 86400, true);   // the clock is put back a day
  assert(here.poopSince == day0 - 86400 && pet::computeWant(here, day0 - 86400 + 60) != WANT_POOP);
  const uint8_t fun = here.fun;
  pet::dropCarry(); pet::simulate(here, day0 - 86400 + 300, true);   // five minutes: a quarter point of fun, not a whole one
  assert(here.fun == fun);
}

// Word Fetch draws with `rnd % nc`: every age's word lengths, once widened down to three letters, must hold a word.
static void wordsForEveryAge() {
  for (int age = 5; age <= 10; age++) {
    int lo, hi, n = 0; pet::wordLenRange(age, lo, hi);
    for (int i = 0; i < NUM_WORDS; i++) { const int len = (int)strlen(WORDS[i].word); n += len >= 3 && len <= hi; }
    assert(lo >= 3 && n > 0);
  }
}

static void levels(const Save& s) {
  // spelling word lengths by age (stories follow the reading rating now: host/test_pets_books.cpp)
  { int lo, hi; pet::wordLenRange(6, lo, hi); assert(lo == 3 && hi == 4); pet::wordLenRange(9, lo, hi); assert(lo == 6 && hi == 8); }
  (void)s;
}

// 22:00 in the game: Auto (AppEnter::daylight false) is night; a sun picked on the launcher is day, with no stars.
static void dayOnPickedLight() {
  static Game g; const Profile kid = {0, "Sam", 0, 8, 0}; const SaveSlot none = {nullptr, 0};
  const uint32_t night = day0 + 12 * 3600;
  g.enter({&kid, &kid, &none, 1, night, 0}); assert(g.tint() == TINT_NIGHT && g.nightSky());
  g.enter({&kid, &kid, &none, 1, night, 0, true}); assert(g.tint() == TINT_DAY && !g.nightSky());
}

// A Corgi (5) draws as itself at home, not as the Golden pup.
static void homeFrame(uint8_t breed, uint8_t* out) {
  static Game g; const Profile kid = {0, "Sam", 0, 8, 0};
  Save s; pet::adopt(s, day0, "Sam", "Rex"); s.breed = breed; pet::seal(s);
  const SaveSlot slot = {&s, sizeof s};
  g.enter({&kid, &kid, &slot, 1, day0, 0}); g.update(day0, 2000, Input{}); g.render();   // past the splash: home
  memcpy(out, gfx::fb, sizeof gfx::fb);
}
// Every book's question, both languages: its answers sit whole on the glass and off the forward arrow's spot, where a
// kid tapping on through the last page taps again, or that spot swallows the question's first press there.
static void questionsClearTheArrow() {
  static Game g; const Profile kid = {0, "Sam", 0, 8, 0};
  Save s; pet::adopt(s, day0, "Sam", "Rex"); pet::seal(s);
  const SaveSlot slot = {&s, sizeof s};
  g.enter({&kid, &kid, &slot, 1, day0, 0}); g.update(day0, 2000, Input{});
  char cmd[24]; int swallowing = 0;
  for (int l = 0; l < 2; l++)
    for (int n = 0; n < books::count((books::Lang)l); n++) {
      snprintf(cmd, sizeof cmd, "ask %s%d", l ? "uk" : "en", n); g.debugCmd(cmd);
      assert(&g.debugBook() == &books::at((books::Lang)l, n));
      bool sw = false;
      if (!g.questionClearsArrow(&sw)) { printf("question of %s book %d: an answer on the arrow's spot\n", l ? "uk" : "en", n); assert(false); }
      swallowing += sw;
    }
  // Only books with an answer too wide for the narrow box (4 on 2026-12-10): a new one means rewording it shorter.
  if (swallowing > 4) { printf("%d questions keep an answer on the arrow's spot (at most 4)\n", swallowing); assert(false); }
}
// Demo mode: no parcel, no name, no house. Past the splash a guest is home with a Golden pup, Connor.
static void demoAdoptsAtOnce() {
  static Game g; const Profile kid = {0, "Guest", 0, 8, 0};
  const SaveSlot none = {nullptr, 0};
  AppEnter e{&kid, &kid, &none, 1, day0, 0};
  e.demo = true;
  g.enter(e); g.update(day0, 2000, Input{});
  assert(!strcmp(g.screenName(), "home"));
  const void* data; size_t len; Save s;
  assert(g.takeSave(&data, &len, true) && pet::loadBlob(data, len, s));
  assert(s.hasDog && s.breed == 0 && !strcmp(s.petName, "Connor") && !strcmp(s.kidName, "Guest"));
}
static void breedDraws() {
  static uint8_t golden[sizeof gfx::fb], corgi[sizeof gfx::fb];
  homeFrame(0, golden); homeFrame(5, corgi);
  assert(memcmp(golden, corgi, sizeof golden));
}

// The walk steps through all four frames in order and loops; the idle holds, breathes and blinks only now and then.
static void dogCycles() {
  const int walk[] = {P_WALK0, P_WALK1, P_WALK2, P_WALK3, P_WALK0};
  for (int i = 0, ms = 0; i < 5; i++, ms += i % 2 ? 150 : 120) assert(dogcycle::walk(ms) == walk[i]);
  int blinks = 0, rest = 0;
  for (uint32_t ms = 0; ms < 4200; ms += 10) { int p = dogcycle::rest(ms); blinks += p == P_BLINK; rest += p == P_IDLE0; }
  assert(blinks == 12 && rest > 200 && dogcycle::rest(4200) == P_IDLE0);
}

// A dog that falls asleep at 16:00 and moves to the farm leaves the room in daylight: the night tint follows the dog.
static Tint homeTintAt1600(bool retired) {
  static Game g; const Profile kid = {0, "Sam", 0, 8, 0};
  const uint32_t t = day0 + 6 * 3600;
  Save s; pet::adopt(s, t, "Sam", "Rex"); pet::setAsleep(s, t, true); s.energy = 20;   // too tired to wake by itself
  if (retired) pet::retire(s, t);
  pet::seal(s);
  const SaveSlot slot = {&s, sizeof s};
  g.enter({&kid, &kid, &slot, 1, t, 0}); g.update(t, 2000, Input{});
  assert(!strcmp(g.screenName(), "home"));
  return g.tint();
}
static void retiredSleeperLeavesDay() { assert(homeTintAt1600(false) == TINT_NIGHT && homeTintAt1600(true) == TINT_DAY); }

// The week's streak sticker comes with the day's first touch, the empty room's too: its card shows no dog.
static int celebrateDogInk(bool retired) {
  static Game g; const Profile kid = {0, "Sam", 0, 8, 0};
  const uint32_t t = day0 + 7 * 86400;
  Save s; pet::adopt(s, day0, "Sam", "Rex"); s.streak = 6; s.lastPlayDay = (uint16_t)(pet::dayIndex(t) - 1);
  if (retired) pet::retire(s, t);
  pet::seal(s);
  const SaveSlot slot = {&s, sizeof s};
  g.enter({&kid, &kid, &slot, 1, t, 0}); g.update(t, 2000, Input{});   // past the splash: home
  Input press; press.down = press.pressed = true; press.x = 80; press.y = 150;
  g.update(t, 3000, press); g.render();
  assert(!strcmp(g.screenName(), "celebrate"));
  int ink = 0;   // under the card, where the dog stands: anything but the night sky, its stars and the confetti
  for (int y = 100; y < 134; y++) for (int x = 50; x < 110; x++) { const uint8_t c = gfx::fb[y * gfx::W + x]; ink += c != C_NAVY && (c < C_RED || c > C_PEACH); }
  return ink;
}
// The parcel opens on every tap: one right after the splash's own tap or right after the splash moved on by itself.
static bool parcelOpens(uint32_t splashTapMs, uint32_t parcelMs) {
  static Game g; const Profile kid = {0, "Sam", 0, 8, 0}; const SaveSlot none = {nullptr, 0};
  g.enter({&kid, &kid, &none, 1, day0, 0});
  Input tap; tap.pressed = tap.tap = tap.released = true; tap.x = tap.downX = 80; tap.y = tap.downY = 120;
  g.update(day0, 100, Input{}); g.update(day0, splashTapMs, splashTapMs < 1800 ? tap : Input{});
  assert(!strcmp(g.screenName(), "intro"));
  tap.x = tap.downX = 80; tap.y = tap.downY = 92;   // on the parcel
  g.update(day0, splashTapMs + parcelMs, tap);
  g.update(day0, splashTapMs + parcelMs + 1000, tap);   // "tap to pick": the parcel opened
  return !strcmp(g.screenName(), "shelter");
}
static void parcelTapsCount() { for (const uint32_t ms : (const uint32_t[]){40, 300, 600}) assert(parcelOpens(500, ms) && parcelOpens(1850, ms)); }
static void emptyRoomCelebratesWithoutDog() { assert(celebrateDogInk(false) > 0 && celebrateDogInk(true) == 0); }
// A buzzer pattern ends at its last pair: the firmware asks soundOn() every frame, and one read past its end plays
// whatever lies after it in memory. The streak card's fanfare is 25 ms three times, 40 ms apart, then 70: 145 ms of
// sound, all of it in the first 265 ms.
static void fanfareEnds() {
  static Game g; const Profile kid = {0, "Sam", 0, 8, 0};
  const uint32_t t = day0 + 7 * 86400;
  Save s; pet::adopt(s, day0, "Sam", "Rex"); s.streak = 6; s.lastPlayDay = (uint16_t)(pet::dayIndex(t) - 1); pet::seal(s);
  const SaveSlot slot = {&s, sizeof s};
  g.enter({&kid, &kid, &slot, 1, t, 0}); g.update(t, 2000, Input{});
  Input press; press.down = press.pressed = true; press.x = 80; press.y = 150;
  g.update(t, 3000, press);   // the day's first touch: the card, and its fanfare from ms 3000
  assert(!strcmp(g.screenName(), "celebrate"));
  int on = 0, late = 0;
  for (uint32_t ms = 3000; ms < 13000; ms++) { const bool beep = g.soundOn(ms); on += beep; late += beep && ms >= 3265; }
  assert(on == 145 && late == 0);
}

// A long habit's press on the farm's Yes: Go home, then Bring back in the empty room (after a restart too) puts the
// same dog home (its age, tricks and stats, and the wall as it was) and asks for the one-second checkpoint.
struct Finger {   // frames of 20 ms through the real InputTracker, the clock standing still (no tick, no decay)
  Game& g; uint32_t now, ms = 2000; InputTracker tr; bool draw = false;   // draw: render each frame (home's buttons act there)
  void hold(bool down, int x, int y, uint32_t dur) {
    for (uint32_t e = 0; e < dur; e += 20) { ms += 20; g.update(now, ms, tr.step(down, x, y, ms)); if (draw) g.render(); }
  }
  void tap(int x, int y) { hold(true, x, y, 60); hold(false, x, y, 500); }
};
static Save taken(Game& g) { const void* d = nullptr; size_t n = 0; assert(g.takeSave(&d, &n, true) && n == sizeof(Save)); Save s; memcpy(&s, d, n); return s; }
static void enterAt(Game& g, const Save& s, uint32_t t) {
  static const Profile kid = {0, "Sam", 0, 8, 0}; const SaveSlot slot = {&s, sizeof s};
  g.enter({&kid, &kid, &slot, 1, t, 0}); g.update(t, 2000, Input{});
}
// A first pup: the parcel, the kennels (from the Golden pup for everyone), its name, the house. Every kind comes home.
static void toFirstKennel(Game& g, Finger& f, int x = 80, int y = 136) {
  static const Profile kid = {0, "Sam", 0, 8, 0}; static const SaveSlot none = {nullptr, 0};
  f.ms = 0; g.enter({&kid, &kid, &none, 1, day0, 0});
  f.hold(false, 0, 0, 2000); f.tap(80, 80); f.hold(false, 0, 0, 1000); assert(!strcmp(g.screenName(), "intro"));
  f.tap(x, y); assert(!strcmp(g.screenName(), "shelter"));
}
static void firstPupIsChosen() {
  static Game g; Finger f{g, day0}; f.draw = true;
  for (int b = 0; b < NUM_BREEDS; b++) {
    toFirstKennel(g, f);
    f.tap(80, 136); assert(!strcmp(g.screenName(), "shelter"));   // the parcel's second tap picks nobody
    f.hold(false, 0, 0, 1000);
    for (int i = 0; i < b; i++) f.tap(134, 80);
    f.tap(80, 139); assert(!strcmp(g.screenName(), "name_pet"));
    f.tap(92, 132);   // Pick me! tapped twice: no letter goes
    f.tap(119, 125); assert(!strcmp(g.screenName(), "theme"));
    f.tap(64, 78); assert(!strcmp(g.screenName(), "celebrate"));
    const Save s = taken(g);
    assert(s.hasDog && s.breed == b && s.theme == 1 && !strcmp(s.petName, SHELTER_NAMES[b]));
  }
  const struct { int x; const char* name; } lineup[] = {{56, "Boxy"}, {80, "Connor"}, {104, "Romeo"}};   // the pup tapped in the parcel is on show
  for (const auto& l : lineup) {
    toFirstKennel(g, f, l.x, 80); f.tap(134, 80); f.tap(26, 80); f.tap(80, 139); f.tap(119, 125); f.tap(64, 78);
    assert(!strcmp(taken(g).petName, l.name));
  }
  toFirstKennel(g, f); f.hold(false, 0, 0, 1000); f.tap(134, 80); f.tap(80, 139);
  f.tap(80, 12); assert(!strcmp(g.screenName(), "shelter"));      // back from the name: the kennels
  f.tap(80, 12); assert(!strcmp(g.screenName(), "shelter") && !g.wantsHome());                          // tapped twice: still there
  f.ms += 30u * 86400000u; f.tap(80, 139); assert(!strcmp(g.screenName(), "name_pet"));   // a page left open for a month still answers
  f.tap(119, 125); f.hold(false, 0, 0, 1000); f.tap(80, 12); f.tap(80, 12); assert(!strcmp(g.screenName(), "name_pet"));
  f.hold(false, 0, 0, 1000); f.tap(80, 12); f.hold(false, 0, 0, 1000);
  f.tap(80, 12); assert(g.wantsHome());                           // and from there the launcher, nobody adopted
  const void* d; size_t n; assert(!g.takeSave(&d, &n, true));
}
static void bringBackFromTheEmptyRoom() {
  static Game g;
  const uint32_t t = day0 + 40 * 86400;
  Save s = dogWithWall(1); s.adoptedAt = t - 31 * 86400; s.lastSeen = t; s.lastPlayDay = (uint16_t)pet::dayIndex(t); pet::seal(s);
  enterAt(g, s, t);
  Finger f{g, t};
  f.hold(false, 0, 0, 500); f.tap(40, 27); f.tap(80, 77);
  assert(!strcmp(g.screenName(), "confirm_farm"));
  const Save before = taken(g);
  f.hold(true, 115, 102, 2100); f.hold(false, 115, 102, 500);
  assert(!strcmp(g.screenName(), "farm") && g.saveUrgent());
  f.tap(80, 137);
  assert(!strcmp(g.screenName(), "home"));
  const Save gone = taken(g); assert(gone.hasDog == 0 && gone.wallCount == 2);
  // a slow double tap's second press, 500 ms into the room and past the fresh gate, held 700 ms: it lifts after the
  // room's first second but began before it, so it is not taken
  f.hold(true, 43, 103, 700); f.hold(false, 43, 103, 20);
  assert(!strcmp(g.screenName(), "home") && !g.saveUrgent());
  f.hold(false, 0, 0, 500);
  f.hold(true, 43, 103, 60); f.hold(false, 43, 103, 20);   // the release frame: home, before the dog's first idle roll
  assert(!strcmp(g.screenName(), "home") && g.saveUrgent());
  const Save back = taken(g);
  assert(back.hasDog == 1 && !strcmp(back.petName, "Rex") && back.breed == 5 && back.hat == 1);
  sameDog(back, before); assert(back.wallCount == 1 && !strcmp(back.wallNames[0], "A") && back.dogsRaised == 1);
  // a restart in the empty room: Bring back is still there
  enterAt(g, gone, t + 600);
  Finger r{g, t + 600}; r.hold(false, 0, 0, 1000);
  r.hold(true, 43, 103, 2500); r.hold(false, 43, 103, 20);   // a long press works too
  const Save again = taken(g);
  assert(!strcmp(g.screenName(), "home") && again.hasDog == 1 && again.lastSeen == t + 600 && again.wallCount == 1);
  sameDog(again, before);
}

// Start over is gone (a parent decision of 2026-11-09: two ordinary holds erased a pup): the strip under Stats'
// last row, where its long press was, does nothing however long it is held.
static void statsStripDoesNothing() {
  static Game g;
  const uint32_t t = day0 + 3 * 86400;
  Save s = dogWithWall(0); s.lastSeen = t; s.lastPlayDay = (uint16_t)pet::dayIndex(t); pet::seal(s);
  enterAt(g, s, t);
  Finger f{g, t};
  f.hold(false, 0, 0, 500); f.tap(40, 27); assert(!strcmp(g.screenName(), "stats"));
  f.hold(true, 80, 146, 2500); f.hold(false, 80, 146, 500); assert(!strcmp(g.screenName(), "stats"));
  f.hold(true, 115, 102, 2500); f.hold(false, 115, 102, 500); assert(!strcmp(g.screenName(), "stats"));   // Yes's old spot
  assert(taken(g).hasDog == 1);
}

// Word Fetch's live round as `debug` prints it (word=, cols=, typed=, tiles=): the test reads what the kid sees.
struct WordRound { char word[16], tiles[16]; int cols, typed; };
static WordRound wordRound(Game& g) {
  fflush(stdout); FILE* tmp = tmpfile(); const int out = dup(1); dup2(fileno(tmp), 1);
  g.debugPrint(); fflush(stdout); dup2(out, 1); close(out); rewind(tmp);
  WordRound w{}; char line[256];
  while (fgets(line, sizeof line, tmp)) sscanf(line, "word=%15s cols=%d typed=%d tiles=%15s", w.word, &w.cols, &w.typed, w.tiles);
  fclose(tmp);
  return w;
}
static void tileCenter(const WordRound& w, char ch, int& x, int& y) {
  const int i = (int)(strchr(w.tiles, ch) - w.tiles);
  x = (w.cols == 3 ? 41 : 28) + (i % w.cols) * 26 + 12; y = (w.cols == 3 ? 66 : 60) + (i / w.cols) * 26 + 12;
}
static void wordsUpToSecond(Game& g, Finger& f, const Save& s, uint32_t t) {   // the first word spelled, its pause begun
  enterAt(g, s, t); f.draw = true;
  f.hold(false, 0, 0, 500); f.tap(66, 129); f.tap(80, 75); assert(!strcmp(g.screenName(), "words"));
  WordRound w = wordRound(g);
  for (const char* c = w.word; *c; c++) {   // a used tile is blanked so a repeated letter takes its next tile
    int x, y; tileCenter(w, *c, x, y); w.tiles[strchr(w.tiles, *c) - w.tiles] = '.';
    f.hold(true, x, y, 60); f.hold(false, 0, 0, 100);
  }
}
// A press begun in the pause between words that lifts on the next word's first letter types nothing; a fresh tap
// there does. The second word is read from a twin game fed the same touches (the round is seeded by the save).
static void wordPauseTypesNothing() {
  static Game ahead, g;
  const uint32_t t = day0 + 3 * 86400;
  Save s = dogWithWall(0); s.lastSeen = t; s.lastPlayDay = (uint16_t)pet::dayIndex(t); pet::seal(s);
  Finger fa{ahead, t}; wordsUpToSecond(ahead, fa, s, t); fa.hold(false, 0, 0, 2000);
  const WordRound next = wordRound(ahead); assert(next.typed == 0 && next.word[0]);
  int x, y; tileCenter(next, next.word[0], x, y);
  Finger f{g, t}; wordsUpToSecond(g, f, s, t);
  f.hold(true, x, y, 2000); f.hold(false, x, y, 100);
  WordRound w = wordRound(g); assert(!strcmp(w.word, next.word) && w.typed == 0);
  f.hold(true, x, y, 60); f.hold(false, x, y, 100);
  w = wordRound(g); assert(w.typed == 1);
}

// Ten minutes with one kid's dog leave two thirds of a food point and most of an energy point uncounted. They are
// that visit's: five minutes with the next kid's dog must not turn them into a point off each.
static void decayCarryStaysWithTheVisit() {
  static Game g;
  Save a; pet::adopt(a, day0, "Sam", "Rex"); a.lastPlayDay = (uint16_t)pet::dayIndex(day0); pet::seal(a);
  enterAt(g, a, day0);
  g.update(day0 + 300, 2020, Input{}); g.update(day0 + 600, 2040, Input{});
  g.debugCmd("hearts"); Save got = taken(g); assert(got.food == a.food && got.energy == a.energy);
  g.leave();
  Save b; pet::adopt(b, day0 + 600, "Kai", "Dot"); b.lastPlayDay = a.lastPlayDay; pet::seal(b);
  enterAt(g, b, day0 + 600);
  g.update(day0 + 900, 2020, Input{});
  g.debugCmd("hearts"); got = taken(g); assert(got.food == b.food && got.energy == b.energy);
}

static void petting(uint32_t t) {
  // Petting: always a little fun, but bond only from the first 20 pets a day; never while asleep
  Save s; pet::adopt(s, t, "Sam", "Biscuit");
  s.asleep = 1; assert(!pet::petDog(s, t) && s.petsGiven == 0);
  s.asleep = 0; s.fun = 50;
  for (int i = 0; i < 25; i++) assert(pet::petDog(s, t));
  assert(s.petsGiven == 25 && s.petsToday == 20 && s.fun == 100 && s.bondToday == 20);
  assert(pet::petDog(s, t + 86400) && s.petsToday == 1 && s.bondToday == 1);   // a new day starts over
}

// millis() wraps every 49.7 days. Home's deadlines (the dog's next idle move, the window's next visitor) outlive a
// visit: a visit that runs over the wrap neither rolls them every frame on the way there (they read as already
// passed) nor waits 49.7 days on one left just under it. The save's seed counts the rolls: every one draws from it.
static uint32_t seedNow(Game& g) { g.debugCmd("hearts"); return taken(g).seed; }
static int draws(uint32_t from, uint32_t to) {   // xorshift steps from one seed to the other (pet::rnd)
  Save s{}; s.seed = from;
  for (int n = 0; n < 5000; n++) { if (s.seed == to) return n; pet::rnd(s); }
  return 5000;
}
static void homeOverTheUptimeWrap() {
  static Game games[6];   // a fresh one each: a deadline from the visit before would be 49.7 days old here
  static const Profile kid = {0, "Sam", 0, 8, 0};
  static const uint32_t LEADS[6] = {3000, 5000, 8000, 12000, 20000, 70000};   // ms before the wrap when the visit starts
  for (int i = 0; i < 6; i++) {
    Game& g = games[i];
    Save s; pet::adopt(s, day0, "Sam", "Rex"); s.lastPlayDay = (uint16_t)pet::dayIndex(day0); pet::seal(s);
    const SaveSlot slot = {&s, sizeof s};
    uint32_t ms = 0u - LEADS[i];
    g.enter({&kid, &kid, &slot, 1, day0, ms});
    auto run = [&](uint32_t dur) { for (uint32_t e = 0; e < dur; e += 20) { ms += 20; g.update(day0, ms, Input{}); } };
    run(2000); assert(!strcmp(g.screenName(), "home"));
    const uint32_t before = seedNow(g);
    run(LEADS[i] - 1000);   // to 1 s past the wrap
    const uint32_t at = seedNow(g);
    assert(draws(before, at) < 60);   // a few moves and at most three visitors, not one roll a frame
    run(150000);
    assert(draws(at, seedNow(g)) > 20);   // and the dog and the window go on after it
  }
}

// A number the live `debug` line prints (key=value), or -1: the test reads what the kid sees.
static int dbg(Game& g, const char* key) {
  fflush(stdout); FILE* tmp = tmpfile(); const int out = dup(1); dup2(fileno(tmp), 1);
  g.debugPrint(); fflush(stdout); dup2(out, 1); close(out); rewind(tmp);
  char line[512], pat[40]; snprintf(pat, sizeof pat, " %s=", key); int v = -1;
  while (fgets(line, sizeof line, tmp)) {
    char padded[520]; snprintf(padded, sizeof padded, " %s", line);
    if (const char* at = strstr(padded, pat)) v = atoi(at + strlen(pat));
  }
  fclose(tmp);
  return v;
}
// Answers every question of the round on screen right: puzzles tap the answer button, reads page to the question first.
static void rightPuzzles(Finger& f, Game& g) {
  for (int n = 0; n < learn::puzzles::ROUND; n++) {
    assert(dbg(g, "asked") == n && dbg(g, "answered") == -1);
    f.hold(false, 0, 0, 3000);   // a kid's time to read it: an answer faster is a guess (os/api/skills.h)
    f.tap(41 + 39 * dbg(g, "answer"), 105); assert(dbg(g, "answered") >= 0);
    f.tap(80, 133);
  }
}
static void rightReads(Finger& f, Game& g) {
  for (int n = 0; n < 3; n++) {
    while (!strcmp(g.screenName(), "little")) f.tap(120, 80);
    assert(!strcmp(g.screenName(), "little_ask") && dbg(g, "read_asked") == n);
    f.hold(false, 0, 0, 3000);
    f.tap(80, dbg(g, "read_ay") + dbg(g, "read_answer") * 24 + 11); assert(dbg(g, "read_answered") >= 0);
    f.tap(80, 133);
  }
}
// Puzzles and little reads from the Play menu: a round of five right puzzles moves the strand's level up and pays the
// kid's wallet at its end, three right reads too (os/api/skills.h); the Hats page sells a hat not found yet for stars.
static void learningPaysStars() {
  static Game g;
  const uint32_t t = day0 + 5 * 86400;
  Save s; pet::adopt(s, t, "Sam", "Rex"); s.kidAge = 8; s.energy = 90; s.hatsMask = 0; pet::seal(s);
  static const Profile kid = {0, "Sam", 0, 8, 0}; const SaveSlot slot = {&s, sizeof s};
  uint32_t wallet = 0;
  g.enter({&kid, &kid, &slot, 1, t, 0, false, &wallet}); g.update(t, 2000, Input{});
  Finger f{g, t}; f.draw = true;
  f.hold(false, 0, 0, 2500); f.tap(66, 129); assert(!strcmp(g.screenName(), "playmenu"));
  f.tap(80, 99); assert(!strcmp(g.screenName(), "puzzles"));
  f.tap(80, 68); assert(!strcmp(g.screenName(), "puzzle") && dbg(g, "strand") == 0);
  rightPuzzles(f, g);
  Save got = taken(g);
  // A new kid calibrates: five right jump the level up 1, 2, 4... (os/api/skills.h), at a flat 40 points each: 200 points,
  // 2 stars, and the day's first stars count twice.
  assert(dbg(g, "right") == 5 && wallet == 4 && got.puzzlesRight == 5 && got.puzzleLevels[0] == learn::puzzles::LEVELS[0] && !got.puzzleReviewCount);
  f.hold(false, 0, 0, 1000); f.tap(80, 129); assert(!strcmp(g.screenName(), "puzzles"));
  f.tap(80, 12); assert(!strcmp(g.screenName(), "playmenu"));
  f.tap(80, 123); assert(!strcmp(g.screenName(), "little") && dbg(g, "pages") >= 1);
  rightReads(f, g);
  got = taken(g);
  // three right reads at the kid's level: about 300 points, 2 stars, both still fresh (x2); the reading rating moves up
  // but not yet a whole level
  assert(wallet == 8 && got.readsRight == 3 && got.readLevel == pet::ageReadLevel(8));
  wallet = 2;
  // the hats (Stats > Shop > Hats): Red Bow (3 stars) is not found yet; two stars buy nothing and say "1 more"; with
  // five a tap still buys nothing, a one-second hold does
  f.tap(80, 12); f.tap(80, 12); assert(!strcmp(g.screenName(), "home"));
  f.tap(40, 27); assert(!strcmp(g.screenName(), "stats"));
  f.tap(114, 123); assert(!strcmp(g.screenName(), "shop"));
  f.tap(50, 78); assert(!strcmp(g.screenName(), "hats"));
  f.tap(134, 80); f.tap(80, 134); assert(dbg(g, "short") == 1);
  g.leave(); assert(wallet == 2 && !(taken(g).hatsMask & 2));   // leave() marks the save to hand over
  f.tap(80, 80); assert(dbg(g, "short") == 0);                    // any tap closes the panel
  wallet = 5; f.tap(80, 134);
  g.leave(); assert(wallet == 5 && !(taken(g).hatsMask & 2));
  f.hold(true, 80, 134, 1100); f.hold(false, 80, 134, 100);
  assert(!strcmp(g.screenName(), "celebrate"));
  got = taken(g);
  assert(wallet == 2 && (got.hatsMask & 2) && got.hat == 1);
}

int main() {
  Save s;
  decayCarryStaysWithTheVisit();
  parcelTapsCount();
  homeOverTheUptimeWrap();
  decayAndGrowth(s);
  uint32_t t = day0 + 3 * 86400;
  feeding(s, t);
  bondAndTricks(s, t);
  giftsStreakReading(s, t);
  saveV1(s);
  saveV2Migrates(s);
  saveV3Migrates(s);
  saveV4Migrates(s);
  shopFieldsStartEmpty(s);
  collarTable();
  learningPaysStars();
  retireKeepsKidProgress();
  demoAdoptsAtOnce();
  giftAfterClockSetBack();
  wallRollsAtFour();
  simulateEmptyRoom();
  breedSurvivesRoundTrip();
  corruptFieldsLoadSafe();
  clockSetBackKeepsStage();
  awayMessKeepsTheFloor();
  wordsForEveryAge();
  levels(s);
  dayOnPickedLight();
  breedDraws();
  firstPupIsChosen();
  dogCycles();
  questionsClearTheArrow();
  retiredSleeperLeavesDay();
  emptyRoomCelebratesWithoutDog();
  fanfareEnds();
  petting(day0);
  bringBackRestores();
  adoptionEndsBringBack();
  shelterPupGetsTodaysCare();
  bringBackOntoFullWall();
  bringBackFromTheEmptyRoom();
  statsStripDoesNothing();
  wordPauseTypesNothing();
  printf("test_pet: all checks passed (sizeof Save = %zu)\n", sizeof(Save));
  return 0;
}
