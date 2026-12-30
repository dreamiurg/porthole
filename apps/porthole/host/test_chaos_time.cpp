// Clocks in chaos: the real shell and every game in the image on one board whose clock does what real ones do. Wifi's
// time corrects it both ways (seconds to days), a grown-up sets it, sometimes wrong (serial T), the RTC loses its time
// on a flat battery (the firmware's guess and Shell::clockRestored), zones and daylight saving change (os/timezone),
// millis() starts hours before its 49.7-day wrap, the board sleeps through evenings and weekends, and a new board is
// set up on its build date's clock and put right later (Shell::clockMoved). The board's clock is modelled the way
// firmware/main.cpp keeps it (UTC + a millis() anchor, timezones::local, followClock); everything above it is the
// product's own code. One or two kids play through it with ordinary taps on whatever buttons the screen offers,
// mostly in Pets Club, Biscuit, Times Cards and Rally. Checked as they go:
//   - the daily cap: never more play than allowed in one day as the board sees it (a new day, or a clock the
//     firmware had to guess, gives a new budget, by design), and never locked out of a day that has time left;
//   - the session: never more than a session's play without a rest, and a rest is not cut short by a clock that only
//     slipped back a little (counted; fails in the steady room);
//   - the play window: no game outside it, but on a board's first day;
//   - nothing waits on a future date: a rest, a window, a card's due day, a daily reward;
//   - daily rewards (Pets Club's gift, Biscuit's visits, Rally's stars): at most once a day as the board sees it, and
//     not withheld on a day that differs from the last one;
//   - saves still load, every game's and every profile's, on every visit and after a reboot.
// `make test` runs a fast set; `--seeds A-B` sweeps (make chaos, the Chaos workflow), `--seed N --profile ROOM` replays one,
// CHAOS_TRACE=1 prints what the clock and the kid did (2: every screen change too). Not reachable from the host: the board's real light sleep and
// its RC clock's drift, the RTC chip itself, NVS internals, the real network (NTP, ipapi.co).
#include "host/check.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include <memory>
#include <new>
#include <string>
#include <vector>
#include "host/chaos.h"
#include "games/apps.h"
#include "day.h"
#include "fastmem.h"
#include "gfx565.h"
#include "launcher.h"
#include "profiles.h"
#include "timezone.h"

