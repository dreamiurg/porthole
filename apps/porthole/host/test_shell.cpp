// Self-check for the shell's profile store: records, migration from Pets Club houses (and power loss during it),
// migration of Biscuit's pre-Porthole save, delete, the secret code encoding, rest budget, daily cap, what counts
// as activity for the idle rule, the launcher's layout for every number of games, version order for wireless updates,
// the "something new" card and the hidden system menu's way in.
// Run: make test
#include "telemetry_queue.h"
#include "host/check.h"
#include <stdio.h>
#include <string.h>
#include <initializer_list>
#include "games/biscuit/pet.h"
#include "games/pets-club/pet.h"
#include "crc32.h"
#include "input.h"
#include "gfx565.h"
#include "timezone.h"
#include "installed.h"
#include "launcher.h"
#include "news_entries.h"
#include "profiles.h"
#include "save.h"
#include "shell.h"
#include "stars.h"

// In-memory stand-in for NVS: (namespace, key) -> bytes. `budget` >= 0 is power loss: after that many writes
// (saves and erases) every further write is dropped. `last` is the most recent write that landed. `refuse` ("ns/key")
// is a flash write that does not land while the board keeps running: saves of that one key fail, the rest go on.
struct MemStore : shell::Store {
  struct Entry { char ns[16], key[16]; uint8_t data[shell::BLOB_MAX]; size_t len; bool used; };
  Entry e[32] = {};
  int budget = -1, writes = 0, refused = 0; char last[32] = ""; const char* refuse = nullptr;   // refused: tries at `refuse`
  bool land(const char* ns, const char* key) {
    if (budget >= 0 && writes >= budget) return false;
    writes++; snprintf(last, sizeof last, "%s/%s", ns, key); return true;
  }
  Entry* find(const char* ns, const char* key) {
    for (auto& x : e) if (x.used && !strcmp(x.ns, ns) && !strcmp(x.key, key)) return &x;
    return nullptr;
  }
  const char* unreadable = nullptr; int failLoads = 0; bool lastFailed = false;   // loads of `unreadable` fail failLoads times
  size_t load(const char* ns, const char* key, void* buf, size_t max) override {
    char name[32]; snprintf(name, sizeof name, "%s/%s", ns, key);
    if ((lastFailed = unreadable && !strcmp(unreadable, name) && failLoads && failLoads--)) return 0;
    Entry* x = find(ns, key);
    if (!x || x->len > max) return 0;
    memcpy(buf, x->data, x->len); return x->len;
  }
  bool save(const char* ns, const char* key, const void* data, size_t len) override {
    char name[32]; snprintf(name, sizeof name, "%s/%s", ns, key);
    if (refuse && !strcmp(refuse, name)) { refused++; return false; }
    if (!land(ns, key)) return false;
    Entry* x = find(ns, key);
    for (int i = 0; !x && i < 32; i++) if (!e[i].used) x = &e[i];
    assert(x && len <= shell::BLOB_MAX);
    snprintf(x->ns, sizeof x->ns, "%s", ns); snprintf(x->key, sizeof x->key, "%s", key);
    memcpy(x->data, data, len); x->len = len; x->used = true;
    return true;
  }
  void erase(const char* ns, const char* key) override { if (!land(ns, key)) return; if (Entry* x = find(ns, key)) x->used = false; }
  bool failed() const override { return lastFailed; }
  bool has(const char* ns, const char* key) { return find(ns, key) != nullptr; }
};

static const char* const STORES[] = {"crago", "other"};
static const uint32_t NOW = 1790000000u - (1790000000u % 86400u) + 10 * 3600;

static Save house(const char* kid, const char* dog, uint8_t age, uint16_t pin) {
  Save s; pet::adopt(s, NOW - 86400, kid, dog);
  s.kidAge = age; s.pin = pin; s.muted = 1; s.restUntil = NOW + 60; s.playSec = 42; pet::seal(s);
  return s;
}
static shell::Record draft(const char* name, uint8_t age, uint16_t pin) {
  shell::Record r = {}; snprintf(r.name, sizeof r.name, "%s", name); r.age = age; r.pin = pin; return r;
}

static void records() {
  shell::Record r = draft("Sam", 8, 1234); shell::seal(r);
  shell::Record out;
  assert(shell::loadRecord(&r, sizeof r, out) && !strcmp(out.name, "Sam") && out.pin == 1234);
  shell::Record bad = r; bad.age ^= 1;
  assert(!shell::loadRecord(&bad, sizeof bad, out));          // CRC mismatch
  assert(!shell::loadRecord(&r, sizeof r - 1, out));          // truncated
  memset(r.name, 'A', sizeof r.name); shell::seal(r);          // a valid CRC over an unterminated name
  assert(shell::loadRecord(&r, sizeof r, out) && strlen(out.name) == sizeof out.name - 1);
}

// A code is stored as its value + 1 so 0 can mean "none": 0000 and 0001 are different codes.
static void pinCodes() {
  assert(shell::pinCode("") == 0 && shell::pinCode(nullptr) == 0);
  assert(shell::pinCode("0000") != 0 && shell::pinCode("0000") != shell::pinCode("0001"));
  // A kid's code the nine keys cannot type is no code, wherever it comes from: Pets Club's pad had a 0.
  assert(shell::kidPin(0) == 0 && shell::kidPin(shell::pinCode("1234")) == shell::pinCode("1234"));
  assert(shell::kidPin(shell::pinCode("9999")) && !shell::kidPin(shell::pinCode("1203")) && !shell::kidPin(shell::pinCode("0001")));
  assert(!shell::kidPin(shell::pinCode("0000")) && !shell::kidPin(shell::pinCode("1110")) && !shell::kidPin(10001));
  MemStore st; shell::Profiles p;
  Save old0 = house("Kai", "Rex", 6, 1203), old9 = house("Sam", "Dot", 8, 1299);   // Pets Club stored the value itself
  st.save("crago", "s0", &old0, sizeof old0); st.save("crago", "s1", &old9, sizeof old9);
  shell::loadAll(st, p);
  assert(p.count() == 2 && p.rec[0].pin == 0 && p.rec[1].pin == shell::pinCode("1299"));
  shell::Record made = {}; made.pin = shell::pinCode("1203"); snprintf(made.name, sizeof made.name, "Ava");
  p.rec[2] = made; p.used[2] = true; assert(shell::saveRecord(st, p, 2));   // migrated by a firmware before this rule
  shell::loadAll(st, p);
  assert(p.count() == 3 && p.rec[2].pin == 0 && p.rec[1].pin == shell::pinCode("1299"));
  assert(shell::pinCode("1234") == 1235 && shell::pinCode("9999") == 10000);
}

// Separate versioned schedule settings never resize shipped profile records or the 4-byte limits blob.
static void playWindowRules() {
  MemStore st;
  auto w = shell::loadPlayWindow(st);
  assert(w.enabled && w.startMinute == 14 * 60 && w.endMinute == 19 * 60 + 30 && st.writes == 0);
  const uint32_t day = NOW - NOW % shell::DAY_SEC;
  assert(!shell::windowAllows(w, day + 14 * 3600 - 1));
  assert(shell::windowAllows(w, day + 14 * 3600));
  assert(shell::windowAllows(w, day + 19 * 3600 + 30 * 60 - 1));
  assert(!shell::windowAllows(w, day + 19 * 3600 + 30 * 60));
  assert(shell::windowWait(w, day + 19 * 3600 + 30 * 60) == 18 * 3600 + 30 * 60);
  w.startMinute = 20 * 60; w.endMinute = 6 * 60;
  assert(shell::windowAllows(w, day + 23 * 3600) && shell::windowAllows(w, day + 5 * 3600));
  assert(!shell::windowAllows(w, day + 6 * 3600) && !shell::windowAllows(w, day + 19 * 3600));
  assert(shell::savePlayWindow(st, w)); const auto again = shell::loadPlayWindow(st);
  assert(again.startMinute == w.startMinute && again.endMinute == w.endMinute);
  st.budget = st.writes; w.startMinute = 15 * 60; assert(!shell::savePlayWindow(st, w));
  assert(shell::loadPlayWindow(st).startMinute == 20 * 60); st.budget = -1;
  w.endMinute = w.startMinute; assert(!shell::savePlayWindow(st, w));
  w.enabled = false; assert(shell::windowAllows(w, day + 2 * 3600) && !shell::windowWait(w, day));
  w.version = 99; st.save("sys", "window", &w, sizeof w); assert(shell::loadPlayWindow(st).version == 1);
  const uint8_t partial = 1; st.save("sys", "window", &partial, 1);
  assert(shell::loadPlayWindow(st).startMinute == 14 * 60);
}
static void combinedRestPrompts() {
  const uint32_t day = NOW - NOW % shell::DAY_SEC;
  shell::PlayWindow window{}; shell::Record r = draft("Sam", 8, 0);
  const uint32_t beforeOpening = day + 14 * 3600 - 60;
  r.restUntil = beforeOpening + shell::REST_SEC;
  assert(shell::restHint(r, window, beforeOpening) == shell::REST_BREAK);   // a 1:59 break ends at 2:09, not 2:00
  const uint32_t beforeClosing = day + 19 * 3600 + 29 * 60;
  r.restUntil = beforeClosing + shell::REST_SEC;
  assert(shell::restHint(r, window, beforeClosing) == shell::REST_WINDOW);   // ten minutes later is outside play hours
  r.playDay = day / shell::DAY_SEC; r.dayPlaySec = shell::DAILY_SEC;
  assert(shell::restHint(r, window, beforeClosing) == shell::REST_DAY);
  r.dayPlaySec = 0; r.restUntil = 0;
  assert(shell::restHint(r, window, beforeOpening) == shell::REST_WINDOW);
}
static void temporaryAllowance() {
  shell::Allowance a;
  assert(!a.active(0)); a.start(0); assert(a.active(0) && a.active(1799999) && !a.active(1800000));
  a.tick(1800000); assert(!a.active(0) && !a.enabled);
  a.start(0xfffffff0u); assert(a.active(0x00001000u));
  a.stop(); assert(!a.active(0x00001000u));
  shell::Record r = draft("Sam", 8, 0); r.restUntil = NOW + 600;
  shell::playUnrestricted(r, NOW, 5, false); assert(r.dayPlaySec == 5 && r.playSec == 5);
  shell::playUnrestricted(r, NOW, 5, true); assert(r.dayPlaySec == 5 && r.playSec == 5);
  r.dayPlaySec = 1800; r.playSec = 901; r.restUntil = 0;
  assert(shell::enforceBudget(r, NOW, {15, 30}) && shell::playedToday(r, NOW, {15, 30}));
  r.dayPlaySec = 1; r.playSec = 901;
  assert(shell::enforceBudget(r, NOW, {15, 30}) && shell::resting(r, NOW) && r.playSec == 0);
  shell::playUnrestricted(r, NOW + shell::DAY_SEC, 2, false); assert(r.dayPlaySec == 2);
}

static void configurableLimits() {
  MemStore st;
  auto l = shell::loadLimits(st); assert(l.sessionMinutes == 15 && l.dailyMinutes == 30 && st.writes == 0);
  assert(shell::saveLimits(st, {6, 25})); l = shell::loadLimits(st); assert(l.sessionMinutes == 6 && l.dailyMinutes == 25);
  assert(shell::saveLimits(st, {2, 3})); l = shell::loadLimits(st);
  assert(l.sessionMinutes == 2 && l.dailyMinutes == 3);
  int w = st.writes; assert(!shell::saveLimits(st, {0, 3}) && !shell::saveLimits(st, {1, 1441}) && st.writes == w);
  st.budget = st.writes; assert(!shell::saveLimits(st, {7, 30})); assert(shell::loadLimits(st).sessionMinutes == 2);
  st.budget = -1; const shell::Limits bad{1441, 25}; st.save("sys", "limits", &bad, sizeof bad);
  assert(shell::loadLimits(st).sessionMinutes == 15);
  const uint8_t shortBlob = 1; st.save("sys", "limits", &shortBlob, 1); assert(shell::loadLimits(st).dailyMinutes == 30);
  shell::Record r = draft("Sam", 8, 0); uint32_t now = NOW;
  for (int i = 1; i < 120; i++) assert(!shell::play(r, ++now, 1, false, l));
  assert(shell::play(r, ++now, 1, false, l) && shell::restLeft(r, now, l) == shell::REST_SEC);
  now += shell::REST_SEC; shell::recharge(r, now); assert(!shell::restLeft(r, now, l));
  for (int i = 1; i < 60; i++) assert(!shell::play(r, ++now, 1, false, l));
  assert(shell::play(r, ++now, 1, false, l) && shell::playedToday(r, now, l));
  assert(!shell::playedToday(r, now, {2, 4}) && shell::playedToday(r, now, {2, 2}));
  assert(!shell::playedToday(r, now + shell::DAY_SEC, l) && !shell::playedToday(r, now - shell::DAY_SEC, l));
}

static void createAndLimit() {
  MemStore st; shell::Profiles p; shell::loadAll(st, p);
  assert(p.count() == 0);
  for (int i = 0; i < MAX_PROFILES; i++) assert(shell::create(st, p, draft("Kid", 7, 0), STORES, 2) == i);
  assert(shell::create(st, p, draft("Extra", 7, 0), STORES, 2) == -1);   // four is the limit
  assert(st.has(shell::NS, "p3"));
  shell::Profiles again; shell::loadAll(st, again);            // round trip through the store
  assert(again.count() == MAX_PROFILES && again.rec[2].age == 7 && again.nth(3) == 3 && again.nth(4) == -1);
}

// Delete wipes that id's save in every app store, then the record (last: power loss mid-delete leaves a profile
// without a pup, never a pup waiting for whoever takes the id next), keeps everyone else, and frees the id.
static void removal() {
  MemStore st; shell::Profiles p; shell::loadAll(st, p);
  shell::create(st, p, draft("Sam", 8, 0), STORES, 2); shell::create(st, p, draft("Kai", 6, 1234), STORES, 2);
  Save s = house("Kai", "Rex", 6, 0);
  st.save("crago", "s0", &s, sizeof s); st.save("crago", "s1", &s, sizeof s); st.save("other", "s1", &s, 4);
  shell::removeProfile(st, p, 1, STORES, 2);
  assert(!strcmp(st.last, "porthole/p1"));
  assert(!p.used[1] && p.count() == 1 && p.nth(0) == 0 && p.nth(1) == -1);
  assert(!st.has(shell::NS, "p1") && !st.has("crago", "s1") && !st.has("other", "s1"));
  assert(st.has(shell::NS, "p0") && st.has("crago", "s0"));
  shell::Profiles again; shell::loadAll(st, again);
  assert(again.count() == 1);                                 // no migration: the marker is there
  assert(shell::create(st, p, draft("Ava", 5, 0), STORES, 2) == 1);   // the freed id is reused
}

// A new profile never inherits a save left behind under its id (a delete cut short by power loss).
static void createClearsStale() {
  MemStore st; shell::Profiles p; shell::loadAll(st, p);
  shell::create(st, p, draft("Sam", 8, 0), STORES, 2);
  Save s = house("Old", "Ghost", 6, 0);
  st.save("crago", "s1", &s, sizeof s); st.save("other", "s1", &s, 4); st.save("crago", "s0", &s, sizeof s);
  assert(shell::create(st, p, draft("Kai", 6, 0), STORES, 2) == 1);
  assert(!st.has("crago", "s1") && !st.has("other", "s1") && st.has("crago", "s0") && st.has(shell::NS, "p1"));
}

static bool same(const shell::Record& r, const char* name, int age, int avatar, int pin) {
  return !strcmp(r.name, name) && r.age == age && r.avatar == avatar && r.pin == pin;
}
static const char* petIn(MemStore& st, const char* key) {   // the pup name in a Pets Club save, "" if none
  static Save got; uint8_t blob[shell::BLOB_MAX];
  size_t n = st.load("crago", key, blob, sizeof blob);
  return n && pet::loadBlob(blob, n, got) ? got.petName : "";
}
// v2 houses in s0 and s2 (s1 missing): profiles 0 and 2, keeping their slot numbers; no save moves.
static void migrateGap() {
  MemStore st;
  Save a = house("Sam", "Biscuit", 8, 0), b = house("Kai", "Rex", 6, 1234);
  st.save("crago", "s0", &a, sizeof a); st.save("crago", "s2", &b, sizeof b);
  shell::Profiles p; shell::loadAll(st, p);
  assert(p.count() == 2 && p.used[0] && !p.used[1] && p.used[2] && p.nth(1) == 2);
  assert(same(p.rec[0], "Sam", 8, 0, 0) && same(p.rec[2], "Kai", 6, 2, 1235));   // code 1234 stored as 1235
  assert(p.rec[2].muted == 1 && p.rec[2].restUntil == NOW + 60 && p.rec[2].playSec == 42);
  assert(!strcmp(petIn(st, "s0"), "Biscuit") && !strcmp(petIn(st, "s2"), "Rex") && !st.has("crago", "s1"));
  assert(st.has(shell::NS, "p0") && st.has(shell::NS, "p2") && st.has(shell::NS, "m"));
  shell::Profiles again; shell::loadAll(st, again);           // second boot: records, no second migration
  assert(again.count() == 2 && !strcmp(again.rec[2].name, "Kai"));
  assert(shell::create(st, again, draft("Ava", 5, 0), STORES, 2) == 1 && !strcmp(petIn(st, "s2"), "Rex"));
}

// Power lost after every possible write of a migration: the next boot still ends with every house a profile,
// each with its own pup.
static void setupHouses(MemStore& st) {
  Save a = house("Sam", "Biscuit", 8, 0), b = house("Kai", "Rex", 6, 1234), c = house("Ava", "Pip", 7, 0);
  st.save("crago", "s0", &a, sizeof a); st.save("crago", "s1", &b, sizeof b); st.save("crago", "s2", &c, sizeof c);
  st.save("crago", "save", &a, sizeof a);   // a stale pre-house save Pets Club never cleaned up
}
static void setupLegacy(MemStore& st) { Save a = house("Sam", "Biscuit", 8, 0); st.save("crago", "save", &a, sizeof a); }
static void crashDuringMigration(void (*setup)(MemStore&), int houses, int writes) {
  static const char* const NAMES[] = {"Sam", "Kai", "Ava"}, *const PETS[] = {"Biscuit", "Rex", "Pip"};
  MemStore clean; setup(clean); int base = clean.writes;
  shell::Profiles p; shell::loadAll(clean, p);
  int total = clean.writes - base;
  assert(total == writes);
  for (int n = 0; n <= total; n++) {
    MemStore st; setup(st); st.budget = st.writes + n;
    shell::Profiles cut; shell::loadAll(st, cut);              // the power goes out after n writes
    st.budget = -1;
    shell::Profiles boot; shell::loadAll(st, boot);            // and comes back
    // (cut between the marker and the last erase, "save" lingers: harmless, the marker keeps it from being read)
    assert(boot.count() == houses && st.has(shell::NS, "m") && (n == total - 2 || !st.has("crago", "save")));
    for (int i = 0; i < houses; i++) {
      assert(boot.used[i] && !strcmp(boot.rec[i].name, NAMES[i]) && boot.rec[i].avatar == i);
      assert(!strcmp(petIn(st, shell::key('s', i)), PETS[i]));
    }
  }
}
static void migrateCrash() {
  crashDuringMigration(setupHouses, 3, 6);   // p0 p1 p2, marker, erase "save", Biscuit's marker (no old Biscuit)
  crashDuringMigration(setupLegacy, 1, 5);   // s0 (copy of "save"), p0, marker, erase "save", Biscuit's marker
}

// Deleting every migrated profile sticks: the marker (and the erased legacy key) keep them from coming back.
static void deleteAllStaysDeleted() {
  MemStore st; setupHouses(st);
  shell::Profiles p; shell::loadAll(st, p);
  for (int id = 0; id < 3; id++) shell::removeProfile(st, p, id, STORES, 2);
  shell::Profiles boot; shell::loadAll(st, boot);
  assert(boot.count() == 0 && !st.has("crago", "s0") && !st.has("crago", "save"));
}

// Every record corrupt but the marker present: the shell starts fresh, it does not migrate the houses again.
static void corruptNoRemigrate() {
  MemStore st; Save a = house("Sam", "Biscuit", 8, 0); st.save("crago", "s0", &a, sizeof a);
  shell::Profiles p; shell::loadAll(st, p);
  assert(p.count() == 1);
  uint8_t junk[sizeof(shell::Record)] = {1, 2, 3}; st.save(shell::NS, "p0", junk, sizeof junk);
  shell::Profiles boot; shell::loadAll(st, boot);
  assert(boot.count() == 0 && !boot.used[0]);
  uint8_t rec[shell::BLOB_MAX]; assert(st.load(shell::NS, "p0", rec, sizeof rec) == sizeof junk && rec[0] == 1);
  // The unreadable slot (a newer firmware's record after a rollback, or a torn write) is not free: a new profile
  // never takes its id and erases the saves that may still belong to it.
  assert(shell::create(st, boot, draft("Kai", 6, 0), STORES, 2) == 1 && st.has("crago", "s0"));
  for (int i = 0; i < 2; i++) assert(shell::create(st, boot, draft("Kid", 7, 0), STORES, 2) == i + 2);
  assert(boot.firstFree() < 0 && shell::create(st, boot, draft("Extra", 7, 0), STORES, 2) == -1 && st.has("crago", "s0"));
}

// A kid's record the board cannot read at a boot (not missing): read again once; still not, the slot stays the kid's.
// No new kid takes it or erases its saves, no migration runs over it, and a later boot that reads it shows the kid.
static void unreadableKept() {
  MemStore st; Save a = house("Sam", "Biscuit", 8, 0); st.save("crago", "s0", &a, sizeof a);
  shell::Profiles p; shell::loadAll(st, p);
  assert(p.count() == 1 && p.used[0]);
  st.unreadable = "porthole/p0"; st.failLoads = 1;   // once: the second read works
  shell::Profiles once; shell::loadAll(st, once);
  assert(once.count() == 1 && once.used[0] && !once.blocked[0]);
  st.failLoads = 1000;
  shell::Profiles boot; shell::loadAll(st, boot);
  assert(boot.count() == 0 && boot.blocked[0] && boot.firstFree() == 1);
  assert(shell::create(st, boot, draft("Kai", 6, 0), STORES, 2) == 1 && st.has("crago", "s0"));
  // Before the houses migrated (no marker), a house may wait for any slot: the migration and new kids wait a boot.
  MemStore old; old.save("crago", "s0", &a, sizeof a); Save b = house("Mia", "Pip", 7, 1); old.save("crago", "s1", &b, sizeof b);
  old.save(shell::NS, "p0", &boot.rec[1], sizeof boot.rec[1]);   // any record: it is not read
  old.unreadable = "porthole/p0"; old.failLoads = 1000;
  shell::Profiles waits; shell::loadAll(old, waits);
  assert(waits.count() == 0 && waits.firstFree() < 0 && !old.has(shell::NS, shell::MIGRATED) && old.has("crago", "s1"));
  // The marker itself unread: no migration and no new kid this boot either.
  st.unreadable = "porthole/m";
  shell::Profiles marker; shell::loadAll(st, marker);
  assert(marker.count() == 2 && marker.firstFree() < 0 && st.has(shell::NS, shell::MIGRATED));
  st.failLoads = 0;
  shell::Profiles later; shell::loadAll(st, later);
  assert(later.count() == 2 && !strcmp(later.rec[0].name, "Sam") && !strcmp(later.rec[1].name, "Kai") && !later.blocked[0]);
}

// A v1 blob (140 bytes, before names and ages were per house) still becomes a profile; age stays unknown.
static void migrateV1() {
  MemStore st;
  Save s = house("Mia", "Pip", 0, 0);
  uint8_t v1[SAVE_V1_SIZE]; memcpy(v1, &s, SAVE_V1_SIZE - 4);
  uint16_t ver = 1, size = (uint16_t)SAVE_V1_SIZE; memcpy(v1 + 4, &ver, 2); memcpy(v1 + 6, &size, 2);
  uint32_t crc = pet::crc32(v1, SAVE_V1_SIZE - 4); memcpy(v1 + SAVE_V1_SIZE - 4, &crc, 4);
  st.save("crago", "s0", v1, sizeof v1);
  shell::Profiles p; shell::loadAll(st, p);
  assert(p.count() == 1 && !strcmp(p.rec[0].name, "Mia") && p.rec[0].age == 0 && p.rec[0].pin == 0);
  assert(p.rec[0].restUntil == 0 && p.rec[0].playSec == 0);
  assert(st.load("crago", "s0", v1, sizeof v1) == SAVE_V1_SIZE);   // same key: left as it was, Pets Club reads v1
}

// The pre-house single "save" key becomes profile 0 in s0.
static void migrateLegacyKey() {
  MemStore st;
  Save s = house("Sam", "Biscuit", 8, 0);
  st.save("crago", "save", &s, sizeof s);
  shell::Profiles p; shell::loadAll(st, p);
  assert(p.count() == 1 && !strcmp(p.rec[0].name, "Sam"));
  assert(!strcmp(petIn(st, "s0"), "Biscuit") && !st.has("crago", "save"));
  MemStore empty; shell::Profiles none; shell::loadAll(empty, none);
  assert(none.count() == 0);                                  // a fresh device has nothing to migrate
}

// ---- Biscuit's save from before Porthole ----
// Built the way the old firmware wrote them: {magic, pet, FNV-1a over the pet} with UTC stamps, in namespace
// "zoegotchi" (keys pet3/pet2/pet1) or "biscuit" (key pet1).
namespace old = biscuit::legacy;
static const char* const OLD_NS = "zoegotchi";   // the first firmware's namespace
static uint32_t oldChecksum(const void* d, size_t n) {   // FNV-1a, the old checksum, written out again so the test checks the port
  uint32_t h = 2166136261u; const uint8_t* p = (const uint8_t*)d;
  while (n--) h = (h ^ *p++) * 16777619u;
  return h;
}
template <class P> static void putOld(MemStore& st, const char* ns, const char* key, uint32_t magic, const P& pet) {
  old::Blob<P> b; memset(&b, 0, sizeof b);
  b.magic = magic; b.pet = pet; b.hash = oldChecksum(&b.pet, sizeof b.pet);
  st.save(ns, key, &b, sizeof b);
}
static old::PetV1 oldPet(uint32_t friendship, uint32_t ageSec) {   // last saved ageSec before NOW
  old::PetV1 o; memset(&o, 0, sizeof o);
  o.updatedAt = NOW - ageSec + old::UTC_OFFSET_SEC; o.createdAt = o.updatedAt - 86400;
  o.version = 1; o.lastVisitDay = (int32_t)(NOW / 86400);
  o.fullness = 60; o.happiness = 70; o.energy = 80; o.friendship = friendship; o.daysTogether = 4; o.stories = 5;
  return o;
}
static old::PetV3 oldNamed(const char* kid, const char* dog, uint32_t friendship, uint32_t version) {
  old::PetV3 o; memset(&o, 0, sizeof o);
  o.base = oldPet(friendship, 0); o.base.version = version; o.setupComplete = 1;
  snprintf(o.playerName, sizeof o.playerName, "%s", kid); snprintf(o.petName, sizeof o.petName, "%s", dog);
  return o;
}
static bool biscuitIn(MemStore& st, int id, const char* dog, uint32_t friendship) {   // biscuit/s<id> holds this pup
  uint8_t blob[shell::BLOB_MAX]; biscuit::Save s;
  size_t n = st.load(biscuit::STORE, shell::key('s', id), blob, sizeof blob);
  return n && biscuit::loadBlob(blob, n, s) && !strcmp(s.petName, dog) && s.friendship == friendship;
}
static bool oldGone(MemStore& st) {
  return !st.has(OLD_NS, "pet3") && !st.has(OLD_NS, "pet2") && !st.has(OLD_NS, "pet1") && !st.has("biscuit", "pet1");
}
// Boot: profiles, the Pets Club migration, then Biscuit's (loadAll runs both).
static void boot(MemStore& st, shell::Profiles& p) { shell::loadAll(st, p); }

// The pup goes to the profile named like the kid in the save, whatever the case; the old keys go after the marker.
static void biscuitToNamedProfile() {
  MemStore st;
  Save a = house("Sam", "Rex", 8, 0), b = house("Kai", "Dot", 6, 0);
  st.save("crago", "s0", &a, sizeof a); st.save("crago", "s1", &b, sizeof b);
  putOld(st, OLD_NS, "pet3", old::MAGIC_V3, oldNamed("KAI", "Pip", 30, 3));
  putOld(st, OLD_NS, "pet1", old::MAGIC_V1, oldPet(99, 3600));   // an older generation: never read
  shell::Profiles p; boot(st, p);
  assert(p.count() == 2 && biscuitIn(st, 1, "Pip", 30) && !st.has(biscuit::STORE, "s0"));
  assert(st.has(shell::NS, "mb") && oldGone(st) && !strcmp(petIn(st, "s1"), "Dot"));
  putOld(st, OLD_NS, "pet3", old::MAGIC_V3, oldNamed("Sam", "Ghost", 1, 3));
  shell::Profiles again; boot(st, again);                   // once only: the marker stops a second run
  assert(again.count() == 2 && biscuitIn(st, 1, "Pip", 30) && !st.has(biscuit::STORE, "s0"));
}

// No profile yet: one is made from the kid's name in the save (age unknown, asked once); a save without a name
// (v1) gets a neutral one.
static void biscuitNewProfile() {
  MemStore st;
  putOld(st, OLD_NS, "pet2", old::MAGIC_V2, oldNamed("Sam", "Pip", 30, 2));
  shell::Profiles p; boot(st, p);
  assert(p.count() == 1 && same(p.rec[0], "Sam", 0, 0, 0) && biscuitIn(st, 0, "Pip", 30) && oldGone(st));
  MemStore v1; putOld(v1, "biscuit", "pet1", old::MAGIC_V1, oldPet(7, 0));
  shell::Profiles q; boot(v1, q);
  assert(q.count() == 1 && !strcmp(q.rec[0].name, "Friend") && q.rec[0].age == 0 && biscuitIn(v1, 0, "Biscuit", 7));
  assert(oldGone(v1));
}

