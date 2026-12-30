// Power cuts during saves (host/power.h), one seeded room a seed: a device with up to four kids lives a few lives,
// each ended by pulling the power; in a life the kids play every game in the image through the real shell, with
// random fingers and tilt. Each seed puts about half the games' namespaces in the second store (nvs2), as a new game's
// will be, so a cut, a tear, a full store or a failed read meets both. The NVS loses power at a write (that write lost, or torn: a prefix of its new bytes over
// the old), is full for a while (writes refused), or fails one read at a boot. After each boot:
//   - the shell comes up; every kid whose record landed is there (torn: a record its crc refuses is counted)
//   - a newer firmware's save is never written over (power.h asserts each write)
//   - a game's save the shell was handed is on flash by the end of that frame unless a fault hit it, and on flash when
//     the game is left; stars spent that a record writes are accounted for by the open game's save, already on flash
//   - storage full (the open game's store, or both): Info's line says so exactly while the last game save failed,
//     retries back off to about 5 minutes and catch up once there is room
// Then the sys keys' writers one at a time (old value, a cut new one, the loader), and telemetry's flash log through
// cuts in writes and erases: nothing sent comes back, nothing comes twice, nothing out of order.
// `make test` runs a fast set; `--seeds A-B` sweeps (make chaos), `--seed N --profile ROOM` replays.
#include "host/check.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <new>
#include "games/apps.h"
#include "gfx565.h"
#include "host/power.h"
#include "launcher.h"
#include "pinlock.h"
#include "save.h"
#include "stars.h"
#include "timezone.h"

