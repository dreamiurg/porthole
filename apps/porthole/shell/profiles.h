// Profiles: one small record per kid, persisted as porthole/p<id>, plus the per-profile rest budget.
// Pure logic over a Store; no rendering, no platform calls. host/test_shell.cpp exercises it directly.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include "app.h"
#include "day.h"
#include "save.h"
#include "skills.h"

namespace shell {
constexpr const char* NS = "porthole";   // never rename: it orphans every profile on a device
constexpr const char* MIGRATED = "m";    // porthole/m: present once the Pets Club houses became profiles
constexpr const char* MIGRATED_BISCUIT = "mb";   // porthole/mb: present once Biscuit's old save found its profile
// Session defaults: play 15 min, then rest 10. Parent-configured session limits apply even with one player.
// Accepted: a rest that begins mid-minigame closes the game there (its save is flushed, the round is lost).
constexpr uint32_t SESSION_SEC = 15 * 60, REST_SEC = 10 * 60;
// The daily cap: 30 min per profile per local day, across every game, even alone on the device. The clock is local
// wall-clock seconds, so a day is os::dayOf(now) and it ends at local midnight; a clock that jumps: os/api/day.h.
constexpr uint32_t DAY_SEC = os::DAY_SEC, DAILY_SEC = 30 * 60;
// Device-wide parent settings in "sys"/"limits". Minutes, 1..1440; absent/invalid blobs use the shipped defaults.
// Independent of profile/game records: changing a limit never resets usage or moves a save. The session never exceeds
// the daily total: saveLimits refuses it, and loadLimits brings an older saved session down to the daily total.
struct Limits { uint16_t sessionMinutes = SESSION_SEC / 60, dailyMinutes = DAILY_SEC / 60; };
static_assert(sizeof(Limits) == 4, "sys/limits is two uint16 minute counts");
// No touch and no move of the board (ActivityTracker, os/api/input.h) for this long is not play (counts toward neither
// budget). Matches the backlight's first dimming step.
constexpr uint32_t IDLE_MS = 60000;
constexpr size_t BLOB_MAX = 2048;        // bounded per-profile buffer, including Kingdom's campaign snapshot

// Storage both platforms implement: firmware -> board NVS, host -> files, tests -> memory.
class Store {
 public:
  virtual size_t load(const char* ns, const char* key, void* buf, size_t max) = 0;   // 0 = missing or bigger than max
  virtual bool save(const char* ns, const char* key, const void* data, size_t len) = 0;   // false = it did not land
  virtual void erase(const char* ns, const char* key) = 0;
  // The last load could not read (not missing): its 0 says nothing. A store that passes loads on passes this on too.
  virtual bool failed() const { return false; }
  // The whole store did not open at boot and is left as it is (board::nvsInit): the shell shows only its notice.
  virtual bool shut() const { return false; }