// A name longer than the shell lets a kid type: the profile gets its first ui::NAME_LEN letters, and that is also
// what matches.
static void biscuitLongName() {
  MemStore st;
  putOld(st, OLD_NS, "pet3", old::MAGIC_V3, oldNamed("Christopher", "Pip", 30, 3));
  shell::Profiles p; boot(st, p);
  assert(p.count() == 1 && !strcmp(p.rec[0].name, "Christop") && biscuitIn(st, 0, "Pip", 30));
  MemStore two;
  Save a = house("Sam", "Rex", 8, 0), b = house("CHRISTOP", "Dot", 6, 0);
  two.save("crago", "s0", &a, sizeof a); two.save("crago", "s1", &b, sizeof b);
  putOld(two, OLD_NS, "pet3", old::MAGIC_V3, oldNamed("Christopher", "Pip", 30, 3));
  shell::Profiles q; boot(two, q);
  assert(q.count() == 2 && biscuitIn(two, 1, "Pip", 30) && !two.has(biscuit::STORE, "s0"));
}

// Both old places hold a save: the newer one wins. No name to match: the first profile gets it.
static void biscuitNewestToFirstProfile() {
  MemStore st;
  Save a = house("Ava", "Rex", 7, 0);
  st.save("crago", "s2", &a, sizeof a);                               // one profile, id 2
  putOld(st, OLD_NS, "pet1", old::MAGIC_V1, oldPet(10, 3600));
  putOld(st, "biscuit", "pet1", old::MAGIC_V1, oldPet(20, 60));       // saved later
  shell::Profiles p; boot(st, p);
  assert(p.count() == 1 && biscuitIn(st, 2, "Biscuit", 20));
  assert(!st.has("biscuit", "pet1") && st.has(OLD_NS, "pet1"));        // the other place is left alone
  MemStore other;
  putOld(other, OLD_NS, "pet3", old::MAGIC_V3, oldNamed("Sam", "Pip", 30, 3));
  putOld(other, "biscuit", "pet1", old::MAGIC_V1, oldPet(20, 3600));  // older than pet3
  shell::Profiles q; boot(other, q);
  assert(q.count() == 1 && !strcmp(q.rec[0].name, "Sam") && biscuitIn(other, 0, "Pip", 30));
  assert(!other.has(OLD_NS, "pet3") && other.has("biscuit", "pet1"));
}

// The marker's write failed after the newer pup moved in and its old place was cleared: the next boot finds the older
// place, and must not put that pup over the one played since. The older place stays, unread.
static void biscuitPlayedSinceKept() {
  MemStore st;
  Save a = house("Ava", "Rex", 7, 0);
  st.save("crago", "s2", &a, sizeof a);
  putOld(st, OLD_NS, "pet1", old::MAGIC_V1, oldPet(10, 3600));
  putOld(st, "biscuit", "pet1", old::MAGIC_V1, oldPet(20, 60));
  st.refuse = "porthole/mb";
  shell::Profiles p; boot(st, p);
  assert(biscuitIn(st, 2, "Biscuit", 20) && !st.has(shell::NS, "mb") && st.has(OLD_NS, "pet1"));
  uint8_t blob[shell::BLOB_MAX]; biscuit::Save s;                     // a day's play on the moved pup
  size_t n = st.load(biscuit::STORE, "s2", blob, sizeof blob);
  assert(biscuit::loadBlob(blob, n, s));
  // played on a firmware whose Biscuit saved v4, the longest it ever wrote: the migration reads that one too
  s.friendship = 45; uint8_t v4[biscuit::SAVE_V4_SIZE] = {}; memcpy(v4, &s, sizeof s - 4);
  os::save::seal(v4, sizeof v4, biscuit::SAVE_MAGIC, 4); st.save(biscuit::STORE, "s2", v4, sizeof v4);
  st.refuse = nullptr;
  shell::Profiles again; boot(st, again);
  assert(biscuitIn(st, 2, "Biscuit", 45) && st.has(shell::NS, "mb") && st.has(OLD_NS, "pet1"));
}

// A save that does not convert is left where it is and nothing is made from it. In the first firmware the newest key
// decides: a damaged pet3 hides an older pet2, as it did on that firmware.
static void biscuitCorruptIgnored() {
  MemStore st;
  old::PetV3 bad = oldNamed("Sam", "Pip", 30, 3); bad.base.energy = 500;
  putOld(st, OLD_NS, "pet3", old::MAGIC_V3, bad);
  putOld(st, OLD_NS, "pet2", old::MAGIC_V2, oldNamed("Sam", "Old", 5, 2));
  uint8_t junk[40] = {1, 2, 3}; st.save("biscuit", "pet1", junk, sizeof junk);
  shell::Profiles p; boot(st, p);
  assert(p.count() == 0 && !st.has(biscuit::STORE, "s0") && st.has(shell::NS, "mb"));
  assert(st.has(OLD_NS, "pet3") && st.has(OLD_NS, "pet2") && st.has("biscuit", "pet1"));
}

// Power lost after every write of the Biscuit migration: the next boot still ends with the one profile and its pup.
static void biscuitCrash() {
  auto setup = [](MemStore& st) { putOld(st, OLD_NS, "pet3", old::MAGIC_V3, oldNamed("Sam", "Pip", 30, 3)); };
  MemStore clean; setup(clean); int base = clean.writes;
  shell::Profiles p; boot(clean, p);
  int total = clean.writes - base;
  assert(total == 11);   // marker, erase "save" (Pets Club); erase s0 twice, f0, p0, biscuit/s0, marker, three erases
  for (int n = 0; n <= total; n++) {
    MemStore st; setup(st); st.budget = st.writes + n;
    shell::Profiles cut; boot(st, cut);
    st.budget = -1;
    shell::Profiles again; boot(st, again);
    assert(again.count() == 1 && !strcmp(again.rec[0].name, "Sam") && biscuitIn(st, 0, "Pip", 30));
    assert(st.has(shell::NS, "mb") && (n == 8 || oldGone(st)));   // cut right after the marker: pet3 lingers, unread
  }
}

// A write that fails while the board keeps running (a full or worn flash; power loss stops them all, see the crash
// tests) must not cost the save it was moving: no marker, the old copy kept, and the next boot does it again.
static void migrateFailedWrites() {
  shell::Profiles p, boot;
  MemStore st; setupLegacy(st); st.refuse = "crago/s0";                // the copy of the pre-house save
  shell::loadAll(st, p);
  assert(st.has("crago", "save") && !st.has(shell::NS, shell::MIGRATED));
  st.refuse = nullptr; shell::loadAll(st, boot);
  assert(boot.count() == 1 && !strcmp(petIn(st, "s0"), "Biscuit") && st.has(shell::NS, "m") && !st.has("crago", "save"));
  MemStore rec; setupHouses(rec); rec.refuse = "porthole/p1";          // one house's record
  shell::loadAll(rec, p);
  assert(!rec.has(shell::NS, "m"));                                     // or Kai's pup waits for whoever takes id 1 next
  rec.refuse = nullptr; shell::loadAll(rec, boot);
  assert(boot.count() == 3 && !strcmp(boot.rec[1].name, "Kai") && rec.has(shell::NS, "m"));
  MemStore pup; putOld(pup, OLD_NS, "pet3", old::MAGIC_V3, oldNamed("Sam", "Pip", 30, 3)); pup.refuse = "biscuit/s0";
  shell::loadAll(pup, p);                                               // Biscuit's old pup, its copy
  assert(pup.has(OLD_NS, "pet3") && !pup.has(shell::NS, "mb"));
  pup.refuse = nullptr; shell::loadAll(pup, boot);
  assert(biscuitIn(pup, 0, "Pip", 30) && oldGone(pup) && pup.has(shell::NS, "mb"));
}
// The same for the record of the profile made for Biscuit's old pup: without it the pup has no owner yet.
static void biscuitWaitsForItsProfile() {
  shell::Profiles p, boot;
  MemStore kid; putOld(kid, OLD_NS, "pet3", old::MAGIC_V3, oldNamed("Sam", "Pip", 30, 3)); kid.refuse = "porthole/p0";
  shell::loadAll(kid, p);
  assert(p.count() == 0 && kid.has(OLD_NS, "pet3") && !kid.has(shell::NS, "mb") && !kid.has(biscuit::STORE, "s0"));
  kid.refuse = nullptr; shell::loadAll(kid, boot);
  assert(boot.count() == 1 && !strcmp(boot.rec[0].name, "Sam") && biscuitIn(kid, 0, "Pip", 30) && oldGone(kid));
}
// The marker's own write failed on a device that never had houses, so the migration runs again next boot: a profile
// made since is not a house. Its face, code, stars and day's play are the profile's alone: never rebuilt from the pup.
static void remigrateKeepsProfiles() {
  MemStore st; st.refuse = "porthole/m";
  shell::Profiles p, boot; shell::loadAll(st, p);
  shell::Record kai = draft("Kai", 6, 1235); kai.avatar = 5;
  assert(shell::create(st, p, kai, STORES, 2) == 0);
  p.rec[0].stars = 40; p.rec[0].dayPlaySec = 600; assert(shell::saveRecord(st, p, 0));
  Save rex = house("Kai", "Rex", 6, 0); st.save("crago", "s0", &rex, sizeof rex);   // Kai's pup: Pets Club keeps no code
  shell::loadAll(st, boot);
  assert(!st.has(shell::NS, "m") && boot.count() == 1 && same(boot.rec[0], "Kai", 6, 5, 1235));
  assert(boot.rec[0].stars == 40 && boot.rec[0].dayPlaySec == 600);
  st.refuse = nullptr; shell::loadAll(st, boot);
  assert(st.has(shell::NS, "m") && same(boot.rec[0], "Kai", 6, 5, 1235) && boot.rec[0].stars == 40);
}

static void restBudget() {
  shell::Record r = draft("Sam", 8, 0);
  uint32_t t = NOW;
  for (uint32_t i = 1; i < shell::SESSION_SEC; i++) assert(!shell::play(r, t += 1, 1, false));
  assert(shell::play(r, t += 1, 1, false) && shell::restLeft(r, t) == shell::REST_SEC);
  r = draft("Sam", 8, 0);   // session limits apply even when playing alone
  assert(!shell::play(r, t += 60, 60, false) && r.playSec == 5);               // a clock jump counts 5 s at most
  r.playSec = shell::SESSION_SEC - 1;
  assert(shell::play(r, t += 1, 1, false));                                    // the budget runs out: rest begins
  assert(r.playSec == 0 && shell::resting(r, t) && shell::resting(r, t + shell::REST_SEC - 1));
  assert(!shell::play(r, t += 1, 1, false) && r.playSec == 0);                 // resting time does not count
  assert(!shell::resting(r, r.restUntil));
  shell::Record b = draft("Kai", 6, 0);
  b.playSec = 100; b.lastPlayed = t;
  shell::recharge(b, t + shell::REST_SEC - 1); assert(b.playSec == 100);   // a short break keeps the budget
  shell::recharge(b, t + shell::REST_SEC); assert(b.playSec == 0);         // a real break refills it
  // A clock set backwards must not strand anyone: a rest never lasts longer than REST_SEC from now...
  shell::Record c = draft("Ava", 7, 0);
  c.restUntil = t + 5 * 3600; assert(!shell::resting(c, t));
  c.restUntil = t + shell::REST_SEC; assert(shell::resting(c, t));
  // ...and "last played in the future" is not a real break.
  c.restUntil = 0; c.playSec = 100; c.lastPlayed = t + 3600;
  shell::recharge(c, t); assert(c.playSec == 100);
}

// A v3 record (before the skills book) loads with its stars and every skill new; v4 keeps the book.
static void recordV3() {
  shell::Record r = draft("Sam", 8, 1234); r.stars = 9;
  skills::seed(r.book, skills::ADD_SUB, 3, true); shell::seal(r);
  uint8_t v3[shell::REC_V3_SIZE]; memcpy(v3, &r, sizeof v3 - 4);
  uint16_t ver = 3, size = (uint16_t)shell::REC_V3_SIZE; memcpy(v3 + 4, &ver, 2); memcpy(v3 + 6, &size, 2);
  uint32_t crc = os::crc32(v3, sizeof v3 - 4); memcpy(v3 + sizeof v3 - 4, &crc, 4);
  shell::Record out;
  assert(shell::loadRecord(v3, sizeof v3, out) && out.stars == 9 && !skills::started(out.book, skills::ADD_SUB));
  assert(out.version == shell::REC_VERSION && out.size == sizeof(shell::Record));
  assert(shell::loadRecord(&r, sizeof r, out) && skills::get(out.book, skills::ADD_SUB).theta == 300);
}

static void recordV2V3(shell::Record r);
static void recordV5(shell::Record r);
// Daily cap, v2 record fields: a v1 record (44 bytes) still loads, with nothing played today.
static void recordV1() {
  shell::Record r = draft("Sam", 8, 1234); r.playSec = 42; shell::seal(r);
  uint8_t v1[shell::REC_V1_SIZE]; memcpy(v1, &r, sizeof v1 - 4);
  uint16_t ver = 1, size = (uint16_t)shell::REC_V1_SIZE; memcpy(v1 + 4, &ver, 2); memcpy(v1 + 6, &size, 2);
  uint32_t crc = os::crc32(v1, sizeof v1 - 4); memcpy(v1 + sizeof v1 - 4, &crc, 4);
  shell::Record out;
  assert(shell::loadRecord(v1, sizeof v1, out) && !strcmp(out.name, "Sam") && out.pin == 1234 && out.playSec == 42);
  assert(out.dayPlaySec == 0 && out.playDay == 0 && out.version == shell::REC_VERSION && out.size == sizeof(shell::Record));
  v1[10] ^= 1; assert(!shell::loadRecord(v1, sizeof v1, out));   // still CRC-checked
  r.dayPlaySec = 600; r.playDay = NOW / shell::DAY_SEC; shell::seal(r);   // the new fields round-trip
  assert(shell::loadRecord(&r, sizeof r, out) && out.dayPlaySec == 600 && out.playDay == NOW / shell::DAY_SEC);
  uint8_t wrong[sizeof r]; memcpy(wrong, &r, sizeof r); memcpy(wrong + 4, &ver, 2);
  crc = os::crc32(wrong, sizeof wrong - 4); memcpy(wrong + sizeof wrong - 4, &crc, 4);
  assert(!shell::loadRecord(wrong, sizeof wrong, out));   // a v1 header on a v2-sized blob is not a record
  recordV2V3(r);
  recordV5(r);
  recordV3();
}
// r as an older version would have stored it: its first `size` bytes, then a crc
static void oldRecord(const shell::Record& r, uint16_t ver, size_t size, uint8_t* blob) {
  const uint16_t n = (uint16_t)size; memcpy(blob, &r, size - 4); memcpy(blob + 4, &ver, 2); memcpy(blob + 6, &n, 2);
  const uint32_t crc = os::crc32(blob, size - 4); memcpy(blob + size - 4, &crc, 4);
}
// a v2 record (before the stars) loads with none; a v4 one (before Kid news) keeps its book, with nothing seen
static void recordV2V3(shell::Record r) {
  shell::Record out; uint8_t blob[sizeof r];
  r.stars = 9; r.newsSeen = 3; r.newsFrom = 4; skills::seed(r.book, skills::ADD_SUB, 3, true); shell::seal(r);
  oldRecord(r, 2, shell::REC_V2_SIZE, blob);
  assert(shell::loadRecord(blob, shell::REC_V2_SIZE, out) && out.stars == 0 && out.dayPlaySec == 600 && out.version == shell::REC_VERSION);
  oldRecord(r, 3, shell::REC_V3_SIZE, blob);
  assert(shell::loadRecord(blob, shell::REC_V3_SIZE, out) && out.stars == 9 && out.newsSeen == 0 && out.newsFrom == 0);
  oldRecord(r, 4, shell::REC_V4_SIZE, blob);
  assert(shell::loadRecord(blob, shell::REC_V4_SIZE, out) && skills::get(out.book, skills::ADD_SUB).theta == 300);
  assert(out.newsSeen == 0 && out.newsFrom == 0 && out.version == shell::REC_VERSION);
  assert(shell::loadRecord(&r, sizeof r, out) && out.stars == 9 && out.newsSeen == 3 && out.newsFrom == 4);
}
// a v5 record (16 cleared dots) keeps every one of them, and the 48 entries after start not cleared
static void recordV5(shell::Record r) {
  shell::Record out; uint8_t blob[sizeof r];
  r.stars = 9; r.newsSeen = 20; r.newsFrom = 5; r.newsTiles = 0x8005; r.newsSpots = 0x4002;
  memset(r.newsHi, 0xff, sizeof r.newsHi);   // not in a v5 blob
  oldRecord(r, 5, shell::REC_V5_SIZE, blob);
  assert(shell::loadRecord(blob, shell::REC_V5_SIZE, out) && out.version == shell::REC_VERSION && out.size == sizeof out);
  assert(!strcmp(out.name, r.name) && out.stars == 9 && out.newsSeen == 20 && out.newsFrom == 5);
  for (int n = 1; n <= 80; n++) {
    assert(shell::newsDone(out, n, false) == (n <= 5 || n == 7 || n == 20));
    assert(shell::newsDone(out, n, true) == (n < 5 || n == 6 || n == 19));
  }
  shell::Record again; shell::newsMark(out, 68, false); shell::seal(out);   // the last of the 64: nothing slides, and it is stored
  assert(shell::loadRecord(&out, sizeof out, again) && again.newsFrom == 5 && shell::newsDone(again, 68, false) && shell::newsDone(again, 20, false));
  blob[96] ^= 1; assert(!shell::loadRecord(blob, shell::REC_V5_SIZE, out));   // still CRC-checked
}

// 25 min a day per profile, alone or not; used up means resting until local midnight, then a fresh budget.
static void dailyCap() {
  shell::Record r = draft("Sam", 8, 0);
  const shell::Limits limits{1440, shell::DAILY_SEC / 60};   // isolate the daily cap from the shorter session limit
  uint32_t t = NOW;   // 10:00
  for (uint32_t i = 1; i < shell::DAILY_SEC; i++) assert(!shell::play(r, t += 1, 1, false, limits));
  assert(r.dayPlaySec == shell::DAILY_SEC - 1 && shell::restLeft(r, t) == 0);
  assert(shell::play(r, t += 1, 1, false, limits));                      // the last second: done for today
  assert(shell::playedToday(r, t) && shell::restLeft(r, t) == 14 * 3600 - shell::DAILY_SEC);
  assert(shell::play(r, t += 60, 60, false));                    // still done (a sim hook kept a game open)
  uint32_t midnight = NOW - NOW % shell::DAY_SEC + shell::DAY_SEC;
  assert(shell::restLeft(r, midnight - 1) == 1 && shell::restLeft(r, midnight) == 0);
  assert(!shell::play(r, midnight, 1, false) && r.dayPlaySec == 1 && r.playDay == midnight / shell::DAY_SEC);
  // with two profiles the cap wins over a turn: it ends the session too
  shell::Record k = draft("Kai", 6, 0);
  k.playDay = NOW / shell::DAY_SEC; k.dayPlaySec = shell::DAILY_SEC - 1; k.playSec = 100;
  assert(shell::play(k, NOW, 1, false) && k.playSec == 0 && shell::playedToday(k, NOW) && !shell::resting(k, NOW));
  assert(shell::restLeft(k, NOW) == 14 * 3600);
}

// No touch for a minute is not play: neither budget moves, but a used-up day still ends the game.
static void idleNotCounted() {
  shell::Record r = draft("Sam", 8, 0);
  uint32_t t = NOW;
  for (int i = 0; i < 3600; i++) assert(!shell::play(r, t += 1, 1, true));
  assert(r.dayPlaySec == 0 && r.playSec == 0 && r.lastPlayed == 0);   // idle is not play: lastPlayed stays
  assert(!shell::play(r, t += 1, 1, false) && r.dayPlaySec == 1 && r.playSec == 1);
  r.dayPlaySec = shell::DAILY_SEC;
  assert(shell::play(r, t += 1, 1, true));
}

// A tilt game is played without a touch: moving the board is activity, so two minutes of tilting count toward both
// budgets like touch play. A board at rest (sensor noise) or drifting slowly is idle after IDLE_MS, as before.
static void tiltIsActivity() {
  auto run = [](int seconds, int16_t gx, int16_t noise, ActivityTracker& a, shell::Record& r, uint32_t& t, uint32_t& ms) {
    Input in; in.gy = 1000; in.gz = 0;   // held upright
    for (int s = 0; s < seconds; s++) {
      for (int f = 0; f < 25; f++, ms += 40) {   // 25 frames a second, touch never down
        in.gx = (int16_t)(gx * ((s / 10) & 1) + (f & 1 ? noise : -noise));   // tilts to gx and back every 10 s
        a.step(in, false, ms);
      }
      shell::play(r, t += 1, 1, a.idleMs(ms) >= shell::IDLE_MS);
    }
  };
  ActivityTracker a; shell::Record r = draft("Sam", 8, 0);
  uint32_t t = NOW, ms = 0;
  run(120, 250, 15, a, r, t, ms);                            // tilting: every second counts
  assert(r.dayPlaySec == 120 && r.playSec == 120);
  run(120, 0, 15, a, r, t, ms);                              // set down, 30 mg of jitter: only the first minute counts
  assert(r.dayPlaySec >= 178 && r.dayPlaySec <= 180 && r.playSec == r.dayPlaySec);
  shell::Record d = draft("Kai", 6, 0); ActivityTracker b; ms = 0;
  run(1, 0, 0, b, d, t, ms);
  Input in; in.gy = 1000; in.gz = 0;
  for (int f = 0; f < 3000; f++) { in.gx = (int16_t)(f / 20); b.step(in, false, ms += 40); }   // 150 mg over two minutes
  assert(b.idleMs(ms) >= shell::IDLE_MS);                    // drift is not play (the first frame, from lying flat, was)
  // The widest swing int16 axes allow: three squares of 65535 wrap a 32-bit int negative, which read as "no move".
  ActivityTracker c; Input e; e.gx = e.gz = -32768; e.gy = 32767;
  c.step(e, true, 0);
  e.gx = e.gz = 32767; e.gy = -32768;
  c.step(e, false, 69960);
  c.step(e, false, 70000);   // a move takes two readings that agree
  assert(c.idleMs(70000) == 0);
}

// One sensor spike is not a move: a move takes two readings in a row, both over MOVE_MG from the reference and within
// MOVE_MG of each other, so a real tilt counts one sample late; a finger counts at once (chaos findings, 2026-12-09).
static void activitySpikes() {
  ActivityTracker a;
  Input in; in.gz = -1000;   // lying flat
  a.step(in, true, 0);
  in.gz = 1500; a.step(in, false, 40);    // a spike...
  in.gz = -1000; a.step(in, false, 80);   // ...and its return
  assert(a.idleMs(80) == 80);
  in.gx = 900; a.step(in, false, 120);    // two far readings that disagree
  in.gx = -900; a.step(in, false, 160);
  in.gx = 0; a.step(in, false, 200);
  assert(a.idleMs(200) == 200);
  in.gy = 500; in.gz = -860; a.step(in, false, 240);   // picked up: 30 degrees
  assert(a.idleMs(240) == 240);
  in.gy = 520; a.step(in, false, 280);                 // the next reading agrees
  assert(a.idleMs(280) == 0);
  a.step(in, false, 320);   // held there: the reference moved with it
  assert(a.idleMs(320) == 40);
  a.step(in, true, 360);    // a finger counts at once
  assert(a.idleMs(360) == 0);
  in.gx = 900; a.step(in, false, 400);   // shaken: three readings in a row far off, each far from the last
  in.gx = -900; a.step(in, false, 440);
  assert(a.idleMs(440) == 80);
  in.gx = 900; a.step(in, false, 480);
  assert(a.idleMs(480) == 0);
  ActivityTracker b;        // and so does the first reading (a shell just booted)
  b.step(in, false, 90000);
  assert(b.idleMs(90000) == 0);
}

// The clock set back never strands anyone: to an earlier day it lifts the cap; within the day the rest still ends
// at that day's midnight, so it never lasts more than a day.
static void capClockBack() {
  shell::Record r = draft("Sam", 8, 0);
  r.playDay = NOW / shell::DAY_SEC; r.dayPlaySec = shell::DAILY_SEC;
  assert(shell::restLeft(r, NOW) > 0 && shell::restLeft(r, NOW - 3600) == 15 * 3600);
  assert(shell::restLeft(r, NOW - shell::DAY_SEC) == 0 && !shell::playedToday(r, NOW - 2 * shell::DAY_SEC));
  assert(!shell::play(r, NOW - shell::DAY_SEC, 1, false) && r.dayPlaySec == 1);   // yesterday is a new budget
  // a turn rest stays clamped to REST_SEC and only counts with someone to hand over to
  shell::Record k = draft("Kai", 6, 0); k.restUntil = NOW + shell::REST_SEC;
  assert(shell::restLeft(k, NOW) == shell::REST_SEC && shell::restLeft(k, NOW) == shell::REST_SEC);
  k.restUntil = NOW + 5 * 3600; assert(shell::restLeft(k, NOW) == 0);
}

// An adult reset clears all budgets across stable profile ids and reboot, while preserving codes and game saves.
static void resetAllLimits() {
  static const int IDS[] = {0, 2, 3};
  MemStore st; shell::Profiles p; shell::loadAll(st, p);
  for (int i = 0; i < MAX_PROFILES; i++) shell::create(st, p, draft("Sam", 8, 1235), STORES, 2);
  shell::removeProfile(st, p, 1, STORES, 2);   // a hole must not stop the reset
  for (int id : IDS) {
    auto& r = p.rec[id];
    r.restUntil = NOW + shell::REST_SEC; r.playSec = shell::SESSION_SEC - 1;
    r.playDay = NOW / shell::DAY_SEC; r.dayPlaySec = shell::DAILY_SEC; r.lastPlayed = NOW;
    shell::saveRecord(st, p, id);
    Save s = house("Sam", "Rex", 8, 0); st.save("crago", shell::key('s', id), &s, sizeof s);
  }
  shell::resetLimits(st, p);
  shell::Profiles boot; shell::loadAll(st, boot);
  assert(boot.count() == 3 && !boot.used[1]);
  for (int id : IDS) {
    auto& r = boot.rec[id];
    assert(!r.restUntil && !r.playSec && !r.dayPlaySec && r.lastPlayed == NOW);
    assert(r.pin == 1235 && r.age == 8 && !strcmp(r.name, "Sam") && !strcmp(petIn(st, shell::key('s', id)), "Rex"));
    assert(!shell::restLeft(r, NOW) && !shell::restLeft(r, NOW - shell::DAY_SEC));
    assert(!shell::play(r, NOW + 1, 1, false) && r.playSec == 1 && r.dayPlaySec == 1);
    assert(!shell::play(r, NOW + shell::DAY_SEC, 1, false) && r.dayPlaySec == 1);
  }
  int w = st.writes; shell::resetLimits(st, p); assert(st.writes == w);   // repeat is harmless
}

// A failed write must not clear the RAM copy or make the retry skip it. Partial success stays valid after reboot.
static void resetLimitsRetry() {
  MemStore st; shell::Profiles p; shell::loadAll(st, p);
  for (int id = 0; id < MAX_PROFILES; id++) {
    shell::create(st, p, draft("Sam", 8, 0), STORES, 2);
    p.rec[id].restUntil = NOW + 60; p.rec[id].playSec = 359;
    p.rec[id].playDay = NOW / shell::DAY_SEC; p.rec[id].dayPlaySec = shell::DAILY_SEC;
    shell::saveRecord(st, p, id);
  }
  st.budget = st.writes + 1;
  assert(!shell::resetLimits(st, p));
  assert(!p.rec[0].dayPlaySec && !p.rec[0].playSec && !p.rec[0].restUntil);
  for (int id = 1; id < MAX_PROFILES; id++) assert(p.rec[id].dayPlaySec == shell::DAILY_SEC && p.rec[id].restUntil == NOW + 60);
  shell::Profiles boot; shell::loadAll(st, boot);
  for (int id = 0; id < MAX_PROFILES; id++) assert(!memcmp(&p.rec[id], &boot.rec[id], sizeof(shell::Record)));
  st.budget = -1; assert(shell::resetLimits(st, p));
  shell::loadAll(st, boot);
  for (int id = 0; id < MAX_PROFILES; id++) assert(!boot.rec[id].restUntil && !boot.rec[id].dayPlaySec && !boot.rec[id].playSec);
}

// RTC lost: the firmware guesses the clock as the newest lastPlayed + 60 s, the same day a capped kid was capped
// (a capped kid never moves lastPlayed). liftCaps frees them, on disk too, and leaves untouched records unwritten.
static void capAfterClockGuess() {
  MemStore st; shell::Profiles p; shell::loadAll(st, p);
  shell::create(st, p, draft("Sam", 8, 0), STORES, 2); shell::create(st, p, draft("Kai", 6, 0), STORES, 2);
  shell::Record& sam = p.rec[0];
  sam.playDay = NOW / shell::DAY_SEC; sam.dayPlaySec = shell::DAILY_SEC; sam.lastPlayed = NOW; shell::saveRecord(st, p, 0);
  uint32_t guess = sam.lastPlayed + 60;
  assert(shell::restLeft(sam, guess) > 0);                 // without the fix: "Back tomorrow" on every cold boot
  int before = st.writes;
  shell::liftCaps(st, p);
  assert(shell::restLeft(p.rec[0], guess) == 0 && st.writes == before + 1 && !strcmp(st.last, "porthole/p0"));
  shell::Profiles boot; shell::loadAll(st, boot);
  assert(boot.rec[0].dayPlaySec == 0 && shell::restLeft(boot.rec[0], guess) == 0);
}

