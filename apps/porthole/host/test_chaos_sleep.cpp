// Sleep, wake and brown-out at random points, seeded and replayable (host/chaos.h's sweep). A model of the board's loop
// drives the real Shell, every game, WakeGate, ActivityTracker, shell::backlightFor/sleepFor and battery::Gauge in the
// order firmware/main.cpp's loop() does: a seeded finger taps, holds, double-taps and puts the board down for minutes
// or hours; it dims, darkens, light-sleeps (the loop stops and the clocks jump), wakes on a touch, is plugged in or out
// while asleep, and loses power (the switch, or a cell sagging to brown-out) at any moment, asleep or awake. Checked:
//   - the touch that wakes a dark glass never reaches the shell, and the screen does not change until a touch passes;
//   - a sleep adds no play time (the shell's dt after a jump), and nothing runs while asleep (the loop is stopped);
//   - every game save is on flash when the board sleeps (a power cut while asleep loses nothing);
//   - with a computer on its USB it never sleeps and the bolt never goes, also when the chip loses sight of it for moments;
//   - the percent shown moves by the Gauge's documented rules: a step a minute awake (but once to the reading's own as
//     the cable comes out after a boot on the charger), never up across a sleep without a charger, up by no more than a
//     charge could add with one, no bolt without a charger, and no bolt missing while one charges.
// The board's own sleep (board::sleepUntilWoken, the RC clock's drift, NVS) is not here: this models its effect.
// Run: make test (the fast set), make chaos (the sweep); replay: build/host/test_chaos_sleep --seed N --profile ROOM
#include "host/check.h"
#include "host/chaos.h"
#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "battery.h"
#include "gfx.h"
#include "games/apps.h"
#include "input.h"
#include "profiles.h"
#include "shell.h"
#include "system.h"
#include "usb_host.h"