namespace {
// A room: what this board's clock goes through. Rates are % per visit unless said otherwise.
struct Clocks {
  const char* name;
  int ntp;          // wifi's time puts the clock right
  int driftMax;     // seconds the clock may have drifted or been set off by, either way, before a fix
  int byHand;       // a grown-up sets the clock over serial T, off by up to handMaxH hours either way (0: exactly)
  int handMaxH;
  int zone;         // a zone is picked or guessed (Admin, ipapi.co); some seeds start a day before a DST change
  int reboot;       // the board loses power and boots again...
  int rtcLost;      // ...with its RTC's time lost (% of reboots): the firmware guesses, clockRestored()
  int nearWrap;     // 1: millis() starts hours before the 49.7-day wrap
  int firstBoot;    // % of seeds set up on the build date's clock, put right by wifi a visit or more later
  int longGap;      // % of gaps that are a weekend or a week away
};
constexpr Clocks ROOMS[] = {
    // name        ntp drift    hand  h  zone reboot rtc wrap first long
    // seed % 8 picks the room; make test runs seeds 1-8, one in each
    {"byhand",      15,     60,  30, 72,  10,    5,   0,   0,   0,  10},
    {"steady",       0,      0,   0,  0,   0,    0,   0,   0,   0,  10},
    {"ntp",         50, 3 * 86400, 0,  0,   0,    5,   0,   0,   0,  10},
    {"rtc",         30,     60,   0,  0,   0,   35,  60,   0,   0,  15},
    {"zones",       20,     30,   0,  0,  35,    5,   0,   0,   0,  10},
    {"uptime",      20,     30,   0,  0,   5,    0,   0,   1,   0,  20},
    {"firstboot",   30,     30,   5, 24,   5,    5,  10,   0, 100,  10},
    {"everything",  30, 86400,   10, 48,  15,   10,  30,   1,  30,  15},
};
constexpr const char* ZONES[] = {"America/Los_Angeles", "Europe/Kyiv", "Australia/Lord_Howe", "Asia/Kolkata",
                                 "Pacific/Chatham", "America/St_Johns", "UTC", "Pacific/Kiritimati", "Pacific/Pago_Pago",
                                 "America/Sao_Paulo", "Europe/London", "Asia/Tehran"};
// Outcomes the design excuses fail in the steady room or with --strict.
bool hard(const Clocks& c) { return chaos::strict() || !strcmp(c.name, "steady"); }
constexpr int NZONES = (int)(sizeof ZONES / sizeof ZONES[0]);

// What the sweep counts. Outcomes the design can excuse are counted, and fail with --strict or in the steady room.
struct Figures {
  uint64_t visits = 0, frames = 0, playSec = 0, rests = 0;
  uint64_t ntp = 0, byHand = 0, zones = 0, reboots = 0, guessed = 0, moved = 0, wraps = 0;
  uint64_t gifts = 0, visitsDays = 0, cardsChecked = 0, raceDays = 0;
  uint64_t restsCut = 0, restsEarly = 0, giftsMissed = 0;
};

// In-memory NVS: (namespace, key) -> bytes. Every write lands.
struct Store final : shell::Store {
  std::map<std::string, std::vector<uint8_t>> e;
  static std::string at(const char* ns, const char* key) { return std::string(ns) + "/" + key; }
  size_t load(const char* ns, const char* key, void* buf, size_t max) override {
    auto it = e.find(at(ns, key));
    if (it == e.end() || it->second.size() > max) return 0;
    memcpy(buf, it->second.data(), it->second.size());
    return it->second.size();
  }
  uint64_t gen = 1;   // bumped by every write, so what was read from it can be kept until then
  bool save(const char* ns, const char* key, const void* d, size_t n) override {
    e[at(ns, key)].assign((const uint8_t*)d, (const uint8_t*)d + n); gen++; return true;
  }
  void erase(const char* ns, const char* key) override { e.erase(at(ns, key)); gen++; }
  const std::vector<uint8_t>* blob(const char* ns, int id) const {
    auto it = e.find(at(ns, shell::key('s', id)));
    return it == e.end() ? nullptr : &it->second;
  }
};

// A power cycle builds every game again (their RAM, Rally's race counts among it, starts over), as the board's does.
template <class T> void fresh(T& g) { g.~T(); new (&g) T(); }
void rebuildGames() {
  static_assert(N_APPS == 25, "a game was added to games/apps.h: rebuild it here too");
  fresh(g_pets); fresh(g_kiwigame); fresh(g_biscuit); fresh(g_marble); fresh(g_tiltfc); fresh(g_pumpkin); fresh(g_radar);
  fresh(g_starfighter); fresh(g_kingdom); fresh(g_toytown); fresh(g_racing); fresh(g_sandjar); fresh(g_cards);
  fresh(g_invisible); fresh(g_rimshot); fresh(g_tangle); fresh(g_windup); fresh(g_kaleido); fresh(g_dawn);
  fresh(g_island); fresh(g_whereabouts); fresh(g_fifty); fresh(g_lemon); fresh(g_spools); fresh(g_goldwake);
}
constexpr int PETS = 0, BISCUIT = 2, RACING = 10, CARDS = 12;   // their places in APPS (and on the launcher)
// The games on this board: all but the last, Spools, an add-on listed only where an NFC reader answered at boot.
constexpr int GAMES = N_APPS - 1;
static_assert(APP_IDS[GAMES] == 17, "Spools is last in APPS");
// Which game is open: screen names never repeat across games (tools/playtest.py), so the one whose screen it is.
int openGame(const char* screen) {
  for (int g = 0; g < N_APPS; g++) if (!strcmp(APPS[g]->screenName(), screen)) return g;
  return -1;
}
bool inGame(const char* screen) { return openGame(screen) >= 0; }

// What the records allow, as the store holds them.
struct Rules {
  shell::Profiles p;
  shell::Limits limits;
  shell::PlayWindow window;
  bool windowSet, on;
};
// The board: its clock as firmware/main.cpp keeps it, and the shell on top.
struct Board {
  const Clocks& c;
  Figures& fig;
  chaos::Rng rng;
  Store store;
  std::unique_ptr<Shell> sh{new Shell()};
  uint64_t trueMs = 0;           // the room's time since the seed began
  uint32_t startUtc = 0;         // true UTC at trueMs 0
  int64_t err = 0;               // the board's UTC minus the true one, seconds
  uint32_t ms0 = 0;              // millis() at the last boot...
  uint64_t bootMs = 0;           // ...which was at this trueMs
  uint32_t lastNow = 0, lastMs = 0;   // followClock's
  uint32_t buildUtc = 0;
  int kids = 0;
  bool drawn = false;   // the glass shows this frame's update
  Rules rules; uint64_t rulesGen = 0;   // rules(), as of this store generation
  int trace = 0;
  // What the kids did, as the invariants count it (true seconds; a "stretch" is a run of frames on one board day).
  uint64_t stretch = 0; uint32_t day = 0xFFFFFFFFu;
  int32_t cardsHalf = 0;   // the newest half-day Times Cards was open in, any kid
  double dayPlayed[MAX_PROFILES] = {}, session[MAX_PROFILES] = {};
  double dayOpens[MAX_PROFILES] = {}, sessionOpens[MAX_PROFILES] = {};   // games opened: the shell's count starts over
  int owner = -1;                        // whose game is open (the last kid who went into one)
  std::vector<uint32_t> daysIn[MAX_PROFILES];   // the board days each kid's open game saw since their last visit's check
  bool wasIn = false;                                                      // at a whole second on each (openIdx)
  uint64_t outAt[MAX_PROFILES] = {};
  uint32_t restSeen[MAX_PROFILES] = {}; uint64_t restAt[MAX_PROFILES] = {}; int64_t restAhead[MAX_PROFILES] = {};
  bool resting[MAX_PROFILES] = {};
  ActivityTracker act;                   // the kid's last touch or move, by the true clock
  int blocked = 0;                       // frames a kid has tried to play while the records allow it
  uint32_t checkpoint = 0, nextCheckpoint = 0;   // the firmware's hourly UTC checkpoint (sys/rtc_clock), and the next
  int64_t jump = 0;                      // how far the board's day moved this frame, beyond its millis()
  Board(uint32_t seed, const Clocks& room, Figures& f) : c(room), fig(f), rng(seed), trace(getenv("CHAOS_TRACE") ? atoi(getenv("CHAOS_TRACE")) : 0) {}
  uint32_t trueUtc() const { return startUtc + (uint32_t)(trueMs / 1000); }
  uint32_t utc() const { const int64_t u = (int64_t)trueUtc() + err; return u < 1600000000 ? 1600000000u : (uint32_t)u; }
  uint32_t ms() const { return ms0 + (uint32_t)(trueMs - bootMs); }
  uint32_t local() const { return timezones::local(utc()); }
  uint32_t trueLocal() const { return timezones::local(trueUtc()); }
  void log(const char* what, long a = 0, long b = 0) {
    if (trace) printf("  t=%7.2fh local=%u day=%u ms=%u %s %ld %ld\n", (double)trueMs / 3.6e6, local(), os::dayOf(local()), ms(), what, a, b);
  }
};

// One frame as the firmware's loop runs it: followClock (the shell hears of a jump, shell::clockJumped), then the shell.
void frame(Board& b, const Input& in, uint32_t stepMs) {
  b.trueMs += stepMs;
  const uint32_t ms = b.ms(), now = b.local(), expected = b.lastNow + (ms - b.lastMs) / 1000;
  b.jump = b.lastNow ? (int64_t)(int32_t)(now - expected) : 0;
  if (shell::clockJumped((int32_t)b.jump)) { b.sh->clockMoved(expected, now); b.fig.moved++; }
  b.lastMs = ms; b.lastNow = now;
  b.act.step(in, in.down, (uint32_t)b.trueMs);   // the shell's idle rule: a touch, or the board moved
  if ((int32_t)(ms - b.nextCheckpoint) >= 0) { b.checkpoint = b.utc(); b.nextCheckpoint = ms + 3600000u; }   // checkpointClock
  UiAudit::reset();
  const char* before = b.sh->screenName();
  b.sh->update(now, ms, in);
  // shortcut: drawing is most of the run's time and none of its clock, so a screen is drawn when it changes and on
  // every 32nd; draw every frame if a game ever keeps state in render().
  const bool changed = strcmp(before, b.sh->screenName());
  if (changed && b.trace > 1) b.log(b.sh->screenName(), in.pressed, in.x * 1000 + in.y);
  b.drawn = changed || b.fig.frames % 32 == 0;
  if (b.drawn) b.sh->render();
  b.fig.frames++;
}
void boot(Board& b, bool cold) {   // a power cycle: every game and the shell start from nothing
  fastmem::setDark(true); fastmem::setDark(false);   // the old games' internal-RAM loan goes back first
  rebuildGames();
  b.sh.reset(new Shell());
  b.bootMs = b.trueMs; b.lastNow = 0;
  b.ms0 = b.c.nearWrap && cold ? 0xFFFFFFFFu - b.rng.range(60000, 6 * 3600000u) : b.rng.range(300, 2000);
  b.nextCheckpoint = b.ms0;   // the first loop writes one
  b.sh->begin(b.store, APPS, GAMES, nullptr, APP_IDS);
}

// ---------------------------------------------------------------- the clock's events (between visits, board dark)
void ntpFix(Board& b) { b.err = b.rng.pct(70) ? 0 : (int64_t)b.rng.range(0, 3) - 1; b.fig.ntp++; b.log("ntp fix", (long)b.err); }
void drift(Board& b) {   // what the clock wandered off by since: an RTC that runs fast or slow, a day's mistake
  if (!b.c.driftMax) return;
  const int64_t d = (int64_t)b.rng.range(0, (uint32_t)b.c.driftMax * 2) - b.c.driftMax;
  b.err += b.rng.pct(80) ? d / 600 : d;   // mostly seconds, now and then the whole of it
}
void setByHand(Board& b) {   // serial T: local seconds, read back through toUtc as firmware/main.cpp does
  const int64_t off = b.c.handMaxH ? (int64_t)b.rng.range(0, (uint32_t)b.c.handMaxH * 7200) - b.c.handMaxH * 3600 : 0;
  const uint32_t want = (uint32_t)((int64_t)b.trueLocal() + off);
  b.err = (int64_t)timezones::toUtc(want) - b.trueUtc();
  b.fig.byHand++; b.log("set by hand", (long)off);
}
void pickZone(Board& b) {
  const int z = (int)b.rng.below(NZONES); assert(timezones::select(ZONES[z]));
  b.fig.zones++; b.log(ZONES[z]);
}
void clockBack(Board& b, uint32_t now);
void newBudget(Board& b) { for (int id = 0; id < MAX_PROFILES; id++) b.dayPlayed[id] = b.dayOpens[id] = 0; }
// The RTC lost its time: firmware/main.cpp beginClock() resumes from its last hourly UTC checkpoint (sys/rtc_clock),
// else the newest play (lastSeen() + 60 s), else the build date, and tells the shell. Then a normal boot.
void reboot(Board& b) {
  b.fig.reboots++;
  const bool lost = b.rng.pct(b.c.rtcLost);
  boot(b, false);
  if (!lost) { b.log("reboot"); return; }
  const uint32_t last = b.sh->lastSeen();   // beginClock(): the hourly checkpoint, else the newest play (as UTC)
  uint32_t utc = timezones::fallbackUtc(last ? last + 60 : b.buildUtc, b.checkpoint, false, 0);
  if (utc < b.buildUtc) utc = b.buildUtc;
  b.err = (int64_t)utc - b.trueUtc();
  b.sh->clockRestored();
  newBudget(b);   // liftCaps: "today" cannot be trusted, every cap lifts
  clockBack(b, b.local());
  b.fig.guessed++; b.log("rtc lost, guessed", (long)b.err);
}

// ---------------------------------------------------------------- what the board must hold to, every frame
constexpr double SLACK = 10;   // seconds: the shell counts whole seconds, at most 5 a tick
const Rules& rules(Board& b) {   // read again only once the store has changed
  Rules& r = b.rules;
  if (b.rulesGen == b.store.gen) return r;
  b.rulesGen = b.store.gen;
  r = Rules{};
  shell::loadAll(b.store, r.p);
  r.limits = shell::loadLimits(b.store);
  r.window = shell::loadPlayWindow(b.store);
  r.windowSet = b.store.e.count("sys/window") > 0;
  r.on = shell::loadLimitsOn(b.store);
  return r;
}
bool windowOpen(const Rules& r, uint32_t now) {
  return !r.on || shell::windowAllows(r.window, now) || (!r.windowSet && shell::firstDay(r.p, now));
}
// What the stored record lets this kid do now (it can lag the shell's by a minute of play, never more).
bool mayPlay(const Rules& r, int id, uint32_t now) {
  const shell::Record& rec = r.p.rec[id];
  // The rules as the design states them, not through the shell's own helpers, so a broken helper is caught.
  const bool rest = rec.restUntil > now && rec.restUntil - now <= shell::REST_SEC;
  const bool dayLeft = rec.playDay != os::dayOf(now) || rec.dayPlaySec + 60 < (uint32_t)r.limits.dailyMinutes * 60;
  return !r.on || (windowOpen(r, now) && dayLeft && !rest);
}
void newStretch(Board& b, uint32_t now) {
  if (os::dayOf(now) == b.day) return;
  b.day = os::dayOf(now); b.stretch++;
  newBudget(b);   // a new day on the board's clock: a new budget, earlier days too (os/api/day.h)
}
// A rest the shell just started (restUntil moved to REST_SEC ahead): from now it must last REST_SEC of real time,
// less however far the clock jumped ahead meanwhile.
void watchRest(Board& b, int id, const shell::Record& rec, const shell::Limits& limits, uint32_t now) {
  // A rest under way that Shell::clockMoved shifted with the clock is the same rest, not a new one.
  const bool shifted = b.resting[id] && b.jump && (int64_t)rec.restUntil - b.restSeen[id] == b.jump;
  if (rec.restUntil != b.restSeen[id] && !shifted && rec.restUntil > now && rec.restUntil - now >= shell::REST_SEC - 2) {
    b.resting[id] = true; b.restAt[id] = b.trueMs; b.restAhead[id] = 0; b.fig.rests++;
    b.log("rest starts, kid", id);
    if (b.session[id] + 60 < limits.sessionMinutes * 60) {   // a session cut short: its budget never refilled
      b.fig.restsEarly++; b.log("rest after only (s), last played", (long)b.session[id], (long)rec.lastPlayed);
      assert(!hard(b.c));
    }
    b.session[id] = b.sessionOpens[id] = 0;
  }
  b.restSeen[id] = rec.restUntil;
  if (b.resting[id] && b.jump > 0) b.restAhead[id] += b.jump;
  if (b.resting[id] && b.trueMs - b.restAt[id] >= shell::REST_SEC * 1000ull) b.resting[id] = false;
}
// Back in a game: was the rest cut short by a clock that only went back (or not at all)?
void restKept(Board& b, int id) {
  if (!b.resting[id]) return;
  b.resting[id] = false;
  const double rested = (double)(b.trueMs - b.restAt[id]) / 1000 + (double)b.restAhead[id];
  if (rested + SLACK >= shell::REST_SEC) return;
  b.fig.restsCut++; b.log("rest cut short after (s)", (long)rested);
  assert(!hard(b.c));   // with nothing wrong with the clock, a rest lasts
}
void playing(Board& b, const Rules& r, int id, uint32_t stepMs, bool opened) {
  const uint32_t now = b.local();
  restKept(b, id);
  if (opened) { b.dayOpens[id]++; b.sessionOpens[id]++; }
  b.dayPlayed[id] += stepMs / 1000.0; b.session[id] += stepMs / 1000.0;
  b.outAt[id] = b.trueMs;
  b.fig.playSec += stepMs;
  if (!r.on) return;
  // The daily cap and the session. Each game opened restarts the shell's count at a whole second (Shell::openIdx), so
  // up to a second of every visit to a game is not counted: a kid hopping between games gets that much more.
  const bool over = b.dayPlayed[id] > r.limits.dailyMinutes * 60 + SLACK + b.dayOpens[id] ||
                    b.session[id] > r.limits.sessionMinutes * 60 + SLACK + b.sessionOpens[id];
  if (over) {
    printf("  kid %d: %.0f s today, %.0f s this session; the record: %u today on day %u, %u this session, rest until %u, now %u, %s\n",
           id, b.dayPlayed[id], b.session[id], r.p.rec[id].dayPlaySec, r.p.rec[id].playDay, r.p.rec[id].playSec,
           r.p.rec[id].restUntil, now, b.sh->screenName());
    b.sh->debugPrint();
  }
  assert(!over);
  assert(windowOpen(r, now));   // the play window
}
// The clock was guessed behind a kid's last play (shell::restAhead): their session refills.
void clockBack(Board& b, uint32_t now) {
  const Rules& r = rules(b);
  for (int id = 0; id < MAX_PROFILES; id++)
    if (r.p.used[id] && r.p.rec[id].lastPlayed > now) b.session[id] = b.sessionOpens[id] = 0;
}
// A real break, by the true clock, or by the board's once the kid left the game (shell::recharge, from the record's
// own lastPlayed); in a game left open only the true clock counts (Shell::update).
void away(Board& b, int id, uint32_t now, bool left, uint32_t lastPlayed) {
  if (b.trueMs - b.outAt[id] >= shell::REST_SEC * 1000ull || (left && os::elapsed(now, lastPlayed) >= shell::REST_SEC))
    b.session[id] = b.sessionOpens[id] = 0;
}
// Nothing waits on a future date: no rest, cap or window keeps a kid out for more than a day.
void noFutureWaits(const Rules& r, uint32_t now) {
  for (int id = 0; id < MAX_PROFILES; id++) {
    if (!r.p.used[id]) continue;
    assert(shell::restLeft(r.p.rec[id], now, r.limits) <= os::DAY_SEC);
    assert(!r.p.rec[id].restUntil || !shell::resting(r.p.rec[id], now) || r.p.rec[id].restUntil - now <= shell::REST_SEC);
  }
  assert(shell::windowWait(r.window, now) <= os::DAY_SEC);
}
void stuck(Board& b, int id) {
  const Rules& r = rules(b); const shell::Record& rec = r.p.rec[id]; const uint32_t now = b.local();
  printf("  kid %d still on %s at %u (day %u): %u s on day %u, %u this session, rest until %u, last played %u, "
         "made day %u, hint %d, window %d\n", id, b.sh->screenName(), now, os::dayOf(now), rec.dayPlaySec, rec.playDay,
         rec.playSec, rec.restUntil, rec.lastPlayed, rec.madeDay, (int)shell::restHint(rec, r.window, now, r.limits),
         (int)windowOpen(r, now));
}
// Each kid's play and breaks this frame, by the true clock.
void countPlay(Board& b, const Rules& r, uint32_t stepMs, bool present, bool in) {
  const uint32_t now = b.local();
  // Play counts for whoever's game is open (a kid still finding their own name plays on a sibling's), while someone
  // touched it within the shell's idle minute, one second short of it.
  const bool active = present && b.act.idleMs((uint32_t)b.trueMs) + 1000 < shell::IDLE_MS;
  // Still signed in (the launcher, its light page): only select()'s recharge reads the board's clock, so a jump of it
  // is no break here.
  const char* const s = b.sh->screenName();
  const bool held = !strcmp(s, "launcher") || !strcmp(s, "light") || !strcmp(s, "log") || !strcmp(s, "new_avatar");
  for (int id = 0; id < MAX_PROFILES; id++) {
    if (!r.p.used[id]) continue;
    watchRest(b, id, r.p.rec[id], r.limits, now);
    if (shell::playedToday(r.p.rec[id], now, r.limits)) b.session[id] = b.sessionOpens[id] = 0;   // as shell::play does
    if (id == b.owner && in && active) playing(b, r, id, stepMs, !b.wasIn);
    else away(b, id, now, id != b.owner || !(in || held), r.p.rec[id].lastPlayed);   // an open game left alone is a break too
  }
}
// kid: who is at the board (-1: nobody); picked: they have picked their own name this visit.
void check(Board& b, int kid, uint32_t stepMs, bool present, bool picked = true) {
  const uint32_t now = b.local();
  newStretch(b, now);
  const Rules& r = rules(b);
  noFutureWaits(r, now);
  const bool in = inGame(b.sh->screenName());
  if (in && picked && kid >= 0) b.owner = kid;
  countPlay(b, r, stepMs, present, in);
  b.wasIn = in;
  if (in && b.owner >= 0 && (b.daysIn[b.owner].empty() || b.daysIn[b.owner].back() != b.day)) b.daysIn[b.owner].push_back(b.day);
  // Never locked out: a kid who tries for a while gets in when the records say they may (a stuck millis() deadline,
  // a rest held at a date the clock once ran ahead to).
  b.blocked = present && !in && mayPlay(r, kid, now) ? b.blocked + 1 : 0;
  if (b.blocked > 80) { b.log("locked out, kid", kid, 0); stuck(b, kid); b.sh->debugPrint(); }
  assert(b.blocked <= 80);
}

// ---------------------------------------------------------------- a kid, with ordinary taps
constexpr uint32_t STEP = 500;   // ms a frame while someone is there
struct Kid {
  int id = 0, game = 0;   // who, and the game this visit is for
  bool leave = false;               // wants out of the game, to the launcher
  bool picked = false;              // has picked their own name on the picker this visit (until then, finds it)
  int16_t gx = 0, gy = 0, gz = -1000;   // how the board is held: kept while the kid only looks
};
Input tapAt(Board& b, int x, int y) {   // an imprecise finger: a few px off where it aimed
  Input in{};
  in.pressed = in.tap = in.released = true;   // touch() sends the press a frame before
  in.x = in.downX = in.px = x + (int)b.rng.range(0, 4) - 2;
  in.y = in.downY = in.py = y + (int)b.rng.range(0, 4) - 2;
  in.heldMs = b.rng.range(40, 400);
  return in;
}
Input tapBox(Board& b, const ui::Box& box) { return tapAt(b, box.x + box.w / 2, box.y + box.h / 2); }
// Whatever the screen offers (every box the last frame hit-tested), but the house when the kid wants to stay.
Input anyButton(Board& b, bool home) {
  const UiAudit::Rect* pick[UiAudit::MAX]; int n = 0;
  for (int i = 0; i < UiAudit::count; i++) {
    const UiAudit::Rect& r = UiAudit::regions[i];
    const bool house = r.x == 64 && r.y == -4 && r.w == 32 && r.h == 32;   // ui::home's circle (os/api/ui.cpp)
    if (house == home) pick[n++] = &r;
  }
  if (!n && home) return anyButton(b, false);   // no house here (Rally's own Home button): try what there is
  if (!n) {   // nothing hit-tested: a tap anywhere on the glass (an intro that takes any tap)
    int x, y;
    do { x = 10 + (int)b.rng.below(140); y = 10 + (int)b.rng.below(140); } while (!gfx::inCircle(x, y, 8));
    return tapAt(b, x, y);
  }
  const UiAudit::Rect& r = *pick[b.rng.below((uint32_t)n)];
  return tapAt(b, r.x + (int)b.rng.below((uint32_t)(r.w > 2 ? r.w - 2 : 1)) + 1, r.y + (int)b.rng.below((uint32_t)(r.h > 2 ? r.h - 2 : 1)) + 1);
}
// Learn the printed page numbers once, before the clock run. A badge can cover a game's picture and the
// middle pages share both arrows. The counter stays put, including when the next page holds only two games.
constexpr int PAGES = (GAMES + launcher::PER_PAGE - 1) / launcher::PER_PAGE;
using Number = uint16_t[20][20];
Number pages[PAGES];
void readNumber(Number& number) {
  for (int y = 0; y < 20; y++) memcpy(number[y], gfx565::fb + (407 + y) * gfx565::W + 214, sizeof number[y]);
}
void learnPages() {
  Store store; Shell sh;
  sh.begin(store, APPS, GAMES, nullptr, APP_IDS);
  sh.createProfile("Sam", shell::AGE_ADULT, "");
  const ui::Box next = launcher::pageArrow(true);
  Input tap{}; tap.tap = tap.pressed = tap.released = true;
  tap.x = tap.downX = next.x + next.w / 2; tap.y = tap.downY = next.y + next.h / 2;
  for (int p = 0; p < PAGES; p++) {
    sh.update(1790000000, (p + 1) * 600, p ? tap : Input{});
    sh.render(); readNumber(pages[p]);
    for (int i = 0; i < p; i++) assert(memcmp(pages[i], pages[p], sizeof(Number)));
  }
}
int launcherPage(Board& b) {
  if (!b.drawn) { b.sh->render(); b.drawn = true; }   // what is on the glass now
  Number number; readNumber(number);
  for (int p = 0; p < PAGES; p++) if (!memcmp(number, pages[p], sizeof number)) return p;
  assert(false && "unrecognised launcher page");
  return 0;
}
Input onLauncher(Board& b, Kid& k) {
  const int n = GAMES, at = k.game;   // every game, in APPS order
  const int want = launcher::pageOf(n, at);
  const int page = launcherPage(b);
  if (page != want) return tapBox(b, launcher::pageArrow(page < want));
  const int m = launcher::count(n, page), i = at - launcher::first(n, page);
  return tapBox(b, launcher::wheel(i < m ? i : 0, m));
}
Input onPicker(Board& b, Kid& k) {   // the kid's own name
  shell::Profiles p; shell::loadAll(b.store, p);
  const int rows = p.count() + (p.firstFree() >= 0 ? 1 : 0);
  int row = 0; for (int i = 0; i < p.count(); i++) if (p.nth(i) == k.id) row = i;
  k.picked = true;
  return tapBox(b, launcher::picker(row, rows));
}
Input inAGame(Board& b, Kid& k) {
  if (!k.picked) k.leave = true;   // a sibling's game: out, to pick their own name
  if (!k.leave && b.rng.permille(4)) k.leave = true;   // now and then, off to another game
  if (k.leave) return anyButton(b, true);
  Input in = anyButton(b, false);
  k.gx = (int16_t)(b.rng.range(0, 800) - 400); k.gy = (int16_t)(600 + b.rng.range(0, 400)); k.gz = -300;   // held, tilting
  in.gx = k.gx; in.gy = k.gy; in.gz = k.gz;
  return in;
}
Input kidInput(Board& b, Kid& k) {
  const char* screen = b.sh->screenName();
  if (b.rng.pct(25)) { Input in; in.gx = k.gx; in.gy = k.gy; in.gz = k.gz; return in; }   // looking, held still
  if (!strcmp(screen, "picker")) return onPicker(b, k);
  if (!strcmp(screen, "launcher") && !k.picked) return tapAt(b, 80, 12);   // back to the picker
  if (!strcmp(screen, "launcher")) { k.leave = false; return onLauncher(b, k); }
  if (!strcmp(screen, "rest")) return b.rng.pct(k.picked ? 20 : 100) ? tapBox(b, {50, 120, 60, 24}) : Input{};   // its OK
  if (inGame(screen)) return inAGame(b, k);
  return anyButton(b, false);   // news, the light screen, anything else: whatever it offers
}
int pickGame(Board& b) {
  static const int FAVORITES[] = {PETS, BISCUIT, CARDS, RACING};
  if (b.rng.pct(80)) return FAVORITES[b.rng.below(4)];
  return (int)b.rng.below(GAMES);
}

// ---------------------------------------------------------------- daily rewards and saves, after each visit
// A count a game raises at most once a day (Pets Club's gifts, Biscuit's visits): never by more than the board days
// the kids spent in that game this visit, the first not counted when it is the day the save last rose on.
struct Daily { uint32_t count = 0, last = ~0u; };
void onceADay(const char* what, Daily& d, uint32_t now, uint32_t lastDay, const std::vector<uint32_t>& days) {
  if (now < d.count) { d.count = now; d.last = lastDay; return; }   // a fresh save (a new pup after the farm)
  uint32_t allowed = (uint32_t)days.size();
  if (allowed && days.front() == d.last) allowed--;
  if (now - d.count > allowed) printf("  once a day, %s: %u -> %u over %u board days this visit (last rose on %u)\n", what, d.count, now, allowed, d.last);
  assert(now - d.count <= allowed);
  d.count = now; d.last = lastDay;
}
struct Days {   // per kid
  Daily gifts, visits;
  racing::purse::Day race;   // Rally's own, in RAM: a reboot forgets it, as the game does
  uint64_t raceStretch = ~0ull; uint32_t raceStars = 0;
};
void petsClub(Board& b, Days& d, int id, const std::vector<uint32_t>& days, double secs) {
  const auto* blob = b.store.blob("crago", id);
  if (!blob) return;
  Save s; assert(pet::loadBlob(blob->data(), blob->size(), s));   // saves still load
  if (!s.hasDog) return;
  onceADay("Pets Club gifts", d.gifts, s.giftsOpened, s.lastGiftDay, days);
  b.fig.gifts = b.fig.gifts > s.giftsOpened ? b.fig.gifts : s.giftsOpened;
  if (secs >= 60 && pet::giftReady(s, b.local())) b.fig.giftsMissed++;   // counted: taps may never reach the parcel
}
void biscuitDays(Board& b, Days& d, int id, const std::vector<uint32_t>& days) {
  const auto* blob = b.store.blob(biscuit::STORE, id);
  if (!blob) return;
  biscuit::Save s; assert(biscuit::loadBlob(blob->data(), blob->size(), s));
  if (!s.named) return;
  onceADay("Biscuit visits", d.visits, s.daysTogether, (uint32_t)s.lastVisitDay, days);
  b.fig.visitsDays++;
}
// No card is scheduled further than its box's wait past the newest half-day the game has run in. A clock set back
// leaves stored due days ahead of the new now; the game clamps them as it opens (cards::clampDue).
void timesCards(Board& b, int id) {
  const auto* blob = b.store.blob(cards::STORE, id);
  if (!blob) return;
  cards::Save s; assert(cards::loadBlob(blob->data(), blob->size(), s));
  for (int c = 0; c < cards::ALL; c++)
    if (s.boxOf(c)) assert((int32_t)s.dueOf(c) <= b.cardsHalf + cards::INTERVAL[s.boxOf(c)]);
  b.fig.cardsChecked++;
}
// Rally's pay on this kid's real book (a copy) at the visit's end: a board day pays at most SOLO_RACES, and a day that
// differs from the last one pays its first finish.
void racingStars(Board& b, Days& d, int id) {
  shell::Profiles p; shell::loadAll(b.store, p);
  if (const auto* blob = b.store.blob("racing", id)) { racing::Save s; assert(racing::loadBlob(blob->data(), blob->size(), s)); }
  skills::Book book = p.rec[id].book; uint32_t wallet = p.rec[id].stars;
  const uint32_t now = b.local();
  const bool fresh = os::newDay(os::dayOf(now), d.race.day) && os::newDay((uint32_t)(now / 86400u), book.day);
  if (d.raceStretch != b.stretch && os::newDay(os::dayOf(now), d.race.day)) { d.raceStars = 0; b.fig.raceDays++; }
  d.raceStretch = b.stretch;
  for (int race = 0; race < 7; race++) {
    const uint32_t paid = racing::purse::payFinish(&book, &wallet, d.race, now, false);
    if (!race && fresh) assert(paid >= 1);
    d.raceStars += paid;
  }
  assert(d.raceStars <= racing::purse::SOLO_RACES);
}
void savesLoad(Board& b) {
  shell::Profiles p; shell::loadAll(b.store, p);
  for (int id = 0; id < MAX_PROFILES; id++) assert(!p.blocked[id]);
  assert(p.count() == b.kids);
}

// ---------------------------------------------------------------- visits
// One step of the kid: a tap is the finger down one frame and lifted the next, as InputTracker reports it.
void touch(Board& b, Kid& k) {
  Input in = kidInput(b, k);
  if (in.tap) {
    Input down = in; down.down = true; down.released = down.tap = false;
    frame(b, down, 100); check(b, k.id, 100, true, k.picked);
    in.pressed = down.pressed = false;
    // Out of a round takes a hold: a kid who wants out keeps the finger there.
    for (uint32_t ms = 0; k.leave && UiAudit::heldMs >= 0 && ms < ui::HOLD_MS; ms += 100) { frame(b, down, 100); check(b, k.id, 100, true, k.picked); }
  }
  frame(b, in, STEP - (in.tap ? 100 : 0));
  check(b, k.id, STEP - (in.tap ? 100 : 0), true, k.picked);
}
void play(Board& b, Kid& k, double* secs, uint64_t untilMs) {   // secs: true seconds in each game
  uint64_t minute = b.trueMs + 60000;
  while (b.trueMs < untilMs) {
    if (b.trueMs >= minute) {   // wifi's time can land while a kid plays too (a sync with telemetry's send)
      minute += 60000;
      if (b.rng.pct(b.c.ntp / 5)) { drift(b); ntpFix(b); }
    }
    touch(b, k);
    if (!inGame(b.sh->screenName())) continue;
    const int g = openGame(b.sh->screenName());
    if (g >= 0) secs[g] += STEP / 1000.0;
    const int32_t half = cards::halfOf(b.local());
    if (g == CARDS && half > b.cardsHalf) b.cardsHalf = half;
  }
}
// The kid goes: the board lies there (a few frames lit, then dark and asleep), for minutes, hours, a night or a week.
void gap(Board& b) {
  // Minutes away, or back some afternoon or evening (after school: 1 to 9 PM by the true clock), now and then days on.
  uint64_t sec = b.rng.range(60, 5400);
  if (b.rng.pct(65)) {
    const uint32_t now = b.trueLocal(), at = now - now % os::DAY_SEC + b.rng.range(13 * 3600, 21 * 3600);
    sec = at > now + 600 ? at - now : at + os::DAY_SEC - now;
  }
  if (b.rng.pct(b.c.longGap)) sec += b.rng.range(2, 8) * (uint64_t)os::DAY_SEC;
  for (int i = 0; i < 3; i++) { frame(b, Input{}, 1000); check(b, -1, 1000, false); }
  frame(b, Input{}, (uint32_t)(sec * 1000)); check(b, -1, 0, false);
}
void events(Board& b, std::vector<Days>& days) {
  drift(b);
  bool moved = false;
  if (b.rng.pct(b.c.ntp)) { ntpFix(b); moved = true; }
  if (b.rng.pct(b.c.byHand)) { setByHand(b); moved = true; }
  if (b.rng.pct(b.c.zone)) { pickZone(b); moved = true; }
  // The board is awake when its clock changes (a radio job, the menu, serial), so a loop frame hears of it
  // (clockMoved) before any power cut can follow.
  if (moved) { frame(b, Input{}, 1000); check(b, -1, 1000, false); }
  if (b.rng.pct(b.c.reboot)) { reboot(b); for (Days& d : days) { d.race = {}; d.raceStars = 0; } }
}
void visit(Board& b, std::vector<Days>& days) {
  Kid k; k.id = (int)b.rng.below((uint32_t)b.kids); k.game = pickGame(b);
  b.log("visit, kid / game", k.id, k.game);
  double secs[N_APPS] = {};
  play(b, k, secs, b.trueMs + b.rng.range(60, 25 * 60) * 1000ull);
  if (b.rng.pct(50)) { k.leave = true; play(b, k, secs, b.trueMs + 3000); }   // home, or just put down mid-game
  b.fig.visits++;
  if (b.trace) {
    printf("    played");
    for (int g = 0; g < N_APPS; g++) if (secs[g] > 0) printf(" %s %.0f s", APPS[g]->name(), secs[g]);
    printf(", ends on %s\n", b.sh->screenName());
  }
  std::vector<uint32_t>& seen = b.daysIn[k.id];
  petsClub(b, days[k.id], k.id, seen, secs[PETS]);
  biscuitDays(b, days[k.id], k.id, seen);
  seen.clear();
  if (secs[CARDS] > 0) timesCards(b, k.id);
  racingStars(b, days[k.id], k.id);
  savesLoad(b);
}
// Where a seed starts: some date in 2026-2031, in some zone, often a day before its clocks change.
void start(Board& b) {
  b.startUtc = 1767225600u + b.rng.below(5 * 365) * 86400u + b.rng.below(86400);
  assert(timezones::select(ZONES[b.rng.below(NZONES)]));
  if (b.c.zone && b.rng.pct(60)) {   // the next change of offset, then back off up to a day and a half
    const int16_t off = timezones::offset(b.startUtc);
    for (uint32_t d = b.startUtc + 86400; d < b.startUtc + 400 * 86400u; d += 86400) {
      if (timezones::offset(d) == off) continue;
      uint32_t t = d - 86400;
      while (timezones::offset(t) == off) t += 1800;
      b.startUtc = t - b.rng.range(3600, 36 * 3600); break;
    }
  }
  b.buildUtc = b.startUtc - b.rng.range(86400, 90 * 86400);
  if (b.rng.pct(b.c.firstBoot)) b.err = (int64_t)b.buildUtc - b.startUtc;   // set up before wifi set the clock
  b.trueMs = 0;
  boot(b, true);
  if (b.c.nearWrap) b.fig.wraps++;
  frame(b, Input{}, STEP);
  b.kids = 1 + (int)b.rng.below(2);
  static const char* const NAMES[] = {"Sam", "Kai"};
  for (int i = 0; i < b.kids; i++) { b.sh->createProfile(NAMES[i], (uint8_t)(5 + b.rng.below(6)), ""); frame(b, Input{}, STEP); }
  b.owner = b.kids - 1;   // the last one made is on the launcher
  b.log("start", (long)b.err, b.kids);
}
// Wifi puts the clock right, the next afternoon comes, and every kid gets in: nothing is locked out for good. A day
// played on a clock set ahead keeps its cap when that day comes for real (os/api/day.h), so the afternoon is one after it.
void settle(Board& b) {
  b.err = 0; b.fig.ntp++;
  frame(b, Input{}, STEP);
  uint32_t day = os::dayOf(b.trueLocal());
  const Rules& r = rules(b);
  for (int id = 0; id < MAX_PROFILES; id++)
    if (r.p.used[id] && r.p.rec[id].playDay > day && r.p.rec[id].playDay - day <= 2) day = r.p.rec[id].playDay;   // by hand: a day or two ahead
  const uint32_t now = b.trueLocal(), next = (day + 1) * os::DAY_SEC + 15 * 3600;
  frame(b, Input{}, (next - now) * 1000); check(b, -1, 0, false);   // the night counts as a break, as gap()'s does
  for (int id = 0; id < b.kids; id++) {   // each plays a minute; a rest the clock left behind may come first
    Kid k; k.id = id; k.game = PETS;
    const int most = (shell::REST_SEC + 120) * 1000 / STEP;
    int tries = 0;
    for (; tries < most && !inGame(b.sh->screenName()); tries++) touch(b, k);
    if (tries == most) stuck(b, id);
    assert(tries < most);
    for (int i = 0; i < 120 && inGame(b.sh->screenName()); i++) touch(b, k);
    k.leave = true;
    for (int i = 0; i < 20 && inGame(b.sh->screenName()); i++) touch(b, k);
  }
  reboot(b);
  frame(b, Input{}, STEP);
  savesLoad(b);
}
void room(uint32_t seed, const Clocks& c, Figures& fig) {
  Board b(seed, c, fig);
  start(b);
  std::vector<Days> days((size_t)MAX_PROFILES);
  const int visits = 10 + (int)b.rng.below(10);
  for (int i = 0; i < visits; i++) {
    visit(b, days);
    gap(b);
    events(b, days);
  }
  settle(b);
}
void report(const Figures& f) {
  auto u = [](uint64_t v) { return (unsigned long long)v; };
  printf("; %llu visits, %llu frames, %.1f h played; %llu rests, %llu ntp fixes, %llu set by hand, %llu zones, "
         "%llu reboots (%llu with the RTC lost), %llu first-day moves, %llu near the uptime wrap; checked %llu pup "
         "visits, %llu decks, %llu race days, %llu gifts; outcomes: %llu rests cut short, %llu sessions cut short, %llu gifts not found\n",
         u(f.visits), u(f.frames), (double)f.playSec / 3.6e6, u(f.rests), u(f.ntp), u(f.byHand), u(f.zones),
         u(f.reboots), u(f.guessed), u(f.moved), u(f.wraps), u(f.visitsDays), u(f.cardsChecked), u(f.raceDays),
         u(f.gifts), u(f.restsCut), u(f.restsEarly), u(f.giftsMissed));
}
}  // namespace

uint16_t g_native[gfx565::W * gfx565::H];   // the panel an RGB565 game draws into

int main(int argc, char** argv) {
  setvbuf(stdout, nullptr, _IOLBF, 0);   // a failed check aborts: what was printed must be out first
  gfx565::target(g_native);
  learnPages();
  UiAudit::enabled = true;   // the kid taps what the screen hit-tests
  // Every seed in a process of its own, even in make test: the games and the shell keep globals (Rally's scratch,
  // telemetry's counts, the internal-RAM loan) that would otherwise carry from one seed into the next replay.
  std::vector<char*> args(argv, argv + argc);
  char keepGoing[] = "--keep-going";
  args.push_back(keepGoing);
  return chaos::sweep((int)args.size(), args.data(), 8, ROOMS, chaos::Job<Clocks, Figures>{room, report});   // make test: every room once
}