// The launcher for 1..MAX_APPS games: every page's tiles and arrows are whole 24x22 targets a margin inside the glass,
// and nothing touches what it shares the screen with.
static bool within(const ui::Box& b, int margin) {
  return gfx::inCircle(b.x, b.y, margin) && gfx::inCircle(b.x + b.w, b.y, margin) && gfx::inCircle(b.x, b.y + b.h, margin) &&
         gfx::inCircle(b.x + b.w, b.y + b.h, margin);
}
static bool target(const ui::Box& b) { return b.w >= 24 && b.h >= 22 && within(b, 2); }   // 8 mm, 2 px off the bezel
static bool apart(const ui::Box& a, const ui::Box& b, int gap = 2) {   // targets: 2 px between them, the UI audit's spacing
  return a.x + a.w + gap <= b.x || b.x + b.w + gap <= a.x || a.y + a.h + gap <= b.y || b.y + b.h + gap <= a.y;
}
static constexpr ui::Box BACK = {64, -4, 32, 32};
static void launcherPages() {   // six a page; each game on exactly one page, in order
  assert(launcher::pages(0) == 1 && launcher::count(0, 0) == 0);
  assert(launcher::pages(6) == 1 && launcher::pages(7) == 2 && launcher::pages(10) == 2 && launcher::pages(12) == 2);
  assert(launcher::count(10, 0) == 6 && launcher::count(10, 1) == 4 && launcher::count(10, 2) == 0);
  for (int n = 1; n <= MAX_APPS; n++) {
    int seen = 0;
    for (int p = 0; p < launcher::pages(n); p++) {
      assert(launcher::first(n, p) == seen && launcher::count(n, p) >= 1);
      for (int k = seen; k < seen + launcher::count(n, p); k++) assert(launcher::pageOf(n, k) == p);
      seen += launcher::count(n, p);
    }
    assert(seen == n);
  }
}
// The Workshop: the add-ons after the games, three a page in the second row, each on exactly one page, in order.
static void workshopPages() {
  for (int g = 1; g + 1 <= MAX_APPS; g++)
    for (int a = 0; g + a <= MAX_APPS; a++) {
      const launcher::Pages pg = {g, a};
      assert(pg.total() == launcher::pages(g) + (a + 2) / 3 && (a > 0) == pg.workshop(pg.total() - 1));
      int seen = 0;
      for (int p = 0; p < pg.total(); p++) {
        assert(pg.first(p) == seen && pg.count(p) >= 1);
        for (int i = 0; i < pg.count(p); i++) {
          assert(pg.pageOf(seen + i) == p && target(pg.tile(p, i)));
          if (pg.workshop(p)) assert(pg.tile(p, i).y > launcher::WORKSHOP_Y + 8);   // under the title
        }
        seen += pg.count(p);
      }
      assert(seen == g + a && pg.count(pg.total()) == 0);
    }
}
// Demo mode's launcher: "What is this?" in the header row, and the QR key between arrows that stand further apart.
static void demoLauncherLayout() {
  const ui::Box demo[] = {launcher::DEMO_WHAT, launcher::DEMO_QR, launcher::pageArrow(false, true), launcher::pageArrow(true, true)};
  for (int a = 0; a < 4; a++) {
    assert(target(demo[a]));
    for (int b = 0; b < a; b++) assert(apart(demo[a], demo[b]));
  }
  assert(within(launcher::CAPTION, 2));
  for (int m = 1; m <= launcher::PER_PAGE; m++)
    for (int i = 0; i < m; i++) {
      const int rowStart = i / 3 * 3, rowEnd = rowStart + 3 < m ? rowStart + 3 : m;   // this tile's row: [rowStart, rowEnd)
      const ui::Box t = launcher::tile(i, m), first = launcher::tile(rowStart, m), last = launcher::tile(rowEnd - 1, m);
      assert(target(t) && first.x == 160 - last.x - last.w);   // whole, and each row centered
      for (const ui::Box& f : demo) assert(apart(t, f));
      for (int j = 0; j < i; j++) assert(apart(t, launcher::tile(j, m)));
    }
}
static void controls(const ui::Box* boxes, int n) {
  for (int i = 0; i < n; i++) {
    assert(target(boxes[i]) && apart(boxes[i], BACK));
    for (int j = 0; j < i; j++) assert(apart(boxes[i], boxes[j]));
  }
}
static void launcherLayout() {
  launcherPages();
  demoLauncherLayout();
  ui::Box picker[MAX_PROFILES + 1] = {shell::GEAR};
  for (int count = 1; count <= MAX_PROFILES; count++) {
    for (int i = 0; i < count; i++) picker[i + 1] = launcher::picker(i, count);
    controls(picker, count + 1);
  }
  ui::Box wheel[launcher::PER_PAGE + 3] = {launcher::PROFILE, launcher::pageArrow(false), launcher::pageArrow(true)};
  for (int m = 1; m <= launcher::PER_PAGE; m++) {
    for (int i = 0; i < m; i++) wheel[i + 3] = launcher::wheel(i, m);
    controls(wheel, m + 3);
  }
  const ui::Box log[] = {launcher::CHANGE_AVATAR, launcher::LIGHT};
  controls(log, 2);
  ui::Box edit[launcher::COLORS + 4] = {launcher::faceArrow(false), launcher::faceArrow(true), launcher::ROLL, launcher::SAVE};
  for (int i = 0; i < launcher::COLORS; i++) edit[i + 4] = launcher::scarf(i);
  controls(edit, launcher::COLORS + 4);
  for (int i = 0; i < 3; i++) assert(target(launcher::sun(i)) && apart(launcher::sun(i), launcher::LIGHT_AUTO));
  assert(launcher::nameFits("Star Fighter") && launcher::nameFits("Pets Club") && !launcher::nameFits("A very long game name"));
}

// Paging through a Shell with eight stub games (6 + 2): the arrows, a game's page kept after it, page 0 for a new pick.
struct StubApp : App {
  const char* label; int entered = 0, left = 0, updated = 0; bool home = false, saving = false; uint32_t payload = 42;
  bool maker = false;   // an add-on (App::addon): the Workshop
  explicit StubApp(const char* n) : label(n) {}
  const char* name() const override { return label; }
  bool addon() const override { return maker; }
  const gfx::Sprite& icon() const override { static const uint8_t px[1] = {C_T}; static const gfx::Sprite s = {1, 1, px}; return s; }
  const char* store() const override { return "stub"; }
  bool daylight = false; uint32_t* stars = nullptr;
  size_t got = 0;   // the open profile's save as the last enter handed it over (its length; 0 = none)
  void enter(const AppEnter& e) override {
    assert(e.svc);
    entered++; daylight = e.daylight; stars = e.stars; got = 0;
    for (int i = 0; i < e.n; i++) if (e.who && e.all[i].id == e.who->id) got = e.saves[i].len;
  }
  void update(uint32_t, uint32_t, const Input&) override { updated++; }
  void render() override {}
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  const void* blob = nullptr; size_t blobLen = 0;   // what takeSave hands over instead of payload, when set
  bool takeSave(const void** data, size_t* len, bool allowed) override {
    if (!saving || !allowed) return false;
    *data = blob ? blob : &payload; *len = blob ? blobLen : sizeof payload; return true;
  }
  bool wantsHome() override { const bool h = home; home = false; return h; }
  int suspends = 0;
  uint32_t exitMs = 0;
  const char* exitWhy = "";
  void suspend() override { suspends++; }
  void leaveAt(uint32_t ms, const char* why) override { exitMs = ms; exitWhy = why; leave(); }
  void leave() override { left++; }
  const char* screenName() const override { return "stub"; }
  void debugPrint() override {}
  void debugCmd(const char*) override {}
};
// These pre-existing tests isolate profiles, brightness, PIN recovery and cap behavior from the new schedule, and from
// the first-run wizard: their board was set up already (a fresh one asks the grown-up first).
static void bootWithoutHours(Shell& sh, shell::Store& st, App* const* apps, int n, shell::System* sys = nullptr) {
  auto window = shell::loadPlayWindow(st); window.enabled = 0;
  shell::Setup setup;
  if (!shell::loadSetup(st, setup)) assert(shell::saveSetup(st, setup));
  assert(shell::savePlayWindow(st, window)); sh.begin(st, apps, n, sys);
}
static uint32_t testNow = NOW;   // the wall clock frame() hands the shell; tests that move it put it back
static void frame(Shell& sh, uint32_t& ms, const Input& in) { ms += 700; sh.update(testNow, ms, in); sh.render(); }   // past FreshGate
static void tapAt(Shell& sh, uint32_t& ms, const ui::Box& b) {   // the middle of b
  Input in{}; in.pressed = in.tap = in.released = true; in.x = in.downX = b.x + b.w / 2; in.y = in.downY = b.y + b.h / 2;
  frame(sh, ms, in);
}
static bool on(const Shell& sh, const char* screen) { return !strcmp(sh.screenName(), screen); }
static void home(Shell& sh, uint32_t& ms, StubApp& a) { a.home = true; frame(sh, ms, Input{}); assert(on(sh, "launcher")); }
static constexpr ui::Box FIRST_PLAYER = launcher::picker(0, 2);   // one profile and the +
// A break with the game left open refills the session: idle frames keep moving lastPlayed, so the picker's recharge
// never sees it; the first touch after REST_SEC without one does (clock chaos finding 1, 2026-12-11). A shorter
// pause keeps the session.
static void breakInAGame() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  StubApp app("One"); App* const apps[1] = {&app};
  bootWithoutHours(sh, st, apps, 1); frame(sh, ms, Input{}); sh.createProfile("Sam", 8, "");
  Input touch{}; touch.down = true;
  auto played = [&](uint32_t idleMs) {   // 5 min of play, idleMs put down, one touch; the session as saved
    assert(sh.openApp("One"));
    for (int i = 0; i < 300; i++) { testNow++; frame(sh, ms, touch); ms += 300; }
    ms += idleMs; testNow += idleMs / 1000; frame(sh, ms, Input{});
    testNow++; frame(sh, ms, touch); home(sh, ms, app);
    shell::Profiles p; shell::loadAll(st, p); return p.rec[0].playSec;
  };
  assert(played(5 * 60000) >= 300);                 // a short pause: the session goes on
  assert(played(shell::REST_SEC * 1000) <= 5);      // a real break: a fresh session
  testNow = NOW;
}
// The clock went back past a kid's last play: recharge cannot see the break (clock chaos finding 2, 2026-12-11). A
// guessed clock (lost RTC) refills the session; a clock put right moves the last play back by the same jump.
static void clockBackRefills() {
  MemStore st; shell::Profiles p; shell::loadAll(st, p);
  shell::create(st, p, draft("Sam", 8, 0), STORES, 2); shell::create(st, p, draft("Kai", 6, 0), STORES, 2);
  p.rec[0].playSec = 500; p.rec[0].lastPlayed = NOW + 1800; shell::saveRecord(st, p, 0);
  p.rec[1].playSec = 400; p.rec[1].lastPlayed = NOW - 60; shell::saveRecord(st, p, 1);
  const int before = st.writes;
  shell::restAhead(st, p, NOW);
  assert(p.rec[0].playSec == 0 && p.rec[1].playSec == 400 && st.writes == before + 1);
  StubApp app("One"); App* const apps[1] = {&app}; uint32_t ms = 0;
  static Shell sh; bootWithoutHours(sh, st, apps, 1); frame(sh, ms, Input{});
  shell::loadAll(st, p); p.rec[1].lastPlayed = NOW + 3600; shell::saveRecord(st, p, 1);
  sh.begin(st, apps, 1); sh.clockRestored(); frame(sh, ms, Input{});
  shell::loadAll(st, p); assert(p.rec[1].playSec == 0);
  p.rec[0].playSec = 300; p.rec[0].lastPlayed = NOW; shell::saveRecord(st, p, 0); sh.begin(st, apps, 1);
  sh.clockMoved(NOW, NOW + 7200);   // forward: no break hides
  shell::loadAll(st, p); assert(p.rec[0].playSec == 300);
  sh.clockMoved(NOW, NOW - 7200);   // back, mid-game: the last play moves with it and the session goes on
  shell::loadAll(st, p); assert(p.rec[0].playSec == 300 && p.rec[0].lastPlayed == NOW - 7200);
  p.rec[0].lastPlayed = NOW - 1800; shell::saveRecord(st, p, 0); sh.begin(st, apps, 1);
  sh.clockMoved(NOW, NOW - 7200);   // back, half an hour after the last play: that break counts
  shell::loadAll(st, p); shell::recharge(p.rec[0], NOW - 7200); assert(p.rec[0].playSec == 0);
  // A rest under way when the clock goes back still ends on the true clock, whether by 200 s or a day; one over stays over.
  for (const uint32_t back : {200u, 86400u}) {
    p.rec[0].restUntil = NOW + 300; p.rec[1].restUntil = NOW - 10; shell::saveRecord(st, p, 0); shell::saveRecord(st, p, 1);
    sh.begin(st, apps, 1); sh.clockMoved(NOW, NOW - back);
    shell::loadAll(st, p);
    assert(p.rec[0].restUntil == NOW + 300 - back && shell::resting(p.rec[0], NOW - back));
    assert(p.rec[1].restUntil == NOW - 10 - back && !shell::resting(p.rec[1], NOW - back));
  }
  assert(shell::clockJumped(-2) && shell::clockJumped(2) && shell::clockJumped(3600) && shell::clockJumped(-3600));
  assert(!shell::clockJumped(-1) && !shell::clockJumped(1) && !shell::clockJumped(0));
}
// The clock jumps forward mid-game (a new board's first time fix): no break, so the session keeps counting and ends at
// 900 s of play; a rest under way when it jumps still lasts in full. A real night away still refills the session
// (clock chaos finding, seed 48182 firstboot, 2026-12-17).
static void clockForwardKeepsSession() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  StubApp app("One"); App* const apps[1] = {&app};
  bootWithoutHours(sh, st, apps, 1); frame(sh, ms, Input{}); sh.createProfile("Sam", 8, "");
  Input touch{}; touch.down = true;
  auto play = [&](int sec) {   // seconds of play until the rest comes, or sec
    int n = 0;
    while (n < sec && !on(sh, "rest")) { ms += 300; testNow++; frame(sh, ms, touch); n++; }
    return n;
  };
  auto fiveMin = [&] { assert(sh.openApp("One") && play(300) == 300); home(sh, ms, app); };
  auto jump = [&](int64_t by) { const uint32_t from = testNow; testNow = (uint32_t)(testNow + by); sh.clockMoved(from, testNow); };
  auto repick = [&] {   // out to the picker and back in: the picker's recharge is where a hidden break would show
    tapAt(sh, ms, BACK); assert(on(sh, "picker"));
    tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "launcher"));
  };
  shell::Profiles p;
  auto reboot = [&] {   // limits cleared, back in from the picker
    shell::loadAll(st, p); shell::resetLimits(st, p); sh.begin(st, apps, 1); frame(sh, ms, Input{}); tapAt(sh, ms, FIRST_PLAYER);
  };
  fiveMin(); jump(23 * 3600);
  repick(); assert(sh.openApp("One"));
  const int more = play(900);
  assert(app.exitMs == ms && !strcmp(app.exitWhy, "time_up"));
  assert(on(sh, "rest") && more <= 900 - 300 + 5);   // the session ends at 900 s of play, jump or no jump
  jump(3600); frame(sh, ms, Input{});
  shell::loadAll(st, p); assert(shell::resting(p.rec[0], testNow) && on(sh, "rest"));
  reboot(); fiveMin();
  ms += 10 * 3600 * 1000u; testNow += 10 * 3600;   // a night away: the clock and millis both move, no jump
  repick(); assert(sh.openApp("One") && play(900) >= 900 - 5);   // a fresh session
  // An earlier boot's last play stays a break through a clock set back past this boot's start and then put forward.
  reboot(); fiveMin();
  ms += 3600 * 1000u; testNow += 3600; sh.begin(st, apps, 1); frame(sh, ms, Input{});   // a reboot an hour on
  shell::loadAll(st, p); jump((int64_t)p.rec[0].lastPlayed - testNow); jump(10 * 3600);   // back to it, then on
  tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "launcher") && sh.openApp("One") && play(900) >= 900 - 5);
  testNow = NOW;
}
// Telemetry from the shell: a kid's player id comes from their name and the device's secret, so it is the same on
// every pick and nothing is stored for it; then the game's open and close with how long, the stars and the way out.
static uint32_t telemetryClock() { return testNow; }
static void telemetryEvents() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  StubApp app("One"); App* const apps[1] = {&app};
  bootWithoutHours(sh, st, apps, 1); frame(sh, ms, Input{});
  sh.createProfile("Sam", 8, "");
  static telemetry::Queue q; q.begin(telemetryClock, "1.0.0");
  telemetry::Config c; assert(telemetry::parseConfig("posthog https://h.example phc_k", c));
  c.salt[0] = 9;
  q.configure(c); telemetry::install(&q);
  tapAt(sh, ms, BACK); tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "launcher"));
  assert(q.size() == 1);   // player_selected
  sh.suspend(); assert(!app.suspends);   // launcher
  assert(sh.openApp("One")); stars::award(app.stars, 3); frame(sh, ms, Input{});
  sh.suspend(); assert(app.suspends == 1 && !app.left);
  home(sh, ms, app);
  assert(app.exitMs == ms && !strcmp(app.exitWhy, "home"));
  assert(q.size() == 4);   // and game_opened, the screen it was on, game_closed
  static char body[8192]; int taken = 0;
  q.batch(body, sizeof body, &taken);
  char sam[17]; q.playerId(0, "Sam", sam);
  assert(taken == 4 && strstr(body, "\"event\":\"player_selected\"") && strstr(body, sam) && strstr(body, "\"age\":8"));
  assert(strstr(body, "\"event\":\"game_opened\"") && strstr(body, "\"game\":\"One\",\"screen\":\"stub\",\"secs\":1"));
  assert(strstr(body, "\"game\":\"One\",\"seconds\":1,\"stars\":3,\"exit\":\"home\",\"active_s\":1,\"where\":\"stub\""));
  q.drop(taken);
  // A minute and a half with no touch: a heartbeat at the minute, and the idle stretch is not active time.
  assert(sh.openApp("One"));
  for (int i = 0; i < 130; i++) frame(sh, ms, Input{});
  home(sh, ms, app);
  q.batch(body, sizeof body, &taken);
  const char* beat = strstr(body, "\"event\":\"game_heartbeat\"");
  const char* closed = strstr(body, "\"seconds\":91,");
  int active = -1;
  assert(beat && strstr(beat, "\"game\":\"One\",\"active_s\":") && closed && sscanf(strstr(closed, "active_s"), "active_s\":%d", &active) == 1);
  assert(active >= 55 && active <= 61);   // idle from the last tap, a few frames before
  q.drop(taken);
  assert(!strstr(body, "Sam"));   // the name stays on the board
  char kai[17], again[17]; q.playerId(1, "Kai", kai); q.playerId(0, "Sam", again);
  assert(strcmp(sam, kai) && !strcmp(sam, again));
  c.salt[0] = 10; q.configure(c); q.playerId(0, "Sam", again);
  assert(strcmp(sam, again));     // turned off and on: a new secret, new ids
  telemetry::install(nullptr);
}
// A tap on Save right after the name's OK picks the displayed face; a slow double tap on OK does not pick what lies under it.
static bool faceAfterName(int x, int y, uint32_t after) {
  MemStore st; static Shell sh; uint32_t ms = 0;
  StubApp app("One"); App* const apps[1] = {&app};
  bootWithoutHours(sh, st, apps, 1); frame(sh, ms, Input{}); tapAt(sh, ms, launcher::picker(0, 1)); assert(on(sh, "new_name"));
  tapAt(sh, ms, {65, 52, 1, 1}); tapAt(sh, ms, {119, 127, 1, 1}); assert(on(sh, "new_avatar"));   // a letter, then OK
  Input in{}; in.pressed = in.tap = in.released = true; in.x = in.downX = x; in.y = in.downY = y;
  ms += after; sh.update(testNow, ms, in);
  return on(sh, "age");
}
static void quickTapAfterName() {
  assert(faceAfterName(94, 135, 300));   // the first portrait
  ui::FreshGate g; g.shownAt(1000, 119, 127);   // where OK lifted: a slow double tap's second press waits
  Input again{}; again.pressed = again.tap = true; again.x = 121; again.y = 125;
  g.filter(again, 1300); assert(!again.tap && g.closed);
}
// A page that came up by itself: its button where the last page had one takes no tap from a finger that never stopped,
// however long it goes on. The rest of the page does, and opens nothing for the next tap there.
static void tapsOnAPageThatCame() {
  ui::FreshGate g; g.shownAlone(1000, {40, 90, 60, 30});
  const auto tap = [&g](uint32_t ms, int y = 100) {
    Input in{}; in.down = in.pressed = true; in.x = 50; in.y = y; g.filter(in, ms);
    Input up{}; up.released = up.tap = true; up.x = 50; up.y = y; g.filter(up, ms + 60);
    return up.tap;
  };
  assert(!tap(1200, 12));
  for (uint32_t ms = 1300; ms < 20000; ms += 800) assert(!tap(ms) && tap(ms + 400, 12));
  assert(tap(21300) && tap(21500));
}
// The arrows and the page kept after a game. A new player starts on the first page.
static void launcherPaging() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  StubApp a[8] = {StubApp("One"), StubApp("Two"), StubApp("Three"), StubApp("Four"), StubApp("Five"), StubApp("Six"),
                  StubApp("Seven"), StubApp("Eight")};
  App* const list[8] = {&a[0], &a[1], &a[2], &a[3], &a[4], &a[5], &a[6], &a[7]};
  bootWithoutHours(sh, st, list, 8); frame(sh, ms, Input{});
  sh.createProfile("Sam", 8, "");
  const ui::Box l = launcher::pageArrow(false), r = launcher::pageArrow(true), first = launcher::wheel(0, 6);
  const ui::Box p1 = launcher::wheel(1, 2);
  assert(on(sh, "launcher"));
  tapAt(sh, ms, l);                                   // page 0: no page to the left, nothing there
  // Just inside the top of each painted disc, including both badges below the middle row.
  tapAt(sh, ms, {40, 22, 1, 1}); assert(a[0].entered == 1); home(sh, ms, a[0]);
  tapAt(sh, ms, {36, 92, 1, 1}); assert(a[2].entered == 1); home(sh, ms, a[2]);
  tapAt(sh, ms, {123, 92, 1, 1}); assert(a[5].entered == 1); home(sh, ms, a[5]);
  tapAt(sh, ms, r);                                   // page 1: games 6 and 7
  tapAt(sh, ms, r);                                   // the last page: no right arrow
  tapAt(sh, ms, p1); assert(a[7].entered == 1 && on(sh, "stub")); home(sh, ms, a[7]);
  tapAt(sh, ms, p1); assert(a[7].entered == 2); home(sh, ms, a[7]);   // back from a game: still its page
  tapAt(sh, ms, l); tapAt(sh, ms, first); assert(a[0].entered == 2); home(sh, ms, a[0]);
  tapAt(sh, ms, r);                                   // page 1, then a new pick from the picker lands on page 0
  tapAt(sh, ms, BACK); assert(on(sh, "picker"));
  tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "launcher"));
  tapAt(sh, ms, first); assert(a[0].entered == 3 && a[7].entered == 2);
  // A page turned is a new screen: a second tap 100 ms later (a kid's double tap, here on the other arrow) is not taken.
  home(sh, ms, a[0]); tapAt(sh, ms, r);
  Input quick{}; quick.pressed = quick.tap = quick.released = true; quick.x = quick.downX = l.x + 12; quick.y = quick.downY = l.y + 11;
  ms += 100; sh.update(testNow, ms, quick); sh.render();
  tapAt(sh, ms, p1); assert(a[7].entered == 3);   // still page 1
}
// The device's games ("sys"/"games"): versioned, crc'd, read back; anything else loads as all on. Ids are unique and
// 1..32. A profile's create and delete still erase porthole/f<id>, the favorites older firmware wrote, and so does
// loading an older record.
static void gamesOffBlob() {
  MemStore st;
  assert(shell::loadGamesOff(st) == 0 && shell::saveGamesOff(st, 0x5) && shell::loadGamesOff(st) == 0x5);
  st.find("sys", "games")->data[4] ^= 0x10; assert(shell::loadGamesOff(st) == 0);    // corrupt: every game on
  st.budget = st.writes; assert(!shell::saveGamesOff(st, 0x1)); st.budget = -1;
  static const uint8_t good[] = {1, 2, 32}, dup[] = {1, 2, 1}, zero[] = {1, 0}, big[] = {33};
  assert(shell::validIds(good, 3) && !shell::validIds(dup, 3) && !shell::validIds(zero, 2) && !shell::validIds(big, 1));
  shell::Profiles p; shell::loadAll(st, p);
  const uint8_t old[24] = {1};
  const int id = shell::create(st, p, draft("Sam", 8, 0), STORES, 2);
  assert(st.save(shell::NS, "f0", old, sizeof old)); shell::removeProfile(st, p, id, STORES, 2); assert(!st.has(shell::NS, "f0"));
  assert(st.save(shell::NS, "f0", old, sizeof old)); shell::create(st, p, draft("Kai", 6, 0), STORES, 2); assert(!st.has(shell::NS, "f0"));
  // a record from before Kid news (v4) frees its favorites as it loads; a current one leaves the key alone
  uint8_t v4[shell::REC_V4_SIZE]; oldRecord(p.rec[0], 4, shell::REC_V4_SIZE, v4);
  assert(st.save(shell::NS, "p0", v4, sizeof v4) && st.save(shell::NS, "f0", old, sizeof old));
  shell::loadAll(st, p); assert(p.used[0] && !strcmp(p.rec[0].name, "Kai") && !st.has(shell::NS, "f0"));
}
// An older firmware's favorites (porthole/f<id>) are left alone: the launcher shows every game switched on.
static void oldFavoritesIgnored() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  StubApp a[8] = {StubApp("One"), StubApp("Two"), StubApp("Three"), StubApp("Four"), StubApp("Five"), StubApp("Six"),
                  StubApp("Seven"), StubApp("Eight")};
  App* const list[8] = {&a[0], &a[1], &a[2], &a[3], &a[4], &a[5], &a[6], &a[7]};
  bootWithoutHours(sh, st, list, 8); sh.createProfile("Sam", 8, "");
  const uint8_t old[24] = {0x50, 0x46, 0x41, 0x56, 1, 0, 24, 0, 1, 1, 8};   // "PFAV" v1, Eight starred
  assert(st.save(shell::NS, "f0", old, sizeof old));
  bootWithoutHours(sh, st, list, 8); frame(sh, ms, Input{}); tapAt(sh, ms, FIRST_PLAYER);
  tapAt(sh, ms, launcher::wheel(0, 6)); assert(a[0].entered == 1); home(sh, ms, a[0]);
  MemStore::Entry* e = st.find(shell::NS, "f0"); assert(e && e->len == sizeof old && !memcmp(e->data, old, sizeof old));
}
// Every game is on every profile's launcher, a kid's, a teen's and a grown-up's alike.
static void everyGameEveryAge() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  StubApp a[2] = {StubApp("One"), StubApp("Two")};
  App* const list[2] = {&a[0], &a[1]};
  bootWithoutHours(sh, st, list, 2);
  const uint8_t ages[3] = {8, shell::AGE_TEEN, shell::AGE_ADULT};
  const char* names[3] = {"Kid", "Teen", "Mum"};
  for (int i = 0; i < 3; i++) {
    sh.createProfile(names[i], ages[i], ""); frame(sh, ms, Input{});
    assert(on(sh, "launcher"));
    tapAt(sh, ms, launcher::wheel(1, 2));   // the second tile of two, whatever the age
    assert(a[1].entered == i + 1);
    home(sh, ms, a[1]);
  }
}
// The captain's sun at 22:00. Auto keeps the clock's night at a full backlight; a picked level is daylight on the
// shell's screens and in the games (AppEnter::daylight) at its own backlight, kept in "sys"/"lite" across a reboot;
// picking the level already on writes nothing, and a stray byte is Auto.
static void brightness() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubApp a("One"); App* const list[1] = {&a};
  const uint32_t night = NOW + 12 * 3600;
  auto step = [&](const Input& in) { ms += 700; sh.update(night, ms, in); sh.render(); };
  auto tap = [&](const ui::Box& b) { Input in{}; in.pressed = in.tap = in.released = true; in.x = in.downX = b.x + b.w / 2; in.y = in.downY = b.y + b.h / 2; step(in); };
  auto pick = [&](const ui::Box& b) {
    tap(launcher::PROFILE); assert(on(sh, "log")); tap(launcher::LIGHT); assert(on(sh, "light"));
    tap(b); assert(on(sh, "log")); tap(BACK); assert(on(sh, "launcher"));
  };
  bootWithoutHours(sh, st, list, 1); sh.createProfile("Sam", 8, ""); step(Input{});
  assert(on(sh, "launcher") && sh.tint() == TINT_NIGHT && sh.backlight() == 100);   // Auto, as before
  tap(launcher::wheel(0, 1)); assert(a.entered == 1 && !a.daylight); home(sh, ms, a);
  static const uint8_t PCT[3] = {100, 65, 40};   // Bright, Medium, Soft: the suns left to right
  for (int i = 0; i < 3; i++) { pick(launcher::sun(i)); assert(sh.tint() == TINT_DAY && sh.backlight() == PCT[i]); }
  tap(launcher::wheel(0, 1)); assert(a.entered == 2 && a.daylight); home(sh, ms, a);
  int w = st.writes;
  pick(launcher::sun(2)); assert(st.writes == w);   // Soft again: no flash write
  pick(BACK); assert(sh.backlight() == 40);   // Back keeps it
  bootWithoutHours(sh, st, list, 1); step(Input{}); assert(on(sh, "picker") && sh.tint() == TINT_DAY && sh.backlight() == 40);   // reboot
  tap(FIRST_PLAYER); pick(launcher::LIGHT_AUTO); assert(sh.tint() == TINT_NIGHT && sh.backlight() == 100);
  const uint8_t bad = shell::LIGHT_COUNT; st.save("sys", "lite", &bad, 1);
  bootWithoutHours(sh, st, list, 1); step(Input{}); assert(sh.tint() == TINT_NIGHT && sh.backlight() == 100);
}

// The firmware's backlight at every level: the level in use, 30% after a minute idle, dark after five; a game asleep
// 40%, dark after 20 s. Dark whatever the level, or the wireless updater never runs.
static void backlightSteps() {
  for (uint8_t active : shell::LIGHT_BACKLIGHT) {
    assert(shell::backlightFor(false, 0, active) == active && shell::backlightFor(false, shell::IDLE_MS, active) == active);
    assert(shell::backlightFor(false, shell::IDLE_MS + 1, active) == 30 && shell::backlightFor(false, 300000, active) == 30);
    assert(shell::backlightFor(false, 300001, active) == 0 && shell::backlightFor(false, 3600000, active) == 0);
    assert(shell::backlightFor(true, 0, active) == 40 && shell::backlightFor(true, 20000, active) == 40);
    assert(shell::backlightFor(true, 20001, active) == 0);
  }
  // Sleep follows whichever dark applies, 10 s into it, and only ever in the dark.
  for (int a = 0; a < 2; a++) {
    const bool asleep = a;
    const uint32_t dark = (asleep ? shell::ASLEEP_DARK_MS : shell::DARK_MS) + shell::SLEEP_AFTER_DARK_MS;
    assert(!shell::sleepFor(asleep, dark) && shell::sleepFor(asleep, dark + 1) && shell::backlightFor(asleep, dark + 1, 100) == 0);
  }
}