namespace {

// One room: where the board starts, and what the world does to it.
enum Start : uint8_t { AT_GAME, AT_PAD, AT_DEMO, AT_UPDATE };
struct Room {
  const char* name;
  Start start;
  int noiseMv;      // each battery reading +- up to this
  int plugPct;      // % of put-downs that plug the charger in or pull it out (often while asleep)
  int cutPct;       // % of put-downs that end in the power switch (asleep or awake)
  int flakyPct;     // % of flash writes that do not land (a worn or full flash)
  int socLo, socHi; // the cell's charge at the start, %
  bool hard;        // every outcome fails (clean rooms); else the excusable ones are counted
  uint32_t restLo = 4100, restHi = 4100;   // where the cell's full rests, mV: the sweep's cells were all 4100 until one board's was 4150
  bool computer = false;   // the cable goes to a computer, which the chip loses sight of for moments
};
constexpr Room ROOMS[] = {
    {"clean",   AT_GAME,   0,  0,  0,  0, 30, 90, true},
    {"game",    AT_GAME,   5, 20, 10,  0,  5, 95, true},
    {"pad",     AT_PAD,    5, 20, 10,  0,  5, 95, true},
    {"demo",    AT_DEMO,   5, 20, 10,  0,  5, 95, true},
    {"update",  AT_UPDATE, 5, 20, 10,  0,  5, 95, true},
    {"charger", AT_GAME,   5, 60,  5,  0,  2, 99, true},
    {"lowbat",  AT_GAME,   5, 10,  0,  0,  1,  6, true},
    {"flaky",   AT_GAME,   5, 20, 20, 30,  5, 95, false},
    {"noisy",   AT_GAME,  30, 20, 10,  0,  5, 95, false},
    {"cells",   AT_GAME,   5, 40, 10,  0, 40, 99, true, 4080, 4170},
    {"cellsup", AT_UPDATE, 5, 40, 10,  0, 40, 99, true, 4080, 4170},
    {"computer", AT_GAME,  5, 60,  5,  0,  2, 99, true, 4100, 4100, true},
};

struct Stats {   // all uint64_t (chaos::forked adds them up)
  uint64_t frames = 0, sleeps = 0, holds = 0, cuts = 0, brownouts = 0, plugs = 0, refused = 0;
  uint64_t unsaved = 0, falseBolts = 0, wakeJumps = 0, staleBolts = 0, lostBolts = 0, noiseDrops = 0, swallowed = 0;   // outcomes: counted in soft rooms, fail in hard ones
};

// NVS in memory; it survives a power cut. Writes fail at the room's rate.
struct Flash : shell::Store {
  std::map<std::string, std::vector<uint8_t>> e;
  chaos::Rng* rng = nullptr; int flakyPct = 0; uint64_t* refused = nullptr;
  size_t load(const char* ns, const char* key, void* buf, size_t max) override {
    auto i = e.find(std::string(ns) + "/" + key);
    if (i == e.end() || i->second.size() > max) return 0;
    memcpy(buf, i->second.data(), i->second.size());
    return i->second.size();
  }
  bool save(const char* ns, const char* key, const void* data, size_t len) override {
    if (flakyPct && rng->pct(flakyPct)) { (*refused)++; return false; }
    const uint8_t* b = (const uint8_t*)data;
    e[std::string(ns) + "/" + key] = std::vector<uint8_t>(b, b + len);
    return true;
  }
  void erase(const char* ns, const char* key) override { e.erase(std::string(ns) + "/" + key); }
};

// The wireless updater, as the shell sees it: idle, or (the update room) a download running for a while.
struct Sys final : shell::System {
  bool downloading = false; uint8_t pct = 0;
  void info(shell::SysInfo& o) override { o = {}; o.version = "0.45.0"; }
  shell::UpdStatus status() override {
    shell::UpdStatus s{}; if (downloading) { s.state = shell::UP_DOWNLOADING; s.pct = pct; } return s;
  }
  void checkNow() override {}
  void restart() override {}
  shell::Channel channel() override { return shell::CH_STABLE; }
  void setChannel(shell::Channel) override {}
  bool startScan() override { return false; }
  int scanResult(shell::Network*, int) override { return 0; }
  bool startTest(const char*, const char*) override { return false; }
  int testResult() override { return 0; }
  bool saveWifi(const char*, const char*) override { return false; }
};

// The cell: its charge, and the voltage the ADC reads under the board's load, with the charger's lift on top.
struct Cell {
  float soc = 50;   // %, of the charger's full
  uint16_t rest = 4100;   // the full at rest: 4100 mV on most boards, 4150 on one (battery events, 2026-11-30)
  bool plugged = false; uint32_t fullSince = 0, taper = 1800;   // from fullSince (a plugged cell reached 100) the charger tapers for `taper` s, then stops
  int lift = 90, sag = 40, noise = 0;
  bool real = false;        // the rooms of cells that rest high: the taper from when it filled, and top-ups. The older rooms' seeds keep theirs
  uint32_t topUp = 0;       // after the taper the charger tops the cell up for TOP_S, every `topUp` s
  int drift = 0;   // mV in two minutes the reading falls over the taper's last 20 minutes (boards: 1-2 mV a minute)
  // The resting voltage for a charge: the Gauge's own curve, inverted (it maps `rest` to 100). Unrounded: a whole percent
  // is 68 mV at the empty end, which would fall as one step, like a cable coming out.
  uint16_t ocv(float soc) const {
    uint16_t lo = 3270, hi = rest;
    while (lo < hi) { const uint16_t mid = (uint16_t)((lo + hi) / 2); if (battery::percentF(mid) * 100 / battery::percentF(rest) < soc) lo = (uint16_t)(mid + 1); else hi = mid; }
    return lo;
  }
  bool charging(uint32_t utc) const { return plugged && (soc < 100 || utc - fullSince < taper); }
  int quietMv(bool lit, uint32_t utc) const { return ocv(soc) - (lit ? sag : 0) + (charging(utc) || toppingUp(utc) ? lift - fallen(utc) : 0); }
  static constexpr uint32_t TOP_S = 1800;
  bool toppingUp(uint32_t utc) const { return topUp && plugged && !charging(utc) && (utc - fullSince - taper) % topUp >= topUp - TOP_S; }
  int fallen(uint32_t utc) const {
    const uint32_t in = utc - fullSince, from = taper > 1200 ? taper - 1200 : 0;
    return soc >= 100 && in > from && in < taper ? drift * (int)(in - from) / 120 : 0;
  }
  uint16_t mv(bool lit, uint32_t utc, chaos::Rng& rng) const {
    return (uint16_t)(quietMv(lit, utc) + (noise ? (int)rng.range(0, 2 * (uint32_t)noise) - noise : 0));
  }
  void age(uint32_t secs, bool lit, bool asleep, uint32_t utc) {   // a lit board ~1 % in 5 min, asleep ~1 % in 8 h
    if (plugged && soc < 100) { soc += (float)secs / 72; if (soc >= 100) { fullSince = real ? utc + secs - (uint32_t)((soc - 100) * 72) : utc; soc = 100; } return; }
    if (plugged) return;
    soc -= (float)secs / (asleep ? 28800.0f : lit ? 300.0f : 1800.0f);
    if (soc < 0) soc = 0;
  }
};

constexpr uint32_t START_UTC = 1797000000u - 1797000000u % 86400u + 15 * 3600;   // mid-afternoon, in the play window
constexpr uint32_t BATTERY_MS = 10000;
constexpr uint16_t BROWNOUT_MV = 3300;   // the regulator lets go about here under load

struct Board {
  const Room& room; Stats& st; chaos::Rng rng, own;   // own: what came after the seeds were filed, so they keep their draws
  Flash flash; Sys sys; Cell cell; UsbHost usb; uint32_t quietUntil = 0;
  std::unique_ptr<Shell> sh;
  WakeGate gate; InputTracker input; ActivityTracker act; battery::Gauge gauge;
  uint32_t ms = 1000, utc = START_UTC, nextBattery = 0;   // ms: millis(), which counts through light sleep as on the board
  uint8_t backlight = 100, batPct = 0; bool sleepAsked = false, charged = false;   // charged: a charger since boot
  battery::Reading shown{}; uint32_t bootUtc = 0; bool sleptSince = false, plugSince = false, settled = false, cableOut = false;
  uint32_t sleptGap = 0, unplugUtc = 0, highUtc = 0, rests = 0;   // rests: long sleeps off the charger since a cable moved; highUtc: when the cell last read over the full with no charger
  uint32_t evenFrom = 0; bool evenBolt = false;   // since the last boot, wake, cable or backlight step: when, and a bolt in the taper
  uint32_t playDay = 0, playSec = 0, litMs = 0;   // the kid's play today as stored at the last sleep, and time since that could count
  // The waking touch: from the frame it lands until a touch reaches the shell, the screen stays what it was.
  bool waking = false; char wakeScreen[24] = "";