 protected:
  ~Store() = default;
};
Limits loadLimits(Store& st);
bool saveLimits(Store& st, const Limits& limits);   // validates and verifies persistence; caller updates RAM only on success
// The master switch, "sys"/"stime": one byte, 0 = screen time off (no session, daily or play-window limit); missing = on.
// Its own key, so "sys"/"limits" keeps its four bytes; the limits and the window stay saved for when it is back on.
bool loadLimitsOn(Store& st);
bool saveLimitsOn(Store& st, bool on);   // read back: false if it did not land

// Ages: the age screen's 5..10, then Teen and Adult. Screen time holds a profile up to KID_MAX_AGE (0, a migrated kid
// never asked, too), a teen only when the grown-up's Teens too switch is on, never a grown-up.
constexpr uint8_t KID_MAX_AGE = 10, AGE_TEEN = 13, AGE_ADULT = 18;
inline bool limitedAge(uint8_t age, bool teens) { return age <= KID_MAX_AGE || (teens && age < AGE_ADULT); }
// The first-run wizard's answers, "sys"/"setup" (shell/setup.cpp). Missing on a board that has profiles: a board from
// before the wizard, which never sees it and plays on as "My kids".
enum Who : uint8_t { WHO_ME, WHO_FAMILY, WHO_KIDS, WHO_COUNT };
struct Setup { uint8_t version = 1, who = WHO_KIDS, teens = 0, reserved = 0; };
static_assert(sizeof(Setup) == 4, "sys/setup is a versioned four-byte blob");
bool newerSetup(Store& st);   // a record from a newer build is stored: never written over
bool loadSetup(Store& st, Setup& out);         // false (out the default) when missing or not a valid version 1
bool saveSetup(Store& st, const Setup& s);     // read back: false if it did not land

// Separate, versioned device schedule. Local play is allowed [startMinute, endMinute); an overnight
// interval is valid. Equal endpoints are rejected instead of hiding an ambiguous all-day/no-play setting.
struct PlayWindow {
  uint16_t version = 1, startMinute = 14 * 60, endMinute = 19 * 60 + 30;
  uint8_t enabled = 1, reserved = 0;
};
static_assert(sizeof(PlayWindow) == 8, "sys/window is a versioned independent blob");
PlayWindow loadPlayWindow(Store& st, bool* saved = nullptr);   // *saved: a valid window is stored (a grown-up's hours)
bool savePlayWindow(Store& st, const PlayWindow& window);
bool windowAllows(const PlayWindow& window, uint32_t now);
uint32_t windowWait(const PlayWindow& window, uint32_t now);
// A deliberate adult exception, in RAM only. Unsigned elapsed time handles millis() rollover; reboot clears it.
struct Allowance {
  uint32_t startedMs = 0; bool enabled = false;
  void start(uint32_t ms) { startedMs = ms; enabled = true; }
  void stop() { enabled = false; }
  void tick(uint32_t ms) { if (enabled && ms - startedMs >= 1800000u) stop(); }
  bool active(uint32_t ms) const { return enabled && ms - startedMs < 30u * 60u * 1000u; }
  uint32_t minutesLeft(uint32_t ms) const { return active(ms) ? (1800000u - (ms - startedMs) + 59999u) / 60000u : 0; }
};

// Persisted as a raw blob, append-only like Pets Club's Save: new fields go right before crc, bump the version,
// and teach loadRecord the older size. Never reorder or resize a field.
constexpr uint32_t REC_MAGIC = 0x50525450;   // "PTRP"
constexpr uint16_t REC_VERSION = 6;
constexpr size_t REC_V1_SIZE = 44;           // v1: no daily cap fields; loads with them zeroed
constexpr size_t REC_V2_SIZE = 52;           // v2: no stars; loads with none
constexpr size_t REC_V3_SIZE = 56;           // v3: no skills book; loads with every skill new (games seed them)
constexpr size_t REC_V4_SIZE = 96;           // v4: no Kid news seen; loads as a kid from before it (all of it is news)
constexpr size_t REC_V5_SIZE = 104;          // v5: 16 cleared dots; loads with them, the 48 entries after not cleared
struct Record {
  uint32_t magic;
  uint16_t version, size;
  char name[12];
  uint8_t avatar, age, muted, reserved0;   // age 0 = not asked yet (profiles migrated from v1 Pets Club saves)
  uint16_t pin, madeDay;                   // 4-digit code + 1 (pinCode), 0 = none; the local day it was made, 0 = before
                                           // 2026-12 (this was a spare that was always 0, so no version bump)
  uint32_t restUntil, playSec, lastPlayed; // rest budget; lastPlayed also restores the clock when the RTC is lost
  uint32_t dayPlaySec, playDay;            // v2: play counted on local day playDay (now / DAY_SEC)
  uint32_t stars;                          // v3: the kid's star balance, earned and spent in any game (os/api/stars.h)
  skills::Book book;                       // v4: the kid's skill ratings and today's star counters (os/api/skills.h)
  // v5: the Kid news this kid has seen (shell/news.h), in news.toml entry numbers: the newest the "New for" screen
  // showed, and the red dots cleared, a bit each for entries newsFrom.. newsFrom + 15 (tiles opened, spots tapped);
  // an entry before newsFrom is done. In the record, not a key of its own: these 20 bytes cost no NVS entry.
  uint16_t newsSeen, newsFrom, newsTiles, newsSpots;
  uint16_t newsHi[2][3];                   // v6: the same bits, tiles then spots, for newsFrom + 16.. newsFrom + 63
  uint32_t crc;
};
static_assert(sizeof(Record) == 116, "Record is persisted: append before crc, never resize");
static_assert(offsetof(Record, dayPlaySec) == REC_V1_SIZE - sizeof(uint32_t), "v2 fields start where v1's crc was");
static_assert(offsetof(Record, book) == REC_V3_SIZE - sizeof(uint32_t), "v3 ends where the book starts");
static_assert(offsetof(Record, newsSeen) == REC_V4_SIZE - sizeof(uint32_t), "v4 ends where Kid news starts");
static_assert(offsetof(Record, newsHi) == REC_V5_SIZE - sizeof(uint32_t), "v5 ends where the high bits start");
static_assert(offsetof(Record, stars) == REC_V2_SIZE - sizeof(uint32_t), "v3's stars start where v2's crc was");

// Local play history is independent of the grown-up's resettable screen-time budgets.
constexpr const char* LOG_NS = "playlog";   // nvs2/p<id>
constexpr size_t LOG_V1_SIZE = 72;
struct PlayLogSave {
  os::save::Head head;
  uint32_t seconds, day[7], played[7];
  uint32_t budgetDay, budgetSeconds;   // v2: Record's daily budget at this checkpoint, including resets
  uint32_t crc;
};
static_assert(offsetof(PlayLogSave, budgetDay) == LOG_V1_SIZE - sizeof(uint32_t), "v2 starts where v1's crc was");
static_assert(sizeof(PlayLogSave) == 80, "playlog/p<id> is append-only");
struct PlayLog {
  PlayLogSave data;
  bool dirty, blocked;
  void add(uint32_t day, uint32_t seconds);
  uint32_t today(uint32_t now) const;
  uint32_t week(uint32_t now) const;
  uint32_t total() const { return data.seconds; }
};
struct Profiles {   // indexed by stable id (a migrated house keeps its slot number); a deleted id is reused
  Record rec[MAX_PROFILES];
  PlayLog log[MAX_PROFILES];
  bool used[MAX_PROFILES];
  bool blocked[MAX_PROFILES];   // a record is there but will not load: not shown, and never handed to a new profile
  int count() const;
  int firstFree() const;  // the id a new profile gets, -1 when none is left
  int nth(int i) const;   // id of the i-th used profile, -1 past the end
  bool play(int id, uint32_t now, uint32_t dt, bool idle, const Limits* limits);   // nullptr: unrestricted
};

const char* key(char prefix, int id);   // "p0", "s3" (static buffer)
// Store::load, tried once more when it could not read; st.failed() after it: it still could not (0 is not "missing").
size_t loadRetry(Store& st, const char* ns, const char* key, void* buf, size_t max);
void seal(Record& r);
bool loadRecord(const void* data, size_t n, Record& out);
// The stored form of a typed code ("0000".."9999"): value + 1, so 0000 is a real code; nullptr or "" = none.
inline uint16_t pinCode(const char* digits) { return digits && *digits ? (uint16_t)(atoi(digits) + 1) : 0; }
// The kids' pad has keys 1 to 9, and Pets Club's own pad had a 0: a kid's stored code with a 0 in it cannot be typed,
// so it is no code (the profile opens; a grown-up could only have cleared it in Admin anyway).
inline uint16_t kidPin(uint16_t pin) {
  for (int v = pin - 1, i = 0; i < 4; i++, v /= 10) if (v % 10 <= 0) return 0;
  return pin;
}
// porthole/p0..p3; migrates Pets Club houses until porthole/m exists, then Biscuit's old save until porthole/mb does.
void loadAll(Store& st, Profiles& p);
bool saveRecord(Store& st, Profiles& p, int id, bool flushLog = true);   // false = the record write failed
// p.rec[id] becomes want, written and read back; false when it did not land: the old record stays, in RAM and on flash.
bool saveChecked(Store& st, Profiles& p, int id, const Record& want);
// Name/avatar/age/pin from draft after clearing old saves. Returns -1 when full or an old log could not be cleared.
int  create(Store& st, Profiles& p, const Record& draft, const char* const* stores, int nStores);
// Every app's s<id> and f<id> first, the record last: power loss in between leaves a profile without saves, never
// saves waiting for whoever takes the id next.
void removeProfile(Store& st, Profiles& p, int id, const char* const* stores, int nStores);
Profile toProfile(const Profiles& p, int id);
void migrate(Store& st, Profiles& p);   // migrate.cpp: Pets Club houses -> profiles; safe to re-run after power loss
// migrate.cpp: Biscuit's pre-Porthole save -> biscuit/s<id>, once (porthole/mb); safe to re-run after power loss.
void migrateBiscuit(Store& st, Profiles& p);

// The launcher's games. Every game has a stable id, 1..32 (APP_IDS in games/apps.h): a bit in a mask is bit id - 1.
// A grown-up's games switched off are "sys"/"games"; missing is all on. An id this image does not know (a game that
// left the firmware) is skipped, never an error. porthole/f<profile id> held a kid's favorites until they were
// removed (the parent's ruling of 2026-11-16): nothing reads it now, a profile's create and delete still erase it.
constexpr int MAX_GAME_ID = 32;
constexpr uint32_t gameBit(uint8_t id) { return id >= 1 && id <= MAX_GAME_ID ? 1u << (id - 1) : 0; }
constexpr bool validIds(const uint8_t* ids, int n) {   // unique, 1..MAX_GAME_ID: apps.h asserts it at compile time
  uint32_t seen = 0;
  for (int k = 0; k < n; k++) {
    if (!gameBit(ids[k]) || (seen & gameBit(ids[k]))) return false;
    seen |= gameBit(ids[k]);
  }
  return true;
}
struct GamesOff { uint16_t version, size; uint32_t off, crc; };    // "sys"/"games"
static_assert(sizeof(GamesOff) == 12, "sys/games is persisted: append before crc, never resize");
uint32_t loadGamesOff(Store& st);                                    // 0 (all on) when missing or invalid
bool saveGamesOff(Store& st, uint32_t off);                          // false unless it reads back
inline bool allOff(const uint8_t* ids, int n, uint32_t off) {   // every game in the image switched off
  for (int k = 0; k < n; k++) if (!(off & gameBit(ids[k]))) return false;
  return true;
}
// The image's games a kid sees (indexes into the app table, launcher order): never none, so a mask that switches
// off every game in the image (they all left but the switched-off ones) counts as all on.
int enabledGames(const uint8_t* ids, int n, uint32_t off, int* out);

// A board's first day plays at any hour (a fix of 2026-12-09: a board set up after 7:30 PM sent its first kid to "Come
// back at 2 PM"): the play window waits while every profile on it was made today. Profiles from before have madeDay 0.
bool firstDay(const Profiles& p, uint32_t now);

// Rest budget.
// Never more than REST_SEC from now: a clock set backwards must not strand a kid on the rest screen for hours.
inline bool resting(const Record& r, uint32_t now) { return r.restUntil > now && r.restUntil - now <= REST_SEC; }
// The daily cap is kept as (playDay, dayPlaySec), not as a restUntil: it ends at the next midnight by construction,
// and a clock set back to an earlier day lifts it instead of stranding anyone.
inline bool playedToday(const Record& r, uint32_t now, const Limits& limits = {}) {
  return r.playDay == now / DAY_SEC && r.dayPlaySec >= (uint32_t)limits.dailyMinutes * 60;
}
// Seconds until this profile may play again, 0 = now. Every player gets a break after their session.
inline uint32_t restLeft(const Record& r, uint32_t now, const Limits& limits = {}) {
  if (playedToday(r, now, limits)) return DAY_SEC - now % DAY_SEC;
  return resting(r, now) ? r.restUntil - now : 0;
}
// The child's prompt reflects both the budget release and the schedule at that time.
enum RestHint : uint8_t { REST_DAY, REST_WINDOW, REST_BREAK };
RestHint restHint(const Record& r, const PlayWindow& window, uint32_t now, const Limits& limits = {});
// The clock was guessed (RTC lost: the firmware resumes from the newest lastPlayed, which a capped kid never moves),
// so "today" cannot be trusted: lift every day's cap, like a clock set back. Saves only the records it changed.
void liftCaps(Store& st, Profiles& p);
// A grown-up's fresh start for everyone: clear daily usage, session usage and rest deadlines, saving changed
// records. Keep lastPlayed (clock recovery), profile details and every game's save intact. False if any write did
// not read back: that record keeps its old in-memory limits so the grown-up can retry (others may have reset).
bool resetLimits(Store& st, Profiles& p);
void recharge(Record& r, uint32_t now);   // a real break (REST_SEC away) refills the session budget
// The clock was guessed after a lost RTC: a lastPlayed ahead of now hides how long the kid was away, so recharge()
// cannot see the break. Refill those sessions, as liftCaps does the day. Saves only what changed.
void restAhead(Store& st, Profiles& p, uint32_t now);
// Counts dt seconds of play (none while idle or resting); true when the profile must stop now (a rest began, or the
// day's play is used up).
// Count ordinary active play while an explicit allowance bypasses restrictions, including a pre-existing rest.
void playUnrestricted(Record& r, uint32_t now, uint32_t dt, bool idle);
// Apply a cap/session boundary after an allowance expires or settings are lowered (even on the launcher).
bool enforceBudget(Record& r, uint32_t now, const Limits& limits = {});
bool play(Record& r, uint32_t now, uint32_t dt, bool idle, const Limits& limits = {});
}  // namespace shell