// Release order is numeric per part, and a dev build is never offered anything.
static void versions() {
  int v[3];
  assert(shell::parseVersion("0.15.0", v) && v[0] == 0 && v[1] == 15 && v[2] == 0);
  assert(shell::parseVersion("v0.15.0", v) && v[1] == 15);
  // The huge parts: strtol saturates at 2^31-1 on the board and wraps through a 64-bit long here; both must refuse.
  static const char* const BAD[] = {"dev", "", "1.2", "1.2.3x", "1..2", "v", "-1.2.3", nullptr, "100000.0.0",
                                    "0.4294967297.0", "0.0.99999999999999999999"};
  assert(shell::parseVersion("99999.99999.99999", v) && v[2] == 99999);
  for (const char* bad : BAD) assert(!shell::parseVersion(bad, v));
  assert(shell::newer("0.10.0", "0.9.0") && !shell::newer("0.9.0", "0.10.0"));   // 10 > 9, not "1" < "9"
  assert(!shell::newer("v0.15.0", "0.15.0") && !shell::newer("0.15.0", "v0.15.0"));   // equal: no update
  assert(shell::newer("1.0.0", "0.99.99"));
  assert(!shell::newer("0.16.0", "dev") && !shell::newer("dev", "0.15.0") && !shell::newer("0.16", "0.15.0"));
  // Only installed test builds can name a release base. A channel must still offer a real release.
  assert(shell::newer("0.50.0", "test-0.49.23"));
  assert(!shell::newer("0.49.23", "test-0.49.23"));
  assert(!shell::newer("0.49.22", "test-0.49.23"));
  assert(!shell::newer("0.50.0", "test-dev"));
  assert(!shell::newer("test-0.50.0", "0.49.23"));
  assert(!shell::parseVersion("test-0.49.23", v));
  // A release that started and rolled back is not downloaded again; anything else is, older or newer.
  assert(shell::rolledBack("0.30.0", "0.30.0", true));
  assert(!shell::rolledBack("0.30.1", "0.30.0", true) && !shell::rolledBack("0.29.5", "0.30.0", true));
  assert(!shell::rolledBack("0.30.0", "0.30.0", false));   // it started fine, or a USB flash cleared the mark
  assert(!shell::rolledBack("0.30.0", "", true) && !shell::rolledBack("0.30.0", nullptr, true));   // nothing on record
}

// A scan list keeps one entry per name at its strongest, strongest first, no hidden ones, and drops the weakest when full.
static void scanList() {
  shell::Network l[shell::MAX_NETWORKS]; int n = 0;
  n = shell::addNetwork(l, n, "Home", -70, true);
  n = shell::addNetwork(l, n, "", -20, true);                       // hidden
  n = shell::addNetwork(l, n, "123456789012345678901234567890123", -20, true);   // 33 bytes: no network has it
  n = shell::addNetwork(l, n, "Cafe", -60, false);
  n = shell::addNetwork(l, n, "Home", -80, true);                   // a weaker copy: ignored
  assert(n == 2 && !strcmp(l[0].ssid, "Cafe") && !strcmp(l[1].ssid, "Home") && l[1].rssi == -70);
  n = shell::addNetwork(l, n, "Home", -50, true);                   // a stronger copy moves it up
  assert(n == 2 && !strcmp(l[0].ssid, "Home") && l[0].rssi == -50 && !strcmp(l[1].ssid, "Cafe") && !l[1].secured);
  char name[16];   // room for any int: under UBSan gcc no longer sees that i stays below 10 (-Wformat-truncation)
  for (int i = 0; i < 10; i++) { snprintf(name, sizeof name, "Far%d", i); n = shell::addNetwork(l, n, name, -80 - i, true); }
  assert(n == shell::MAX_NETWORKS && !strcmp(l[11].ssid, "Far9"));
  n = shell::addNetwork(l, n, "Farthest", -99, true);               // full and weakest: not listed
  n = shell::addNetwork(l, n, "Near", -55, true);                   // full: the weakest falls off
  assert(n == shell::MAX_NETWORKS && !strcmp(l[1].ssid, "Near") && !strcmp(l[11].ssid, "Far8"));
}

// The password keyboard: shift, the three pages, space, backspace, the length cap, OK only with something typed.
static void textEntry() {
  shell::TextEntry t;
  assert(!shell::textKey(t, shell::TK_OK) && !shell::textKey(t, shell::TK_DEL) && t.len == 0);
  shell::textKey(t, shell::TK_SHIFT); shell::textKey(t, 10);          // A (QWERTY: a starts the second row)
  shell::textKey(t, shell::TK_PAGE); shell::textKey(t, 16);           // $ (shift leaves symbols alone)
  shell::textKey(t, shell::TK_SPACE);
  shell::textKey(t, shell::TK_PAGE); shell::textKey(t, 10);           // backslash
  assert(shell::textChar(t, 16) == 0);                                // the third page's empty slots
  shell::textKey(t, 16);
  shell::textKey(t, shell::TK_PAGE); shell::textKey(t, shell::TK_SHIFT); shell::textKey(t, 19);   // back to letters: z
  assert(!strcmp(t.buf, "A$ \\z") && t.len == 5);
  shell::textKey(t, shell::TK_DEL); assert(!strcmp(t.buf, "A$ \\"));
  assert(shell::textKey(t, shell::TK_OK));
  for (int i = 0; i < 80; i++) shell::textKey(t, 1);
  assert(t.len == shell::TEXT_MAX && t.buf[shell::TEXT_MAX] == 0);
}