  Board(uint32_t s, const Room& r, Stats& stats) : room(r), st(stats), rng(chaos::stream(s)), own(rng) {
    flash.rng = &rng; flash.refused = &st.refused;
    cell.soc = (float)rng.range((uint32_t)r.socLo, (uint32_t)r.socHi);
    cell.lift = (int)rng.range(60, 120); cell.sag = (int)rng.range(10, 70);   // the backlight and a game: ~60 mV at 100 % (battery events, 2026-11-28 on)
    cell.noise = r.noiseMv; flash.flakyPct = r.flakyPct;
    cell.plugged = r.plugPct && rng.pct(30);
    own = rng;
    cell.taper = own.range(10, 120) * 60;
    cell.rest = (uint16_t)own.range(r.restLo, r.restHi);
    cell.real = r.restLo != r.restHi;
    if (cell.real) cell.topUp = own.range(4, 14) * 3600;
    if (cell.real) cell.drift = (int)own.range(0, 3);   // 2 mV a minute with the noise on top is the stop step to the gauge
  }
  void uneven() { evenFrom = utc; evenBolt = false; }
  uint32_t now() const { return utc; }   // local = UTC here: time zones are the time-chaos sweep's
};

bool hard(const Board& b) { return b.room.hard || chaos::strict(); }

// ------------------------------------------------------------------ the board's loop (firmware/main.cpp's order)
void readBattery(Board& b);
// The chip's answer to "is a computer there", as batteryTick asks it: with the cable in, a no for up to 2 s now and then.
void askUsb(Board& b) {
  if (!b.room.computer) return;
  if (b.usb.here() && !b.usb.unsure() && b.own.permille(5)) b.quietUntil = b.ms + b.own.range(1, 2000);
  b.usb.step(b.cell.plugged && !os::before(b.ms, b.quietUntil), b.ms);
}
void powerOn(Board& b) {
  b.sh.reset(new Shell());
  b.sh->begin(b.flash, APPS, N_APPS, &b.sys, APP_IDS);
  b.gate = WakeGate(); b.input = InputTracker(); b.act = ActivityTracker(); b.gauge = battery::Gauge();
  b.gauge.seed(b.batPct);
  b.gauge.load(b.utc, 100);   // lit from the start (the firmware: dark until its first frame lights it)
  b.backlight = 100; b.sleepAsked = false; b.charged = b.cell.plugged; b.bootUtc = b.utc; b.nextBattery = b.ms;
  b.shown = {}; b.sleptSince = b.plugSince = b.settled = b.cableOut = false; b.rests = 0; b.waking = false; b.uneven();
  b.act.step(Input{}, true, b.ms);
  b.usb = UsbHost(); b.quietUntil = b.ms; askUsb(b);
  readBattery(b);
}

bool sleepQuiet(const Board& b) { return b.sleepAsked && b.gate.quieting(b.ms); }
uint32_t lightIdle(const Board& b) { return b.sh->keepLit() && !b.sleepAsked ? 0 : b.act.idleMs(b.ms); }

// The bolt: never without a charger since boot, and never half an hour after an unplug (findings 1 and 3 of the
// 2026-12-09 sleep sweep). A noisy ADC (the noisy room, +-30 mV) can pass for either, so it is counted there.
constexpr uint32_t RESTED_S = 5 * 3600;   // over the gauge's fill time and FLOAT_S for a cell this full
// A cell that rests over the full, not learned yet, reads as one its charger holds: two long sleeps off it tell (under
// HELD_MV), or half an hour lit. One is enough to end a bolt from before it.
bool mayHold(const Board& b, const battery::Reading& r) {
  if (!b.highUtc || b.utc - b.highUtc > 1800) return false;
  if (b.backlight && b.utc - b.evenFrom > 1800) return false;
  const bool past = b.sleptSince && b.shown.charging && b.sleptGap >= RESTED_S + (100u - b.shown.pct) * 72;   // #670's night
  return (b.rests < 2 && !past) || r.mv >= battery::Gauge::HELD_MV;
}
void checkBolt(Board& b, const battery::Reading& r) {
  if (b.cell.plugged) b.rests = 0;
  if (b.cell.ocv(b.cell.soc) + b.cell.noise + 5 >= b.gauge.full() + battery::Gauge::ABOVE_MV) b.highUtc = b.utc;
  if (b.room.computer && b.cell.plugged) assert(r.charging);   // power known for sure: no blink
  if (!r.charging) return;
  if (!b.charged) { b.st.falseBolts++; assert(b.room.noiseMv && !chaos::strict()); }
  if (!b.cell.plugged && b.utc - b.unplugUtc > 1800) {
    b.st.staleBolts++;
    const bool fails = hard(b) && !mayHold(b, r);
    if (fails) fprintf(stderr, "bolt: still on %u s after the unplug\n", b.utc - b.unplugUtc);
    assert(!fails);
  }
}
// The full in use: never ABOVE_MV over where this cell rests (or the default). A charger's voltage learned as one reads
// low for good. (Under ABOVE_MV finished() cannot tell the two apart.)
void checkFull(const Board& b) {
  const int most = std::max((int)battery::FULL_DEFAULT_MV, (int)b.cell.rest) + battery::Gauge::ABOVE_MV + b.cell.noise;
  if (b.gauge.full() <= most || !hard(b)) return;
  fprintf(stderr, "full: %u mv, the cell rests at %u\n", b.gauge.full(), b.cell.rest);
  assert(b.gauge.full() <= most);
}
// The bolt while a charger charges: on, once the board has been awake at one brightness for EVEN_S (the gauge decides on
// ten-minute trends, and the flat parts of the curve take it two). In the taper only the voltage tells: over the full
// keeps a bolt seen in that time, over any resting cell (HELD_MV) brings it on.
constexpr uint32_t EVEN_S = 1800;
void checkBoltOn(Board& b, const battery::Reading& r) {
  const bool taper = b.cell.soc >= 100;
  b.evenBolt = b.evenBolt || (taper && r.charging);
  if (r.charging || !b.cell.charging(b.utc) || b.utc - b.evenFrom < EVEN_S) return;
  const int over = b.evenBolt ? std::max(battery::FULL_DEFAULT_MV, b.gauge.full()) + battery::Gauge::ABOVE_MV : battery::Gauge::HELD_MV;
  if (taper && b.cell.quietMv(b.backlight > 0, b.utc) - b.cell.noise < over) return;
  b.st.lostBolts++;
  if (hard(b)) fprintf(stderr, "bolt: off %u s into an even charge, cell %.0f%%, %u mv\n", b.utc - b.evenFrom, (double)b.cell.soc, r.mv);
  assert(!hard(b));
}
// Across a sleep: down to the resting cell, up only by what a charge could add (or full: a charge done asleep).
void checkWake(Board& b, const battery::Reading& was, const battery::Reading& r) {
  const int up = (int)r.pct - (int)was.pct;
  const bool charge = b.plugSince || was.charging;   // a charger on it, or the Gauge still thought so (an unplug unseen)
  const int could = charge ? (int)(b.sleptGap / 72) + 1 : 0;
  if (up <= 0 || (charge && (up <= could || r.pct >= 99))) return;
  b.st.wakeJumps++;
  if (hard(b)) fprintf(stderr, "wake: %u%% -> %u%% after %u s, charger %d, bolt before %d\n", was.pct, r.pct, b.sleptGap, b.plugSince, was.charging);
  assert(!hard(b));   // a noisy reading can look like a charger (the noisy room)
}
// Once a boot, the drop as the cable comes out takes the percent to the reading's own. Never without a charger since
// boot, but in the noisy room, where noise can pass for the drop (as for a bolt, above).
bool cableOut(Board& b, int up, const battery::Reading& r) {
  if (b.cableOut || up >= -1 || r.pct != battery::percent(r.mv, b.gauge.full())) return false;
  return b.cableOut = b.charged || !hard(b);
}
// The noisy room's +-30 mV (boards read within ~5) passes for a plug-in at a wake, then for a charge done in a night
// asleep (100 %), then for the cable coming out: the percent drops to the reading's at once (seeds 33641 and 99683). The
// Gauge telling that from a real charge would miss real plug-ins, whose lift starts at 60 mV, so it is counted here.
bool noiseDrop(Board& b, int up, const battery::Reading& r) {
  if (b.room.noiseMv < 30 || chaos::strict() || up >= -1 || r.pct != battery::percent(r.mv, b.gauge.full())) return false;
  b.st.noiseDrops++;
  return true;
}
// Awake: a step a minute, or full, or one of the two corrections after a boot.
bool awakeStep(Board& b, const battery::Reading& was, const battery::Reading& r) {
  const int up = (int)r.pct - (int)was.pct;
  const bool seedOff = !b.settled && up < -battery::Gauge::SEED_OFF;   // the settle's end drops a seed far over the cell
  b.settled = true;
  return (up <= 1 && up >= -1) || seedOff || cableOut(b, up, r) || noiseDrop(b, up, r) || r.pct == 100 || (was.pct == 100 && r.pct == 99);
}
// The rules the percent on screen keeps (os/battery.h), from the last reading to this one.
void checkShown(Board& b, const battery::Reading& r) {
  const battery::Reading was = b.shown;
  assert(r.pct <= 100 && (r.minutesLeft == -1 || (r.minutesLeft >= 1 && r.minutesLeft <= 30000)));
  checkBolt(b, r);
  checkBoltOn(b, r);
  checkFull(b);
  if (!was.present() || !r.present() || b.utc < b.bootUtc + battery::SETTLE_S) return;   // the settle takes readings as they are
  if (b.sleptSince && b.sleptGap >= battery::Gauge::GAP_S) { checkWake(b, was, r); return; }   // shorter reads as awake
  assert(awakeStep(b, was, r));
}
void readBattery(Board& b) {
  b.gauge.powered(b.usb.here());
  b.gauge.sample(b.utc, b.cell.mv(b.backlight > 0, b.utc, b.rng));
  const battery::Reading r = b.gauge.now();
  static const bool trace = getenv("CHAOS_TRACE");
  if (trace)
    fprintf(stderr, "battery utc=+%u mv=%u pct=%u charging=%d left=%d soc=%.1f plugged=%d lit=%d slept=%d\n", b.utc - START_UTC, r.mv,
           r.pct, r.charging, r.minutesLeft, (double)b.cell.soc, b.cell.plugged, b.backlight > 0, b.sleptSince);
  checkShown(b, r);
  b.shown = r; b.sleptSince = b.plugSince = false;
  if (r.present() && !b.gauge.lifted(b.batPct) && (r.pct + 2) / 5 != (b.batPct + 2) / 5) b.batPct = r.pct;   // keepPct: NVS "sys"/"batpct"
}

void dimWhenIdle(Board& b, uint8_t want) {
  if (want == b.backlight) return;
  if (b.backlight == 0) b.sh->woke(b.ms);
  b.backlight = want; b.uneven();
  b.gauge.load(b.utc, want);
}

// The kid's play today, as the profile record on flash has it (false: no kid, or demo mode's guest in RAM).
bool storedPlay(Board& b, uint32_t& day, uint32_t& sec) {
  shell::Record r;
  uint8_t blob[sizeof r];
  const size_t n = b.flash.load("porthole", shell::key('p', 0), blob, sizeof blob);   // the kid is profile 0
  if (b.sh->demo() || !shell::loadRecord(blob, n, r)) return false;
  day = r.playDay; sec = r.dayPlaySec;
  return true;
}
// A sleep is no play: since the last one, today's play grew by no more than the time that counts (lit, or a minute past the
// last touch or move) plus the minute a record waits for its checkpoint.
void checkPlay(Board& b) {
  uint32_t day, sec;
  if (!storedPlay(b, day, sec)) return;
  if (day == b.playDay && sec > b.playSec + b.litMs / 1000 + 70) {
    fprintf(stderr, "play: %u s today after a sleep, %u s before, counting %u s since\n", sec, b.playSec, b.litMs / 1000);
    assert(false);
  }
  b.playDay = day; b.playSec = sec; b.litMs = 0;
}

// The open game, if the screen is one of a game's (null on the shell's own screens).
App* inGame(const Board& b) {
  for (int k = 0; k < N_APPS; k++) if (!strcmp(APPS[k]->screenName(), b.sh->screenName())) return APPS[k];
  return nullptr;
}

// Every game's save is on flash: what it would write now is what is stored (nothing, or the same bytes).
void checkSaved(Board& b) {
  if (b.sh->demo()) return;   // demo mode keeps its guest in RAM by design
  App* app = inGame(b);   // only the open game has anything unwritten (closing one writes it)
  const void* data = nullptr; size_t len = 0;
  if (!app || !app->takeSave(&data, &len, true) || !len) return;
  uint8_t stored[shell::BLOB_MAX];
  if (b.flash.load(app->store(), shell::key('s', 0), stored, sizeof stored) == len && !memcmp(stored, data, len)) return;
  b.st.unsaved++;
  if (!b.room.flakyPct) fprintf(stderr, "sleep: %s's save is not on flash (screen %s)\n", app->name(), b.sh->screenName());
  assert(b.room.flakyPct && !chaos::strict());   // excusable only where the flash refused the write
}

void cable(Board& b, uint32_t utc) {
  b.cell.plugged = !b.cell.plugged; b.uneven(); b.st.plugs++;
  if (!b.cell.plugged) b.unplugUtc = utc;
  b.charged = b.charged || b.cell.plugged; b.plugSince = b.plugSince || b.cell.plugged;
}
// board::sleepUntilWoken: the loop stops; the clocks run on for `gap` seconds; the cell rests (and charges if plugged).
void lightSleep(Board& b, uint32_t gap) {
  assert(!b.room.computer || !b.cell.plugged);   // it would stop the chip's USB
  b.sleepAsked = false;
  readBattery(b);   // "sleep", at the dark load
  checkSaved(b);
  checkPlay(b);
  b.sh->suspend();
  b.st.sleeps++;
  const bool off = !b.cell.plugged;
  const uint32_t before = b.cell.real && gap > 1 && b.own.pct(25) ? b.own.range(1, gap - 1) : 0;   // the cable moves this far in
  if (before) { b.cell.age(before, false, true, b.utc); cable(b, b.utc + gap); b.cableOut = b.cableOut && !b.cell.plugged; }   // the gauge can tell only from the wake on
  b.cell.age(gap - before, false, true, b.utc + before);
  b.ms += gap * 1000; b.utc += gap;
  if (off && !b.cell.plugged && gap >= RESTED_S) b.rests++;
  b.sleptSince = true; b.sleptGap = gap; b.plugSince = b.plugSince || b.cell.plugged || !off;
  b.act.step(Input{}, true, b.ms);
  b.gate.quiet(b.ms); b.uneven();
  readBattery(b);   // "wake"
}
bool mayLightSleep(Board& b) {
  askUsb(b);
  if (b.usb.here()) return false;
  if (b.backlight || b.sys.downloading || !shell::sleepFor(b.sh->asleep(), lightIdle(b))) return false;
  return !sleepQuiet(b);
}

// From the waking touch until a touch reaches the shell (or the gate lets go), the screen stays what it was. Only
// screen time may move it (a wake past the play window or the day's cap shows the rest screen, a rest the picker),
// or a game's own clock (a match's whistle): the touch never reached it.
void checkWaking(Board& b, const Input& in, bool down) {
  if (in.pressed || (!down && !b.gate.quieting(b.ms))) b.waking = false;
  if (!b.waking || inGame(b) || !strcmp(b.wakeScreen, b.sh->screenName())) return;
  if (!strcmp(b.sh->screenName(), "rest") || !strcmp(b.wakeScreen, "rest")) return;
  if (!strcmp(b.sh->screenName(), "show")) return;   // demo's attract timer: a held, swallowed finger is no visitor
  fprintf(stderr, "wake: the screen moved from %s to %s before any touch reached it\n", b.wakeScreen, b.sh->screenName());
  assert(false);
}
// The finger through WakeGate, as the shell gets it, and the firmware's own idle tracker.
Input finger(Board& b, bool down, int x, int y) {
  const bool dark = b.backlight == 0;
  const Input in = b.input.step(b.gate.pass(down, dark, b.ms), x, y, b.ms);
  if (dark && down) b.st.swallowed++;
  assert(!(dark && in.down));   // the touch on a dark glass is never input
  checkWaking(b, in, down);
  const bool touch = down && !sleepQuiet(b);
  if (touch || !b.sleepAsked) b.act.step(in, touch, b.ms);
  return in;
}
// The clocks and the cell move on a step; a battery reading every 10 s. False: it browned out (read under load).
bool tick(Board& b, uint32_t stepMs) {
  // Play counts until a minute without a touch or a move (shell::IDLE_MS), lit or not: an asleep game's glass goes dark
  // after 20 s, a sleep hold's at once.
  if (b.backlight || b.act.idleMs(b.ms) < shell::IDLE_MS) b.litMs += stepMs;
  b.cell.age(stepMs / 1000 + (b.rng.below(1000) < stepMs % 1000), b.backlight > 0, false, b.utc);
  b.utc += (b.ms + stepMs) / 1000 - b.ms / 1000;
  b.ms += stepMs;
  askUsb(b);
  if (os::before(b.ms, b.nextBattery) || b.usb.unsure()) return true;
  b.nextBattery = b.ms + BATTERY_MS;
  readBattery(b);
  return b.cell.plugged || b.shown.mv >= BROWNOUT_MV;
}
// One pass of loop(): the finger, the shell, the backlight, the battery. Returns false once the board browned out.
bool frame(Board& b, bool down, int x, int y, uint32_t stepMs) {
  b.sh->update(b.now(), b.ms, finger(b, down, x, y));
  if (b.sh->takeSleep()) { b.act.idleFor(b.ms, shell::DARK_MS + shell::SLEEP_AFTER_DARK_MS + 1); b.sleepAsked = true; b.gate.quiet(b.ms); b.st.holds++; }
  dimWhenIdle(b, shell::backlightFor(b.sh->asleep(), lightIdle(b), b.sh->backlight()));
  if (b.backlight) b.sleepAsked = false;
  b.st.frames++;
  return tick(b, stepMs);
}

// ------------------------------------------------------------------ the finger
void brownOut(Board& b) { b.st.brownouts++; b.cell.soc = 0.5f + (float)b.rng.below(3); b.ms += 1000; powerOn(b); }
void press(Board& b, int x, int y, uint32_t holdMs) {
  if (b.backlight == 0 && !sleepQuiet(b)) { b.waking = true; snprintf(b.wakeScreen, sizeof b.wakeScreen, "%s", b.sh->screenName()); }
  for (uint32_t t = 0; t < holdMs; t += 33) if (!frame(b, true, x, y, 33)) { brownOut(b); return; }
  if (!frame(b, false, x, y, 33)) brownOut(b);
}
void tapAnywhere(Board& b) {
  int x, y;
  do { x = (int)b.rng.below(160); y = (int)b.rng.below(160); } while (!gfx::inCircle(x, y, 4));
  press(b, x, y, b.rng.range(33, 250));
  if (b.rng.pct(25)) press(b, x + (int)b.rng.below(7) - 3, y + (int)b.rng.below(7) - 3, b.rng.range(33, 120));   // a double tap
}
// Put down for a while: lit, dimmed, dark, asleep. Asleep, the rest of the wait goes at once (the loop is stopped).
void putDown(Board& b, uint32_t waitMs) {
  for (uint32_t t = 0; t < waitMs;) {
    if (mayLightSleep(b)) { lightSleep(b, (waitMs - t) / 1000 + 1); return; }
    const uint32_t step = t < 2000 ? 33 : t < 60000 ? 250 : 1000;   // a board kept awake (demo, an update) hours on end
    if (!frame(b, false, 0, 0, step)) { brownOut(b); return; }
    t += step;
  }
}
uint32_t aWhile(chaos::Rng& rng) {
  switch (rng.below(6)) {
    case 0: return rng.range(100, 3000);                   // a pause
    case 1: return rng.range(20000, 40000);               // around a game's dark (asleep(): 20 s, sleep 10 s later)
    case 2: return rng.range(55000, 70000);               // around the first dim
    case 3: return rng.range(300000, 330000);             // around the dark and the sleep after it
    case 4: return rng.range(330000, 4 * 3600000u);       // asleep for hours
    default: return rng.range(8 * 3600000u, 16 * 3600000u);   // overnight
  }
}
void world(Board& b) {   // while it is down: the charger, the power switch
  if (b.rng.pct(b.room.plugPct)) cable(b, b.utc);
  if (b.rng.pct(b.room.cutPct)) { b.st.cuts++; b.ms += b.rng.range(1000, 600000); b.utc += 600; powerOn(b); }
}
void gesture(Board& b) {
  switch (b.rng.below(10)) {
    case 0: press(b, 80, 16, b.rng.range(1000, 1400)); break;   // the top strip's sleep hold
    case 1: press(b, 80, 16, b.rng.range(5000, 5600)); break;   // held on: Admin
    case 2: case 3: { const uint32_t wait = aWhile(b.rng); world(b); putDown(b, wait); break; }
    default: tapAnywhere(b); break;
  }
}

// ------------------------------------------------------------------ where each room starts
void startIn(Board& b) {
  if (b.room.start == AT_DEMO) { const uint8_t on = 1; b.flash.save("sys", "demo", &on, 1); }
  powerOn(b);
  if (b.room.start == AT_DEMO) return;
  b.sh->createProfile("Kid", (uint8_t)b.rng.range(5, 11), b.room.start == AT_PAD ? "1234" : "");
  if (b.room.start == AT_PAD) { b.sh->createProfile("Two", 7, "2580"); powerOn(b); return; }   // a boot lands on the picker
  b.sh->openApp(APPS[b.rng.below(N_APPS)]->name());
  b.sys.downloading = b.room.start == AT_UPDATE;
}

void run(uint32_t seed, const Room& room, Stats& st) {
  Board b(seed, room, st);
  startIn(b);
  for (int g = 0; g < 60; g++) {
    if (room.start == AT_UPDATE && b.rng.pct(10)) { b.sys.downloading = !b.sys.downloading; b.sys.pct = (uint8_t)b.rng.below(101); }
    gesture(b);
  }
}

void figures(const Stats& s) {
  auto u = [](uint64_t v) { return (unsigned long long)v; };
  printf("; %llu frames, %llu sleeps and wakes (%llu by the hold), %llu touches swallowed, %llu power cuts, %llu brown-outs, "
         "%llu plugs, %llu flash writes refused; outcomes: %llu saves not on flash at a sleep, %llu bolts with no charger, %llu wakes up past the rules, %llu readings with the bolt on 30 min after an unplug, %llu with it lost while charging, %llu drops at once from noise\n",
         u(s.frames), u(s.sleeps), u(s.holds), u(s.swallowed), u(s.cuts), u(s.brownouts), u(s.plugs),
         u(s.refused), u(s.unsaved), u(s.falseBolts), u(s.wakeJumps), u(s.staleBolts), u(s.lostBolts), u(s.noiseDrops));
}

}  // namespace