namespace {
using power::Disk;
using power::Room;
using power::Stats;
using power::Bytes;

uint16_t g_fb[gfx565::W * gfx565::H];
constexpr uint32_t START = 1790000000u - 1790000000u % 86400u + 15 * 3600;   // a weekday, 15:00 local: in play hours
const char* const NAMES[MAX_PROFILES] = {"Ana", "Bo", "Cy", "Di"};

// A boot: the object as psram::make builds it. A power-off wipes RAM, but a game frees nothing (no destructor frees
// what Sand Jar or Invisible Life take on first entry), so the old object's bytes are kept: what it held stays
// reachable instead of reading as a leak to the sanitizers.
template <class T> void fresh(T& g) {
  static auto* ram = new std::vector<Bytes>;   // never destroyed: the leak check runs after static destructors
  ram->emplace_back((const uint8_t*)&g, (const uint8_t*)&g + sizeof g);
  g.~T(); new (&g) T();
}
// Every game's RAM gone, as at a power-on. One line a game: apps.h's table, by name.
void rebootGames() {
  fresh(g_pets); fresh(g_kiwigame); fresh(g_biscuit); fresh(g_marble); fresh(g_tiltfc); fresh(g_pumpkin); fresh(g_radar);
  fresh(g_starfighter); fresh(g_kingdom); fresh(g_toytown); fresh(g_racing); fresh(g_sandjar); fresh(g_invisible);
  fresh(g_cards); fresh(g_rimshot); fresh(g_tangle); fresh(g_windup); fresh(g_kaleido); fresh(g_dawn);
  fresh(g_island); fresh(g_whereabouts); fresh(g_fifty); fresh(g_lemon); fresh(g_spools); fresh(g_goldwake);
  static_assert(N_APPS == 25, "a game added to games/apps.h is rebooted here too");
}

// Sits between the shell and a game: what the game handed over to be saved, and for whom.
struct Spy final : App {
  App* g = nullptr;
  int who = -1;
  bool handed = false, left = false;   // this frame
  bool buy = false;                     // the next save handed over spends a star in it, as a game's shop does
  Bytes last;                           // the last save handed over this visit (empty: none yet)
  uint32_t handStars = 0, flashStars = 0;   // the balance when last was handed over; when the last save that landed was
  const char* name() const override { return g->name(); }
  const gfx::Sprite& icon() const override { return g->icon(); }
  const char* store() const override { return g->store(); }
  uint32_t* stars = nullptr;            // the kid's balance, as the game was handed it
  void enter(const AppEnter& e) override {
    who = e.who->id; stars = e.stars; flashStars = e.stars ? *e.stars : 0; k = Disk::name(store(), shell::key('s', who)); last.clear();
    g->enter(e);
  }
  void update(uint32_t s, uint32_t ms, const Input& in) override { g->update(s, ms, in); }
  void render() override { if (g->surface() == SURFACE_RGB565) gfx565::target(g_fb); g->render(); }
  Surface surface() const override { return g->surface(); }
  bool quiz() const override { return g->quiz(); }
  QuizState quizState() const override { return g->quizState(); }
  Tint tint() const override { return g->tint(); }
  bool asleep() const override { return g->asleep(); }
  bool soundOn(uint32_t ms) override { return g->soundOn(ms); }
  bool takeSave(const void** d, size_t* n, bool allowed) override {
    const bool r = g->takeSave(d, n, allowed);
    if (r && *n) {
      if (buy) { stars::spend(stars, 1); buy = false; }
      handed = true; last.assign((const uint8_t*)*d, (const uint8_t*)*d + *n); handStars = stars ? *stars : 0;
    }
    return r;
  }
  bool saveUrgent() const override { return g->saveUrgent(); }
  bool wantsHome() override { return g->wantsHome(); }
  void leave() override { left = true; g->leave(); }
  void leaveAt(uint32_t ms, const char* why) override { left = true; g->leaveAt(ms, why); }
  const char* screenName() const override { return g->screenName(); }
  void debugPrint() override { g->debugPrint(); }
  void debugCmd(const char* c) override { g->debugCmd(c); }
  std::string k;                        // its save's key, for who
  const std::string& key() const { return k; }
};

struct World {
  const Room& room;
  Stats& st;
  chaos::Rng rng;
  Disk disk;
  Shell sh{};
  Spy spy[N_APPS];
  App* list[N_APPS];
  InputTracker touch;
  uint32_t now = START, ms = 1000;
  bool down = false; int fx = 80, fy = 80;
  int16_t gx = 0, gy = 0;                 // how the board is tilted
  uint32_t holdTo = 0;                    // the finger stays on the home sign until then
  bool known[MAX_PROFILES] = {};          // a kid whose record landed (we never delete one)
  std::string open;                       // the open game's save key, while one is open
  int openK = -1;                         // and its spy
  uint32_t fullUntil = 0, fullSince = 0;  // storage full from fullSince to fullUntil (ms; 0: not this life)
  int tries = 0, opens = 0;               // writes at the open game's key while full; games opened while full
  World(uint32_t seed, const Room& r, Stats& s) : room(r), st(s), rng(seed) {
    disk.rng = &rng; disk.st = &st; disk.room = &room; disk.who = this; disk.landed = onLand;
    for (int k = 0; k < N_APPS; k++) {
      spy[k].g = APPS[k]; list[k] = &spy[k];
      if (APPS[k]->store() && rng.pct(50)) disk.second.insert(APPS[k]->store());   // before any write: for good
    }
  }
  static void onLand(void* w, const std::string& k, const Bytes& v) { ((World*)w)->gameLanded(k, v); ((World*)w)->landed(k, v); }
  void gameLanded(const std::string& k, const Bytes& v);
  void landed(const std::string& k, const Bytes& v);
};

// ---------------------------------------------------------------- what is on flash
bool validRecord(const Disk& d, int id, shell::Record* out = nullptr) {
  const Bytes* v = d.get(Disk::name(shell::NS, shell::key('p', id)));
  shell::Record r;
  if (!v || !shell::loadRecord(v->data(), v->size(), r)) return false;
  if (out) *out = r;
  return true;
}
Spy* openSpy(World& w) { return w.open.empty() ? nullptr : &w.spy[w.openK]; }
// The open game's newest save landed: every star spent before it was handed over is on flash.
void World::gameLanded(const std::string& k, const Bytes& v) {
  if (Spy* o = openSpy(*this); o && k == o->key() && v == o->last) o->flashStars = o->handStars;
}

// A record with changed stars landed: what stars spent bought is in the open game's save, on flash already.
void World::landed(const std::string& k, const Bytes& v) {
  if (k.compare(0, strlen(shell::NS) + 2, std::string(shell::NS) + "/p") || v.size() != sizeof(shell::Record)) return;
  const int id = k.back() - '0';
  shell::Record was{}, now;
  memcpy(&now, v.data(), sizeof now);
  validRecord(disk, id, &was);   // still the old one: the store calls this before it keeps the new
  known[id] = true;
  Spy* s = openSpy(*this);
  if (!s || s->who != id || s->last.empty() || disk.pinned.count(s->key()) || now.stars == was.stars) return;
  st.starSaves++;
  const Bytes* game = disk.get(s->key());
  // Ahead: stars spent landed while the game's newest save, which holds what they bought, is not on flash. A full store
  // refuses a game's save and nothing else, so with the game in nvs2 the record's can still land: spends wait for the
  // save (Shell::flushApp); stars earned go anyway.
  // A save that landed holds every star spent before it was handed over, so only a balance under the one it was handed
  // at is ahead: stars earned since go anyway, and the record's write can come after a newer save the store refused.
  // shortcut: stars earned after that save can hide a spend that came later, until the harness counts spends apart.
  if ((!game || *game != s->last) && now.stars < was.stars && now.stars < s->flashStars) { st.starsAhead++; assert(!power::hard(room) && !room.full); }
}

// ---------------------------------------------------------------- fingers
// One frame of the loop: the clock moves, the shell runs. The frame's faults and hand-overs start afresh.
void tick(World& w, uint32_t dt, const Input& in) {
  w.ms += dt; w.now = START + (w.ms - 1000) / 1000;
  for (Spy& s : w.spy) s.handed = s.left = false;
  w.disk.faulted = false;
  w.sh.update(w.now, w.ms, in);
}
void frame(World& w, uint32_t dt = 33) {
  if (w.ms >= w.holdTo && w.rng.below(3) == 0) {
    w.down = !w.down;
    w.fx = w.rng.below(8) ? (int)w.rng.below(160) : 80; w.fy = w.fx == 80 ? 12 : (int)w.rng.below(160);
    if (w.down && w.fx == 80 && w.rng.pct(50)) w.holdTo = w.ms + ui::HOLD_MS + 100;   // a round's way out takes a hold
  }
  Input in = w.touch.step(w.down, w.fx, w.fy, w.ms + dt);
  if (w.rng.below(30) == 0) { w.gx = (int16_t)(w.rng.range(0, 2000) - 1000); w.gy = (int16_t)(w.rng.range(0, 2000) - 1000); }   // a hand tilts it about once a second: a new tilt every frame is a shake
  in.gx = w.gx; in.gy = w.gy; in.gz = -500;
  tick(w, dt, in);
  gfx565::target(g_fb);
  if (w.rng.pct(10)) w.sh.render();
  w.st.frames++;
}
void idle(World& w, uint32_t ms, uint32_t dt = 33) {
  for (const uint32_t end = w.ms + ms; w.ms < end;) tick(w, dt, w.touch.step(false, 80, 80, w.ms + dt));
}
void tap(World& w, int x, int y) {
  idle(w, 600);   // past the screen's fresh gate
  for (int i = 0; i < 3; i++) { w.ms += 33; w.sh.update(w.now, w.ms, w.touch.step(true, x, y, w.ms)); }
  w.ms += 33; w.sh.update(w.now, w.ms, w.touch.step(false, x, y, w.ms));
}

// ---------------------------------------------------------------- the checks
// The frame's game saves: each one handed over is on flash, unless a fault hit the frame (or it is a newer save's).
void handedLanded(World& w) {
  for (Spy& s : w.spy) {
    if (!(s.handed || s.left) || s.last.empty() || w.disk.faulted) continue;
    if (w.disk.pinned.count(s.key())) { w.st.newerKept++; continue; }
    const Bytes* v = w.disk.get(s.key());
    assert(v && *v == s.last);
  }
}
// Storage full: Info's line is the last game save's, and the shell backs off.
void infoLine(World& w) {
  assert(w.sh.savesFailing() == !w.disk.lastGameOk);
  if (!w.disk.refusing) return;
  const uint32_t span = (w.ms - w.fullSince) / 1000;
  assert(w.tries <= (w.opens + 1) * 8 + (int)(span / 300) * (w.opens + 1));   // 5, 10, ... 320 s, then every 320 s
}

// After a boot: every kid whose record landed is there.
void booted(World& w) {
  int valid = 0;
  for (int id = 0; id < MAX_PROFILES; id++) {
    const bool ok = validRecord(w.disk, id);
    valid += ok;
    if (w.known[id] && !ok) { w.st.profilesTorn++; assert(!power::hard(w.room)); w.known[id] = false; }
  }
  if (w.sh.profileCount() != valid) { w.st.profilesHidden++; assert(!power::hard(w.room)); }   // a read failed
  const char* s = w.sh.screenName();
  assert(!strcmp(s, "picker") || !strcmp(s, "new_name") || !strcmp(s, "new_avatar") || !strcmp(s, "setup_who"));
}

// ---------------------------------------------------------------- a life
void boot(World& w) {
  rebootGames();
  w.sh.~Shell(); new (&w.sh) Shell();
  w.open.clear(); w.down = false; w.touch = InputTracker{};
  w.st.boots++;
  w.sh.begin(w.disk, w.list, N_APPS, nullptr, APP_IDS);
}
// The life's fault, armed before its boot (a read fault hits the boot's loads).
void arm(World& w) {
  w.fullUntil = 0;
  if (w.room.readFail && w.rng.pct(70)) w.disk.failRead = w.disk.reads + (long)w.rng.below(16);
  if (w.room.cut && w.rng.pct(85)) w.disk.cutAt = w.disk.writes + (long)w.rng.below(60);
}
// A kid on the launcher: made new (while there is room and the seed says so), or picked on the picker.
bool pickKid(World& w) {
  const int n = w.sh.profileCount();
  if (n < MAX_PROFILES && (n == 0 || w.rng.pct(20))) {
    int id = 0;
    while (id < MAX_PROFILES - 1 && validRecord(w.disk, id)) id++;
    return w.sh.createProfile(NAMES[id], (uint8_t)w.rng.range(5, 11), "") >= 0;
  }
  const int rows = n + (n < MAX_PROFILES), i = (int)w.rng.below((uint32_t)n);
  const ui::Box kid = launcher::picker(i, rows);
  tap(w, kid.x + kid.w / 2, kid.y + kid.h / 2);
  return !strcmp(w.sh.screenName(), "launcher") || !strcmp(w.sh.screenName(), "news");
}
void openGame(World& w) {
  const int k = (int)w.rng.below(N_APPS);
  if (!w.sh.openApp(APPS[k]->store())) return;
  w.open = w.spy[k].key(); w.openK = k;
  if (w.fullUntil && w.ms < w.fullUntil) w.opens++;
}
// One frame of play and its checks; `quiet`: no finger (a kid watching, or away). False once a game was left.
bool step(World& w, uint32_t dt, bool quiet = false) {
  const uint64_t before = w.st.gameSaves;
  const bool inGame = !w.open.empty();
  if (quiet) idle(w, dt, dt); else frame(w, dt);
  if (inGame && w.disk.refusing) w.tries += (int)(w.st.gameSaves - before);
  handedLanded(w);
  infoLine(w);
  const Spy* s = openSpy(w);
  if (inGame && s && s->left) { w.open.clear(); return false; }
  return true;
}
// The spell itself: play goes on, now and then spending a star with a save that cannot land.
void playFull(World& w, const std::string& k) {
  stars::award(w.spy[w.openK].stars, 3);   // a round's pay, to spend in the spell
  while (w.ms < w.fullUntil && !w.disk.down) {
    if (w.open == k && w.rng.pct(2)) w.spy[w.openK].buy = true;
    step(w, w.rng.pct(50) ? 2000 : 33, w.rng.pct(50));
  }
}
// Storage full for a while in a game (the board keeps running), then room again: with the same game open, its save is
// on flash within the retries' longest wait (320 s), and Info's line is gone.
void fullSpell(World& w) {
  w.fullSince = w.ms; w.fullUntil = w.ms + w.rng.range(3000, 400000); w.tries = w.opens = 0;
  const std::string k = w.open;
  w.disk.refusing = w.disk.store(w.spy[w.openK].store()) | (w.rng.pct(30) ? Disk::NVS | Disk::NVS2 : 0);
  playFull(w, k);
  w.disk.refusing = 0;
  for (const uint32_t end = w.ms + 330000; w.ms < end && !w.disk.down && w.open == k;) step(w, 1000, true);
  Spy* s = openSpy(w);
  if (w.disk.down || w.open != k || !s || s->last.empty() || w.disk.pinned.count(k)) return;
  assert(w.disk.get(k) && *w.disk.get(k) == s->last && !w.sh.savesFailing());
}
void play(World& w, uint32_t ms) {
  const uint32_t end = w.ms + ms;
  while (w.ms < end && !w.disk.down) {
    if (w.room.full && !w.fullUntil && !w.open.empty() && w.rng.pct(1)) fullSpell(w);
    if (!w.open.empty() && !w.open.compare(0, 6, "crago/") && w.rng.permille(10)) w.sh.debugCmd("rich");   // stars to spend
    step(w, 33);
    const char* s = w.sh.screenName();
    if (w.open.empty() && !strcmp(s, "launcher") && w.rng.pct(10)) openGame(w);
    if (!strcmp(s, "picker") && !pickKid(w)) return;
  }
}
void life(World& w) {
  w.disk.boot();
  arm(w);
  boot(w);
  if (w.disk.down) return;   // the boot's own writes took the power
  booted(w);
  for (int visits = 0; visits < 4 && !w.disk.down; visits++) {
    const char* at = w.sh.screenName();
    if (!strcmp(at, "new_name") || !strcmp(at, "setup_who")) w.sh.createProfile(NAMES[0], 7, "");
    if (!strcmp(w.sh.screenName(), "picker") && !pickKid(w)) return;
    openGame(w);
    play(w, w.rng.range(2000, 40000));
  }
}

// Between two lives an older build is flashed over a newer one: one kid's save of one game is a version on (sealed).
// From then on that key is the newer build's, and no write may touch it.
void downgrade(World& w) {
  if (w.rng.pct(40)) return;
  std::vector<std::string> keys;
  for (const auto& kv : w.disk.kv)
    if (kv.first.compare(0, 4, "sys/") && kv.first.compare(0, strlen(shell::NS) + 1, std::string(shell::NS) + "/") &&
        os::save::sealed(kv.second.data(), kv.second.size()) && !w.disk.pinned.count(kv.first))
      keys.push_back(kv.first);
  if (keys.empty()) return;
  const std::string& k = keys[w.rng.below((uint32_t)keys.size())];
  Bytes& b = w.disk.kv[k];
  os::save::Head h{};
  os::save::sealed(b.data(), b.size(), &h);
  os::save::seal(b.data(), b.size(), h.magic, (uint16_t)(h.version + 1));
  w.disk.pinned.insert(k);
}

// ---------------------------------------------------------------- the sys keys, one writer at a time
// The key holds `was`; the writer puts `now` and the power goes at that write (lost or torn), or storage is full.
// The next boot's loader must read was, now, or (refused by its check) the shipped default: never a mix.
struct Writer {
  const char* name;
  void (*put)(Disk& d, uint32_t value);   // writes the value `value` stands for
  uint32_t (*get)(Disk& d);               // the loader, and what it read as such a value (DEFAULT: the default)
};
constexpr uint32_t DEFAULT = 0xFFFFFFFFu;
shell::Limits limitsOf(uint32_t v) { shell::Limits l; l.dailyMinutes = (uint16_t)(30 + v % 400); l.sessionMinutes = (uint16_t)(1 + v % l.dailyMinutes); return l; }
shell::PlayWindow windowOf(uint32_t v) { shell::PlayWindow w; w.startMinute = (uint16_t)(v % 1440); w.endMinute = (uint16_t)((v / 7 + 1 + w.startMinute) % 1440); if (w.endMinute == w.startMinute) w.endMinute = (uint16_t)((w.startMinute + 1) % 1440); return w; }
shell::PinLocks locksOf(uint32_t v) { shell::PinLocks l; for (int i = 0; i < shell::PIN_LOCKS; i++) l.lock[i] = {v * 13 + (uint32_t)i, (uint8_t)(v % 9), 0, (uint16_t)(v % 10000 + 1)}; return l; }
timezones::Settings zoneOf(uint32_t v) { return timezones::settings(v % 2 ? "Europe/Kyiv" : "America/New_York", v % 3 == 0); }
timezones::RtcJournal journalOf(uint32_t v) { return timezones::journal(1790000000u + v, 1790000000u + v * 3, v % 2); }
template <class T> bool same(const T& a, const T& b) { return !memcmp(&a, &b, sizeof a); }
template <class T> uint32_t which(const T& got, uint32_t a, uint32_t b, T (*of)(uint32_t), const T& dflt) {
  if (same(got, of(a))) return a;
  if (same(got, of(b))) return b;
  return same(got, dflt) ? DEFAULT : DEFAULT - 1;   // DEFAULT - 1: a value nobody wrote
}
uint32_t g_a, g_b;   // the writer's two values, for get()
template <class T> uint32_t raw(Disk& d, const char* key, T (*of)(uint32_t), bool (*valid)(const T&)) {
  T t{};
  if (d.load("sys", key, &t, sizeof t) != sizeof t || !valid(t)) return DEFAULT;   // refused by its check
  const uint32_t v = which(t, g_a, g_b, of, T{});
  return v == DEFAULT ? DEFAULT - 1 : v;
}
const Writer WRITERS[] = {
    {"limits", [](Disk& d, uint32_t v) { shell::saveLimits(d, limitsOf(v)); },
     [](Disk& d) { shell::Limits l = shell::loadLimits(d); return which(l, g_a, g_b, limitsOf, shell::Limits{}); }},
    {"stime", [](Disk& d, uint32_t v) { shell::saveLimitsOn(d, v % 2); },
     [](Disk& d) { const bool on = shell::loadLimitsOn(d); return on == (bool)(g_a % 2) ? g_a : on == (bool)(g_b % 2) ? g_b : DEFAULT - 1; }},
    {"window", [](Disk& d, uint32_t v) { shell::savePlayWindow(d, windowOf(v)); },
     [](Disk& d) { return which(shell::loadPlayWindow(d), g_a, g_b, windowOf, shell::PlayWindow{}); }},
    {"games", [](Disk& d, uint32_t v) { shell::saveGamesOff(d, v & 0xFFF); },
     [](Disk& d) { const uint32_t o = shell::loadGamesOff(d); return o == (g_a & 0xFFF) ? g_a : o == (g_b & 0xFFF) ? g_b : o ? DEFAULT - 1 : DEFAULT; }},
    {"pinlock", [](Disk& d, uint32_t v) { shell::savePinLocks(d, locksOf(v)); },
     [](Disk& d) { return which(shell::loadPinLocks(d), g_a, g_b, locksOf, shell::PinLocks{}); }},
    {"tz", [](Disk& d, uint32_t v) { const auto z = zoneOf(v); d.save("sys", "tz", &z, sizeof z); },
     [](Disk& d) { return raw<timezones::Settings>(d, "tz", zoneOf, timezones::validSettings); }},
    {"rtc_clock", [](Disk& d, uint32_t v) { const auto j = journalOf(v); d.save("sys", "rtc_clock", &j, sizeof j); },
     [](Disk& d) { return raw<timezones::RtcJournal>(d, "rtc_clock", journalOf, timezones::validJournal); }},
};
// `was` and `now` differ in whatever a loader reads (the one-byte switches: on and off).
void sysWriter(World& w) {
  const Writer& k = WRITERS[w.rng.below(sizeof WRITERS / sizeof WRITERS[0])];
  Disk d; d.rng = &w.rng; d.st = &w.st; d.room = &w.room;
  g_a = w.rng.range(1, 100000) * 2; g_b = g_a + 1 + 2 * w.rng.below(1000);
  k.put(d, g_a);
  assert(k.get(d) == g_a);
  d.boot();
  if (w.room.cut) d.cutAt = d.writes;
  else if (w.room.full) d.refusing = Disk::NVS;   // sys is in nvs
  k.put(d, g_b);
  w.st.sysCuts++;
  d.boot();
  const uint32_t got = k.get(d);
  if (!w.room.torn) { assert(got == (w.room.cut || w.room.full ? g_a : g_b)); return; }   // lost or refused: the old value
  if (got == g_a || got == g_b || got == DEFAULT) return;   // DEFAULT: its check refused the torn blob, as documented
  w.st.sysMixed++;   // half the old value and half the new: a blob with no check
  if (getenv("CHAOS_TRACE")) fprintf(stderr, "sys/%s: a torn write read back as a value nobody set\n", k.name);
  assert(!power::hard(w.room));
}

// ---------------------------------------------------------------- telemetry's flash log
// Events carry an id ("i"); the model knows which are on flash for sure (a save with no fault since they were
// recorded) and which were sent for sure (dropped, then such a save wrote the log's 'A').
uint32_t g_utc = 1794817800u;
uint32_t utcNow() { return g_utc; }
struct Log {
  power::Flash flash;
  telemetry::Queue* q = nullptr;
  std::vector<long> ram, durable, sending;   // in the queue; on flash for sure; dropped, its 'A' not yet sure
  std::set<long> sent;                       // sent for sure: never again
  long next = 0;
  ~Log() { delete q; }
};
std::vector<long> queued(telemetry::Queue& q) {
  static char body[1 << 18]; int taken = 0;
  std::vector<long> ids;
  if (!q.size()) return ids;
  q.batch(body, sizeof body, &taken);
  assert(taken == q.size());   // every event fits in one body here
  for (const char* p = body; (p = strstr(p, "\"i\":")); p += 4) ids.push_back(strtol(p + 4, nullptr, 10));
  return ids;
}
// What came back from the log at a boot: in order and once; nothing sent for sure; everything on flash for sure that was
// not being sent (the ring taking its oldest sector is by design). A failed read of the log excuses the last two.
void logBack(World& w, Log& g, const std::vector<long>& got) {
  const bool trace = getenv("CHAOS_TRACE") != nullptr;
  for (size_t i = 0; i < got.size(); i++) {
    assert(!i || got[i] > got[i - 1]);
    if (!g.sent.count(got[i])) continue;
    w.st.eventsResent++;
    if (trace) fprintf(stderr, "event %ld sent, back after a boot (log read failed: %d)\n", got[i], g.flash.faulted);
    assert(!power::hard(w.room) && w.room.readFail);   // a read failed at this boot or an earlier one
  }
  if (g.flash.erases > (int)power::Flash::SECTORS) return;
  for (long id : g.durable) {
    const bool back = std::find(got.begin(), got.end(), id) != got.end();
    const bool going = std::find(g.sending.begin(), g.sending.end(), id) != g.sending.end();   // its 'A' may have landed
    if (back || going) continue;
    w.st.eventsLost++;
    if (trace) fprintf(stderr, "event %ld on flash, not back after a boot (log read failed: %d)\n", id, g.flash.faulted);
    assert(!power::hard(w.room) && w.room.readFail);
  }
}
void bootLog(World& w, Log& g, uint32_t bootId) {
  delete g.q; g.q = new telemetry::Queue();
  g.q->begin(utcNow, "1.2.3", bootId);
  telemetry::Config c; assert(telemetry::parseConfig("posthog https://h.example phc_k", c));
  for (int i = 0; i < 8; i++) { c.device[i] = (uint8_t)(i + 1); c.salt[i] = (uint8_t)(0x40 + i); }
  g.q->configure(c);
  g.flash.boot();
  if (w.room.readFail && w.rng.pct(30)) g.flash.failRead = g.flash.reads + (long)w.rng.below(40);
  if (w.room.cut && w.rng.pct(60)) g.flash.cutAt = g.flash.ops + (long)w.rng.below(30);
  g.flash.refusing = w.room.full && w.rng.pct(20);
  g.q->restore(&g.flash);
  if (getenv("CHAOS_TRACE")) fprintf(stderr, "log boot %u: cut at op %ld (now %ld), read fault at %ld, full %d; %d back\n", bootId,
                                     g.flash.cutAt, g.flash.ops, g.flash.failRead, g.flash.refusing, g.q->size());
  const std::vector<long> got = queued(*g.q);
  logBack(w, g, got);
  g.ram = got; g.durable = got; g.sending.clear();
}
void logStep(World& w, Log& g) {
  const uint32_t r = w.rng.below(100);
  g_utc += w.rng.range(1, 90);
  if (r < 50) {
    const telemetry::Prop p[] = {telemetry::P("game", "racing"), telemetry::P("i", g.next)};
    g.q->record("game_heartbeat", p, 2); g.ram.push_back(g.next++); w.st.events++;
  } else if (r < 75) {
    g.flash.faulted = false;
    g.q->save();
    if (getenv("CHAOS_TRACE")) fprintf(stderr, "log save%s, %zu queued, %zu sending\n", g.flash.faulted ? " (fault)" : "", g.ram.size(), g.sending.size());
    if (g.flash.faulted) return;
    g.durable = g.ram;
    g.sent.insert(g.sending.begin(), g.sending.end()); g.sending.clear();
  } else if (r < 90 && !g.ram.empty()) {
    const int n = (int)w.rng.range(1, (uint32_t)g.ram.size());   // the body went out and was accepted
    g.q->drop(n);
    g.sending.insert(g.sending.end(), g.ram.begin(), g.ram.begin() + n);
    g.ram.erase(g.ram.begin(), g.ram.begin() + n);
  }
}
void telemetryLog(World& w) {
  Log g; g.flash.rng = &w.rng; g.flash.st = &w.st; g.flash.torn = w.room.torn;
  bootLog(w, g, 1);
  for (uint32_t boot = 2, step = 0; step < 400 && boot < 12; step++) {
    logStep(w, g);
    if (g.flash.down || w.rng.pct(3)) bootLog(w, g, boot++);
  }
}

// ---------------------------------------------------------------- a seed
void trace(const World& w) {
  if (!getenv("CHAOS_TRACE")) return;
  fprintf(stderr, "room %s: %llu boots, %llu writes, screen %s, kids %d\n", w.room.name, (unsigned long long)w.st.boots,
          (unsigned long long)w.disk.writes, w.sh.screenName(), w.sh.profileCount());
  for (const auto& kv : w.disk.kv) fprintf(stderr, "  %s: %zu bytes%s\n", kv.first.c_str(), kv.second.size(), w.disk.pinned.count(kv.first) ? " (newer)" : "");
}
void seed(uint32_t seed, const Room& room, Stats& st) {
  World w(seed, room, st);
  if (w.rng.pct(70)) shell::saveLimitsOn(w.disk, false);   // most seeds: no rest stops the play
  for (int lives = (int)w.rng.range(2, 4), i = 0; i < lives; i++) {
    life(w);
    downgrade(w);
    w.ms += 1000; w.now += (uint32_t)w.rng.range(60, 20000);   // unplugged a while
  }
  w.disk.boot();   // the last boot, with nothing going wrong
  boot(w);
  booted(w);
  trace(w);
  for (int i = 0; i < 4; i++) sysWriter(w);
  telemetryLog(w);
}
void tell(const Stats& s) {
  auto u = [](uint64_t v) { return (unsigned long long)v; };
  printf("; %llu boots, %llu frames, %llu writes landed (%llu game saves tried), %llu cuts (%llu torn), %llu refused, "
         "%llu reads failed (nvs2: %llu writes, %llu cuts, %llu torn, %llu refused, %llu reads failed), %llu sys writes cut, %llu events, %llu flash writes (%llu cut), %llu star records, %llu newer saves kept; outcomes: %llu kids lost to a "
         "torn record, %llu boots missing a kid, %llu saves written over unread, %llu stars ahead of their save, "
         "%llu sys values mixed, %llu events lost, %llu sent again\n",
         u(s.boots), u(s.frames), u(s.writes), u(s.gameSaves), u(s.cuts), u(s.torn), u(s.refused), u(s.readFails),
         u(s.writes2), u(s.cuts2), u(s.torn2), u(s.refused2), u(s.readFails2),
         u(s.sysCuts), u(s.events), u(s.flashWrites), u(s.flashCuts), u(s.starSaves), u(s.newerKept), u(s.profilesTorn), u(s.profilesHidden),
         u(s.overwroteUnread), u(s.starsAhead), u(s.sysMixed), u(s.eventsLost), u(s.eventsResent));
}
}  // namespace

// Seeds that once failed, replayed strict first: a kid's unread record handed to a new kid (5), a failed log read
// dropping the rest of its sector (8, 1).
const chaos::Fixed FIXED[] = {{5, "readfail"}, {8, "readfail"}, {1, "readfail"}};
int main(int argc, char** argv) {
  gfx565::target(g_fb);
  return chaos::sweep(argc, argv, 12, power::ROOMS,
                      chaos::Job<power::Room, power::Stats>{seed, tell, FIXED, (int)(sizeof FIXED / sizeof *FIXED)});
}