struct StubSys : shell::System {
  shell::ClockStatus clock{}; bool zoneWrite = true; int detections = 0;
  const char* version = "0.15.0";
  void info(shell::SysInfo& o) override { o = {}; o.version = version; }
  shell::UpdStatus status() override { return {}; }
  void checkNow() override {}
  void restart() override {}
  shell::Channel channel() override { return shell::CH_STABLE; }
  void setChannel(shell::Channel) override {}
  bool radio = false; int scans = 0;   // radio: a scan may start
  bool startScan() override { scans += radio; return radio; }
  int scanResult(shell::Network*, int) override { return 0; }
  bool startTest(const char*, const char*) override { return false; }
  int testResult() override { return 0; }
  bool saveWifi(const char*, const char*) override { return false; }
  shell::ClockStatus clockStatus() override { return clock; }
  bool setTimeZone(const char* id, bool automatic) override {
    const auto* zone = timezones::find(id); if (!zoneWrite || !zone) return false;
    snprintf(clock.zone, sizeof clock.zone, "%s", zone->id); clock.automaticZone = automatic; return true;
  }
  bool detectTimeZone() override { detections++; clock.zoneState = shell::ZONE_LOOKING; return true; }
};
// What a System that implements neither Home nor a clock gets from the interface: every such call refuses or reports
// nothing, so the menu hides Home and such a build cannot claim a lookup, a sync or a saved zone.
static void systemDefaults() {
  StubSys stub; shell::System& sys = stub; shell::Home home{};
  assert(!sys.hasHome() && !sys.home(home) && !sys.saveHome(home) && !sys.startLookup("1 Main St"));
  assert(sys.lookupResult(home) == 0 && home.name[0] == 0);
  assert(!sys.syncClock() && !sys.setUtcOffset(60));
  const shell::ClockStatus clock = stub.System::clockStatus();
  assert(clock.state == shell::TIME_IDLE && clock.zoneState == shell::ZONE_IDLE && clock.lastSync == 0);
  assert(!stub.System::setTimeZone("Europe/Kyiv", true) && !stub.System::detectTimeZone() && stub.detections == 0);
}
static void holdTitle(Shell& sh, uint32_t& ms, uint32_t heldMs) {
  Input in{}; in.pressed = in.down = true; in.x = in.downX = 80; in.y = in.downY = 16; in.heldMs = heldMs; frame(sh, ms, in);
}
static const ui::Box ADMIN_HOME = BACK, ADMIN_OPEN = {82, 122, 48, 20};
// Settings: Screen time; Device 2/3 (past Device 1/3's arrow): the grown-up code and its removal. The confirm screens'
// Cancel and Yes keep the old Admin boxes: LIMIT_RESET and CODE_REMOVE.
static const ui::Box DEV_NEXT = {114, 26, 20, 18}, SCREEN_TIME = {30, 64, 100, 20}, DEV_REMOVE = {42, 81, 76, 18};
static const ui::Box CODE_SET = {30, 60, 100, 20}, LIMIT_RESET = {30, 84, 100, 20}, CODE_REMOVE = {30, 108, 100, 20};
static void keyAt(Shell& sh, uint32_t& ms, const ui::Box& b) {   // a key: pressed and lifted in one frame
  Input in{}; in.pressed = in.released = true; in.x = in.downX = b.x + b.w / 2; in.y = in.downY = b.y + b.h / 2;
  frame(sh, ms, in);
}
static void typeAdminCode(Shell& sh, uint32_t& ms, const char* code) {
  for (; *code; code++) {
    int k = *code == '0' ? 9 : *code - '1';
    keyAt(sh, ms, k == 9 ? ui::Box{65, 117, 28, 19} : ui::Box{35 + k % 3 * 30, 54 + k / 3 * 21, 28, 19});
  }
  frame(sh, ms, Input{});   // automatic submit after 400 ms
}
static uint16_t storedAdmin(MemStore& st) {
  uint16_t code = 0; st.load("sys", "admin", &code, sizeof code); return code;
}
static uint8_t storedStrikes(MemStore& st, int lock) { return shell::loadPinLocks(st).lock[lock].strikes; }
static void typeKidCode(Shell& sh, uint32_t& ms, const char* code) {   // the kids' nine keys, 1-9
  for (; *code; code++) { const int k = *code - '1'; keyAt(sh, ms, {23 + (k % 3) * 39, 50 + (k / 3) * 28, 36, 25}); }
  frame(sh, ms, Input{});   // automatic submit after 400 ms
}
// The strip's ring under a finger, on whatever screen shows it: white filling navy to 1 s (sleep), then green with orange
// filling over it to 5 s (Admin). Read clockwise: top right of the middle, bottom right, bottom left, top left.
static uint16_t pixel(const Shell& sh, int x, int y) {
  if (sh.surface() == SURFACE_RGB565) return gfx565::fb[(y * 3 + 1) * gfx565::W + x * 3 + 1];
  return rgb888_to_565(PALETTE_RGB[gfx::fb[y * gfx::W + x]]);
}
static void holdRing(Shell& sh, uint32_t& ms, uint32_t heldMs, const char* want) {
  holdTitle(sh, ms, heldMs);
  const int top = on(sh, "picker") ? 6 : 8, bottom = on(sh, "picker") ? 18 : 22;
  const int at[4][2] = {{84, top}, {90, bottom}, {70, bottom}, {76, top}};
  for (int i = 0; i < 4; i++) {
    const uint8_t c = want[i] == 'w' ? C_WHITE : want[i] == 'n' ? C_NAVY : want[i] == 'g' ? C_DKGREEN : C_ORANGE;
    assert(pixel(sh, at[i][0], at[i][1]) == rgb888_to_565(PALETTE_RGB[c]));
  }
}
static void holdRingToAdmin(Shell& sh, uint32_t& ms) {
  const char* const screen = sh.screenName();
  holdRing(sh, ms, 10, "wwww"); holdRing(sh, ms, 500, "nnww"); holdRing(sh, ms, 1000, "gggg"); holdRing(sh, ms, 1500, "oggg");
  holdRing(sh, ms, 3000, "oogg"); holdRing(sh, ms, 4999, "oooo");
  Input off{}; off.released = true; off.downX = 80; off.downY = 16; off.x = 80; off.y = 60;   // slid off: neither
  frame(sh, ms, off); assert(!sh.takeSleep() && on(sh, screen));
}
// The top strip's sleep hold (a user decision of 2026-12-09): held 1 s and let go there, the board sleeps; let go
// sooner, or slid off, nothing; held on to 5 s, Admin and no sleep. The ring fills over the second, then
// again in orange to 5 s. Demo mode's launcher and posters have the same strip.
static void sleepHold() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys;
  StubApp a("One"); App* const list[1] = {&a};
  bootWithoutHours(sh, st, list, 1, &sys); sh.createProfile("Sam", 8, ""); bootWithoutHours(sh, st, list, 1, &sys);
  frame(sh, ms, Input{}); assert(on(sh, "picker"));
  auto hold = [&](uint32_t heldMs, int liftX, int liftY) {   // pressed on the strip, held, let go at (liftX, liftY)
    holdTitle(sh, ms, heldMs);
    Input up{}; up.released = true; up.downX = 80; up.downY = 16; up.x = liftX; up.y = liftY; up.tap = liftY < 30;
    frame(sh, ms, up);
    return sh.takeSleep();
  };
  for (int i = 0; i < 10; i++) assert(!hold(120, 80, 16));     // ten short taps: never
  for (int i = 0; i < 10; i++) assert(hold(1000, 80, 16));     // ten holds: every time
  assert(!hold(900, 80, 16));                                  // let go before the ring is full
  assert(!hold(1500, 80, 60));                                 // slid off the strip
  assert(!sh.takeSleep() && on(sh, "picker"));
  const uint16_t sky = pixel(sh, 80, 6);
  holdRingToAdmin(sh, ms);
  frame(sh, ms, Input{}); assert(pixel(sh, 80, 6) == sky);   // no ring without a finger
  holdTitle(sh, ms, 5000); assert(!sh.takeSleep() && on(sh, "sys_info"));   // held on: Admin
  sh.debugCmd("demo"); frame(sh, ms, Input{}); assert(on(sh, "launcher"));
  holdRingToAdmin(sh, ms);
  assert(!hold(300, 80, 16) && hold(1200, 80, 16));
  for (int i = 0; i < 90; i++) frame(sh, ms, Input{});   // a minute asleep: no posters meanwhile
  assert(on(sh, "launcher")); sh.woke(ms); frame(sh, ms, Input{}); assert(on(sh, "launcher"));   // nor once woken
  for (int i = 0; i < 90 && !on(sh, "show"); i++) frame(sh, ms, Input{});   // left alone: the same strip over the posters
  assert(on(sh, "show")); holdRingToAdmin(sh, ms);
  holdTitle(sh, ms, 5000); assert(!sh.takeSleep() && on(sh, "sys_admin"));
}
// Laid face down and still for two seconds (os/facedown.h): the same sleep as the strip's hold, on any screen, a
// game's save written first; a finger, a flip back, or Device 3/3's switch off and it never comes. A board with no
// stored switch (every board from before it) is on. The switch is in nvs2's "device" namespace.
static void faceDownSleep() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys;
  StubApp a("One"); App* const list[1] = {&a};
  bootWithoutHours(sh, st, list, 1, &sys); sh.createProfile("Sam", 8, ""); bootWithoutHours(sh, st, list, 1, &sys);
  frame(sh, ms, Input{}); assert(on(sh, "picker"));
  Input down{}; down.gx = 10; down.gy = -5; down.gz = 1000;
  auto lie = [&](uint32_t span, const Input& in) {   // frames 100 ms apart: whether it asked for sleep
    bool asked = false;
    for (uint32_t t = 0; t < span; t += 100) { ms += 100; sh.update(testNow, ms, in); sh.render(); asked |= sh.takeSleep(); }
    return asked;
  };
  assert(!lie(1800, down) && lie(400, down));     // two seconds, then once
  assert(!lie(5000, down));                       // still lying there: asked already
  sh.woke(ms); assert(!lie(1800, down) && lie(400, down));   // woken (no flip) and left there again: again
  sh.woke(ms); lie(1000, Input{});                // picked up
  Input touched = down; touched.down = true;
  assert(!lie(1000, down) && !lie(300, touched) && !lie(1800, down) && lie(400, down));   // a finger starts it over
  // In a game: the save goes before the sleep.
  sh.woke(ms); lie(1000, Input{}); tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "launcher") && sh.openApp("One"));
  a.saving = true; a.payload = 99; st.writes = 0;
  assert(lie(2200, down) && on(sh, "stub") && st.find("stub", "s0") && st.writes > 0);
  uint32_t saved = 0; assert(st.load("stub", "s0", &saved, sizeof saved) == sizeof saved && saved == 99);
  a.saving = false; sh.woke(ms); lie(1000, Input{}); home(sh, ms, a);
  // Device 3/3: the switch, read back; off never sleeps; a failed write leaves it on.
  uint8_t v = 2; assert(!st.load("device", "facedown", &v, 1));   // never written: on
  const ui::Box face = {30, 118, 100, 19};
  tapAt(sh, ms, BACK); assert(on(sh, "picker")); holdTitle(sh, ms, 5000); assert(on(sh, "sys_info"));
  tapAt(sh, ms, ADMIN_OPEN); tapAt(sh, ms, DEV_NEXT); tapAt(sh, ms, DEV_NEXT); assert(on(sh, "sys_admin"));
  st.budget = st.writes; tapAt(sh, ms, face); st.budget = -1; assert(!st.load("device", "facedown", &v, 1));
  assert(!lie(1000, Input{}) && lie(2200, down));   // still on
  sh.woke(ms); lie(1000, Input{});
  tapAt(sh, ms, face); assert(st.load("device", "facedown", &v, 1) == 1 && v == 0);
  assert(!lie(10000, down));
  bootWithoutHours(sh, st, list, 1, &sys); assert(!lie(10000, down));   // kept across a reboot
  frame(sh, ms, Input{}); holdTitle(sh, ms, 5000); assert(on(sh, "sys_info")); tapAt(sh, ms, ADMIN_OPEN); tapAt(sh, ms, DEV_NEXT); tapAt(sh, ms, DEV_NEXT);
  tapAt(sh, ms, face); assert(st.load("device", "facedown", &v, 1) == 1 && v == 1);
  sh.woke(ms); lie(1000, Input{}); assert(lie(2200, down));
}
// Info -> Games: a switch per game, three a page; off hides a game from the launcher and `open`; the last game
// on stays on; a failed write changes nothing.
static void adminGames() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  StubApp a[8] = {StubApp("One"), StubApp("Two"), StubApp("Three"), StubApp("Four"), StubApp("Five"), StubApp("Six"),
                  StubApp("Seven"), StubApp("Eight")};
  App* const list[8] = {&a[0], &a[1], &a[2], &a[3], &a[4], &a[5], &a[6], &a[7]};
  bootWithoutHours(sh, st, list, 8, &sys); sh.createProfile("Sam", 8, ""); bootWithoutHours(sh, st, list, 8, &sys);
  const ui::Box games = {59, 98, 42, 20}, next = {106, 122, 22, 18}, prev = {32, 122, 22, 18};
  auto row = [](int i) { return ui::Box{22, 30 + i * 23, 116, 21}; };
  holdTitle(sh, ms, 5000); tapAt(sh, ms, games); assert(on(sh, "sys_games"));   // on Info, beside Wifi and Updates
  tapAt(sh, ms, row(0)); assert(shell::loadGamesOff(st) == shell::gameBit(1));   // One off
  tapAt(sh, ms, next); tapAt(sh, ms, row(2)); assert(shell::loadGamesOff(st) == (shell::gameBit(1) | shell::gameBit(6)));
  tapAt(sh, ms, next); st.budget = st.writes; tapAt(sh, ms, row(0)); st.budget = -1;   // a failed write: Seven stays on
  assert(shell::loadGamesOff(st) == (shell::gameBit(1) | shell::gameBit(6)));
  tapAt(sh, ms, prev); tapAt(sh, ms, prev); tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "sys_info"));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "picker"));
  tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "launcher") && !sh.openApp("One") && !sh.openApp("Six"));
  tapAt(sh, ms, launcher::wheel(0, 6)); assert(a[1].entered == 1); home(sh, ms, a[1]);   // six on: Home shows them all
  tapAt(sh, ms, launcher::wheel(5, 6)); assert(a[7].entered == 1); home(sh, ms, a[7]);
  assert(shell::saveGamesOff(st, 0xfe));   // all but One off
  bootWithoutHours(sh, st, list, 8, &sys); holdTitle(sh, ms, 5000);
  tapAt(sh, ms, games); tapAt(sh, ms, row(0)); assert(shell::loadGamesOff(st) == 0xfe);   // the last one on stays on
  tapAt(sh, ms, row(1)); tapAt(sh, ms, row(2)); tapAt(sh, ms, next);
  tapAt(sh, ms, row(0)); tapAt(sh, ms, row(1)); tapAt(sh, ms, row(2)); tapAt(sh, ms, next);
  tapAt(sh, ms, row(0)); assert(shell::loadGamesOff(st) == 0x80);   // seven on
  tapAt(sh, ms, ADMIN_HOME); tapAt(sh, ms, ADMIN_HOME); tapAt(sh, ms, FIRST_PLAYER);
  tapAt(sh, ms, launcher::wheel(0, 6)); assert(a[0].entered == 1); home(sh, ms, a[0]);   // seven on: six, then a page
  tapAt(sh, ms, launcher::pageArrow(true)); tapAt(sh, ms, launcher::wheel(0, 1)); assert(a[6].entered == 1);
}
// The Workshop: an add-on, wherever it is in the app table, comes after the games on a page of its own, under its
// title, and back from it the launcher is on that page. It is no game: with it on, the last game still stays on.
static void workshop() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  StubApp a[3] = {StubApp("Tool"), StubApp("One"), StubApp("Two")}; a[0].maker = true;
  App* const list[3] = {&a[0], &a[1], &a[2]};
  bootWithoutHours(sh, st, list, 3, &sys); sh.createProfile("Sam", 8, ""); bootWithoutHours(sh, st, list, 3, &sys);
  tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "launcher"));
  tapAt(sh, ms, launcher::wheel(0, 2)); assert(a[1].entered == 1); home(sh, ms, a[1]);   // the games' page: One, Two
  tapAt(sh, ms, launcher::pageArrow(true)); tapAt(sh, ms, launcher::wheel(0, 1)); assert(a[0].entered == 1); home(sh, ms, a[0]);
  tapAt(sh, ms, launcher::wheel(0, 1)); assert(a[0].entered == 2); home(sh, ms, a[0]);   // still the Workshop
  tapAt(sh, ms, BACK); assert(on(sh, "picker"));
  const ui::Box games = {59, 98, 42, 20};
  auto row = [](int i) { return ui::Box{22, 30 + i * 23, 116, 21}; };
  holdTitle(sh, ms, 5000); tapAt(sh, ms, games); assert(on(sh, "sys_games"));
  tapAt(sh, ms, row(1)); assert(shell::loadGamesOff(st) == shell::gameBit(2));   // One off
  tapAt(sh, ms, row(2)); assert(shell::loadGamesOff(st) == shell::gameBit(2));   // Two is the last game: it stays on
}
static void launcherGames() {
  launcherPaging(); workshopPages(); workshop(); gamesOffBlob(); oldFavoritesIgnored(); everyGameEveryAge(); adminGames(); sleepHold(); faceDownSleep();
}
// The waits: three wrong tries are free, then 5 s doubling to a 60 s cap. An hour quiet forgets them, a clock set
// back never makes a wait longer than the cap, and strikes against one code never slow a new one.
static void pinWaits() {
  const uint32_t want[] = {0, 0, 0, 0, 5, 10, 20, 40, 60, 60};
  for (uint8_t n = 0; n < 10; n++) assert(shell::pinWaitFor(n) == want[n]);
  assert(shell::pinWaitFor(255) == shell::PIN_MAX_WAIT);
  const uint16_t c = 1235;
  shell::PinLock l{};
  for (int i = 0; i < 4; i++) shell::pinWrong(l, NOW, c);
  assert(shell::pinWaitLeft(l, NOW, c) == 5 && shell::pinWaitLeft(l, NOW + 4, c) == 1 && !shell::pinWaitLeft(l, NOW + 5, c));
  for (int i = 0; i < 20; i++) shell::pinWrong(l, NOW, c);
  assert(shell::pinWaitLeft(l, NOW, c) == 60 && shell::pinWaitLeft(l, NOW - 86400, c) == 60);   // clock set back a day
  shell::PinLock back = l; shell::pinSettle(back, NOW - 86400, c);   // the shell settles each frame: it counts down from there
  assert(shell::pinWaitLeft(back, NOW - 86400 + 30, c) == 30 && !shell::pinWaitLeft(back, NOW - 86400 + 60, c));
  assert(!shell::pinWaitLeft(l, NOW, 4322));   // a grown-up changed (or removed) the code: the guessing is moot
  assert(!shell::pinWaitLeft(l, NOW + shell::PIN_FORGET_SEC, c));
  shell::pinWrong(l, NOW + shell::PIN_FORGET_SEC, c); assert(l.strikes == 1);   // forgotten: a fresh first strike
  shell::pinWrong(l, NOW, 4322); assert(l.strikes == 1 && l.code == 4322);        // a new code starts its own count
  for (int i = 0; i < 255 + 5; i++) shell::pinWrong(l, NOW, c);
  assert(l.strikes == 255 && shell::pinWaitLeft(l, NOW, c) == 60);   // never wraps back to free tries
}
// "sys"/"admin" of any other size is not a code: half of one would lock Admin behind a code nobody chose.
static void adminStrayBlob() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  const uint8_t half = 5; st.save("sys", "admin", &half, sizeof half);
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, "");
  bootWithoutHours(sh, st, nullptr, 0, &sys); holdTitle(sh, ms, 5000); assert(on(sh, "sys_info"));
}
// Guessing a kid's code: the fourth wrong try hides the keys for 5 s. Back and a reboot do not skip the wait, the
// keys come back when it ends, the right code then clears the strikes, and the admin code keeps its own count.
static void kidCodeLockout() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, "1111"); sh.createProfile("Kai", 6, "");
  const uint16_t admin = 1235; st.save("sys", "admin", &admin, sizeof admin);
  const ui::Box SAM = launcher::picker(0, 3);
  bootWithoutHours(sh, st, nullptr, 0, &sys); tapAt(sh, ms, SAM); assert(on(sh, "pin"));
  for (int i = 0; i < 3; i++) { typeKidCode(sh, ms, "2222"); frame(sh, ms, Input{}); }
  assert(on(sh, "pin") && storedStrikes(st, 0) == 3);
  typeKidCode(sh, ms, "1111"); assert(on(sh, "launcher") && !storedStrikes(st, 0));   // three slips are free
  tapAt(sh, ms, BACK); tapAt(sh, ms, SAM);
  for (int i = 0; i < 4; i++) { typeKidCode(sh, ms, "2222"); frame(sh, ms, Input{}); }
  assert(storedStrikes(st, 0) == 4);
  typeKidCode(sh, ms, "1111"); assert(on(sh, "pin"));   // keys hidden: nothing typed
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "picker")); tapAt(sh, ms, SAM); typeKidCode(sh, ms, "1111"); assert(on(sh, "pin"));
  bootWithoutHours(sh, st, nullptr, 0, &sys); tapAt(sh, ms, SAM); typeKidCode(sh, ms, "1111"); assert(on(sh, "pin"));
  holdTitle(sh, ms, 5000); tapAt(sh, ms, ADMIN_HOME);   // the admin code is not slowed by Sam's strikes
  bootWithoutHours(sh, st, nullptr, 0, &sys); holdTitle(sh, ms, 5000); typeAdminCode(sh, ms, "1234"); assert(on(sh, "sys_info"));
  bootWithoutHours(sh, st, nullptr, 0, &sys); tapAt(sh, ms, SAM);
  testNow = NOW + 5; typeKidCode(sh, ms, "1111"); assert(on(sh, "launcher") && !storedStrikes(st, 0));
  testNow = NOW;
}
// Keypads take a quick first key anywhere but where the tap that opened them landed (a double tap's second press
// there still waits out the fresh-screen gate), and a slow, deliberate press counts once lifted.
static void padQuickAndSlowKeys() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, "1234"); sh.createProfile("Kai", 6, "");
  const ui::Box SAM = launcher::picker(0, 3);   // tapped at its middle, (48, 106)
  auto key = [&](int d) { const int k = d - 1; return ui::Box{23 + (k % 3) * 39, 50 + (k / 3) * 28, 36, 25}; };
  auto at = [&](const ui::Box& b, uint32_t dt, bool down, bool pressed, bool released) {
    Input in{}; in.down = down; in.pressed = pressed; in.released = released; in.tap = pressed && released;
    in.x = in.downX = b.x + b.w / 2; in.y = in.downY = b.y + b.h / 2; in.heldMs = down ? dt : 0;
    ms += dt; sh.update(NOW, ms, in); sh.render();
  };
  bootWithoutHours(sh, st, nullptr, 0, &sys); tapAt(sh, ms, SAM); assert(on(sh, "pin"));
  at(SAM, 100, false, true, true);       // 100 ms later over key 7: a double tap, ignored
  at(key(1), 100, false, true, true);    // 200 ms in, far from it: a quick first key, typed
  at(key(2), 300, false, true, true); at(key(3), 300, false, true, true); at(key(4), 300, false, true, true);
  frame(sh, ms, Input{}); assert(on(sh, "launcher"));   // 1234, not 7123
  tapAt(sh, ms, BACK); tapAt(sh, ms, SAM); assert(on(sh, "pin"));
  at(key(1), 700, true, true, false);    // a slow press: down 1.4 s, past the long press
  at(key(1), 700, true, false, false); at(key(1), 40, false, false, true);
  at(key(2), 300, false, true, true); at(key(3), 300, false, true, true); at(key(4), 300, false, true, true);
  frame(sh, ms, Input{}); assert(on(sh, "launcher"));
}
// The board stays up for weeks and millis() wraps every 49.7 days: a deadline is told from the clock across the wrap
// (os/api/ticks.h), and one nobody set again is not "still ahead" 24.8 days later, which hid the kids' code pad's keys
// behind the hourglass for the 25 days after it.
static void uptimeWraps() {
  assert(os::before(10, 20) && !os::before(20, 20) && !os::before(21, 20));
  assert(os::before(0xFFFFFFF0u, 5) && !os::before(5, 0xFFFFFFF0u));               // set before the wrap, due after it
  uint32_t t = 0; os::settle(0x80000001u, t, 60000); assert(t == 0x80000001u);     // an old one: no longer ahead
  t = 0xFFFFFF00u; os::settle(0x10, t, 60000); assert(t == 0x10);                  // stranded just under the wrap
  t = 0x80000001u + 500; os::settle(0x80000001u, t, 60000); assert(t == 0x80000001u + 500);   // a running one stays
  t = 100; os::settle(0xFFFFFFF0u, t, 60000); assert(t == 100);                    // across the wrap too
  for (uint32_t up : {0x80000000u + 5000u, 0xFFFFFFFFu - 9000u}) {   // 24.8 days up, and a session over the wrap
    MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
    bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, "1234"); sh.createProfile("Kai", 6, "");
    const ui::Box SAM = launcher::picker(0, 3);
    bootWithoutHours(sh, st, nullptr, 0, &sys); frame(sh, ms, Input{});
    ms = up; frame(sh, ms, Input{});   // the picker, left alone all that time
    tapAt(sh, ms, SAM); assert(on(sh, "pin"));
    typeKidCode(sh, ms, "1235"); assert(on(sh, "pin"));   // a wrong try, its "Hmm" and shake
    typeKidCode(sh, ms, "1234"); assert(on(sh, "launcher"));
  }
}
// A grown-up typing the repeat straight away: the key pressed while the fourth dot still shows is the repeat's first.
static void adminRepeatRightAway() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, ""); bootWithoutHours(sh, st, nullptr, 0, &sys);
  holdTitle(sh, ms, 5000); tapAt(sh, ms, ADMIN_OPEN); tapAt(sh, ms, DEV_NEXT); tapAt(sh, ms, CODE_SET); assert(on(sh, "sys_pin_set"));
  auto quick = [&](const char* code) {   // 100 ms apart
    for (; *code; code++) {
      const int k = *code == '0' ? 9 : *code - '1';
      const ui::Box b = k == 9 ? ui::Box{65, 117, 28, 19} : ui::Box{35 + k % 3 * 30, 54 + k / 3 * 21, 28, 19};
      Input in{}; in.pressed = in.released = true; in.x = in.downX = b.x + b.w / 2; in.y = in.downY = b.y + b.h / 2;
      ms += 100; sh.update(NOW, ms, in); sh.render();
    }
  };
  quick("1470"); quick("1470"); frame(sh, ms, Input{});
  assert(on(sh, "sys_admin") && storedAdmin(st) == 1471);
  // a press that goes down in the pause and lifts after it would have ended still counts: the pause waits for it
  tapAt(sh, ms, CODE_SET); assert(on(sh, "sys_pin_set")); quick("1580");   // 1: away from the button just tapped
  const ui::Box k3 = {95, 54, 28, 19};
  auto finger = [&](uint32_t dt, bool down, bool pressed, bool released) {
    Input in{}; in.down = down; in.pressed = pressed; in.released = released;
    in.x = in.downX = k3.x + k3.w / 2; in.y = in.downY = k3.y + k3.h / 2; ms += dt; sh.update(NOW, ms, in); sh.render();
  };
  finger(300, true, true, false); finger(80, true, false, false); finger(80, true, false, false); finger(40, false, false, true);
  quick("580"); frame(sh, ms, Input{});
  assert(on(sh, "sys_pin_set") && storedAdmin(st) == 1471);   // 1580 then 3580: a mismatch, so the 3 was typed
}
// The admin keypad: the same waits, its own lock; changing the code clears it.
static void adminCodeLockout() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, "");
  const uint16_t admin = 1235; st.save("sys", "admin", &admin, sizeof admin);
  bootWithoutHours(sh, st, nullptr, 0, &sys); holdTitle(sh, ms, 5000); assert(on(sh, "sys_pin"));
  for (int i = 0; i < 8; i++) { testNow = NOW + i * 60u; typeAdminCode(sh, ms, "9999"); frame(sh, ms, Input{}); }
  assert(storedStrikes(st, shell::ADMIN_LOCK) == 8);
  testNow = NOW + 7 * 60 + 59; typeAdminCode(sh, ms, "1234"); assert(on(sh, "sys_pin"));   // 60 s, not yet over
  testNow = NOW + 8 * 60; typeAdminCode(sh, ms, "1234"); assert(on(sh, "sys_info") && !storedStrikes(st, shell::ADMIN_LOCK));
  tapAt(sh, ms, ADMIN_HOME); tapAt(sh, ms, ADMIN_HOME); holdTitle(sh, ms, 5000);
  for (int i = 0; i < 5; i++) { typeAdminCode(sh, ms, "9999"); frame(sh, ms, Input{}); }   // 5 s wait after the 4th
  assert(storedStrikes(st, shell::ADMIN_LOCK) == 4);
  testNow += 5; typeAdminCode(sh, ms, "1234"); tapAt(sh, ms, ADMIN_OPEN); tapAt(sh, ms, DEV_NEXT); tapAt(sh, ms, CODE_SET);
  assert(on(sh, "sys_pin_set")); typeAdminCode(sh, ms, "4321"); frame(sh, ms, Input{});   // setting a code is not throttled
  typeAdminCode(sh, ms, "4321"); assert(on(sh, "sys_admin") && storedAdmin(st) == 4322);
  testNow = NOW;
}
// Independent from profile codes, optional on existing devices; mismatches/cancel never install a code. Reboot and
// leaving the menu both require the code again. Leading zeroes work, and a profile's code cannot unlock the menu.
static void adminAccess() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, "1111"); bootWithoutHours(sh, st, nullptr, 0, &sys);
  holdTitle(sh, ms, 5000); assert(on(sh, "sys_info")); tapAt(sh, ms, ADMIN_OPEN);
  tapAt(sh, ms, DEV_NEXT); tapAt(sh, ms, CODE_SET); typeAdminCode(sh, ms, "0000"); assert(on(sh, "sys_pin_again"));
  typeAdminCode(sh, ms, "1234"); assert(on(sh, "sys_pin_set") && !storedAdmin(st));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "sys_admin") && !storedAdmin(st));
  tapAt(sh, ms, CODE_SET); typeAdminCode(sh, ms, "0000"); typeAdminCode(sh, ms, "0000");
  assert(on(sh, "sys_admin") && storedAdmin(st) == 1);
  tapAt(sh, ms, ADMIN_HOME); tapAt(sh, ms, ADMIN_HOME); holdTitle(sh, ms, 5000);
  assert(on(sh, "sys_pin"));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "picker"));
  bootWithoutHours(sh, st, nullptr, 0, &sys); holdTitle(sh, ms, 5000); assert(on(sh, "sys_pin"));
  typeAdminCode(sh, ms, "1111"); assert(on(sh, "sys_pin")); frame(sh, ms, Input{});
  typeAdminCode(sh, ms, "0000"); assert(on(sh, "sys_info"));
  tapAt(sh, ms, ADMIN_OPEN); tapAt(sh, ms, DEV_NEXT); tapAt(sh, ms, CODE_SET);
  typeAdminCode(sh, ms, "9870"); typeAdminCode(sh, ms, "9870"); assert(storedAdmin(st) == 9871);
  bootWithoutHours(sh, st, nullptr, 0, &sys); holdTitle(sh, ms, 5000);
  typeAdminCode(sh, ms, "0000"); assert(on(sh, "sys_pin")); frame(sh, ms, Input{});
  typeAdminCode(sh, ms, "9870"); assert(on(sh, "sys_info"));
}
// With an admin code set, New and delete ask for it first (a kid could otherwise make a fresh profile, or delete
// one, to dodge the limits); the wrong code or back changes nothing. Without one, they work as before.
static void adminGatesProfiles() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  sh.begin(st, nullptr, 0, &sys); sh.createProfile("Sam", 8, ""); sh.createProfile("Kai", 6, "");
  const ui::Box NEW_PLAYER = launcher::picker(2, 3);   // Sam, Kai, New
  sh.begin(st, nullptr, 0, &sys); tapAt(sh, ms, NEW_PLAYER); assert(on(sh, "new_name"));
  const uint16_t admin = 1235; st.save("sys", "admin", &admin, sizeof admin);
  sh.begin(st, nullptr, 0, &sys); tapAt(sh, ms, NEW_PLAYER); assert(on(sh, "sys_pin"));
  typeAdminCode(sh, ms, "1111"); assert(on(sh, "sys_pin")); frame(sh, ms, Input{});
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "picker"));
  tapAt(sh, ms, NEW_PLAYER); typeAdminCode(sh, ms, "1234"); assert(on(sh, "new_name"));
  sh.begin(st, nullptr, 0, &sys);
  Input hold{}; hold.down = true; hold.heldMs = 3000; hold.x = hold.downX = 48; hold.y = hold.downY = 106; frame(sh, ms, hold);
  assert(on(sh, "sys_pin")); typeAdminCode(sh, ms, "1234"); assert(on(sh, "delete"));
}
// Deleting a profile always takes a code (parent, 2026-11-09): the kid's own on their pad or, from its "Admin" key,
// the grown-up's; with no kid code, the grown-up's; with neither, a card and no delete. Each code keeps its own strikes
// and waits, so one locked out never blocks the other.
static void deleteNeedsACode() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, "1111"); sh.createProfile("Kai", 6, "");
  const ui::Box SAM = launcher::picker(0, 3), KAI = launcher::picker(1, 3), PAD_ADMIN = {60, 134, 40, 22}, NO = {30, 66, 100, 28};
  auto longPress = [&](const ui::Box& b) {
    Input in{}; in.down = in.pressed = true; in.heldMs = 3000; in.x = in.downX = b.x + b.w / 2; in.y = in.downY = b.y + b.h / 2; frame(sh, ms, in);   // pressed: past the fresh gate
  };
  bootWithoutHours(sh, st, nullptr, 0, &sys);
  Input held{}; held.pressed = held.tap = held.released = held.longTap = true; held.x = held.downX = 48; held.y = held.downY = 106;
  frame(sh, ms, held); assert(on(sh, "pin"));   // a press lifted before 3 s signs in: Sam's code opens his games
  typeKidCode(sh, ms, "1111"); assert(on(sh, "launcher")); tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "picker"));
  longPress(KAI); assert(on(sh, "no_delete"));   // no code anywhere: nobody may delete Kai
  tapAt(sh, ms, {50, 120, 60, 24}); assert(on(sh, "picker"));
  longPress(KAI); assert(on(sh, "no_delete")); tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "picker") && sh.profileCount() == 2);
  longPress(SAM); assert(on(sh, "pin"));
  keyAt(sh, ms, PAD_ADMIN); assert(on(sh, "pin"));   // no grown-up's code: no Admin key
  typeKidCode(sh, ms, "2222"); frame(sh, ms, Input{});
  assert(on(sh, "pin") && storedStrikes(st, 0) == 1 && !storedStrikes(st, shell::ADMIN_LOCK));
  typeKidCode(sh, ms, "1111"); assert(on(sh, "delete") && !storedStrikes(st, 0));
  tapAt(sh, ms, NO); assert(on(sh, "picker") && sh.profileCount() == 2);

  const uint16_t admin = 1235; st.save("sys", "admin", &admin, sizeof admin);
  bootWithoutHours(sh, st, nullptr, 0, &sys);
  longPress(KAI); assert(on(sh, "sys_pin")); tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "picker"));   // no kid's pad to go back to
  longPress(KAI); assert(on(sh, "sys_pin")); typeAdminCode(sh, ms, "1234"); assert(on(sh, "delete"));
  tapAt(sh, ms, NO);
  longPress(SAM); assert(on(sh, "pin")); typeKidCode(sh, ms, "1111"); assert(on(sh, "delete"));   // his own code
  tapAt(sh, ms, NO);
  longPress(SAM); keyAt(sh, ms, PAD_ADMIN); assert(on(sh, "sys_pin"));   // or the grown-up's
  for (int i = 0; i < 4; i++) { typeAdminCode(sh, ms, "9999"); frame(sh, ms, Input{}); }
  assert(storedStrikes(st, shell::ADMIN_LOCK) == 4 && !storedStrikes(st, 0));
  typeAdminCode(sh, ms, "1234"); assert(on(sh, "sys_pin"));   // the grown-up's code waits 5 s...
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "pin"));   // back from the grown-up's pad: Sam's pad again, not the picker
  typeKidCode(sh, ms, "1111"); assert(on(sh, "delete"));   // ...and Sam's code does not wait
  tapAt(sh, ms, NO);
  longPress(SAM);
  for (int i = 0; i < 4; i++) { typeKidCode(sh, ms, "2222"); frame(sh, ms, Input{}); }
  assert(storedStrikes(st, 0) == 4 && storedStrikes(st, shell::ADMIN_LOCK) == 4);
  typeKidCode(sh, ms, "1111"); assert(on(sh, "pin"));   // Sam's keys hidden; the Admin key still there
  keyAt(sh, ms, PAD_ADMIN); assert(on(sh, "sys_pin"));
  testNow = NOW + 5; typeAdminCode(sh, ms, "1234"); assert(on(sh, "delete") && !storedStrikes(st, shell::ADMIN_LOCK));
  testNow = NOW;
  assert(storedStrikes(st, 0) == 4 && sh.profileCount() == 2);
}
// A press counts however long it is held (kids of 5-7 press 1-3 s), unless it slid away (a drag); longTap marks
// one that fired the long press, for a target with its own long-press meaning. A button sinks only under a press
// that began on it, never under a finger slid onto it from another.
static void longPressStillTaps() {
  InputTracker t; t.step(true, 50, 50, 1000);
  Input in = t.step(false, 50, 50, 1080); assert(in.tap && !in.longTap);
  t.step(true, 50, 50, 2000); in = t.step(true, 53, 51, 2600); assert(in.longPress && !in.tap);
  in = t.step(true, 53, 51, 4000); assert(!in.longPress && !in.tap);
  in = t.step(false, 53, 51, 4040); assert(in.released && in.tap && in.longTap);
  t.step(true, 50, 50, 5000); t.step(true, 70, 50, 5100); in = t.step(false, 70, 50, 5200); assert(in.released && !in.tap);
  const ui::Box a = {10, 10, 30, 22}, b = {50, 10, 30, 22};
  Input f{}; f.down = true; f.downX = 20; f.downY = 20; f.x = 60; f.y = 20;
  assert(!ui::pressing(f, b) && !ui::pressing(f, a));
  f.x = 25; assert(ui::pressing(f, a));
}
// Through a Shell with the real tracker: a 1.5 s press on the name keyboard's keys and OK, a launcher tile and
// "No, keep!", and a 2.5 s press on a picker portrait, all act on the lift (only a 3 s hold there asks to delete), and the admin limit's hold adds its 10 alone (no extra 1 on the lift).
static void slowPresses() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  StubApp a("One"); App* const list[1] = {&a};
  InputTracker tr;
  auto slow = [&](const ui::Box& b, uint32_t holdMs) {   // 40 ms frames, starting past the fresh-screen gate
    const int x = b.x + b.w / 2, y = b.y + b.h / 2;
    ms += 500;
    for (uint32_t e = 0; e <= holdMs; e += 40) { ms += 40; sh.update(testNow, ms, tr.step(true, x, y, ms)); sh.render(); }
    ms += 40; sh.update(testNow, ms, tr.step(false, x, y, ms)); sh.render();
  };
  bootWithoutHours(sh, st, list, 1, &sys); slow(launcher::picker(0, 1), 1500); assert(on(sh, "new_name"));
  slow({29, 42, 24, 22}, 1500); slow({107, 114, 24, 22}, 1500);   // A, then OK
  assert(on(sh, "new_avatar"));
  sh.createProfile("Sam", 8, ""); assert(on(sh, "launcher"));
  slow(launcher::wheel(0, 1), 1500); assert(on(sh, "stub") && a.entered == 1); home(sh, ms, a);
  const uint16_t admin = 1235; st.save("sys", "admin", &admin, sizeof admin);
  bootWithoutHours(sh, st, list, 1, &sys);
  slow(FIRST_PLAYER, 2500); assert(on(sh, "launcher"));   // a 6-year-old's 2.5 s press on his name: his games
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "picker"));
  ms += 500;   // past the fresh gate; a delete asks once the hold reaches 3 s, the finger still down
  for (uint32_t e = 0; e <= 3000 && on(sh, "picker"); e += 40) { ms += 40; sh.update(testNow, ms, tr.step(true, 64, 106, ms)); sh.render(); }
  assert(on(sh, "sys_pin")); ms += 40; sh.update(testNow, ms, tr.step(false, 64, 106, ms)); assert(on(sh, "sys_pin"));
  typeAdminCode(sh, ms, "1234"); assert(on(sh, "delete"));
  slow({30, 66, 100, 28}, 1500); assert(on(sh, "picker") && sh.profileCount() == 1);   // No, keep!
  holdTitle(sh, ms, 5000); typeAdminCode(sh, ms, "1234"); tapAt(sh, ms, SCREEN_TIME);
  assert(on(sh, "sys_time"));
  slow({108, 59, 24, 18}, 1000);   // the session's + held: 15 -> 25, not 26, saved at once
  assert(on(sh, "sys_time") && shell::loadLimits(st).sessionMinutes == 25);
}
// Cancel and failed writes preserve the old protection; successful removal persists, without changing profile PINs.
static void adminChangesAndReset() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, "1111"); sh.createProfile("Kai", 6, "");
  shell::Profiles p; shell::loadAll(st, p);
  p.rec[0].restUntil = NOW + 100; p.rec[0].playSec = 359;
  p.rec[1].playDay = NOW / shell::DAY_SEC; p.rec[1].dayPlaySec = shell::DAILY_SEC;
  shell::saveRecord(st, p, 0); shell::saveRecord(st, p, 1);
  uint16_t pin = 1235; st.save("sys", "admin", &pin, sizeof pin);
  bootWithoutHours(sh, st, nullptr, 0, &sys); holdTitle(sh, ms, 5000); typeAdminCode(sh, ms, "1234");
  tapAt(sh, ms, SCREEN_TIME); assert(on(sh, "sys_time"));
  tapAt(sh, ms, {27, 122, 52, 18}); assert(on(sh, "sys_reset"));
  int w = st.writes; tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "sys_time") && st.writes == w);
  tapAt(sh, ms, {27, 122, 52, 18}); tapAt(sh, ms, CODE_REMOVE); assert(on(sh, "sys_time"));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "sys_info")); tapAt(sh, ms, ADMIN_OPEN); tapAt(sh, ms, DEV_NEXT);
  shell::loadAll(st, p); assert(!p.rec[0].restUntil && !p.rec[0].playSec && !p.rec[1].dayPlaySec && p.rec[0].pin == 1112);
  tapAt(sh, ms, CODE_SET); typeAdminCode(sh, ms, "0000");
  st.budget = st.writes; typeAdminCode(sh, ms, "0000"); assert(on(sh, "sys_admin") && storedAdmin(st) == 1235);
  tapAt(sh, ms, DEV_REMOVE); assert(on(sh, "sys_remove")); tapAt(sh, ms, LIMIT_RESET); assert(storedAdmin(st) == 1235);
  tapAt(sh, ms, DEV_REMOVE); tapAt(sh, ms, CODE_REMOVE); assert(on(sh, "sys_admin") && storedAdmin(st) == 1235);
  st.budget = -1;
  tapAt(sh, ms, DEV_REMOVE); tapAt(sh, ms, CODE_REMOVE); assert(on(sh, "sys_admin") && !storedAdmin(st));
  bootWithoutHours(sh, st, nullptr, 0, &sys); holdTitle(sh, ms, 5000); assert(on(sh, "sys_info"));
}
// Settings > Players: a row opens that player's page (stable ids, with a hole); name, face, age, PIN set, change and
// remove, and delete, each with no kid's code. An edit writes that one field and reads it back; a failed write changes
// nothing; saves, stars, usage, other players and the grown-up code are never touched.
static const ui::Box P_NAME = {22, 48, 38, 20}, P_FACE = {62, 48, 36, 20}, P_AGE = {100, 48, 38, 20};
static const ui::Box P_PIN_SET = {30, 86, 48, 20}, P_PIN_REMOVE = {82, 86, 48, 20}, P_DELETE = {44, 116, 72, 20};
static const ui::Box KEY_DEL = {81, 114, 24, 22}, KEY_OK = {107, 114, 24, 22}, KEY_B = {55, 42, 24, 22};
static shell::Record storedRec(MemStore& st, int id) { shell::Profiles q; shell::loadAll(st, q); return q.rec[id]; }
// A child can change their own face and scarf without touching a sibling's profile, PINs or earned progress.
static void captainLog() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  bootWithoutHours(sh, st, nullptr, 0);
  sh.createProfile("Sam", 8, "1234"); sh.createProfile("Kai", 6, "5678");
  const auto sam = storedRec(st, 0); auto kai = storedRec(st, 1);
  auto tap = [&](ui::Box b) { tapAt(sh, ms, b); };
  const int writes = st.writes;
  tap(launcher::PROFILE); assert(on(sh, "log") && sh.surface() == SURFACE_RGB565);
  tap(launcher::CHANGE_AVATAR); assert(on(sh, "new_avatar"));
  tap(launcher::ROLL); tap(BACK); assert(on(sh, "log"));
  tap(launcher::CHANGE_AVATAR); tap(launcher::SAVE); assert(on(sh, "log") && st.writes == writes);
  tap(launcher::CHANGE_AVATAR); tap(launcher::scarf(3)); tap(launcher::faceArrow(true));
  assert(on(sh, "new_avatar") && st.writes == writes);
  st.budget = st.writes; tap(launcher::SAVE); assert(on(sh, "new_avatar") && storedRec(st, 1).avatar == kai.avatar);
  st.budget = -1; tap(launcher::SAVE); assert(on(sh, "log"));
  kai.avatar = launcher::FACES * 3 + 9; shell::seal(kai);   // next after the original kitten
  auto saved = storedRec(st, 1); assert(!memcmp(&saved, &kai, sizeof kai));
  saved = storedRec(st, 0); assert(!memcmp(&saved, &sam, sizeof sam));
  tap(launcher::CHANGE_AVATAR); tap(launcher::ROLL); tap(launcher::SAVE);
  const int rolled = storedRec(st, 1).avatar;
  assert(rolled != kai.avatar && rolled < launcher::FACES * launcher::COLORS);
  tap(BACK); assert(on(sh, "launcher")); tap(BACK); assert(on(sh, "picker"));
  tap(launcher::picker(1, 3)); assert(on(sh, "pin")); typeKidCode(sh, ms, "5678"); assert(on(sh, "launcher"));
}
static void editPin(Shell& sh, MemStore& st, uint32_t& ms);
static void editDelete(Shell& sh, MemStore& st, uint32_t& ms);
static void editPlayerPage() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  bootWithoutHours(sh, st, nullptr, 0, &sys);
  sh.createProfile("Sam", 8, "1111"); sh.createProfile("Kai", 6, "2222"); sh.createProfile("Ava", 7, "3333");
  shell::Profiles p; shell::loadAll(st, p); shell::removeProfile(st, p, 1, STORES, 2);
  p.rec[2].dayPlaySec = 42; p.rec[2].playSec = 37; p.rec[2].lastPlayed = NOW; p.rec[2].stars = 55; shell::saveRecord(st, p, 2);
  Save pet = house("Ava", "Rex", 7, 0); st.save("crago", "s2", &pet, sizeof pet);
  const auto before = p.rec[2], sam = p.rec[0]; const uint16_t admin = 9871; st.save("sys", "admin", &admin, sizeof admin);
  auto stored = [&]() { return storedRec(st, 2); };
  bootWithoutHours(sh, st, nullptr, 0, &sys); holdTitle(sh, ms, 5000); assert(on(sh, "sys_pin"));
  typeAdminCode(sh, ms, "9870"); tapAt(sh, ms, {30, 40, 100, 20});   // Settings: Players
  assert(on(sh, "sys_players")); tapAt(sh, ms, {30, 68, 100, 20}); assert(on(sh, "sys_player"));   // Ava, id 2

  int w = st.writes;
  tapAt(sh, ms, P_NAME); assert(on(sh, "new_name")); tapAt(sh, ms, ADMIN_HOME);   // back: nothing written
  assert(on(sh, "sys_player") && st.writes == w);
  tapAt(sh, ms, P_NAME); tapAt(sh, ms, KEY_OK); assert(on(sh, "sys_player") && st.writes == w);   // the same name: no write
  tapAt(sh, ms, P_NAME); tapAt(sh, ms, KEY_DEL); tapAt(sh, ms, KEY_B); tapAt(sh, ms, KEY_OK);   // "Av" + "b"
  assert(on(sh, "sys_player") && !strcmp(stored().name, "Avb"));
  tapAt(sh, ms, P_FACE); assert(on(sh, "new_avatar")); tapAt(sh, ms, launcher::faceArrow(false)); tapAt(sh, ms, launcher::SAVE);
  assert(on(sh, "sys_player") && stored().avatar == 5);
  tapAt(sh, ms, P_AGE); assert(on(sh, "age")); tapAt(sh, ms, {81, 119, 44, 22});   // Adult, offered to a grown-up
  assert(on(sh, "sys_player") && stored().age == shell::AGE_ADULT);

  st.budget = st.writes;   // a failed write: nothing changes, on flash or in RAM
  tapAt(sh, ms, P_FACE); tapAt(sh, ms, launcher::faceArrow(true)); tapAt(sh, ms, launcher::SAVE); assert(on(sh, "sys_player") && stored().avatar == 5);
  st.budget = -1; tapAt(sh, ms, P_AGE); tapAt(sh, ms, {17, 56, 40, 26});   // age 5 lands; the face in RAM is still 5
  assert(stored().avatar == 5 && stored().age == 5);
  editPin(sh, st, ms);

  auto now = stored(); auto expected = before;   // only the edited fields moved
  memcpy(expected.name, "Avb", 4); expected.avatar = 5; expected.age = 5; expected.pin = shell::pinCode("9999"); shell::seal(expected);
  assert(!memcmp(&now, &expected, sizeof expected));
  shell::loadAll(st, p); assert(!memcmp(&p.rec[0], &sam, sizeof sam) && storedAdmin(st) == admin && !strcmp(petIn(st, "s2"), "Rex"));
  editDelete(sh, st, ms);
  bootWithoutHours(sh, st, nullptr, 0, &sys); assert(sh.profileCount() == 1);
}
// Where kids play and no grown-up code is set (Settings opens on a 5 s hold), nobody deletes from the page, as on the
// picker. An edit keeps what a clock fix wrote to the record while it was open.
static void editPlayerNoCode() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, ""); bootWithoutHours(sh, st, nullptr, 0, &sys);
  holdTitle(sh, ms, 5000); tapAt(sh, ms, {30, 40, 100, 20}); tapAt(sh, ms, {30, 46, 100, 20}); assert(on(sh, "sys_player"));
  tapAt(sh, ms, P_DELETE); assert(on(sh, "sys_player") && sh.profileCount() == 1);
  shell::Profiles p; shell::loadAll(st, p); p.rec[0].lastPlayed = NOW; shell::saveRecord(st, p, 0);
  bootWithoutHours(sh, st, nullptr, 0, &sys);
  holdTitle(sh, ms, 5000); tapAt(sh, ms, {30, 40, 100, 20}); tapAt(sh, ms, {30, 46, 100, 20}); tapAt(sh, ms, P_AGE);
  sh.clockMoved(NOW, NOW - 600); tapAt(sh, ms, {17, 56, 40, 26});   // set back 10 min while the ages show; then 5
  assert(on(sh, "sys_player") && storedRec(st, 0).age == 5 && storedRec(st, 0).lastPlayed == NOW - 600);
}
// Ava's PIN on her page: change (a mismatch starts over), back, remove (Cancel first), set from off.
static void editPin(Shell& sh, MemStore& st, uint32_t& ms) {
  auto stored = [&]() { return storedRec(st, 2); };
  tapAt(sh, ms, P_PIN_SET); assert(on(sh, "pin_set")); typeKidCode(sh, ms, "4567"); assert(on(sh, "pin_again"));
  typeKidCode(sh, ms, "4568"); assert(on(sh, "pin_set") && stored().pin == shell::pinCode("3333"));   // not the same
  typeKidCode(sh, ms, "4567"); typeKidCode(sh, ms, "4567"); assert(on(sh, "sys_player") && stored().pin == shell::pinCode("4567"));
  tapAt(sh, ms, P_PIN_SET); assert(on(sh, "pin_set")); tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "sys_player"));
  const int w = st.writes; tapAt(sh, ms, P_PIN_REMOVE); assert(on(sh, "sys_player_pin"));
  tapAt(sh, ms, LIMIT_RESET); assert(on(sh, "sys_player") && st.writes == w);   // Cancel
  tapAt(sh, ms, P_PIN_REMOVE); tapAt(sh, ms, CODE_REMOVE); assert(on(sh, "sys_player") && !stored().pin);
  tapAt(sh, ms, {30, 86, 100, 20}); assert(on(sh, "pin_set"));   // PIN off: one Set button
  typeKidCode(sh, ms, "9999"); typeKidCode(sh, ms, "9999"); assert(stored().pin == shell::pinCode("9999"));
}
// Delete from the page: "No, keep!" goes back to it; the hold deletes and lands on the list.
static void editDelete(Shell& sh, MemStore& st, uint32_t& ms) {
  tapAt(sh, ms, P_DELETE); assert(on(sh, "delete"));
  tapAt(sh, ms, {30, 66, 100, 28}); assert(on(sh, "sys_player") && sh.profileCount() == 2);   // No, keep!
  tapAt(sh, ms, P_DELETE);
  Input hold{}; hold.down = hold.pressed = true; hold.heldMs = 1000; hold.x = hold.downX = 80; hold.y = hold.downY = 42;
  frame(sh, ms, hold); assert(on(sh, "sys_players") && sh.profileCount() == 1 && !st.has("porthole", "p2"));   // the picker's removeProfile
  tapAt(sh, ms, {30, 68, 100, 20}); assert(on(sh, "sys_players"));   // no second row now
  assert(!sh.clearPin(-1) && !sh.clearPin(MAX_PROFILES) && !sh.clearPin(1));
}

