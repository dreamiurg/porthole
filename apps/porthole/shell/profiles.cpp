#include "profiles.h"
#include <stdio.h>
#include <string.h>
#include "crc32.h"

namespace shell {
static bool validLimits(const Limits& l) {
  return l.sessionMinutes >= 1 && l.sessionMinutes <= 1440 && l.dailyMinutes >= 1 && l.dailyMinutes <= 1440;
}
Limits loadLimits(Store& st) {
  Limits l{};
  if (st.load("sys", "limits", &l, sizeof l) != sizeof l || !validLimits(l)) return Limits{};
  if (l.sessionMinutes > l.dailyMinutes) l.sessionMinutes = l.dailyMinutes;   // saved before the session was capped
  return l;
}
bool saveLimits(Store& st, const Limits& l) {
  return validLimits(l) && l.sessionMinutes <= l.dailyMinutes && st.save("sys", "limits", &l, sizeof l);
}
bool loadLimitsOn(Store& st) {
  uint8_t on = 1;
  return st.load("sys", "stime", &on, 1) != 1 || on != 0;
}
bool saveLimitsOn(Store& st, bool on) {
  const uint8_t v = on ? 1 : 0; uint8_t saved = 2;
  st.save("sys", "stime", &v, 1);
  return st.load("sys", "stime", &saved, 1) == 1 && saved == v;
}
bool loadSetup(Store& st, Setup& out) {
  Setup s{};
  const bool ok = st.load("sys", "setup", &s, sizeof s) == sizeof s && s.version == 1 && s.who < WHO_COUNT && s.teens <= 1 && !s.reserved;
  out = ok ? s : Setup{};
  return ok;
}
bool newerSetup(Store& st) {
  uint8_t blob[BLOB_MAX];   // the store reads a record bigger than the buffer as missing: probe at the largest
  return st.load("sys", "setup", blob, sizeof blob) && blob[0] > Setup{}.version;
}
bool saveSetup(Store& st, const Setup& s) {
  st.save("sys", "setup", &s, sizeof s);
  Setup saved{};
  return loadSetup(st, saved) && !memcmp(&saved, &s, sizeof s);
}
static bool validWindow(const PlayWindow& w) {
  return w.version == 1 && w.enabled <= 1 && !w.reserved && w.startMinute < 1440 && w.endMinute < 1440 && w.startMinute != w.endMinute;
}
PlayWindow loadPlayWindow(Store& st, bool* saved) {
  PlayWindow w{};
  const bool ok = st.load("sys", "window", &w, sizeof w) == sizeof w && validWindow(w);
  if (saved) *saved = ok;
  return ok ? w : PlayWindow{};
}
bool savePlayWindow(Store& st, const PlayWindow& w) {
  if (!validWindow(w)) return false;
  st.save("sys", "window", &w, sizeof w);
  PlayWindow saved{};
  return st.load("sys", "window", &saved, sizeof saved) == sizeof saved && !memcmp(&saved, &w, sizeof w);
}
bool windowAllows(const PlayWindow& w, uint32_t now) {
  if (!w.enabled) return true;
  const uint32_t minute = now % DAY_SEC / 60;
  return w.startMinute < w.endMinute ? minute >= w.startMinute && minute < w.endMinute : minute >= w.startMinute || minute < w.endMinute;
}
uint32_t windowWait(const PlayWindow& w, uint32_t now) {
  if (windowAllows(w, now)) return 0;
  return (w.startMinute * 60u + DAY_SEC - now % DAY_SEC) % DAY_SEC;
}
bool firstDay(const Profiles& p, uint32_t now) {
  for (int id = 0; id < MAX_PROFILES; id++) if (p.used[id] && p.rec[id].madeDay != (uint16_t)os::dayOf(now)) return false;
  return p.count() > 0;
}
int Profiles::count() const { int n = 0; for (bool u : used) n += u; return n; }
int Profiles::firstFree() const {
  for (int id = 0; id < MAX_PROFILES; id++) if (!used[id] && !blocked[id]) return id;
  return -1;
}
int Profiles::nth(int i) const {
  for (int id = 0; id < MAX_PROFILES; id++) if (used[id] && i-- == 0) return id;
  return -1;
}

const char* key(char prefix, int id) { static char k[4]; snprintf(k, sizeof k, "%c%d", prefix, id); return k; }
size_t loadRetry(Store& st, const char* ns, const char* key, void* buf, size_t max) {
  const size_t n = st.load(ns, key, buf, max);
  return st.failed() ? st.load(ns, key, buf, max) : n;
}

static uint32_t recCrc(const Record& r) { return os::crc32(&r, sizeof r - sizeof r.crc); }
void seal(Record& r) { r.magic = REC_MAGIC; r.version = REC_VERSION; r.size = sizeof(Record); r.crc = recCrc(r); }
bool loadRecord(const void* data, size_t n, Record& out) {   // this version's size, or an older one's (the new fields stay 0)
  const uint16_t version = n == REC_V1_SIZE ? 1 : n == REC_V2_SIZE ? 2 : n == REC_V3_SIZE ? 3 : n == REC_V4_SIZE ? 4 : n == REC_V5_SIZE ? 5 : n == sizeof(Record) ? REC_VERSION : 0;
  if (!version) return false;
  memset(&out, 0, sizeof out);
  memcpy(&out, data, n - sizeof out.crc);
  uint32_t crc; memcpy(&crc, (const uint8_t*)data + n - sizeof crc, sizeof crc);
  bool ok = out.magic == REC_MAGIC && out.version == version && out.size == n &&
            crc == os::crc32(data, n - sizeof crc);
  out.name[sizeof out.name - 1] = 0;   // a CRC proves the bytes, not that the name ends
  if (ok) seal(out);                   // in memory it is a current record
  return ok;
}

constexpr uint32_t LOG_MAGIC = 0x504C4F47;   // PLOG
constexpr uint16_t LOG_VERSION = 2;
void PlayLog::add(uint32_t day, uint32_t seconds) {
  if (!seconds) return;
  const int i = day % 7;
  if (os::newDay(day, data.day[i])) { data.day[i] = day; data.played[i] = 0; }
  data.played[i] += seconds;
  data.seconds += seconds;
  dirty = true;
}
uint32_t PlayLog::today(uint32_t now) const {
  const uint32_t day = os::dayOf(now), i = day % 7;
  return data.day[i] == day ? data.played[i] : 0;
}
uint32_t PlayLog::week(uint32_t now) const {
  const uint32_t day = os::dayOf(now);
  uint32_t sum = 0;
  for (int i = 0; i < 7; i++)   // unsigned subtraction excludes future dates after a clock correction
    if (day - data.day[i] < 7) sum += data.played[i];
  return sum;
}
static void saveLog(Store& st, Profiles& p, int id) {
  PlayLog& log = p.log[id];
  const Record& r = p.rec[id];
  // A reset changes the budget checkpoint even though it never changes the kid's totals.
  const bool reset = r.dayPlaySec < log.data.budgetSeconds;
  if (log.blocked || (!log.dirty && !reset)) return;
  log.data.budgetDay = r.playDay;
  log.data.budgetSeconds = r.dayPlaySec;
  os::save::seal(&log.data, sizeof log.data, LOG_MAGIC, LOG_VERSION);
  log.dirty = !st.save(LOG_NS, key('p', id), &log.data, sizeof log.data);
}
static void loadLog(Store& st, Profiles& p, int id, uint8_t* blob) {
  PlayLog& log = p.log[id];
  const Record& r = p.rec[id];
  const size_t n = loadRetry(st, LOG_NS, key('p', id), blob, BLOB_MAX);
  os::save::Head head{};
  if (os::save::mine(blob, n, LOG_MAGIC, LOG_VERSION, &head)) {
    if (head.version == LOG_VERSION && n == sizeof log.data) memcpy(&log.data, blob, n);
    else if (head.version == 1 && n == LOG_V1_SIZE) {
      memcpy(&log.data, blob, n - sizeof log.data.crc);
      log.data.budgetDay = r.playDay;
      log.data.budgetSeconds = log.today(r.playDay * DAY_SEC);
      log.dirty = true;
    }
  } else log.blocked = st.failed() || (os::save::sealed(blob, n, &head) && head.version > LOG_VERSION);
  // The record lands first. Recover any play since the log checkpoint, even after a budget reset.
  const uint32_t known = os::newDay(r.playDay, log.data.budgetDay) ? 0 : log.data.budgetSeconds;
  if (r.dayPlaySec > known) log.add(r.playDay, r.dayPlaySec - known);
  saveLog(st, p, id);   // keep this day before a later day's first star replaces the sole record carrying it
}

// Its own frame, never inlined: this 2 KB buffer is off the stack again before the migrations put theirs on. Stacked, they
// took 5 KB of the board's 8 KB loop stack at boot. True when a record could not be read: its slot is blocked this boot
// (maybe a kid with saves, never a new kid's).
__attribute__((noinline)) static bool loadRecords(Store& st, Profiles& p) {
  bool unread = false;
  for (int id = 0; id < MAX_PROFILES; id++) {
    uint8_t blob[BLOB_MAX];
    size_t n = loadRetry(st, NS, key('p', id), blob, sizeof blob);
    const bool failed = st.failed();
    p.used[id] = n && loadRecord(blob, n, p.rec[id]);
    p.rec[id].pin = kidPin(p.rec[id].pin);
    p.blocked[id] = (n && !p.used[id]) || failed;
    unread |= failed;
    if (n && n < sizeof(Record)) st.erase(NS, key('f', id));   // an older record's favorites (porthole/f<id>) are dead: free their NVS entries
    if (p.used[id]) loadLog(st, p, id, blob);
  }
  return unread;
}
void loadAll(Store& st, Profiles& p) {
  memset(&p, 0, sizeof p);
  const bool unread = loadRecords(st, p);
  uint8_t mark;
  const bool migrated = loadRetry(st, NS, MIGRATED, &mark, sizeof mark) != 0;
  if (!migrated && (unread || st.failed())) {   // a house may still be waiting for its slot: no new kid takes one this boot
    for (int id = 0; id < MAX_PROFILES; id++) p.blocked[id] |= !p.used[id];
    return;
  }
  if (unread) return;   // a record not read may be the kid a migration matches: a later boot migrates
  if (!migrated) migrate(st, p);
  migrateBiscuit(st, p);   // after migrate: it matches the migrated names; a no-op once porthole/mb exists
}
bool saveRecord(Store& st, Profiles& p, int id, bool flushLog) {
  seal(p.rec[id]);
  if (!st.save(NS, key('p', id), &p.rec[id], sizeof(Record))) return false;
  // A star can land every second. Keep the log in RAM until a minute of play or game exit.
  if (flushLog) saveLog(st, p, id);
  return true;   // retry the log at the next checkpoint without rolling back the profile
}
bool saveChecked(Store& st, Profiles& p, int id, const Record& want) {
  Record& r = p.rec[id];
  const Record before = r;
  r = want; seal(r);
  if (!memcmp(&r, &before, sizeof r)) return true;   // the same again: nothing to write
  Record back{};   // the sealed bytes, compared whole: magic, version, size and crc too
  if (saveRecord(st, p, id) && st.load(NS, key('p', id), &back, sizeof back) == sizeof back && !memcmp(&back, &r, sizeof back)) return true;
  r = before; saveRecord(st, p, id);   // put the old one back where a write half landed
  return false;
}

// A refused erase in nvs2 must not hand another kid's history to a slot being reused in nvs.
__attribute__((noinline)) static bool clearLog(Store& st, int id) {
  uint8_t blob[BLOB_MAX];
  const char* k = key('p', id);
  if (!loadRetry(st, LOG_NS, k, blob, sizeof blob)) return !st.failed();
  st.erase(LOG_NS, k);
  return !loadRetry(st, LOG_NS, k, blob, sizeof blob) && !st.failed();
}
int create(Store& st, Profiles& p, const Record& draft, const char* const* stores, int nStores) {
  const int id = p.firstFree();
  if (id < 0 || !clearLog(st, id)) return -1;
  p.log[id] = {};
  for (int i = 0; i < nStores; i++) st.erase(stores[i], key('s', id));
  st.erase(NS, key('f', id));
  Record& r = p.rec[id];
  memset(&r, 0, sizeof r);
  memcpy(r.name, draft.name, sizeof r.name); r.name[sizeof r.name - 1] = 0;
  r.avatar = draft.avatar; r.age = draft.age; r.pin = draft.pin; r.madeDay = draft.madeDay;
  p.used[id] = true;
  saveRecord(st, p, id);
  return id;
}
void removeProfile(Store& st, Profiles& p, int id, const char* const* stores, int nStores) {
  st.erase(LOG_NS, key('p', id));
  p.log[id] = {};
  for (int i = 0; i < nStores; i++) st.erase(stores[i], key('s', id));
  st.erase(NS, key('f', id));
  st.erase(NS, key('p', id));
  p.used[id] = false;
}
static uint32_t gamesCrc(const GamesOff& g) { return os::crc32(&g, sizeof g - sizeof g.crc); }
uint32_t loadGamesOff(Store& st) {
  GamesOff g{};
  const bool ok = st.load("sys", "games", &g, sizeof g) == sizeof g && g.version == 1 && g.size == sizeof g && g.crc == gamesCrc(g);
  return ok ? g.off : 0;
}
bool saveGamesOff(Store& st, uint32_t off) {
  GamesOff g{1, sizeof(GamesOff), off, 0}; g.crc = gamesCrc(g);
  return st.save("sys", "games", &g, sizeof g) && loadGamesOff(st) == off;
}
int enabledGames(const uint8_t* ids, int n, uint32_t off, int* out) {
  const bool none = allOff(ids, n, off);   // never none: an all-off mask is no mask
  int m = 0;
  for (int k = 0; k < n; k++) if (none || !(off & gameBit(ids[k]))) out[m++] = k;
  return m;
}
Profile toProfile(const Profiles& p, int id) {
  const Record& r = p.rec[id];
  Profile out = {(uint8_t)id, {0}, r.avatar, r.age, r.muted};
  memcpy(out.name, r.name, sizeof out.name);
  return out;
}

RestHint restHint(const Record& r, const PlayWindow& window, uint32_t now, const Limits& limits) {
  if (playedToday(r, now, limits)) return REST_DAY;
  return windowAllows(window, now + restLeft(r, now, limits)) ? REST_BREAK : REST_WINDOW;
}
void liftCaps(Store& st, Profiles& p) {
  for (int id = 0; id < MAX_PROFILES; id++)
    if (p.used[id] && p.rec[id].dayPlaySec) { p.rec[id].dayPlaySec = 0; saveRecord(st, p, id); }
}
bool resetLimits(Store& st, Profiles& p) {
  bool ok = true;
  for (int id = 0; id < MAX_PROFILES; id++) {
    Record& r = p.rec[id];
    if (!p.used[id] || !(r.restUntil || r.playSec || r.dayPlaySec)) continue;
    const Record before = r;
    r.restUntil = r.playSec = r.dayPlaySec = 0;
    if (!saveRecord(st, p, id)) { r = before; ok = false; }
  }
  return ok;
}
void recharge(Record& r, uint32_t now) {   // lastPlayed ahead of now is a clock set back, not a break
  if (!resting(r, now) && os::elapsed(now, r.lastPlayed) >= REST_SEC) r.playSec = 0;
}
void restAhead(Store& st, Profiles& p, uint32_t now) {
  for (int id = 0; id < MAX_PROFILES; id++)
    if (p.used[id] && p.rec[id].lastPlayed > now && p.rec[id].playSec) { p.rec[id].playSec = 0; saveRecord(st, p, id); }
}
void playUnrestricted(Record& r, uint32_t now, uint32_t dt, bool idle) {
  if (!idle) r.lastPlayed = now;   // an idle game is not play: a break with it left open still counts after a reboot
  if (os::newDay(os::dayOf(now), r.playDay)) { r.playDay = os::dayOf(now); r.dayPlaySec = 0; }
  const uint32_t add = idle ? 0 : dt > 5 ? 5 : dt;
  r.dayPlaySec += add; r.playSec += add;
}
bool enforceBudget(Record& r, uint32_t now, const Limits& limits) {
  if (playedToday(r, now, limits)) return true;
  if (resting(r, now)) return true;
  if (r.playSec < (uint32_t)limits.sessionMinutes * 60) return false;
  r.restUntil = now + REST_SEC; r.playSec = 0;
  return true;
}
bool play(Record& r, uint32_t now, uint32_t dt, bool idle, const Limits& limits) {
  // Clock jumps are not play time. Only the monotonic dt supplied by the shell is counted.
  const bool wasResting = resting(r, now);
  playUnrestricted(r, now, dt, idle || wasResting);
  if (playedToday(r, now, limits)) { r.playSec = 0; return true; }
  return !wasResting && enforceBudget(r, now, limits);
}
bool Profiles::play(int id, uint32_t now, uint32_t dt, bool idle, const Limits* limits) {
  Record& r = rec[id];
  const uint32_t before = os::newDay(os::dayOf(now), r.playDay) ? 0 : r.dayPlaySec;
  bool stop = false;
  if (limits) stop = shell::play(r, now, dt, idle, *limits);
  else playUnrestricted(r, now, dt, idle);
  log[id].add(r.playDay, r.dayPlaySec - before);
  return stop;
}
}  // namespace shell