// Each seed in its own process, always: the games are globals, and a seed must replay alone as it ran in the sweep.
// Seeds that once failed, replayed strict before the fast set: a backlight step in the same second as the last reading
// (713), a reading after it in that second (13816), an unplug under JUMP_MV on a board that stays lit (15981366), and
// boards kept awake in the dark with no step-free window: noise taken for a rise (16073500), short sleeps (16050037).
// A nearly empty cell (16224477), and a full learned lit, which a full cell asleep off the charger reads over (16242114).
// Noise across a sleep taken for a charge's rise (126524, 128012), and a charger found late, or its bolt gone at once,
// near full (355, 706, 1345, 77952, 173100).
constexpr chaos::Fixed FIXED[] = {{713, "pad"}, {13816, "game"}, {15981366, "demo"}, {16073500, "update"}, {16050037, "update"},
                                     {16224477, "lowbat"}, {16242114, "demo"}, {126524, "pad"}, {128012, "charger"},
                                     {355, "update"}, {706, "update"}, {1345, "update"}, {77952, "demo"}, {173100, "demo"},
                                     {10, "cells"}, {104, "cells"}, {78, "cellsup"}};

int main(int argc, char** argv) {
  return chaos::sweep(argc, argv, 33, ROOMS, chaos::Job<Room, Stats>{run, figures, FIXED, (int)(sizeof FIXED / sizeof FIXED[0]), true});
}