// Session and daily total step on Screen time itself, each tap saved at once; the session never passes the daily total.
static const ui::Box SESSION_MINUS = {28, 59, 24, 18}, SESSION_PLUS = {108, 59, 24, 18}, DAILY_MINUS = {28, 80, 24, 18};
static const ui::Box LIMITS_SWITCH = {20, 38, 58, 18};
static void limitSettingsFlow() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, ""); bootWithoutHours(sh, st, nullptr, 0, &sys);
  holdTitle(sh, ms, 5000); tapAt(sh, ms, SCREEN_TIME); assert(on(sh, "sys_time"));
  tapAt(sh, ms, SESSION_PLUS); assert(on(sh, "sys_time") && shell::loadLimits(st).sessionMinutes == 16);
  st.budget = st.writes; tapAt(sh, ms, SESSION_PLUS); assert(shell::loadLimits(st).sessionMinutes == 16);   // did not land
  st.budget = -1;
  for (int i = 0; i < 20; i++) tapAt(sh, ms, SESSION_PLUS);   // stops at the daily total
  assert(shell::loadLimits(st).sessionMinutes == 30 && shell::loadLimits(st).dailyMinutes == 30);
  tapAt(sh, ms, DAILY_MINUS);   // a lower daily total takes the session with it
  assert(shell::loadLimits(st).dailyMinutes == 29 && shell::loadLimits(st).sessionMinutes == 29);
  tapAt(sh, ms, SESSION_MINUS); assert(shell::loadLimits(st).sessionMinutes == 28);
  bootWithoutHours(sh, st, nullptr, 0, &sys); assert(shell::loadLimits(st).sessionMinutes == 28);
  assert(!shell::saveLimits(st, {31, 30}));
  const shell::Limits older{35, 30}; st.save("sys", "limits", &older, sizeof older);   // saved before the cap
  assert(shell::loadLimits(st).sessionMinutes == 30 && shell::loadLimits(st).dailyMinutes == 30);
}
// The master switch: off means no session, daily or window limit; the limits stay saved for when it is back on.
static void limitsSwitch() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  assert(shell::loadLimitsOn(st));
  sh.begin(st, nullptr, 0, &sys); sh.createProfile("Sam", 8, "");
  shell::Profiles p; shell::loadAll(st, p);
  p.rec[0].playDay = NOW / shell::DAY_SEC; p.rec[0].dayPlaySec = shell::DAILY_SEC; shell::saveRecord(st, p, 0);
  sh.begin(st, nullptr, 0, &sys); tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "rest"));
  sh.begin(st, nullptr, 0, &sys); holdTitle(sh, ms, 5000); tapAt(sh, ms, SCREEN_TIME);
  st.budget = st.writes; tapAt(sh, ms, LIMITS_SWITCH); assert(shell::loadLimitsOn(st));   // a failed write: still on
  st.budget = -1; tapAt(sh, ms, LIMITS_SWITCH); assert(!shell::loadLimitsOn(st) && on(sh, "sys_time"));
  const int w = st.writes; tapAt(sh, ms, SESSION_PLUS); assert(st.writes == w);   // no steppers while off
  sh.begin(st, nullptr, 0, &sys); tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "launcher"));   // capped, window shut
  assert(shell::loadLimits(st).dailyMinutes == 30);
  assert(shell::saveLimitsOn(st, true)); sh.begin(st, nullptr, 0, &sys); tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "rest"));
}
// A board set up after the play window closed plays on its first day (the 2026-12-09 fix), and the next day the window
// holds; hours a grown-up saved hold on day one too, and a profile from before (madeDay 0) never gets the pass.
static void firstDayPlays() {
  const uint32_t evening = NOW - NOW % shell::DAY_SEC + 21 * 3600;
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  testNow = evening; sh.begin(st, nullptr, 0, &sys); frame(sh, ms, Input{});
  sh.createProfile("Sam", 8, ""); frame(sh, ms, Input{}); assert(on(sh, "launcher"));
  sh.begin(st, nullptr, 0, &sys); tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "launcher"));   // a reboot keeps the day
  testNow = evening + shell::DAY_SEC; sh.begin(st, nullptr, 0, &sys); tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "rest"));
  sh.clockMoved(evening + shell::DAY_SEC, evening + 9 * shell::DAY_SEC); testNow = evening + 9 * shell::DAY_SEC;
  sh.begin(st, nullptr, 0, &sys); tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "rest"));   // not the first day: nothing moves
  MemStore fresh; static Shell sf; testNow = evening - 5 * shell::DAY_SEC;   // set up on the build date's clock
  sf.begin(fresh, nullptr, 0, &sys); frame(sf, ms, Input{}); sf.createProfile("Bo", 6, "");
  sf.clockMoved(testNow, evening); testNow = evening;   // wifi puts it right: still the first day
  sf.begin(fresh, nullptr, 0, &sys); tapAt(sf, ms, FIRST_PLAYER); assert(on(sf, "launcher"));
  MemStore adult; static Shell sa; testNow = evening;
  shell::PlayWindow hours{}; assert(shell::savePlayWindow(adult, hours));
  sa.begin(adult, nullptr, 0, &sys); frame(sa, ms, Input{}); sa.createProfile("Ada", 9, ""); frame(sa, ms, Input{});
  assert(on(sa, "rest"));
  shell::Profiles p; shell::loadAll(st, p); p.rec[0].madeDay = 0; shell::saveRecord(st, p, 0);
  assert(!shell::firstDay(p, evening));
  sh.begin(st, nullptr, 0, &sys); tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "rest"));
  testNow = NOW;
}
static void windowSettingsFlow() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  sh.begin(st, nullptr, 0, &sys); sh.createProfile("Sam", 8, ""); sh.begin(st, nullptr, 0, &sys);
  holdTitle(sh, ms, 5000); tapAt(sh, ms, SCREEN_TIME);
  tapAt(sh, ms, {30, 101, 100, 18}); assert(on(sh, "sys_window"));
  tapAt(sh, ms, {110, 70, 24, 20}); tapAt(sh, ms, {37, 125, 40, 20});
  assert(on(sh, "sys_time") && shell::loadPlayWindow(st).startMinute == 840);
  tapAt(sh, ms, {30, 101, 100, 18}); tapAt(sh, ms, {110, 70, 24, 20});
  st.budget = st.writes; tapAt(sh, ms, {83, 125, 40, 20}); assert(on(sh, "sys_window"));
  assert(shell::loadPlayWindow(st).startMinute == 840); st.budget = -1;
  tapAt(sh, ms, {83, 125, 40, 20}); assert(on(sh, "sys_time") && shell::loadPlayWindow(st).startMinute == 855);
  tapAt(sh, ms, {30, 101, 100, 18}); tapAt(sh, ms, {42, 40, 76, 18}); tapAt(sh, ms, {83, 125, 40, 20});
  assert(!shell::loadPlayWindow(st).enabled);
  const auto before = shell::loadPlayWindow(st);
  tapAt(sh, ms, {27, 122, 52, 18}); tapAt(sh, ms, CODE_REMOVE); assert(on(sh, "sys_time"));
  const auto after = shell::loadPlayWindow(st); assert(!memcmp(&before, &after, sizeof before));
  tapAt(sh, ms, {81, 122, 52, 18}); assert(on(sh, "sys_allow")); tapAt(sh, ms, LIMIT_RESET);
  assert(on(sh, "sys_time")); tapAt(sh, ms, {81, 122, 52, 18}); tapAt(sh, ms, CODE_REMOVE);
  assert(on(sh, "sys_time")); tapAt(sh, ms, {81, 122, 52, 18});   // end early
  sh.begin(st, nullptr, 0, &sys); assert(!shell::loadPlayWindow(st).enabled);
}

// Closing the window takes priority over a running game's next input, even with no activity; progress is flushed.
// The warm-up (shell/warmup.cpp): off by default. On, a round's end opens the quiz game (Times Cards) for its card
// over the open game, which waits un-updated; the quiz's save is stored as it changes, and when the quiz is done the
// game goes on; its house leaves for the launcher, with the card still owed. A round that asks for no pause (a race together) and the quiz game itself start none.
struct QuizStub : StubApp {
  uint8_t warmup = 0; QuizState state = QUIZ_ASKING;
  QuizStub() : StubApp("Quiz") {}
  const char* store() const override { return "quiz"; }
  bool quiz() const override { return true; }
  QuizState quizState() const override { return state; }
  void enter(const AppEnter& e) override { StubApp::enter(e); warmup = e.warmup; state = QUIZ_ASKING; }
};
struct PlayStub : StubApp {   // a game with a play page and a results page, and the clock it was given
  const char* page = "play"; uint32_t sawMs = 0; Input saw;
  PlayStub() : StubApp("Game") {}
  const char* screenName() const override { return page; }
  void update(uint32_t now, uint32_t ms, const Input& in) override { StubApp::update(now, ms, in); sawMs = ms; saw = in; }
};
static void warmupOn(Shell& sh, shell::Store& st, App* const* apps, const char* kid, int n = 2) {   // Device 1/3's switch (playtest c7)
  const uint8_t on1 = 1; st.save("sys", "warmup", &on1, 1);
  bootWithoutHours(sh, st, apps, n); sh.createProfile(kid, 8, ""); assert(sh.warmupOn());
}
static void roundEnds(Shell& sh, uint32_t& ms, PlayStub& game, bool together = false) {
  telemetry::Round r = {"Game", 0, "won", 1, 0};
  r.pause = !together;
  game.page = "play"; frame(sh, ms, Input{});
  telemetry::roundFinished(r); frame(sh, ms, Input{});
}
static void warmupAfterResult() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  PlayStub game; QuizStub quiz; App* apps[] = {&game, &quiz};
  bootWithoutHours(sh, st, apps, 2); sh.createProfile("Sam", 8, "");
  assert(!sh.warmupOn() && sh.openApp("Game"));
  roundEnds(sh, ms, game); game.page = "results"; frame(sh, ms, Input{}); frame(sh, ms, Input{});
  tapAt(sh, ms, {0, 0, 160, 160});
  assert(!sh.warming() && !quiz.entered);   // off: nothing, and the switch turned on later does not catch up
  warmupOn(sh, st, apps, "Kai"); assert(sh.openApp("Game"));
  roundEnds(sh, ms, game, true);
  game.page = "results"; frame(sh, ms, Input{}); frame(sh, ms, Input{}); tapAt(sh, ms, {0, 0, 160, 160});
  assert(!sh.warming());   // a race together: no warm-up
  roundEnds(sh, ms, game); game.page = "results"; frame(sh, ms, Input{});
  int updates = game.updated;
  tapAt(sh, ms, {0, 0, 160, 160}); assert(!sh.warming() && game.updated == updates + 1);   // the result first: too soon
  frame(sh, ms, Input{}); updates = game.updated; const uint32_t saw = game.sawMs;
  tapAt(sh, ms, {60, 110, 40, 20});   // moving on from the result: the cards, and the tap waits for the answer
  assert(sh.warming() && quiz.warmup == 1 && sh.surface() == quiz.surface() && game.updated == updates);
  quiz.saving = true; quiz.payload = 7; frame(sh, ms, Input{});
  uint32_t stored = 0; assert(st.load("quiz", "s1", &stored, sizeof stored) == sizeof stored && stored == 7);
  quiz.saving = false; quiz.state = App::QUIZ_OVER; frame(sh, ms, Input{});
  assert(!sh.warming() && quiz.left == 1 && game.updated == updates && on(sh, "results"));
  frame(sh, ms, Input{}); assert(game.updated == updates + 1 && game.sawMs == saw + 700);   // its clock stood still
}
// The tap that brought the card reaches the game once it is answered ("Try again" needs no second one), but not once
// the kid left by the card's house: it was for a page that is gone.
static void warmupGivesTheTap() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  PlayStub game; QuizStub quiz; App* apps[] = {&game, &quiz};
  warmupOn(sh, st, apps, "Kai"); assert(sh.openApp("Game"));
  roundEnds(sh, ms, game); game.page = "results"; frame(sh, ms, Input{}); frame(sh, ms, Input{}); frame(sh, ms, Input{});
  tapAt(sh, ms, {60, 110, 40, 20}); assert(sh.warming());
  quiz.state = App::QUIZ_OVER; frame(sh, ms, Input{}); frame(sh, ms, Input{});
  assert(game.saw.pressed && game.saw.down && !game.saw.tap && game.saw.x == 80 && game.saw.downY == 120);
  frame(sh, ms, Input{}); assert(ui::clicked(game.saw, {60, 110, 40, 20}) && game.saw.tap && !game.saw.down);
  frame(sh, ms, Input{}); assert(!game.saw.pressed && !game.saw.released);
  roundEnds(sh, ms, game); game.page = "results"; frame(sh, ms, Input{}); frame(sh, ms, Input{}); frame(sh, ms, Input{});
  tapAt(sh, ms, {60, 110, 40, 20}); assert(sh.warming());
  home(sh, ms, quiz);
  assert(sh.openApp("Game") && sh.warming());
  quiz.state = App::QUIZ_OVER; frame(sh, ms, Input{});
  frame(sh, ms, Input{}); assert(!sh.warming() && !game.saw.pressed && !game.saw.down);
}
// A game that moves on by itself (Marble Kick's next level): the cards come as play starts again. Not in the quiz.
static void warmupMovesOnByItself() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  PlayStub game; QuizStub quiz; App* apps[] = {&game, &quiz};
  warmupOn(sh, st, apps, "Kai"); assert(sh.openApp("Game"));
  roundEnds(sh, ms, game); game.page = "goal"; frame(sh, ms, Input{}); assert(!sh.warming());
  game.page = "play"; frame(sh, ms, Input{}); assert(sh.warming() && quiz.entered == 1);
  quiz.state = App::QUIZ_OVER; frame(sh, ms, Input{}); assert(!sh.warming());
  sh.begin(st, apps, 2); sh.createProfile("Ada", 8, ""); assert(sh.openApp("Quiz"));
  telemetry::roundFinished({"Quiz", 0, "won", 1, 0}); frame(sh, ms, Input{});
  frame(sh, ms, Input{}); frame(sh, ms, Input{}); tapAt(sh, ms, {0, 0, 160, 160});
  assert(!sh.warming() && quiz.entered == 2 && quiz.warmup == 0);   // the quiz game itself: no break from it
}
// The card can't be skipped: the house goes to the launcher, and the next game this kid opens starts with the card,
// until it is answered. Another kid owes nothing, and nor does anyone once the switch is off.
static void warmupStaysOwed() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  PlayStub game; QuizStub quiz; StubApp other("Other"), tool("Tool"); tool.maker = true;
  App* apps[] = {&game, &quiz, &other, &tool};
  warmupOn(sh, st, apps, "Kai", 4); assert(sh.openApp("Game"));
  roundEnds(sh, ms, game); game.page = "goal"; frame(sh, ms, Input{}); game.page = "play"; frame(sh, ms, Input{});
  assert(sh.warming());
  const int updates = game.updated;
  home(sh, ms, quiz);   // the house: the launcher, never the game
  assert(!sh.warming() && game.updated == updates && game.left == 1);
  assert(sh.openApp("Quiz") && !sh.warming() && quiz.warmup == 0);   // Times Cards itself: a visit, and the card is still owed
  home(sh, ms, quiz);
  assert(sh.openApp("Tool") && !sh.warming());   // an add-on is not a game
  home(sh, ms, tool);
  assert(sh.openApp("Other") && sh.warming() && quiz.warmup == 1);   // any game: the card first
  frame(sh, ms, Input{}); frame(sh, ms, Input{}); assert(sh.warming() && !other.updated);
  quiz.state = App::QUIZ_ANSWERED; frame(sh, ms, Input{}); assert(sh.warming());   // the green still shows
  quiz.state = App::QUIZ_OVER; frame(sh, ms, Input{}); assert(!sh.warming());
  frame(sh, ms, Input{}); assert(other.updated == 1);
  home(sh, ms, other);
  assert(sh.openApp("Game") && !sh.warming());   // answered: owed no more
}
static void warmupOwedAcrossExits() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  PlayStub game; QuizStub quiz; App* apps[] = {&game, &quiz};
  warmupOn(sh, st, apps, "Kai"); assert(sh.openApp("Game"));
  roundEnds(sh, ms, game); home(sh, ms, game);   // away before the card showed: owed all the same
  assert(sh.openApp("Game") && sh.warming());
  sh.debugCmd("tired"); for (int i = 0; i < 12; i++) frame(sh, ms, Input{});   // screen time runs out over the card
  assert(!sh.warming() && !on(sh, "play"));
  sh.debugCmd("rested");
  sh.createProfile("Ada", 8, ""); assert(sh.openApp("Game") && !sh.warming());   // another kid owes nothing
}
static void scheduleClosesGame() {
  MemStore st; static Shell sh; StubApp app("One"); App* const apps[] = {&app};
  const uint32_t day = NOW - NOW % shell::DAY_SEC, opens = day + 14 * 3600, closes = day + 19 * 3600 + 30 * 60;
  assert(shell::savePlayWindow(st, shell::PlayWindow{}));   // a grown-up's hours: a new board's own skip its first day
  sh.begin(st, apps, 1); sh.update(opens, 0, Input{}); sh.createProfile("Sam", 8, "");
  assert(on(sh, "launcher") && sh.openApp("One")); app.saving = true;
  sh.update(opens + 60, 60000, Input{}); const int before = app.updated;
  sh.update(closes, 90000, Input{});
  assert(on(sh, "rest") && app.updated == before && app.left == 1 && st.has("stub", "s0"));
  assert(!sh.openApp("One"));   // no serial/helper entry bypass
  sh.update(day + shell::DAY_SEC, 91000, Input{}); assert(on(sh, "rest"));
  sh.update(day + shell::DAY_SEC + 14 * 3600, 92000, Input{}); assert(on(sh, "picker"));
  sh.begin(st, apps, 1); sh.update(closes, 100000, Input{}); sh.createProfile("Kai", 8, "");
  assert(on(sh, "rest") && !sh.openApp("One"));   // create/selection and reboot agree
}
static void familyAllowanceFlow() {
  MemStore st; static Shell sh; StubApp app("One"); App* const apps[] = {&app}; StubSys sys; sys.version = "dev"; uint32_t ms = 0;
  shell::Profiles p{}; shell::loadAll(st, p); shell::create(st, p, draft("Sam", 8, 0), STORES, 2);
  p.rec[0].playDay = NOW / shell::DAY_SEC; p.rec[0].dayPlaySec = shell::DAILY_SEC;
  p.rec[0].restUntil = NOW + 600; p.rec[0].playSec = shell::SESSION_SEC;
  p.rec[0].newsSeen = shell::NEWS_COUNT; shell::saveRecord(st, p, 0);   // the launcher's own Kid news already seen
  sh.begin(st, apps, 1, &sys); holdTitle(sh, ms, 5000); tapAt(sh, ms, SCREEN_TIME);
  tapAt(sh, ms, {81, 122, 52, 18}); tapAt(sh, ms, LIMIT_RESET);   // cancel does not grant an allowance
  tapAt(sh, ms, ADMIN_HOME); tapAt(sh, ms, ADMIN_HOME); tapAt(sh, ms, ADMIN_HOME);
  tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "rest")); tapAt(sh, ms, {50, 120, 60, 24});
  holdTitle(sh, ms, 5000); tapAt(sh, ms, SCREEN_TIME);
  tapAt(sh, ms, {81, 122, 52, 18}); tapAt(sh, ms, CODE_REMOVE); const uint32_t started = ms;
  tapAt(sh, ms, ADMIN_HOME); tapAt(sh, ms, ADMIN_HOME); tapAt(sh, ms, ADMIN_HOME);
  tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "launcher") && sh.openApp("One")); app.saving = true;
  Input active{}; active.down = true;
  sh.update(NOW, ms += 1000, active); app.home = true; sh.update(NOW, ms += 10, Input{});
  shell::loadAll(st, p); assert(p.rec[0].dayPlaySec > shell::DAILY_SEC && p.rec[0].playSec >= shell::SESSION_SEC);
  assert(sh.openApp("One"));
  sh.update(NOW, started + 1799999u, Input{}); assert(on(sh, "stub"));
  const int updates = app.updated; sh.update(NOW, started + 1800000u, Input{});
  assert(on(sh, "rest") && app.updated == updates && app.left == 2 && st.has("stub", "s0"));
  sh.update(NOW, started, Input{}); assert(on(sh, "rest"));   // latched expiry never revives after millis wraps
  sh.begin(st, apps, 1, &sys); sh.update(NOW, ms, Input{});
  sh.createProfile("Kai", 8, ""); assert(on(sh, "rest") && !sh.openApp("One"));
}
static void zoneSelectionFlow() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, ""); bootWithoutHours(sh, st, nullptr, 0, &sys);
  holdTitle(sh, ms, 5000); tapAt(sh, ms, ADMIN_OPEN); tapAt(sh, ms, {30, 58, 48, 19});   // Device 1/3: Clock
  assert(on(sh, "sys_clock")); tapAt(sh, ms, {30, 77, 100, 20}); assert(on(sh, "sys_zone"));
  tapAt(sh, ms, {30, 93, 100, 20}); assert(on(sh, "sys_clock") && !strcmp(sys.clock.zone, "America/Chicago") && !sys.clock.automaticZone);
  tapAt(sh, ms, {30, 77, 100, 20}); sys.zoneWrite = false; tapAt(sh, ms, {30, 45, 100, 20});
  assert(on(sh, "sys_zone") && !strcmp(sys.clock.zone, "America/Chicago")); sys.zoneWrite = true;
  tapAt(sh, ms, {82, 125, 48, 20}); assert(on(sh, "sys_zone_search"));
  keyAt(sh, ms, {67, 48, 12, 18}); keyAt(sh, ms, {123, 48, 12, 18}); keyAt(sh, ms, {116, 68, 12, 18});
  keyAt(sh, ms, {81, 48, 12, 18}); keyAt(sh, ms, {123, 48, 12, 18}); keyAt(sh, ms, {109, 108, 30, 18});
  assert(on(sh, "sys_zone")); tapAt(sh, ms, {30, 45, 100, 20});
  assert(on(sh, "sys_clock") && !strcmp(sys.clock.zone, "Asia/Tokyo") && !sys.clock.automaticZone);
  tapAt(sh, ms, {30, 101, 100, 20}); assert(sys.clock.automaticZone);
  tapAt(sh, ms, {37, 125, 40, 20}); assert(sys.detections == 1 && sys.clock.zoneState == shell::ZONE_LOOKING);
}

// Correcting the wall clock changes midnight/rest deadlines, but neither a forward nor a backward correction
// invents seconds of play. Real milliseconds still count, even when a supplied wall second repeats.
static void monotonicPlayDuration() {
  MemStore st; static Shell sh; StubApp app("One"); App* const apps[] = {&app}; uint32_t ms = 0;
  bootWithoutHours(sh, st, apps, 1); frame(sh, ms, Input{}); sh.createProfile("Sam", 8, ""); assert(sh.openApp("One"));
  Input active{}; active.down = true;
  sh.update(NOW + 3600, ms += 100, active);
  sh.update(NOW - 3600, ms += 100, active);
  shell::Profiles p; shell::loadAll(st, p); assert(!p.rec[0].dayPlaySec && !p.rec[0].playSec);
  sh.update(NOW - 3600, ms += 1000, active);
  app.home = true; sh.update(NOW - 3600, ms += 20, Input{});
  shell::loadAll(st, p); assert(p.rec[0].dayPlaySec == 1 && p.rec[0].playSec == 1);
}
static void checkpointBeforeHide() {
  MemStore st; static Shell sh; StubApp game("Stub"); App* apps[] = {&game};
  bootWithoutHours(sh, st, apps, 1);
  sh.checkpoint();   // no game open yet
  sh.createProfile("Sol", 8, "");
  assert(sh.openApp("Stub"));
  game.saving = true;
  sh.checkpoint();
  game.payload++;
  sh.checkpoint();   // a second move within the usual five seconds
  uint32_t saved = 0;
  assert(st.load("stub", "s0", &saved, sizeof saved) == sizeof saved && saved == game.payload);
  assert(game.left == 0 && on(sh, "stub"));
}

// A kid's stars (os/api/stars.h): a game gets the playing kid's balance, the shell saves it as soon as it changes (not
// a minute later), and the next kid has their own.
static void starBalance() {
  MemStore st; static Shell sh; StubApp app("One"); App* const apps[] = {&app}; uint32_t ms = 0;
  bootWithoutHours(sh, st, apps, 1); frame(sh, ms, Input{});
  sh.createProfile("Sam", 8, ""); sh.createProfile("Kai", 6, "");
  assert(sh.openApp("One") && app.stars && stars::balance(app.stars) == 0);
  stars::award(app.stars, 5);
  ms += 1000; sh.update(NOW, ms, Input{});
  shell::Profiles p; shell::loadAll(st, p);
  assert(!strcmp(p.rec[1].name, "Kai") && p.rec[1].stars == 5 && p.rec[0].stars == 0);   // the newest kid plays
  assert(stars::spend(app.stars, 2) && !stars::spend(app.stars, 4));
  ms += 1000; sh.update(NOW, ms, Input{});
  shell::loadAll(st, p); assert(p.rec[1].stars == 3);
  // What the stars paid for is in the game's save: it goes out in the same tick, first, not up to 5 s later.
  app.saving = true; const int before = st.writes;
  assert(stars::spend(app.stars, 1));
  ms += 1000; sh.update(NOW, ms, Input{});
  assert(st.has("stub", "s1") && st.writes == before + 2 && !strcmp(st.last, "porthole/p1"));
  // the balance stops at MAX, and no balance (nullptr) changes nothing
  uint32_t full = stars::MAX - 2;
  stars::award(&full, 5); assert(full == stars::MAX);
  stars::award(&full, 1); assert(full == stars::MAX);
  assert(stars::balance(nullptr) == 0 && !stars::spend(nullptr, 0) && stars::spend(&full, stars::MAX) && full == 0);
}
// An older build flashed over a newer one meets saves it cannot read. The game starts over, but what it then hands
// the shell never replaces its own save from the newer firmware, a game cannot erase a save at all, and the kid's
// stars stay what the kept save accounts for. Anything else stored (a damaged blob, another game's, an older or
// equal version) is replaced as before.
struct Sealed { os::save::Head h; uint32_t body, crc; };
static Sealed sealedSave(uint16_t version, uint32_t body, uint32_t magic = 0x42555453) {
  Sealed s = {{magic, version, sizeof(Sealed)}, body, 0};
  s.crc = os::crc32(&s, sizeof s - 4);
  return s;
}
static bool stored(MemStore& st, const Sealed& want) {
  Sealed got;
  return st.load("stub", "s0", &got, sizeof got) == sizeof got && !memcmp(&got, &want, sizeof got);
}
static void newerSaveKept() {
  MemStore st; static Shell sh; StubApp app("One"); App* const apps[] = {&app}; uint32_t ms = 0;
  bootWithoutHours(sh, st, apps, 1); frame(sh, ms, Input{});
  sh.createProfile("Sam", 8, "");
  const Sealed v3 = sealedSave(3, 7), mine = sealedSave(2, 1);
  assert(os::save::sealed(&v3, sizeof v3) && os::save::newer(&v3, sizeof v3, &mine, sizeof mine));
  assert(!os::save::newer(&mine, sizeof mine, &v3, sizeof v3) && !os::save::newer(&v3, sizeof v3, &v3, sizeof v3));
  assert(!os::save::sealed(&v3, sizeof v3 - 1) && !os::save::sealed(&v3, 8) && !os::save::sealed(nullptr, 0));
  assert(st.save("stub", "s0", &v3, sizeof v3));
  assert(sh.openApp("One")); app.saving = true; app.blob = &mine; app.blobLen = sizeof mine;
  ms += 6000; sh.update(NOW, ms, Input{}); assert(stored(st, v3));            // the older build's save is dropped
  stars::award(app.stars, 5);
  ms += 1000; sh.update(NOW, ms, Input{});
  shell::Profiles p; shell::loadAll(st, p);
  assert(stored(st, v3) && p.rec[0].stars == 0 && stars::balance(app.stars) == 0);   // and what it earned or spent
  app.blobLen = 0; ms += 6000; sh.update(NOW, ms, Input{}); assert(stored(st, v3));   // an erase is not a game's to ask
  app.blobLen = sizeof mine; home(sh, ms, app); assert(stored(st, v3));       // nor does leaving write it
  // Once this build is the newer one again (same version or above), its saves are written.
  const Sealed same = sealedSave(3, 8), next = sealedSave(4, 9);
  assert(sh.openApp("One")); app.blob = &same;
  ms += 6000; sh.update(NOW, ms, Input{}); assert(stored(st, same));
  app.blob = &next; ms += 6000; sh.update(NOW, ms, Input{}); assert(stored(st, next));
  home(sh, ms, app);
  // A newer version that is not a whole save (a flipped bit), or another game's, is nobody's to keep.
  Sealed broken = sealedSave(9, 7); broken.body ^= 1;
  for (const Sealed& junk : {broken, sealedSave(9, 7, 0x4B524D4D)}) {
    assert(st.save("stub", "s0", &junk, sizeof junk) && sh.openApp("One")); app.blob = &mine;
    ms += 6000; sh.update(NOW, ms, Input{}); assert(stored(st, mine));
    home(sh, ms, app);
  }
}
// A game's save that does not land (its store full: with the game's namespace in nvs2, the record's store can still
// take writes) holds back the stars spent on it: the balance on flash stays the one the save on flash accounts for,
// and follows once the save lands. Stars earned go anyway, and leaving with the save still refused gives back what
// was spent on it.
static uint32_t starsOnFlash(MemStore& st) { shell::Profiles p; shell::loadAll(st, p); return p.rec[0].stars; }
static void starsWaitForTheSave() {
  MemStore st; static Shell sh; StubApp app("One"); App* const apps[] = {&app}; uint32_t ms = 0;
  bootWithoutHours(sh, st, apps, 1); frame(sh, ms, Input{});
  sh.createProfile("Sam", 8, "");
  auto play = [&](uint32_t sec) { for (uint32_t end = ms + sec * 1000; ms < end;) { ms += 500; sh.update(NOW + ms / 1000, ms, Input{}); } };
  const Sealed first = sealedSave(2, 1), bought = sealedSave(2, 2), again = sealedSave(2, 3);
  assert(sh.openApp("One")); app.saving = true; app.blob = &first; app.blobLen = sizeof first;
  stars::award(app.stars, 9);
  play(6); assert(stored(st, first) && starsOnFlash(st) == 9);
  st.refuse = "stub/s0";                                       // only the game's store is full
  app.blob = &bought; assert(stars::spend(app.stars, 5));
  play(90);                                                    // the record's minute checkpoint lands, the save does not
  assert(stored(st, first) && starsOnFlash(st) == 9 && stars::balance(app.stars) == 4 && sh.savesFailing());
  st.refuse = nullptr; play(330);                              // the save's retry lands: the stars follow
  assert(stored(st, bought) && starsOnFlash(st) == 4 && !sh.savesFailing());
  st.refuse = "stub/s0"; app.blob = &again; stars::award(app.stars, 2);   // earned while the save is refused: kept
  play(330); assert(stored(st, bought) && starsOnFlash(st) == 6 && sh.savesFailing());
  assert(stars::spend(app.stars, 6));
  play(2); home(sh, ms, app);                                   // leaving tries once more, refused
  assert(stored(st, bought) && starsOnFlash(st) == 6);
  st.refuse = nullptr; assert(sh.openApp("One") && stars::balance(app.stars) == 6);   // what was spent is back
}
// Kid news (shell/news.h): one line per game, a new game before a new thing to do before new things to find, newest
// first; gone, expired and unseen-game entries never show, and a clock that was never set expires nothing.
static void newsLinesOrder() {
  using shell::NewsEntry;
  const uint16_t day = NOW / 86400;
  const NewsEntry e[] = {
    {day, shell::NEWS_NEW, false, "a", "", "a new"}, {day, shell::NEWS_BIG, false, "a", "", "a big"},
    {day, shell::NEWS_GAME, false, "b", "", "b game"}, {day, shell::NEWS_NEW, false, "c", "", "c new"},
    {day, shell::NEWS_BIG, true, "d", "", "d gone"}, {day, shell::NEWS_NEW, false, "", "", "launcher"},
    {(uint16_t)(day - 61), shell::NEWS_GAME, false, "e", "", "e old"}, {day, shell::NEWS_NEW, false, "a", "", "a newer"},
  };
  bool ok[8]; for (bool& b : ok) b = true;
  int out[5];
  assert(shell::newsLines(e, 8, {0, NOW, ok}, out, 5) == 4);
  assert(out[0] == 2 && out[1] == 1 && out[2] == 5 && out[3] == 3);   // b, a's big (not its newer small one), launcher, c
  assert(shell::newsLines(e, 8, {0, NOW, ok}, out, 2) == 2 && out[0] == 2 && out[1] == 1);
  assert(shell::newsLines(e, 8, {2, NOW, ok}, out, 5) == 4 && out[1] == 7);   // seen up to entry 2: a's newer one is a's line, newest of the small
  ok[2] = false; assert(shell::newsLines(e, 8, {0, NOW, ok}, out, 5) == 3 && out[0] == 1);   // b switched off or not here
  assert(shell::newsLines(e, 8, {0, 1000, ok}, out, 5) == 4 && out[0] == 6);   // no clock: the 61-day-old game is news
  assert(shell::newsLines(e, 8, {8, NOW, ok}, out, 5) == 0);
}
// The 64-entry window of cleared dots: marks inside it touch no other entry; past it, it slides.
static void newsWindow() {
  for (const bool spot : {false, true}) {
    shell::Record r{}; r.newsFrom = 1;
    for (int n = 2; n <= 64; n += 2) shell::newsMark(r, n, spot);   // every other one of 64: the rest keep their dots
    for (int n = 1; n <= 64; n++) assert(shell::newsDone(r, n, spot) == (n % 2 == 0) && !shell::newsDone(r, n, !spot));
    assert(r.newsFrom == 1);
    shell::newsMark(r, 67, spot);   // slides by 3: 1 and 3 fall out as done, 5 to 63 stay as they were
    assert(r.newsFrom == 4 && shell::newsDone(r, 3, spot) && shell::newsDone(r, 3, !spot));
    for (int n = 4; n <= 68; n++) assert(shell::newsDone(r, n, spot) == (n == 67 || (n <= 64 && n % 2 == 0)));
    shell::newsMark(r, 200, spot);   // past the whole window: only the new one is in it
    assert(r.newsFrom == 137 && shell::newsDone(r, 200, spot) && !shell::newsDone(r, 137, spot) && !shell::newsDone(r, 199, spot));
  }
}
// What a kid has seen is theirs and on flash: a new kid has nothing new; a kid from before has all of it; a tile's dot
// goes once its game opens, a spot's once it is tapped; nothing new to clear writes nothing.
static void kidNewsRecord() {
  MemStore st; shell::Profiles p; shell::loadAll(st, p); shell::KidNews k; const uint32_t now = shell::NEWS[0].day * 86400u;
  const int id = shell::create(st, p, draft("Sam", 8, 0), STORES, 2); shell::create(st, p, draft("Kai", 6, 0), STORES, 2);
  k.load(st, p, id); k.fresh(); assert(k.seen() == shell::NEWS_COUNT);
  for (const shell::NewsEntry& e : shell::NEWS) assert(!k.tileDot(e.store, now));
  k.forget(); assert(k.seen() == 0 && k.tileDot("crago", now) && k.tileDot("sandjar", now));
  assert(!k.tileDot("crago", now + 200 * 86400u));   // long past its 60 days
  k.open("crago", now, false); assert(k.tileDot("crago", now)); k.open("crago", now); assert(k.isNew("books") && !k.isNew("rivals"));
  shell::Profiles again; shell::loadAll(st, again); k.load(st, again, id);   // kept on flash
  // Opening one game clears no other's dot, the oldest entry's (Sand Jar) included.
  assert(!k.tileDot("crago", now) && k.tileDot("invlife", now) && k.tileDot("sandjar", now));
  k.open("crago", now); k.seen("books"); assert(!k.isNew("books"));
  int w = st.writes; k.seen("books"); k.open("crago", now); assert(st.writes == w);
  shell::loadAll(st, again); k.load(st, again, id); k.open("crago", now); assert(!k.isNew("books"));
  k.showed(); assert(k.seen() == shell::NEWS_COUNT);
  k.load(st, again, 1 - id); assert(k.seen() == 0 && k.tileDot("crago", now));   // another kid's is their own
}
struct NewsApp : StubApp {   // a stub with a real game's store, so its news.toml entries count
  const char* ns; NewSpots* spots = nullptr;
  NewsApp(const char* n, const char* store) : StubApp(n), ns(store) {}
  const char* store() const override { return ns; }
  void enter(const AppEnter& e) override { StubApp::enter(e); spots = e.news; }
};
static bool dotAt(const ui::Box& b) {
  const int x = (b.x + b.w - 4) * 3 + 1, y = (b.y + 4) * 3 + 1;
  return gfx565::fb[y * gfx565::W + x] == rgb888_to_565(PALETTE_RGB[C_RED]);
}
// The flow: a kid from before Kid news picks themselves and sees "New for" (Pets Club's big news, Invisible Life's, the launcher's own) once;
// the tiles keep their dots until opened; Pets Club gets its spot through AppEnter; a new kid sees none of it.
static void newsFlow() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  NewsApp pets("Pets Club", "crago"), sand("Invisible Life", "invlife"); App* const list[2] = {&pets, &sand};
  bootWithoutHours(sh, st, list, 2); sh.createProfile("Sam", 8, "");
  frame(sh, ms, Input{}); assert(on(sh, "launcher") && !dotAt(launcher::wheel(0, 2)));   // new: nothing is news to Sam
  sh.debugCmd("news");
  tapAt(sh, ms, BACK); tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "news"));
  tapAt(sh, ms, {68, 117, 24, 22}); assert(on(sh, "news"));   // the launcher's own news too: a second screen
  tapAt(sh, ms, {45, 116, 70, 26}); assert(on(sh, "launcher") && dotAt(launcher::wheel(0, 2)) && dotAt(launcher::wheel(1, 2)));
  tapAt(sh, ms, BACK); tapAt(sh, ms, FIRST_PLAYER); assert(on(sh, "launcher"));   // seen: not again
  tapAt(sh, ms, launcher::wheel(0, 2)); assert(on(sh, "stub") || pets.entered == 1);
  assert(pets.spots && pets.spots->isNew("books"));
  pets.spots->seen("books"); assert(!pets.spots->isNew("books"));
  home(sh, ms, pets); assert(!dotAt(launcher::wheel(0, 2)) && dotAt(launcher::wheel(1, 2)));
  sh.createProfile("Ava", 7, ""); frame(sh, ms, Input{}); assert(on(sh, "launcher") && !dotAt(launcher::wheel(1, 2)));
}
// The menu is a 5 s hold on the picker's title, and only on a device with a System.
static void systemMenuWayIn() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; StubApp a("One"); App* const list[1] = {&a};
  bootWithoutHours(sh, st, list, 1, &sys); assert(on(sh, "picker"));   // an update shows no card: news is each kid's
  sh.createProfile("Sam", 8, "");
  bootWithoutHours(sh, st, list, 1, &sys); assert(on(sh, "picker"));
  holdTitle(sh, ms, 4900); assert(on(sh, "picker"));
  holdTitle(sh, ms, 5000); assert(on(sh, "sys_info") && sh.surface() == SURFACE_RGB565);
  tapAt(sh, ms, {69, 1, 22, 22}); assert(on(sh, "picker") && sh.surface() == SURFACE_RGB565);
  bootWithoutHours(sh, st, list, 1); assert(on(sh, "picker"));
  holdTitle(sh, ms, 6000); assert(on(sh, "picker"));
}

static void codesAndPresses() {   // the code pads, their waits, what they gate, and how long a press may be
  pinWaits();
  kidCodeLockout(); adminStrayBlob();
  padQuickAndSlowKeys();
  uptimeWraps();
  adminRepeatRightAway();
  adminCodeLockout();
  adminGatesProfiles();
  deleteNeedsACode();
  longPressStillTaps();
  slowPresses();
}

static uint16_t nativePixels[gfx565::W * gfx565::H];
// A panel alternates two buffers. The harbor can reuse a frame only while it still matches a full repaint.
static void harborFrames() {
  struct Power : StubSys {
    battery::Reading reading{};
    battery::Reading battery() override { return reading; }
  } sys;
  static uint16_t other[gfx565::W * gfx565::H], whole[gfx565::W * gfx565::H];
  memset(nativePixels, 0, sizeof nativePixels);   // start all three buffers alike, including outside the glass
  MemStore st; static Shell sh; uint32_t ms = 0, clock = NOW;
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Wwwwwwww", 8, "1234");
  bootWithoutHours(sh, st, nullptr, 0, &sys);
  auto paint = [&](Input in = {}) {
    for (int i = 0; i < 2; i++) {
      sh.update(clock, ms += 500, i ? Input{} : in);
      assert(sh.surface() == SURFACE_RGB565);
      auto* panel = i ? other : nativePixels;
      gfx565::target(panel); sh.render();
      Shell copy = sh;   // the copy has never seen the third buffer
      gfx565::target(whole); copy.render();
      assert(!memcmp(panel, whole, sizeof whole));
    }
  };
  auto tap = [&](ui::Box b) {
    Input in{}; in.pressed = in.tap = in.released = true;
    in.x = in.downX = b.x + b.w / 2; in.y = in.downY = b.y + b.h / 2;
    paint(in);
  };
  paint(); assert(sh.clearPin(0)); paint();
  sys.reading = {3990, 80, false}; paint(); sys.reading = {4200, 100, true}; paint();
  clock += 9 * 3600; paint(); clock += 3 * 3600; paint();
  tap(shell::GEAR); paint(); paint();   // hold hint appears and clears
  tap(FIRST_PLAYER); tap(launcher::PROFILE); tap(launcher::CHANGE_AVATAR);
  tap(launcher::faceArrow(true)); tap(launcher::scarf(3)); tap(launcher::ROLL); tap(launcher::SAVE);
  tap(BACK); tap(BACK); assert(on(sh, "picker"));
  gfx565::target(nativePixels);
}
// A game save that will not land (storage full, or worn out): the shell tries ever less often, still once on leaving,
// and Info tells the grown-up in one line, which the next save that lands takes away. The game plays on; a kid sees
// nothing of it.
static int noticePixels() {   // yellow pixels on Settings' line under Screen time (the version's, in light gray)
  int n = 0; const uint16_t yellow = rgb888_to_565(PALETTE_RGB[C_YELLOW]);
  for (int y = 87 * 3; y < 96 * 3; y++)
    for (int x = 0; x < gfx565::W; x++) n += nativePixels[y * gfx565::W + x] == yellow;
  return n;
}
static void failingSavesToldToGrownUp() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; StubApp game("Stub"); App* apps[] = {&game};
  game.saving = true;
  bootWithoutHours(sh, st, apps, 1, &sys); sh.createProfile("Sam", 8, ""); assert(sh.openApp("Stub"));
  st.refuse = "stub/s0";
  for (int i = 0; i < 600; i++) { ms += 100; sh.update(testNow, ms, Input{}); }   // a minute of play
  assert(st.refused == 3 && sh.savesFailing() && on(sh, "stub"));   // tried at 5, 15 and 35 s, not twelve times
  home(sh, ms, game); assert(st.refused == 4 && !st.has("stub", "s0"));   // leaving tries once more
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "picker")); holdTitle(sh, ms, 5000);
  assert(on(sh, "sys_info") && noticePixels() > 100);
  // Storage works again: back in the game, the save lands at the first cadence, and the line is gone.
  st.refuse = nullptr; tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "picker"));
  sh.createProfile("Kai", 6, ""); assert(sh.openApp("Stub") && sh.savesFailing());
  for (int i = 0; i < 52; i++) { ms += 100; sh.update(testNow, ms, Input{}); }
  assert(st.has("stub", "s1") && !sh.savesFailing());
  home(sh, ms, game); tapAt(sh, ms, ADMIN_HOME); holdTitle(sh, ms, 5000);
  assert(on(sh, "sys_info") && noticePixels() == 0);
}

// The board's nvs would not open at boot and was not wiped (firmware/board.cpp): every load says unreadable, every
// save fails. The device still boots and runs, and erases or reuses nothing it could not read.
struct DeadStore : shell::Store {
  int erases = 0; bool closed = false;
  bool shut() const override { return closed; }
  size_t load(const char*, const char*, void*, size_t) override { return 0; }
  bool failed() const override { return true; }
  bool save(const char*, const char*, const void*, size_t) override { return false; }
  void erase(const char*, const char*) override { erases++; }
};
static void deadStoreRuns() {
  DeadStore st; static Shell sh; uint32_t ms = 0; StubSys sys; StubApp game("Stub"); App* apps[] = {&game};
  sh.begin(st, apps, 1, &sys);
  for (int i = 0; i < 20; i++) frame(sh, ms, Input{});
  assert(on(sh, "setup_who") && st.erases == 0);   // unread: maybe a new board, and no slot looks free to it either
  // Every kid's record is unreadable, not missing: no new profile takes a slot whose saves may still be there.
  assert(sh.createProfile("Sam", 8, "") < 0 && on(sh, "picker") && !sh.openApp("Stub"));
  for (int i = 0; i < 20; i++) frame(sh, ms, Input{});
  assert(on(sh, "picker") && st.erases == 0);
}
// The store says it is shut: a notice in place of the picker and the wizard, that no touch leaves, until a boot opens it.
static void shutStoreNotice() {
  DeadStore st; st.closed = true; static Shell sh; uint32_t ms = 0; StubSys sys; StubApp game("Stub"); App* apps[] = {&game};
  sh.begin(st, apps, 1, &sys);
  assert(on(sh, "saves_shut") && sh.surface() == SURFACE_RGB565);   // from the first frame
  for (int y = 6; y < 160; y += 12) for (int x = 6; x < 160; x += 12) { tapAt(sh, ms, {x, y, 1, 1}); assert(on(sh, "saves_shut")); }
  holdTitle(sh, ms, 6000);
  assert(on(sh, "saves_shut") && !sh.openApp("Stub") && st.erases == 0);
  st.closed = false; sh.begin(st, apps, 1, &sys);
  assert(!on(sh, "saves_shut"));
}

// A game's side store (App::sideStore, Pets Club's parrot): loaded into AppEnter::side, written at the save cadence
// and on leaving, kept when it is a newer firmware's, and erased with its kid.
struct SideApp : StubApp {
  struct Blob { uint32_t magic; uint16_t version, size; uint32_t value, crc; } mine{};
  bool changed = false; SaveSlot got{};
  SideApp() : StubApp("Side") {}
  const char* sideStore() const override { return "side"; }
  void enter(const AppEnter& e) override { StubApp::enter(e); got = e.side; }
  void set(uint32_t v, uint16_t version = 1) { mine.value = v; os::save::seal(&mine, sizeof mine, 0x45444953, version); changed = true; }
  bool takeSide(const void** data, size_t* len, bool allowed) override {
    if (!allowed || !changed) return false;
    *data = &mine; *len = sizeof mine; changed = false; return true;
  }
};
static void sideStore() {
  MemStore st; static Shell sh; uint32_t ms = 0; SideApp game; App* apps[] = {&game};
  bootWithoutHours(sh, st, apps, 1); sh.createProfile("Sam", 8, ""); assert(sh.openApp("Side"));
  assert(game.got.len == 0);   // nothing yet
  game.set(7);
  for (int i = 0; i < 60; i++) { ms += 100; sh.update(testNow, ms, Input{}); }   // past the 5 s cadence
  assert(st.has("side", "s0"));
  game.set(8); home(sh, ms, game);   // leaving writes the last one
  assert(sh.openApp("Side") && game.got.len == sizeof(SideApp::Blob));
  SideApp::Blob back; memcpy(&back, game.got.data, sizeof back); assert(back.value == 8);
  // A newer firmware's blob stays: this build plays on from RAM
  SideApp::Blob newer = back; os::save::seal(&newer, sizeof newer, 0x45444953, 2); st.save("side", "s0", &newer, sizeof newer);
  home(sh, ms, game); assert(sh.openApp("Side"));
  game.set(9); home(sh, ms, game);
  SideApp::Blob kept; assert(st.load("side", "s0", &kept, sizeof kept) == sizeof kept && kept.version == 2 && kept.value == 8);
  // A kid made in the slot again starts with no side blob: create erases it like the game's save
  const char* stores[MAX_STORES]; const int n = sh.debugStores(stores);
  assert(n == 4 && !strcmp(stores[0], "stub") && !strcmp(stores[1], "side"));
  assert(!strcmp(stores[2], shell::TEACH_NS) && !strcmp(stores[3], shell::TEACH_MORE));   // the how-to rows go too
}

// Demo mode (shell/demo.cpp): a guest in RAM, the six demo games in their order, the screen kept lit, an idle board
// on the attract loop; the kids' profiles and saves on flash are never written, and switching off brings them back.
struct StoreApp : StubApp {
  const char* st;
  StoreApp(const char* n, const char* s) : StubApp(n), st(s) {}
  const char* store() const override { return st; }
};
// Demo mode's pictures: the attract loop (lifting the board, a tap on a poster), the QR key and the cards.
static void demoShow(Shell& sh, uint32_t& ms, StoreApp& rally) {
  const int was = rally.entered;
  for (int i = 0; i < 60 && !on(sh, "show"); i++) frame(sh, ms, Input{});   // nobody there for 40 s: the attract loop
  assert(on(sh, "show"));
  Input held{}; held.gx = 600;                             // in a hand, tilted
  frame(sh, ms, held); frame(sh, ms, held);                // picked up (two readings, os/api/input.h): the games, not a game
  assert(on(sh, "launcher") && rally.entered == was);
  for (int i = 0; i < 60 && !on(sh, "show"); i++) frame(sh, ms, held);
  assert(on(sh, "show"));
  for (int i = 0; i < 12; i++) frame(sh, ms, held);        // the brand card's 8 s, then Rally's poster
  Input tap = held; tap.pressed = tap.tap = tap.released = true; tap.x = tap.downX = tap.y = tap.downY = 80;
  frame(sh, ms, tap); assert(rally.entered == was + 1);    // a tap on a poster opens its game
  assert(!rally.got);                                      // as new: the last stranger's save went with the loop
  home(sh, ms, rally);
  // The QR key, bottom center of the launcher: straight to the code. A tap on the code keeps it (a finger steadying
  // the board for a phone); its back button returns to the games.
  const ui::Box back = {68, 2, 24, 20}, what = launcher::DEMO_WHAT, key = launcher::DEMO_QR, cardKey = {68, 134, 24, 22};
  tapAt(sh, ms, key); assert(on(sh, "show"));
  tapAt(sh, ms, {60, 60, 40, 40}); assert(on(sh, "show"));
  tapAt(sh, ms, back); assert(on(sh, "launcher"));
  // "What is this?": the first card has the back button too, and the QR key on a card skips to the code.
  tapAt(sh, ms, what); assert(on(sh, "show"));
  tapAt(sh, ms, back); assert(on(sh, "launcher"));
  tapAt(sh, ms, what); tapAt(sh, ms, cardKey); tapAt(sh, ms, {60, 60, 40, 40}); assert(on(sh, "show"));
  tapAt(sh, ms, back); assert(on(sh, "launcher"));
}
// Demo mode's attract loop: the top strip works over a poster as on the launcher (a board at an event, a grown-up
// leaving demo). Held 5 s: Admin, not the poster's game; held 1 s and let go: sleep, no game; let go sooner: nothing.
// A tap on the poster itself still opens its game.
static void demoPosterStrip() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys;
  StoreApp rally("Rally", "racing"); App* const list[1] = {&rally};
  bootWithoutHours(sh, st, list, 1, &sys); sh.createProfile("Sam", 8, ""); sh.debugCmd("demo");
  frame(sh, ms, Input{}); assert(on(sh, "launcher"));
  auto poster = [&] {   // nobody there for 40 s, then the brand card's 8 s: Rally's poster
    for (int i = 0; i < 60 && !on(sh, "show"); i++) frame(sh, ms, Input{});
    for (int i = 0; i < 12; i++) frame(sh, ms, Input{});
    assert(on(sh, "show"));
  };
  auto letGo = [&](uint32_t heldMs) {
    holdTitle(sh, ms, heldMs);
    Input up{}; up.released = up.tap = true; up.x = up.downX = 80; up.y = up.downY = 16; frame(sh, ms, up);
  };
  poster();
  auto ring = [] { return nativePixels[8 * 3 * gfx565::W + 80 * 3]; };   // the ring's top middle, at native resolution
  const uint16_t navy = rgb888_to_565(PALETTE_RGB[C_NAVY]);
  assert(ring() != navy); holdTitle(sh, ms, 500); assert(ring() == navy);   // the hold shows over the poster
  letGo(500); assert(on(sh, "show") && rally.entered == 0 && !sh.takeSleep());   // too short: nothing
  letGo(2000); assert(rally.entered == 0 && sh.takeSleep());                     // the sleep hold, as on the launcher
  sh.woke(ms);
  tapAt(sh, ms, {60, 60, 40, 40}); assert(rally.entered == 1);                   // the same poster itself: its game
  home(sh, ms, rally); poster();
  holdTitle(sh, ms, 5000); assert(on(sh, "sys_admin") && rally.entered == 1);     // held on: the way out
}
// Games played together are always on (os/api/lan.h): a fresh board, and one a grown-up had switched off on the old
// Device 3/3 switch ("sys"/"together" 0, left in place), both give games the radio; the shell itself never starts it.
static void raceTogether() {
  struct FakeRadio final : lan::Radio {
    int starts = 0;
    void start() override { starts++; } void stop() override {}
    lan::State state() override { return lan::S_OFF; } uint32_t self() override { return 0; }
    void send(const void*, size_t, uint32_t) override {} size_t recv(void*, size_t, uint32_t*) override { return 0; }
  } air;
  lan::setRadio(&air);
  MemStore st; static Shell sh; StubApp one("One"); App* const apps[] = {&one};
  bootWithoutHours(sh, st, apps, 1); sh.createProfile("Sam", 8, "");
  assert(lan::radio() == &air && !st.has("sys", "together"));
  const uint8_t off = 0; st.save("sys", "together", &off, 1);
  sh.begin(st, apps, 1);
  uint8_t v = 1;
  assert(lan::radio() == &air && st.load("sys", "together", &v, 1) == 1 && v == 0);   // a saved Off still races, kept as it was
  assert(!air.starts);
  lan::setRadio(nullptr);
}
static void demoMode() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  StoreApp sand("Sand Jar", "sandjar"), tilt("Tilt FC", "tiltfc"), rally("Rally", "racing"), pets("Pets Club", "crago");
  App* const list[4] = {&sand, &tilt, &rally, &pets};
  bootWithoutHours(sh, st, list, 4); sh.createProfile("Sam", 8, "");
  frame(sh, ms, Input{});
  assert(!sh.demo() && !sh.keepLit() && sh.profileCount() == 1);
  int writes = st.writes;
  sh.debugCmd("demo");
  assert(sh.demo() && sh.keepLit() && on(sh, "launcher") && sh.profileCount() == 1);
  assert(st.writes == writes + 1 && !strcmp(st.last, "sys/demo"));   // the switch, and nothing of the guest's
  // The demo's picks first (Rally, Tilt FC, Pets Club), then every other game switched on (Sand Jar)
  tapAt(sh, ms, launcher::tile(1, 4)); assert(tilt.entered == 1); home(sh, ms, tilt);
  tapAt(sh, ms, launcher::tile(3, 4)); assert(sand.entered == 1); home(sh, ms, sand);
  rally.saving = true;
  tapAt(sh, ms, launcher::tile(0, 4)); assert(rally.entered == 1);
  home(sh, ms, rally);
  assert(st.writes == writes + 1);                         // the guest's game save stayed in RAM
  tapAt(sh, ms, launcher::tile(0, 4)); assert(rally.got);   // and is handed back until the attract loop starts
  home(sh, ms, rally);
  demoShow(sh, ms, rally);
  // A reboot keeps the mode, with a fresh guest. A pick a grown-up switched off (Rally, the third game) is not shown.
  assert(shell::saveGamesOff(st, shell::gameBit(3)));
  static Shell again; ms = 0; bootWithoutHours(again, st, list, 4); frame(again, ms, Input{});
  assert(again.demo() && on(again, "launcher") && again.profileCount() == 1);
  const int tilts = tilt.entered, rallies = rally.entered;
  tapAt(again, ms, launcher::tile(0, 3)); assert(tilt.entered == tilts + 1 && rally.entered == rallies); home(again, ms, tilt);
  // Off: the kids' profiles are back, untouched.
  writes = st.writes;
  again.debugCmd("demo");
  assert(!again.demo() && !again.keepLit() && again.profileCount() == 1 && st.writes == writes + 1);
  shell::Profiles p; shell::loadAll(st, p); assert(p.count() == 1 && !strcmp(p.rec[p.nth(0)].name, "Sam"));
}
// Demo mode's tail: the slow starters (Radar, Sand Jar, Times Cards, Kingdom, Toy Town) go last, in that order,
// after the picks and every other game; one a grown-up switched off is skipped.
static void demoTail() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  StoreApp toys("Toy Town", "toytown"), radar("Radar", "radar"), tangle("Tangle", "tangle"), rally("Rally", "racing"),
      sand("Sand Jar", "sandjar");
  App* const list[5] = {&toys, &radar, &tangle, &rally, &sand};
  const auto walk = [&ms](Shell& s, StubApp* const* order, int n) {   // tile i opens order[i]
    for (int i = 0; i < n; i++) {
      const int was = order[i]->entered;
      tapAt(s, ms, launcher::tile(i, n)); assert(order[i]->entered == was + 1); home(s, ms, *order[i]);
    }
  };
  StubApp* const want[5] = {&rally, &tangle, &radar, &sand, &toys}, *const rest[4] = {&rally, &tangle, &sand, &toys};
  bootWithoutHours(sh, st, list, 5); sh.createProfile("Sam", 8, ""); frame(sh, ms, Input{});
  sh.debugCmd("demo"); assert(sh.demo() && on(sh, "launcher"));
  walk(sh, want, 5);
  assert(shell::saveGamesOff(st, shell::gameBit(2)));   // Radar, the second game, off
  static Shell again; ms = 0; bootWithoutHours(again, st, list, 5); frame(again, ms, Input{});
  walk(again, rest, 4);
}
// Demo mode's picks: games a grown-up recognises first (Rally, Rimshot, Tangle, Tilt FC here), then Pets Club and
// Invisible Life, whatever order the image lists them in.
static void demoPicks() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  StoreApp pets("Pets Club", "crago"), life("Invisible Life", "invlife"), tilt("Tilt FC", "tiltfc"),
      tangle("Tangle", "tangle"), rally("Rally", "racing"), rim("Rimshot", "rimshot");
  App* const list[6] = {&pets, &life, &tilt, &tangle, &rally, &rim};
  StubApp* const want[6] = {&rally, &rim, &tangle, &tilt, &pets, &life};
  bootWithoutHours(sh, st, list, 6); sh.createProfile("Sam", 8, ""); frame(sh, ms, Input{});
  sh.debugCmd("demo"); assert(sh.demo() && on(sh, "launcher"));
  for (int i = 0; i < 6; i++) {
    const int was = want[i]->entered;
    tapAt(sh, ms, launcher::tile(i, 6)); assert(want[i]->entered == was + 1); home(sh, ms, *want[i]);
  }
}
// ---------------------------------------------------------------- the first-run wizard (shell/setup.cpp)
static const ui::Box SET_NEXT = {36, 112, 88, 22}, WIFI_LATER = {56, 120, 48, 20}, CODE_YES = {30, 74, 100, 22}, CODE_LATER = {42, 102, 76, 20};
static ui::Box whoBox(int i) { return {28, 44 + i * 28, 104, 24}; }
static ui::Box timeBox(int i) { return {30, 54 + i * 27, 100, 22}; }
static void typeName(Shell& sh, uint32_t& ms) { tapAt(sh, ms, {65, 52, 1, 1}); tapAt(sh, ms, {119, 127, 1, 1}); }   // "B", OK
// "sys"/"setup": four bytes, version 1; anything else is missing. A board with profiles and none is a board from before
// the wizard: it never sees it, and its answers are written as "My kids" with teens free.
static void setupBlob() {
  MemStore st; shell::Setup s;
  assert(!shell::loadSetup(st, s) && s.who == shell::WHO_KIDS && !s.teens);
  s.who = shell::WHO_ME; s.teens = 1; assert(shell::saveSetup(st, s));
  shell::Setup back; assert(shell::loadSetup(st, back) && back.who == shell::WHO_ME && back.teens == 1);
  const uint8_t bad[][4] = {{2, 0, 0, 0}, {1, 3, 0, 0}, {1, 0, 2, 0}, {1, 0, 0, 1}};
  for (const auto& b : bad) { st.save("sys", "setup", b, 4); assert(!shell::loadSetup(st, back) && back.who == shell::WHO_KIDS); }
  st.save("sys", "setup", bad[0], 3); assert(!shell::loadSetup(st, back));
  st.budget = st.writes; assert(!shell::saveSetup(st, s)); st.budget = -1;
  MemStore old; static Shell sh; uint32_t ms = 0;
  sh.begin(old, nullptr, 0); sh.createProfile("Sam", 8, "");
  old.erase("sys", "setup"); sh.begin(old, nullptr, 0); frame(sh, ms, Input{});
  assert(on(sh, "picker") && shell::loadSetup(old, back) && back.who == shell::WHO_KIDS);
  shell::Profiles p; shell::loadAll(old, p); shell::removeProfile(old, p, 0, STORES, 2);
  sh.begin(old, nullptr, 0); frame(sh, ms, Input{}); assert(on(sh, "picker"));   // the last profile gone: the + and gear remain
}
// Just me, with no System (no Wi-Fi step): who, the grown-up's name, done; Start playing opens their launcher.
static void wizardJustMe() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubApp app("One"); App* const apps[1] = {&app};
  sh.begin(st, apps, 1); frame(sh, ms, Input{}); assert(on(sh, "setup_who") && !st.has("sys", "setup"));
  tapAt(sh, ms, whoBox(0)); assert(on(sh, "new_name"));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "setup_who"));   // back: the step before
  tapAt(sh, ms, whoBox(0)); typeName(sh, ms); assert(on(sh, "setup_done"));
  bool hours = false; assert(!shell::loadPlayWindow(st, &hours).enabled && hours);   // nobody chose hours: none
  shell::Setup s; assert(shell::loadSetup(st, s) && s.who == shell::WHO_ME);
  shell::Profiles p; shell::loadAll(st, p);
  assert(p.count() == 1 && p.rec[0].age == shell::AGE_ADULT && !p.rec[0].pin && !strcmp(p.rec[0].name, "B"));
  tapAt(sh, ms, SET_NEXT); assert(on(sh, "launcher"));
  sh.debugCmd("tired"); frame(sh, ms, Input{}); assert(on(sh, "launcher") && sh.openApp("One"));   // a grown-up has no limits
  sh.begin(st, apps, 1); frame(sh, ms, Input{}); assert(on(sh, "picker"));   // never again
}
// Me and my kids, no System: who, name, screen time (1 hour), code later, done; Add a kid is the kids' New, not behind
// any code. Back from screen time passes the name, whose profile is made, and lands on who.
static void wizardFamily() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  sh.begin(st, nullptr, 0); frame(sh, ms, Input{});
  tapAt(sh, ms, whoBox(1)); typeName(sh, ms); assert(on(sh, "setup_time"));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "setup_who"));
  tapAt(sh, ms, whoBox(1)); assert(on(sh, "setup_time"));   // the grown-up is there already
  tapAt(sh, ms, timeBox(1)); assert(on(sh, "setup_code"));
  const shell::Limits l = shell::loadLimits(st);
  bool saved = false; const shell::PlayWindow w = shell::loadPlayWindow(st, &saved);
  assert(l.sessionMinutes == 15 && l.dailyMinutes == 60 && shell::loadLimitsOn(st) && saved && !w.enabled);
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "setup_time"));
  tapAt(sh, ms, timeBox(0)); tapAt(sh, ms, CODE_LATER); assert(on(sh, "setup_done") && shell::loadLimits(st).dailyMinutes == 30);
  tapAt(sh, ms, SET_NEXT); assert(on(sh, "new_name"));
  typeName(sh, ms); assert(on(sh, "new_avatar"));   // the kids' flow: face, age, code
  shell::Profiles p; shell::loadAll(st, p); assert(p.count() == 1);
  shell::Setup s; assert(shell::loadSetup(st, s) && s.who == shell::WHO_FAMILY);
}
// My kids, with a System: who, Wi-Fi (Not now), screen time, a code, done (which says the code opens Settings).
// No limit skips the code. Set up again keeps every profile and goes round once more.
static void wizardKids() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  sh.begin(st, nullptr, 0, &sys); frame(sh, ms, Input{});
  tapAt(sh, ms, whoBox(2)); assert(on(sh, "sys_wifi") && !sys.scans);   // the radio busy: it looks once it is free
  sys.radio = true; frame(sh, ms, Input{}); assert(sys.scans == 1);
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "setup_who"));
  tapAt(sh, ms, whoBox(2)); tapAt(sh, ms, WIFI_LATER); assert(on(sh, "setup_time"));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "sys_wifi"));
  tapAt(sh, ms, WIFI_LATER); tapAt(sh, ms, timeBox(0)); tapAt(sh, ms, CODE_YES); assert(on(sh, "sys_pin_set"));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "setup_code"));
  tapAt(sh, ms, CODE_YES); typeAdminCode(sh, ms, "2468"); typeAdminCode(sh, ms, "1357"); assert(on(sh, "sys_pin_set"));
  typeAdminCode(sh, ms, "2468"); typeAdminCode(sh, ms, "2468");   // straight after the mismatch: no shake there
  assert(on(sh, "setup_done") && storedAdmin(st) == 2469);
  tapAt(sh, ms, SET_NEXT); assert(on(sh, "picker"));
  tapAt(sh, ms, shell::GEAR); assert(on(sh, "sys_pin"));
  tapAt(sh, ms, BACK); assert(on(sh, "picker"));
  tapAt(sh, ms, launcher::picker(0, 1)); assert(on(sh, "sys_pin"));
  typeAdminCode(sh, ms, "2468"); assert(on(sh, "new_name"));
  sh.createProfile("Kai", 7, "");
  shell::Profiles p; shell::loadAll(st, p); assert(p.count() == 1);
  // Set up again (Device 2/3): every profile and the code stay; this time No limit, so no code step.
  sh.begin(st, nullptr, 0, &sys); holdTitle(sh, ms, 5000); typeAdminCode(sh, ms, "2468");
  tapAt(sh, ms, ADMIN_OPEN); tapAt(sh, ms, DEV_NEXT); tapAt(sh, ms, {30, 102, 100, 19}); assert(on(sh, "sys_setup_again"));
  tapAt(sh, ms, LIMIT_RESET); assert(on(sh, "sys_admin"));   // Cancel
  tapAt(sh, ms, {30, 102, 100, 19}); tapAt(sh, ms, CODE_REMOVE); assert(on(sh, "setup_who"));
  tapAt(sh, ms, whoBox(1)); tapAt(sh, ms, WIFI_LATER); assert(on(sh, "new_name"));   // no grown-up yet: their name
  typeName(sh, ms); tapAt(sh, ms, timeBox(2)); assert(on(sh, "setup_done") && !shell::loadLimitsOn(st));
  shell::loadAll(st, p); assert(p.count() == 2 && storedAdmin(st) == 2469);
  tapAt(sh, ms, SET_NEXT); assert(on(sh, "picker"));   // the kids are here: they pick themselves
}
// Screen time holds kids (and age 0, never asked), a teen only with Teens too, never a grown-up.
static void limitsByAge() {
  for (int teens = 0; teens < 2; teens++)
    for (const uint8_t age : {(uint8_t)5, (uint8_t)10, shell::AGE_TEEN, shell::AGE_ADULT}) {
      MemStore st; static Shell sh; uint32_t ms = 0; StubApp app("One"); App* const apps[1] = {&app};
      shell::Setup s; s.teens = (uint8_t)teens; assert(shell::saveSetup(st, s));
      bootWithoutHours(sh, st, apps, 1); sh.createProfile("Sam", age, "");
      assert(on(sh, "launcher") && shell::limitedAge(0, teens));   // age 0 (never asked) asks first, and counts as a kid
      sh.debugCmd("tired"); frame(sh, ms, Input{});
      assert(on(sh, "rest") == shell::limitedAge(age, teens));
      assert(shell::limitedAge(age, teens) == (age <= shell::KID_MAX_AGE || (teens && age == shell::AGE_TEEN)));
    }
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";   // the switch on Screen time
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Sam", 8, ""); bootWithoutHours(sh, st, nullptr, 0, &sys);
  holdTitle(sh, ms, 5000); tapAt(sh, ms, SCREEN_TIME); tapAt(sh, ms, {82, 38, 58, 18});
  shell::Setup s; assert(shell::loadSetup(st, s) && s.teens == 1);
  st.budget = st.writes; tapAt(sh, ms, {82, 38, 58, 18}); st.budget = -1; assert(shell::loadSetup(st, s) && s.teens == 1);
  tapAt(sh, ms, {82, 38, 58, 18}); assert(shell::loadSetup(st, s) && !s.teens);
}
// The picker's gear: no kid on the board, a tap opens Settings; a grown-up code, a tap asks it; kids and no code, a
// tap shows the grown-up hint, and a 5 s hold opens Settings. No System, no gear.
static void pickerGear() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  bootWithoutHours(sh, st, nullptr, 0, &sys); sh.createProfile("Dad", shell::AGE_ADULT, ""); bootWithoutHours(sh, st, nullptr, 0, &sys);
  frame(sh, ms, Input{}); tapAt(sh, ms, shell::GEAR); assert(on(sh, "sys_info"));
  sh.createProfile("Kai", 7, ""); bootWithoutHours(sh, st, nullptr, 0, &sys); frame(sh, ms, Input{});
  tapAt(sh, ms, shell::GEAR); assert(on(sh, "picker"));
  Input hold{}; hold.pressed = hold.down = true; hold.x = hold.downX = 80; hold.y = hold.downY = 145; hold.heldMs = 4000;
  frame(sh, ms, hold); assert(on(sh, "picker"));
  hold.pressed = false; hold.heldMs = 5000; frame(sh, ms, hold); assert(on(sh, "sys_info"));
  const uint16_t admin = 1235; st.save("sys", "admin", &admin, sizeof admin);
  bootWithoutHours(sh, st, nullptr, 0, &sys); frame(sh, ms, Input{}); tapAt(sh, ms, shell::GEAR); assert(on(sh, "sys_pin"));
  typeAdminCode(sh, ms, "1234"); assert(on(sh, "sys_info"));
  bootWithoutHours(sh, st, nullptr, 0); frame(sh, ms, Input{}); tapAt(sh, ms, shell::GEAR); assert(on(sh, "picker"));
}
// A grown-up's profile is behind the grown-up code where kids play: a kid out of time cannot open it instead. With no
// code set the grown-up chose no lock, and it opens as before.
static void adultBehindCode() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubApp app("One"); App* const apps[1] = {&app};
  bootWithoutHours(sh, st, apps, 1); sh.createProfile("Dad", shell::AGE_ADULT, ""); sh.createProfile("Kai", 7, "");
  sh.debugCmd("tired"); frame(sh, ms, Input{}); assert(on(sh, "rest"));
  const ui::Box dad = launcher::picker(0, 3);   // Dad, Kai, New
  bootWithoutHours(sh, st, apps, 1); frame(sh, ms, Input{}); tapAt(sh, ms, dad); assert(on(sh, "launcher"));
  const uint16_t admin = 1235; st.save("sys", "admin", &admin, sizeof admin);
  bootWithoutHours(sh, st, apps, 1); frame(sh, ms, Input{}); tapAt(sh, ms, dad); assert(on(sh, "sys_pin"));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "picker"));
  tapAt(sh, ms, dad); typeAdminCode(sh, ms, "1111"); assert(on(sh, "sys_pin"));
  frame(sh, ms, Input{}); frame(sh, ms, Input{});   // the wrong code's shake holds the keys a moment
  typeAdminCode(sh, ms, "1234"); assert(on(sh, "launcher"));
  sh.debugCmd("tired"); frame(sh, ms, Input{}); assert(on(sh, "launcher"));   // the grown-up's: no limits
}
// Teen and Adult are offered only where no kid got alone: no kid on the board, behind the grown-up code, or the
// wizard. The age asked once of an old profile (age 0) is always 5 to 10.
static void agesOffered() {
  const ui::Box teen = {35, 119, 44, 22}, ten = {101, 88, 40, 26};
  auto toAge = [](Shell& sh, uint32_t& ms, const ui::Box& add) { tapAt(sh, ms, add); typeName(sh, ms); tapAt(sh, ms, launcher::SAVE); };
  MemStore st; static Shell sh; uint32_t ms = 0;
  bootWithoutHours(sh, st, nullptr, 0); sh.createProfile("Dad", shell::AGE_ADULT, ""); bootWithoutHours(sh, st, nullptr, 0);
  frame(sh, ms, Input{}); toAge(sh, ms, launcher::picker(1, 2)); assert(on(sh, "age"));
  tapAt(sh, ms, teen); assert(on(sh, "pin_set"));   // no kid here yet
  sh.createProfile("Kai", 7, ""); bootWithoutHours(sh, st, nullptr, 0); frame(sh, ms, Input{});
  toAge(sh, ms, launcher::picker(2, 3)); tapAt(sh, ms, teen); assert(on(sh, "age"));   // a kid could have walked in: 5 to 10
  const uint16_t admin = 1235; st.save("sys", "admin", &admin, sizeof admin);
  bootWithoutHours(sh, st, nullptr, 0); frame(sh, ms, Input{});
  tapAt(sh, ms, launcher::picker(2, 3)); typeAdminCode(sh, ms, "1234"); assert(on(sh, "new_name"));
  typeName(sh, ms); tapAt(sh, ms, launcher::SAVE); tapAt(sh, ms, teen); assert(on(sh, "pin_set"));
  MemStore old; static Shell sh2;   // an old profile asked its age once
  bootWithoutHours(sh2, old, nullptr, 0); sh2.createProfile("Old", 8, "");
  shell::Profiles p; shell::loadAll(old, p); p.rec[0].age = 0; assert(shell::saveRecord(old, p, 0));
  bootWithoutHours(sh2, old, nullptr, 0); frame(sh2, ms, Input{}); tapAt(sh2, ms, FIRST_PLAYER); assert(on(sh2, "age"));
  tapAt(sh2, ms, teen); assert(on(sh2, "age"));
  tapAt(sh2, ms, ten); shell::loadAll(old, p); assert(p.rec[0].age == 10);
}
// The answers: a newer record is never written over at boot, a boot write that fails never opens the wizard, a write
// that fails on the last screen says so and stays, and Set up again's back leaves them as they were.
static void setupKept() {
  MemStore st; static Shell sh; uint32_t ms = 0; StubSys sys; sys.version = "dev";
  sh.begin(st, nullptr, 0); sh.createProfile("Kai", 7, "");
  const uint8_t newer[6] = {2, 0, 1, 0, 9, 9}; st.save("sys", "setup", newer, sizeof newer);
  sh.begin(st, nullptr, 0); uint8_t back[6] = {}; assert(st.load("sys", "setup", back, sizeof back) == 6 && !memcmp(back, newer, 6));
  sh.begin(st, nullptr, 0, &sys); holdTitle(sh, ms, 5000); tapAt(sh, ms, SCREEN_TIME); tapAt(sh, ms, {82, 38, 58, 18});
  assert(on(sh, "sys_time") && st.load("sys", "setup", back, sizeof back) == 6 && !memcmp(back, newer, 6));   // Teens too leaves it too
  uint8_t longer[300] = {3}; st.save("sys", "setup", longer, sizeof longer); sh.begin(st, nullptr, 0);
  assert(st.load("sys", "setup", longer, sizeof longer) == sizeof longer);
  const uint8_t corrupt[4] = {1, 9, 0, 0}; st.save("sys", "setup", corrupt, 4); sh.begin(st, nullptr, 0);
  shell::Setup mine; assert(shell::loadSetup(st, mine) && mine.who == shell::WHO_KIDS);   // ours, broken: written again
  st.erase("sys", "setup"); st.budget = st.writes; sh.begin(st, nullptr, 0); st.budget = -1;
  shell::Profiles p; shell::loadAll(st, p); shell::removeProfile(st, p, 0, STORES, 2);
  sh.begin(st, nullptr, 0); assert(!st.has("sys", "setup"));
  MemStore fresh; sh.begin(fresh, nullptr, 0); frame(sh, ms, Input{});
  tapAt(sh, ms, whoBox(2)); fresh.refuse = "sys/setup"; tapAt(sh, ms, timeBox(2));
  assert(on(sh, "setup_done") && !fresh.has("sys", "setup"));
  tapAt(sh, ms, SET_NEXT); assert(on(sh, "setup_done") && !fresh.has("sys", "setup"));
  fresh.refuse = nullptr; tapAt(sh, ms, SET_NEXT); assert(on(sh, "picker") && fresh.has("sys", "setup"));
  sh.createProfile("Kai", 7, ""); sh.begin(fresh, nullptr, 0, &sys); holdTitle(sh, ms, 5000);
  tapAt(sh, ms, ADMIN_OPEN); tapAt(sh, ms, DEV_NEXT); tapAt(sh, ms, {30, 102, 100, 19}); tapAt(sh, ms, CODE_REMOVE);
  assert(on(sh, "setup_who"));
  tapAt(sh, ms, whoBox(1)); tapAt(sh, ms, WIFI_LATER); assert(on(sh, "new_name"));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "sys_wifi"));
  tapAt(sh, ms, ADMIN_HOME); tapAt(sh, ms, whoBox(2)); tapAt(sh, ms, WIFI_LATER); tapAt(sh, ms, timeBox(0));
  assert(on(sh, "setup_code") && shell::loadLimitsOn(fresh));   // 30 minutes, stored at once
  tapAt(sh, ms, ADMIN_HOME); tapAt(sh, ms, ADMIN_HOME); tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "setup_who"));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "sys_admin"));   // back out: No limit again, as it was
  shell::Setup s; assert(shell::loadSetup(fresh, s) && s.who == shell::WHO_KIDS && !shell::loadLimitsOn(fresh));
}
// Just me, then a kid from the picker's New: the wizard asks screen time and the code now that kids play, with no back
// at its first step (the kid is made), and the board becomes Me and my kids.
// The picker's New (at row) to a kid of 6: name, the first portrait, age 6; the code screen next.
static void newKid(Shell& sh, uint32_t& ms, ui::Box row) {
  tapAt(sh, ms, row); typeName(sh, ms); tapAt(sh, ms, launcher::SAVE); tapAt(sh, ms, {59, 56, 40, 26});
}
static void justMeFirstKid() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  sh.begin(st, nullptr, 0); frame(sh, ms, Input{});
  tapAt(sh, ms, whoBox(0)); typeName(sh, ms); tapAt(sh, ms, SET_NEXT); assert(on(sh, "launcher"));
  sh.begin(st, nullptr, 0); frame(sh, ms, Input{}); assert(on(sh, "picker"));
  newKid(sh, ms, launcher::picker(1, 2));
  tapAt(sh, ms, {60, 134, 40, 22}); assert(on(sh, "setup_time"));   // 6, no code of their own
  tapAt(sh, ms, timeBox(1)); assert(on(sh, "setup_code"));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "setup_time"));
  tapAt(sh, ms, timeBox(0)); tapAt(sh, ms, CODE_LATER); assert(on(sh, "setup_done"));
  tapAt(sh, ms, SET_NEXT); assert(on(sh, "picker"));
  shell::Setup s; assert(shell::loadSetup(st, s) && s.who == shell::WHO_FAMILY);
  assert(shell::loadLimitsOn(st) && shell::loadLimits(st).dailyMinutes == 30);
  shell::Profiles p; shell::loadAll(st, p); assert(p.count() == 2);
  newKid(sh, ms, launcher::picker(2, 3));
  tapAt(sh, ms, {60, 134, 40, 22}); assert(on(sh, "launcher"));   // the second kid: asked once already
}
// Back on a first kid's screen time: the picker, the kid kept, the board still Just me and its limits untouched.
static void justMeKidBack() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  sh.begin(st, nullptr, 0); frame(sh, ms, Input{});
  tapAt(sh, ms, whoBox(0)); typeName(sh, ms); tapAt(sh, ms, SET_NEXT);
  sh.begin(st, nullptr, 0); frame(sh, ms, Input{});
  newKid(sh, ms, launcher::picker(1, 2));
  tapAt(sh, ms, {60, 134, 40, 22}); assert(on(sh, "setup_time"));
  tapAt(sh, ms, ADMIN_HOME); assert(on(sh, "picker"));
  shell::Setup s; assert(shell::loadSetup(st, s) && s.who == shell::WHO_ME);
  shell::Profiles p; shell::loadAll(st, p); assert(p.count() == 2);
}
// Switched off after the grown-up's name: the board is what was answered, not one from before the wizard.
static void wizardCutShort() {
  MemStore st; static Shell sh; uint32_t ms = 0;
  sh.begin(st, nullptr, 0); frame(sh, ms, Input{});
  tapAt(sh, ms, whoBox(1)); typeName(sh, ms); assert(on(sh, "setup_time"));
  sh.begin(st, nullptr, 0); frame(sh, ms, Input{}); assert(on(sh, "picker"));
  shell::Setup s; assert(shell::loadSetup(st, s) && s.who == shell::WHO_FAMILY);
}
static void firstRun() {
  setupBlob(); wizardJustMe(); wizardFamily(); wizardKids(); limitsByAge(); pickerGear();
  adultBehindCode(); agesOffered(); setupKept(); justMeFirstKid(); justMeKidBack(); wizardCutShort();
}
static void playHistory() {
  MemStore st; shell::Profiles p; shell::loadAll(st, p);
  const int id = shell::create(st, p, draft("Kai", 8, 0), STORES, 2);
  auto& log = p.log[id];
  auto& r = p.rec[id];
  // A board from before the log has only one day's usage to bring forward.
  shell::playUnrestricted(r, NOW, 4, false);
  assert(shell::saveRecord(st, p, id)); shell::loadAll(st, p);
  assert(log.today(NOW) == 4 && log.week(NOW) == 4 && log.total() == 4);
  assert(shell::resetLimits(st, p)); shell::loadAll(st, p);
  assert(!r.dayPlaySec && log.today(NOW) == 4);
  const shell::Limits limits{};
  for (int i = 1; i <= 7; i++) {
    const uint32_t t = NOW + i * shell::DAY_SEC;
    p.play(id, t, 1, true, nullptr);
    assert(!p.play(id, t, 60, false, &limits));   // same five-second cap as screen time
  }
  const uint32_t end = NOW + 7 * shell::DAY_SEC;
  assert(log.today(end) == 5 && log.week(end) == 35 && log.total() == 39);
  assert(log.week(end - shell::DAY_SEC) == 30 && !log.week(end + 7 * shell::DAY_SEC));
  p.play(id, end - shell::DAY_SEC, 2, false, nullptr);
  assert(shell::saveRecord(st, p, id)); shell::loadAll(st, p);
  assert(log.today(end - shell::DAY_SEC) == 7 && log.week(end) == 37 && log.total() == 41);
  const int writes = st.writes;
  assert(shell::saveRecord(st, p, id) && st.writes == writes + 1);   // no extra write for a clean log
  shell::removeProfile(st, p, id, STORES, 2);
  assert(shell::create(st, p, draft("Sam", 7, 0), STORES, 2) == id && !log.total());
  shell::loadAll(st, p); assert(!log.total());
}
static void playHistoryCuts() {
  MemStore st; shell::Profiles p; shell::loadAll(st, p);
  assert(shell::create(st, p, draft("Kai", 8, 0), STORES, 2) == 0);
  auto& log = p.log[0];
  auto& r = p.rec[0];
  // An older board knows only yesterday's play. Today's first star replaces that record.
  r.playDay = os::dayOf(NOW) - 1; r.dayPlaySec = 1800;
  assert(shell::saveRecord(st, p, 0)); shell::loadAll(st, p);
  const int before = st.writes;
  for (int i = 0; i < 4; i++) {
    p.play(0, NOW + i, 1, false, nullptr);
    assert(shell::saveRecord(st, p, 0, false));
  }
  assert(st.writes == before + 4);   // no extra writes per star
  shell::loadAll(st, p);
  assert(log.today(NOW) == 4 && log.week(NOW) == 1804 && log.total() == 1804);
  const int recovered = st.writes;
  shell::loadAll(st, p);
  assert(st.writes == recovered && log.total() == 1804);   // no second repair
  // Cut either during the reset itself or between the next checkpoint's two writes.
  for (int i = 0; i < 2; i++) {
    if (i) st.budget = st.writes + 1;
    assert(shell::resetLimits(st, p));
    st.budget = -1; shell::loadAll(st, p);
    assert(!r.dayPlaySec);
    p.play(0, NOW + 8, 4, false, nullptr);
    st.budget = st.writes + 1;
    assert(shell::saveRecord(st, p, 0));
    st.budget = -1; shell::loadAll(st, p);
    assert(log.today(NOW) == 8u + 4u * i && log.total() == 1808u + 4u * i);
  }
}
static void playHistoryV1() {
  MemStore st; shell::Profiles p; shell::loadAll(st, p);
  assert(shell::create(st, p, draft("Kai", 8, 0), STORES, 2) == 0);
  const uint32_t day = os::dayOf(NOW);
  p.rec[0].playDay = day; p.rec[0].dayPlaySec = 4;
  assert(shell::saveRecord(st, p, 0));
  uint32_t v1[18] = {};   // old head, total, days, play times and crc
  v1[2] = 302; v1[3 + day % 7] = day; v1[10 + day % 7] = 2;
  os::save::seal(v1, sizeof v1, 0x504C4F47, 1);
  assert(st.save(shell::LOG_NS, "p0", v1, sizeof v1));
  shell::loadAll(st, p);
  assert(p.log[0].total() == 304 && p.log[0].today(NOW) == 4);
  assert(st.find(shell::LOG_NS, "p0")->len == sizeof(shell::PlayLogSave));
}
static void playHistoryFailures() {
  MemStore st; shell::Profiles p; shell::loadAll(st, p);
  assert(shell::create(st, p, draft("Kai", 8, 0), STORES, 2) == 0);
  auto& log = p.log[0];
  p.play(0, NOW, 3, false, nullptr);
  st.refuse = "playlog/p0"; assert(shell::saveRecord(st, p, 0) && st.refused == 1);
  st.refuse = nullptr; assert(shell::saveRecord(st, p, 0));
  auto* blob = st.find(shell::LOG_NS, "p0"); assert(blob);
  st.unreadable = "playlog/p0"; st.failLoads = 2;
  shell::loadAll(st, p); p.play(0, NOW, 2, false, nullptr);
  const int before = st.writes;
  assert(shell::saveRecord(st, p, 0) && st.writes == before + 1);   // never overwrite an unreadable log
  shell::loadAll(st, p); assert(log.total() == 5);   // recover the missing seconds from today's budget
  blob->data[0] ^= 1;
  shell::loadAll(st, p); assert(log.total() == p.rec[0].dayPlaySec);
  os::save::Head old{};
  assert(os::save::sealed(blob->data, blob->len, &old));
  os::save::seal(blob->data, blob->len, old.magic, old.version + 1);
  shell::loadAll(st, p); p.play(0, NOW, 1, false, nullptr);
  assert(shell::saveRecord(st, p, 0));
  assert(os::save::sealed(blob->data, blob->len, &old) && old.version == 3);
  st.erase(shell::NS, "p0"); shell::loadAll(st, p);   // stale history in an otherwise free slot
  st.budget = st.writes;
  assert(shell::create(st, p, draft("Sam", 7, 0), STORES, 2) < 0);
  st.budget = -1;
  assert(shell::create(st, p, draft("Sam", 7, 0), STORES, 2) == 0 && !st.has(shell::LOG_NS, "p0"));
}
int main() {
  gfx565::target(nativePixels); telemetryEvents(); quickTapAfterName(); tapsOnAPageThatCame();
  systemDefaults();
  failingSavesToldToGrownUp(); deadStoreRuns(); shutStoreNotice(); starsWaitForTheSave(); sideStore();
  scheduleClosesGame(); warmupAfterResult(); warmupGivesTheTap(); warmupMovesOnByItself(); warmupStaysOwed(); warmupOwedAcrossExits();
  familyAllowanceFlow();
  zoneSelectionFlow();
  windowSettingsFlow(); firstDayPlays(); breakInAGame(); clockBackRefills(); clockForwardKeepsSession();
  combinedRestPrompts();
  playWindowRules();
  temporaryAllowance();
  limitSettingsFlow(); limitsSwitch();
  monotonicPlayDuration();
  configurableLimits();
  captainLog(); harborFrames(); editPlayerPage(); editPlayerNoCode();
  resetLimitsRetry();
  adminAccess();
  codesAndPresses();
  adminChangesAndReset();
  resetAllLimits();
  versions();
  systemMenuWayIn();
  newsLinesOrder(); newsWindow(); kidNewsRecord(); newsFlow();
  scanList();
  textEntry();
  records(); playHistory(); playHistoryCuts(); playHistoryV1(); playHistoryFailures();
  pinCodes();
  createAndLimit();
  removal();
  createClearsStale();
  migrateGap();
  migrateCrash();
  deleteAllStaysDeleted();
  corruptNoRemigrate(); unreadableKept();
  migrateV1();
  migrateLegacyKey();
  biscuitToNamedProfile();
  biscuitNewProfile();
  biscuitNewestToFirstProfile(); biscuitPlayedSinceKept();
  biscuitLongName();
  biscuitCorruptIgnored();
  biscuitCrash();
  migrateFailedWrites(); biscuitWaitsForItsProfile();
  remigrateKeepsProfiles();
  restBudget();
  recordV1();
  starBalance();
  checkpointBeforeHide(); newerSaveKept();
  dailyCap();
  idleNotCounted();
  tiltIsActivity(); activitySpikes();
  capClockBack();
  capAfterClockGuess();
  launcherLayout();
  launcherGames(); demoMode(); demoPicks(); demoTail(); demoPosterStrip(); raceTogether(); firstRun();
  brightness();
  backlightSteps();
  printf("test_shell: all checks passed (sizeof Record = %zu)\n", sizeof(shell::Record));
  return 0;
}
