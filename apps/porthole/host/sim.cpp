// Host simulator: the whole Porthole shell (profiles, launcher) with its games. With HAVE_SDL: a window (mouse =
// finger). Always: a scripted headless mode that writes BMP snapshots, used to eyeball screens without hardware.
// Also a --serve mode (stdin/stdout protocol) that tools/webemu.py drives to serve the device in a browser.
//   sim                      interactive (SDL)
//   sim --script file.txt    headless; commands: tap X Y | hold X Y | down X Y | move X Y | up | wait MS | skip SEC | snap name
//                            | reset | profile NAME AGE [PIN] | app NAME | newgame KID PET | debug | dbg CMD [ARG] | ui | screen
//                            | echo WORD | watch MS | monkey N SEED | tilt X Y Z | shake | perf | reboot | sys WHAT [ARG]
//                            | feed WHAT [ARG] | spool WHAT [ARG] | store shut|open
//   sim --script FILE --record OUT   also writes every frame's hash, telemetry event and saved blob (host/record.h)
//   sim --serve              headless; stdin commands: down X Y | move X Y | up | tick MS | skip SEC | reset | frame | dbg CMD [ARG]
//                            | tilt X Y Z | shake | perf | do SCRIPT-COMMAND
// tilt sets the motion sensor's gravity (milli-g, Input::gx/gy/gz; upright (0 1000 0) until set), shake jolts it for a
// few frames, perf prints the average update and render time per frame since the last perf. reboot is a power cycle
// (saves kept). sys sets the stub wireless updates (SimSystem below): version V (the running firmware; the shell reads
// it at boot) | newest V (the channel's newest) | nowifi | current | download PCT (100 verifies) | ready | failed, and for wifi setup
// scan (the running scan ends with canned networks) | scanempty (with none) | joinok | joinfail (the running test join
// ends so) | savefail (the next saveWifi fails) | timeok [UTCepoch] | timefail (complete a clock sync). `debug` adds its sys_ver/sys_chan/sys_state/sys_checks/sys_restarts/
// sys_last and sys_ssid/sys_pass/sys_scans/sys_nets/sys_tests/sys_tried/sys_tested. A reboot keeps lastCheck and the saved network (both in NVS).
// `sys telemetry` sets telemetry up as an owner's SD file would (personal, PostHog); the sim keeps the events, sends none.
// `sys radio held|free`: Restart now waits while it is held, as for an upload.
// After that fixture, 'batches' drains synthetic request bodies to stdout for local review.
// feed sets Plane Radar's stub feed (SimFeed below): live (canned planes, the default) | empty (live, none in range) |
// nospot | nowifi | joining | lost | off. Home comes from the stub system (`sys nohome|found|notfound|homefail`).
// `debug` adds feed_state/feed_on/feed_km/feed_starts and sys_home/sys_lat/sys_lon/sys_lookups/sys_addr.
// spool drives the Spools app's fake NFC reader (host/spool_tags.h): reader (this board has one: reboots, and Spools
// shows on the launcher) | noreader (reboots without) | tag N (shelf tag N, 0-6, is in the field) | lift (none is) |
// key (sets the shelf's test salt, as serial spoolkey would) | nokey | json | csv (the log, as the LAN and serial
// exports give it) | clear | lan serving|joining|nowifi|off. A reader is kept across `reboot`.
// env NAME VALUE sets an environment variable for what runs next (Island's card: os/island_card.cpp).
// store shut reboots with the saves unopenable, as a board whose nvs would not open (board::nvsInit); store open
// reboots with them back. The files stay as they were.
// Rally's Together finds other sims on this computer over UDP (SimLan below); not in the browser build.
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <chrono>
#include <string>
#include <vector>
#include "games/apps.h"
#include "firmware/update_picture.h"
#include "host/record.h"
#include "host/spool_tags.h"
#include "gfx565.h"
#include "launcher.h"
#include "shell.h"
#include "netclock.h"
#include "timezone.h"
#include "installed.h"
#include "telemetry_queue.h"
#ifndef __EMSCRIPTEN__
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#include "host/chaos.h"
#include "host/touch_noise.h"
#endif
#ifdef HAVE_SDL
#include <SDL.h>
#endif
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include "island_stream.h"
#include <sys/stat.h>
#endif

// Stands in for the board's NVS (namespace, key) blobs as build/host/<ns>-<key>.sav.
struct FileStore : shell::Store {
  static const char* path(const char* ns, const char* key) {
    assert(strlen(ns) <= 15 && strlen(key) <= 15);   // NVS takes no longer name: on the board that save would never land
    static char p[64]; snprintf(p, sizeof p, "build/host/%s-%s.sav", ns, key); return p;
  }
  size_t load(const char* ns, const char* key, void* buf, size_t max) override {
    if (shut_) { failed_ = true; return 0; }
    FILE* f = fopen(path(ns, key), "rb");
    failed_ = !f && errno != ENOENT;   // like the board: a file that is not there is missing, any other error unreadable
    if (!f) return 0;
    size_t got = fread(buf, 1, max, f); bool more = fgetc(f) != EOF; failed_ = ferror(f); fclose(f);
    return more || failed_ ? 0 : got;   // like NVS: a blob bigger than the buffer is not loaded at all
  }
  bool failed() const override { return failed_; }
  bool shut() const override { return shut_; }
  bool failed_ = false, shut_ = false;
  bool save(const char* ns, const char* key, const void* data, size_t len) override {
    if (shut_) return false;
    record::blob("save", ns, key, data, len);
    FILE* f = fopen(path(ns, key), "wb"); if (!f) return false;
    const bool ok = fwrite(data, 1, len, f) == len;
    return fclose(f) == 0 && ok;
  }
  void erase(const char* ns, const char* key) override {
    if (shut_) return;
    record::blob("erase", ns, key);
    remove(path(ns, key));
  }
};

// Canned wireless updates: the state is whatever a `sys` command last set. A local build, like the firmware's: "dev"
// never shows the "something new" card, so every scenario that does not ask for it starts as before.
static uint32_t now();
static uint32_t utcNow();
static uint32_t simulatedMs();
static void setUtcNow(uint32_t epoch);
struct SimSystem : shell::System {
  shell::ClockStatus clock; int syncs = 0;
  timezones::Settings zoneSettings = timezones::settings(timezones::DEFAULT_ZONE, true);
  uint32_t zoneGeneration = 0, zoneJobToken = 0, clockSequence = 0;
  timezones::DetectionRetry zoneRetryPolicy;
  bool zoneBusy = false, zoneRetry = false, unresolvedZoneCache = false, failZoneSave = false; int detections = 0;
  char version[16] = "dev"; shell::UpdStatus st; shell::Channel ch = shell::CH_STABLE;
  bool rebootDue = false, radioHeld = false; int slot = 0, checks = 0, restarts = 0;
  // Wifi setup: the saved network, the last scan (-1 until `sys scan` or `sys scanempty` ends it) and the last test
  // join (-1 until `sys joinok` or `sys joinfail`). `debug` prints the saved password: host only, never on a board.
  char ssid[33] = "Home-Network-5G-Upstairs", pass[65] = "", tried[33] = "";
  shell::Network nets[shell::MAX_NETWORKS]; int nNets = 0, tested = 0, scans = 0, tests = 0;
  bool failSave = false;   // `sys savefail`: the next saveWifi fails (NVS full or broken)
  // Home (the radar's center): set to Seattle so the radar is live; `sys nohome` clears it. A lookup runs until
  // `sys found` (a canned place) or `sys notfound` ends it; `sys homefail` makes the next saveHome fail.
  shell::Home homeAt = {47.62, -122.35, "Seattle, King County, Washington, United States"};
  bool homeSet = true, failHome = false; int looked = 0, lookups = 0; char addr[65] = "";
  bool hasHome() override { return true; }
  bool home(shell::Home& o) override { o = homeAt; return homeSet; }
  bool saveHome(const shell::Home& h) override {
    if (failHome) { failHome = false; return false; }
    homeAt = h; homeSet = true; return true;
  }
  bool startLookup(const char* a) override {
    if (!radioFree() || looked < 0) return false;
    lookups++; looked = -1; snprintf(addr, sizeof addr, "%s", a); return true;
  }
  int lookupResult(shell::Home& o) override {
    if (looked == 1) o = {47.6205, -122.3493, "Space Needle, 400 Broad Street, Seattle, Washington, United States"};
    return looked;
  }
  bool updating() const { return st.state == shell::UP_CHECKING || st.state == shell::UP_DOWNLOADING; }
  bool radioFree() const { return !updating() && nNets >= 0 && tested >= 0 && looked >= 0 && !zoneBusy && clock.state != shell::TIME_SYNCING; }
  void info(shell::SysInfo& o) override {
    o = {}; o.version = version; snprintf(o.slot, sizeof o.slot, "ota_%d", slot); snprintf(o.reset, sizeof o.reset, "power-on");
    o.heapFree = 187392; o.sd = true; o.wifiSaved = ssid[0] != 0; snprintf(o.ssid, sizeof o.ssid, "%s", ssid);
  }
  shell::UpdStatus status() override { return st; }
  bool manualCheck = false;
  shell::UpdStatus previousCheck;
  ui::FreshGate updateGate;
  void checkNow() override {
    if (!radioFree()) return;   // a scan or a test holds the radio: the contract says nothing happens
    previousCheck = st;
    checks++; st.state = ssid[0] ? shell::UP_CHECKING : shell::UP_NO_WIFI; st.lastCheck = now();
    manualCheck = updating();   // a background `sys download` alone does not take over the glass
    if (manualCheck) updateGate.shown(simulatedMs());
  }
  bool verifying() const { return manualCheck && st.state == shell::UP_DOWNLOADING && st.pct >= 100; }
  bool updateDisplay(Input& in, board::UpdateProgress& progress) {
    using Picture = board::UpdatePicture;
    using Progress = board::UpdateProgress;
    if (manualCheck && !updating()) { manualCheck = false; updateGate.shown(simulatedMs()); }
    updateGate.filter(in, simulatedMs());
    if (!manualCheck) return false;
    if (st.state == shell::UP_DOWNLOADING) progress = {verifying() ? Progress::Verifying : Progress::Downloading, st.pct};
    if (progress.cancellable() && in.tapIn(Picture::BACK_X, Picture::BACK_TOP, Picture::BACK_W, Picture::BACK_H)) {
      st = previousCheck; st.state = shell::UP_IDLE; st.pct = 0;
      progress.stage = Progress::Stopping;
    }
    return true;
  }
  bool startScan() override { if (!radioFree()) return false; scans++; nNets = -1; return true; }
  int scanResult(shell::Network* out, int max) override {
    for (int i = 0; i < nNets && i < max; i++) out[i] = nets[i];
    return nNets < 0 ? -1 : nNets < max ? nNets : max;
  }
  bool startTest(const char* s, const char*) override {
    if (!radioFree()) return false;
    tests++; tested = -1; snprintf(tried, sizeof tried, "%s", s); return true;
  }
  int testResult() override { return tested; }
  bool saveWifi(const char* s, const char* p) override {
    if (failSave || !s[0] || strlen(s) > 32 || strlen(p) > 64) { failSave = false; return false; }
    if (clock.automaticZone && zoneSettings.reserved[0] && !storeZone(clock.zone, true, false)) return false;
    snprintf(ssid, sizeof ssid, "%s", s); snprintf(pass, sizeof pass, "%s", p);
    ++zoneGeneration;   // a pending canned response belongs to the old network
    if (zoneBusy && clock.automaticZone) zoneRetry = true;
    if (st.state == shell::UP_NO_WIFI || st.state == shell::UP_FAILED) st.state = shell::UP_IDLE;   // as the firmware's
    return true;
  }
  shell::ClockStatus clockStatus() override {
    auto result = clock; result.utcOffsetMin = timezones::offset(utcNow());
    if (result.lastSync) result.lastSync = timezones::local(result.lastSync);
    return result;
  }
  bool syncClock() override {
    if (!radioFree()) return false;
    syncs++; clock.state = ssid[0] ? shell::TIME_SYNCING : shell::TIME_NO_WIFI;
    return true;
  }
  bool setUtcOffset(int16_t) override { return false; }
  bool setTimeZone(const char* id, bool automatic) override { return storeZone(id, automatic, false); }
  bool storeZone(const char* id, bool automatic, bool detected) {
    const auto* zone = timezones::find(id);
    if (!zone || failZoneSave) { failZoneSave = false; return false; }
    const auto wanted = timezones::settings(zone->id, automatic, detected);
    FileStore store; timezones::Settings readback{};
    store.save("sys", "tz", &wanted, sizeof wanted);
    if (store.load("sys", "tz", &readback, sizeof readback) != sizeof readback || memcmp(&wanted, &readback, sizeof wanted)) return false;
    if (!timezones::select(zone->id)) return false;
    zoneSettings = wanted; ++zoneGeneration; unresolvedZoneCache = automatic && !detected;
    zoneRetry = zoneBusy && automatic;
    snprintf(clock.zone, sizeof clock.zone, "%s", zone->id); clock.automaticZone = automatic;
    clock.zoneState = zoneBusy ? shell::ZONE_LOOKING : shell::ZONE_IDLE;
    return true;
  }
  // Telemetry: `sys telemetry` sets it up as the SD file would (personal, PostHog); the sim keeps events and sends none.
  bool setTelemetryLevel(uint8_t level) override {
    telemetry::Config c = telemetry::withLevel(telem().config(), level);
    if (c.level) c.device[0] = c.salt[0] = 1;
    telem().configure(c); return true;
  }
  shell::TelemetryStatus telemetryStatus() override {
    shell::TelemetryStatus s;
    s.level = telem().config().level; s.queued = telem().size();
    if (s.level) { telemetry::host(telem().config(), s.host, sizeof s.host); telem().deviceId(s.device); }
    return s;
  }
  static telemetry::Queue& telem() {
    static telemetry::Queue* q = nullptr;
    if (!q) {   // a fresh board: Usage stats on by default (opt-out, 2026-11-21)
      q = new telemetry::Queue(); q->begin(utcNow, "dev"); telemetry::install(q);
      telemetry::Config c = telemetry::withLevel(telemetry::Config{}, telemetry::PERSONAL);
      c.device[0] = c.salt[0] = 1; q->configure(c);
    }
    return *q;
  }
  bool detectTimeZone() override {
    if (!clock.automaticZone || !radioFree()) return false;
    if (zoneSettings.reserved[0] && !storeZone(clock.zone, true, false)) return false;
    detections++; zoneJobToken = zoneGeneration;
    zoneBusy = ssid[0] != 0;
    clock.zoneState = zoneBusy ? shell::ZONE_LOOKING : shell::ZONE_FAILED;
    return true;
  }
  bool setZone(const char* what, const char* arg) {
    if (!strcmp(what, "zonesavefail")) { failZoneSave = true; return true; }
    const bool ok = !strcmp(what, "zoneok");
    if (!ok && strcmp(what, "zonefail")) return false;
    if (!zoneBusy) return true;
    zoneBusy = false;
    if (zoneJobToken != zoneGeneration || !clock.automaticZone) {
      clock.zoneState = shell::ZONE_IDLE;
      if (zoneRetry) { zoneRetry = false; detectTimeZone(); }
      return true;
    }
    const bool applied = ok && storeZone(arg[0] ? arg : timezones::DEFAULT_ZONE, true, true);
    zoneRetryPolicy.completed(clockSequence);
    clock.zoneState = applied ? shell::ZONE_OK : shell::ZONE_FAILED;
    return true;
  }
  void tickClockRetry() { (void)zoneRetryPolicy.afterSync(clockSequence, simulatedMs(), false); }
  bool setClock(const char* what, const char* arg) {
    if (!strcmp(what, "utc")) { setUtcNow((uint32_t)strtoul(arg, nullptr, 10)); return true; }
    const bool ok = !strcmp(what, "timeok");
    if (!ok && strcmp(what, "timefail")) return false;
    if (clock.state != shell::TIME_SYNCING) return true;   // only a pending request can complete
    if (!ok) { clock.state = shell::TIME_FAILED; return true; }
    const uint32_t epoch = arg[0] ? (uint32_t)strtoul(arg, nullptr, 10) : utcNow();
    if (epoch < netclock::MIN_UTC || epoch >= netclock::MAX_UTC) { clock.state = shell::TIME_FAILED; return true; }
    setUtcNow(epoch); clock.state = shell::TIME_OK; clock.lastSync = epoch;
    ++clockSequence;
    if (zoneRetryPolicy.afterSync(clockSequence, simulatedMs(), clock.automaticZone &&
                                      (clock.zoneState == shell::ZONE_FAILED || unresolvedZoneCache)))
      detectTimeZone();
    return true;
  }
  // What a scan hears: one name twice (a dual-band router), a mesh's two nodes, a hidden network, open ones.
  void scanned() {
    static const struct { const char* ssid; int rssi; bool secured; } AIR[] = {
      {"Home-Network-5G-Upstairs", -71, true}, {"Cafe Guest", -80, false}, {"", -40, true}, {"Neighbors_2.4GHz", -66, true},
      {"Home-Network-5G-Upstairs", -48, true}, {"Printer-Direct-7F", -77, true}, {"Library Free WiFi", -58, false},
      {"Mesh-Node", -62, true}, {"Mesh-Node", -55, true}};
    nNets = 0;
    for (const auto& a : AIR) nNets = shell::addNetwork(nets, nNets, a.ssid, a.rssi, a.secured);
  }
  bool setWifi(const char* what) {
    if (!strcmp(what, "scan")) scanned();
    else if (!strcmp(what, "scanempty")) nNets = 0;
    else if (!strcmp(what, "joinok")) tested = 1;
    else if (!strcmp(what, "joinfail")) tested = 0;
    else if (!strcmp(what, "savefail")) failSave = true;
    else if (!strcmp(what, "nohome")) homeSet = false;
    else if (!strcmp(what, "found")) looked = 1;
    else if (!strcmp(what, "notfound")) looked = 0;
    else if (!strcmp(what, "homefail")) failHome = true;
    else return false;
    return true;
  }
  void restart() override { restarts++; rebootDue = st.restarting = true; }   // after this frame, once the radio is free
  void cancelRestart() override { rebootDue = st.restarting = false; }
  shell::Channel channel() override { return ch; }
  void setChannel(shell::Channel c) override {   // the contract in shell/system.h
    ch = c;
    if (st.state == shell::UP_CHECKING || st.state == shell::UP_DOWNLOADING || st.state == shell::UP_READY) return;
    st.state = shell::UP_IDLE; st.available[0] = 0;
  }
  // The battery the board would read (os/battery.h): "sys battery MV" discharging, about 4 min left a percent;
  // "sys charging MV"; "sys nobattery". A boot starts at 3990 mV, discharging (none in the web player).
  battery::Reading bat;
  battery::Reading battery() override { return bat; }
  bool setBattery(const char* what, const char* arg) {
    if (!strcmp(what, "nobattery")) { bat = {}; return true; }
    if (strcmp(what, "battery") && strcmp(what, "charging")) return false;
    bat.mv = (uint16_t)atoi(arg); bat.pct = battery::percent(bat.mv, battery::FULL_DEFAULT_MV); bat.charging = what[0] == 'c';
    bat.minutesLeft = bat.charging ? -1 : (int16_t)(bat.pct * 4);
    return true;
  }
  void powerOn() {   // a READY image starts in the other slot; the status is RAM: idle again, but lastCheck is in NVS
#ifndef __EMSCRIPTEN__
    setBattery("battery", "3990");
#endif
    if (st.state == shell::UP_READY) { snprintf(version, sizeof version, "%s", st.available); slot ^= 1; }
    const uint32_t last = st.lastCheck;
    st = {}; rebootDue = false; st.lastCheck = last; nNets = tested = looked = 0;
    manualCheck = false; updateGate = {};
    FileStore store; timezones::Settings saved{};
    zoneSettings = timezones::settings(timezones::DEFAULT_ZONE, true);
    const bool loaded = store.load("sys", "tz", &saved, sizeof saved) == sizeof saved && timezones::validSettings(saved);
    if (loaded) zoneSettings = saved;
    unresolvedZoneCache = loaded && zoneSettings.automatic && !zoneSettings.reserved[0];
    timezones::select(zoneSettings.zone);
    clock = {}; zoneBusy = zoneRetry = false; ++zoneGeneration;
    zoneRetryPolicy = {}; clockSequence = 0;
    snprintf(clock.zone, sizeof clock.zone, "%s", zoneSettings.zone);
    clock.automaticZone = zoneSettings.automatic != 0;
  }
  bool setFixture(const char* what, const char* arg) {
    if (!strcmp(what, "radio")) { radioHeld = !strcmp(arg, "held"); return true; }   // held: restart() waits, as for an upload
    if (!strcmp(what, "wifi")) { saveWifi(arg, ""); return true; }   // host-only saved-network race fixture
    if (strcmp(what, "telemetry")) return false;
    telemetry::Config c; telemetry::parseConfig("posthog https://us.i.posthog.com phc_sim", c); c.device[0] = c.salt[0] = 1; telem().configure(c);
    return true;
  }
  void set(const char* what, const char* arg) {
    if (setFixture(what, arg) || setZone(what, arg) || setClock(what, arg) || setWifi(what) || setBattery(what, arg)) return;
    if (!strcmp(what, "version")) snprintf(version, sizeof version, "%s", arg);
    else if (!strcmp(what, "newest")) snprintf(st.available, sizeof st.available, "%s", arg);
    else if (!strcmp(what, "nowifi")) { ssid[0] = pass[0] = 0; st.state = shell::UP_NO_WIFI; }
    else if (!strcmp(what, "current")) { st.state = shell::UP_CURRENT; snprintf(st.available, sizeof st.available, "%s", version); }
    else if (!strcmp(what, "download")) { st.state = shell::UP_DOWNLOADING; st.pct = (uint8_t)atoi(arg); }
    else if (!strcmp(what, "ready")) { st.state = shell::UP_READY; st.pct = 100; }
    else if (!strcmp(what, "failed")) st.state = shell::UP_FAILED;
    else { fprintf(stderr, "unknown command: sys %s\n", what); return; }
    if (strcmp(what, "version") && strcmp(what, "newest")) st.lastCheck = now();
  }
  void print() const {
    static const char* const TIME[] = {"idle", "syncing", "ok", "nowifi", "failed"};
    printf("[sys sys_time=%s sys_sync=%lu sys_off=%d sys_syncs=%d]\n", TIME[clock.state],
           (unsigned long)(clock.lastSync ? timezones::local(clock.lastSync) : 0), timezones::offset(utcNow()), syncs);
    static const char* const ZONE[] = {"idle", "looking", "ok", "failed"};
    printf("[sys sys_zone=\"%s\" sys_auto=%d sys_zone_state=%s sys_detections=%d sys_zone_cached=%d sys_utc=%lu sys_local=%lu]\n",
           clock.zone, clock.automaticZone, ZONE[clock.zoneState], detections, zoneSettings.reserved[0], (unsigned long)utcNow(), (unsigned long)now());
    static const char* const S[] = {"idle", "nowifi", "checking", "current", "downloading", "ready", "failed"};
    static_assert(sizeof S / sizeof S[0] == shell::UP_COUNT, "one name per UpdState");
    printf("[sys sys_ver=%s sys_chan=%s sys_state=%s sys_checks=%d sys_restarts=%d sys_last=%lu sys_newest=%s]\n", version,
           ch == shell::CH_BETA ? "beta" : "stable", S[st.state], checks, restarts, (unsigned long)st.lastCheck,
           st.available[0] ? st.available : "-");
    printf("[sys sys_ssid=\"%s\" sys_pass=\"%s\" sys_scans=%d sys_nets=%d sys_tests=%d sys_tried=\"%s\" sys_tested=%d]\n", ssid,
           pass, scans, nNets, tests, tried, tested);
    printf("[sys sys_home=%d sys_lat=%.4f sys_lon=%.4f sys_lookups=%d sys_addr=\"%s\"]\n", homeSet, homeAt.lat, homeAt.lon,
           lookups, addr);
  }
};

// Canned planes for Plane Radar: they fly on, one step per 5 s of sim time (a fetch on the board), and wrap around.
// Between them they cover every kind, a plane with no callsign, one past the 20 km ring (a rim dot) and one near the
// glass's edge (its tag goes on the far side).
struct SimFeed : air::Feed {
  air::State state = air::S_LIVE; bool on = false, empty = false; float km = 0; int starts = 0;
  void start(float radiusKm) override { if (!on) starts++; on = true; km = radiusKm; }
  void stop() override { on = false; }
  void read(air::Snapshot& out) override;
  bool spot(double* la, double* lo) override;   // home, from the system menu (SimSystem)
  void set(const char* what, const char*) {
    static const char* const S[] = {"off", "nospot", "nowifi", "joining", "live", "lost"};
    empty = !strcmp(what, "empty");
    if (empty) { state = air::S_LIVE; return; }
    for (int i = 0; i < air::S_COUNT; i++)
      if (!strcmp(what, S[i])) { state = (air::State)i; return; }
    fprintf(stderr, "unknown command: feed %s\n", what);
  }
  void print() const {
    printf("[feed feed_state=%d feed_on=%d feed_km=%.1f feed_starts=%d]\n", (int)state, on, km, starts);
  }
};
static SimFeed g_feed;

#ifndef __EMSCRIPTEN__
// UDP broadcasts to four loopback ports. Give independent pairs different rooms so one
// running at test speed cannot fill the paused pair's receive queues. Default room is 0.
class SimLan final : public lan::Radio {
 public:
  static constexpr int LAN_PORT = 47800, LAN_PORTS = 4;
  void start() override {
    if (fd_ >= 0) return;
    if (const char* room = getenv("PORTHOLE_SIM_ROOM")) {
      if (*room < '0' || *room > '9' || room[1]) { failed_ = true; return; }
      first_ = LAN_PORT + (*room - '0') * LAN_PORTS;
    }
    fd_ = socket(AF_INET, SOCK_DGRAM, 0);
    for (int p = first_; fd_ >= 0 && p < first_ + LAN_PORTS; p++) {
      sockaddr_in a = to(p);
      if (bind(fd_, (sockaddr*)&a, sizeof a) == 0) { port_ = p; fcntl(fd_, F_SETFL, O_NONBLOCK); return; }
    }
    stop();   // no free port: like a board with no wifi saved
    failed_ = true;
  }
  void stop() override { if (fd_ >= 0) close(fd_); fd_ = -1; port_ = 0; failed_ = false; }
  lan::State state() override { return port_ ? lan::S_READY : failed_ ? lan::S_NO_WIFI : lan::S_OFF; }
  uint32_t self() override { return (uint32_t)port_; }
  bool apart = false;   // out of range of the other sims (serve `apart 1`): nothing goes out, all that comes in is lost
  void send(const void* data, size_t len, uint32_t to) override {
    for (int p = first_; port_ && !apart && p < first_ + LAN_PORTS; p++) {
      if (p == port_ || (to && (uint32_t)p != to)) continue;
      sockaddr_in a = this->to(p);
      sendto(fd_, data, len, 0, (sockaddr*)&a, sizeof a);
    }
  }
  size_t recv(void* buf, size_t cap, uint32_t* from) override {
    if (!port_) return 0;
    sockaddr_in a{}; socklen_t n = sizeof a;
    ssize_t got = recvfrom(fd_, buf, cap, 0, (sockaddr*)&a, &n);
    while (apart && got > 0) got = recvfrom(fd_, buf, cap, 0, (sockaddr*)&a, &n);
    if (got <= 0) return 0;
    *from = ntohs(a.sin_port);
    return (size_t)got;
  }
 private:
  int fd_ = -1, port_ = 0, first_ = LAN_PORT;
  bool failed_ = false;
  static sockaddr_in to(int port) {
    sockaddr_in a{};
    a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return a;
  }
};
static SimLan g_lan;
// --chaos ROOM[:SEED]: this sim's link in one of host/chaos.h's rooms (loss, fades, jitter, ...), seeded; run each sim
// with its own seed (tools/together.py --chaos ROOM does). Loop stalls are not modelled here: the sim runs as it runs.
static chaos::Link* g_chaos = nullptr;
static bool touchArg(int argc, char** argv);   // --touch, below
static bool chaosArg(int argc, char** argv) {   // and --touch
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--chaos")) continue;
    char room[32] = {};
    unsigned seed = 1;
    const chaos::Faults* f = i + 1 < argc && sscanf(argv[i + 1], "%31[^:]:%u", room, &seed) >= 1 ? chaos::profile(room) : nullptr;
    if (!f) {
      fprintf(stderr, "--chaos ROOM[:SEED], ROOM one of host/chaos.h's PROFILES\n");
      return false;
    }
    delete g_chaos;
    g_chaos = new chaos::Link(&g_lan, *f, seed, nullptr);
  }
  return touchArg(argc, argv);
}
// --touch ROOM[:SEED]: the finger through one of host/touch_noise.h's rooms (jitter, failed reads, a second finger,
// ghosts, palms), seeded, as the board's touch controller and TouchHold would report it.
// --touch-monkey ROOM[:SEED]: the same, only while a `monkey` command plays (the script around it stays clean).
static chaos::Touch* g_touch = nullptr;
static bool g_touchMonkey = false;
static bool touchSweepAsked(int argc, char** argv) { return argc > 1 && !strcmp(argv[1], "--touch-sweep"); }
// The sweep's saves (build/host under the cwd) in a private directory of build/, entered before the first boot, so
// the developer's own sim saves are never read and sweeps side by side never share one. A failed seed leaves it.
static char g_sweepDir[] = "build/touch-XXXXXX";
static bool intoSweepDir() {
  mkdir("build", 0755);
  if (mkdtemp(g_sweepDir) && chdir(g_sweepDir) == 0 && mkdir("build", 0755) == 0 && mkdir("build/host", 0755) == 0)
    return true;
  perror(g_sweepDir);
  return false;
}
static bool touchArg(int argc, char** argv) {
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--touch") && strcmp(argv[i], "--touch-monkey")) continue;
    g_touchMonkey = !strcmp(argv[i], "--touch-monkey");
    char room[32] = {};
    unsigned seed = 1;
    const chaos::Fingers* f = i + 1 < argc && sscanf(argv[i + 1], "%31[^:]:%u", room, &seed) >= 1 ? chaos::fingers(room) : nullptr;
    if (!f) {
      fprintf(stderr, "--touch[-monkey] ROOM[:SEED], ROOM one of host/touch_noise.h's FINGERS\n");
      return false;
    }
    delete g_touch;
    g_touch = new chaos::Touch(*f, seed, nullptr);
    g_touch->settle(g_touchMonkey);
  }
  return !touchSweepAsked(argc, argv) || intoSweepDir();
}
#endif

static FileStore g_store;

// The Spools app's reader, its log's flash (the sim's saves) and a LAN export that reports what `spool lan` says.
struct SimSpoolFlash final : spool::Flash {
  size_t load(const char* ns, const char* key, void* buf, size_t max) override { return g_store.load(ns, key, buf, max); }
  bool save(const char* ns, const char* key, const void* d, size_t n) override { return g_store.save(ns, key, d, n); }
  void erase(const char* ns, const char* key) override { g_store.erase(ns, key); }
};
struct SimSpoolServer final : spool::Server {
  spool::Lan when = spool::LAN_SERVING;   // what start() reaches
  bool on = false;
  void start() override { on = true; }
  void stop() override { on = false; }
  spool::Lan state(char* a, size_t n) override {
    snprintf(a, n, "porthole-1a2b.local 192.168.1.23");
    return on ? when : spool::LAN_OFF;
  }
};
static spooltags::FakeReader g_spoolReader;
static SimSpoolFlash g_spoolFlash;
static SimSpoolServer g_spoolServer;
static spool::Scanner g_station;
static bool g_hasReader = false;
static void boot(bool seedClock = true);
static void putOut(void*, const char* t) { fputs(t, stdout); }
static void spoolCmd(const char* what, const char* arg) {
  if (!strcmp(what, "reader") || !strcmp(what, "noreader")) { g_hasReader = !strcmp(what, "reader"); boot(true); return; }
  if (!strcmp(what, "tag")) g_spoolReader.tag = spooltags::shelf(atoi(arg));
  else if (!strcmp(what, "lift")) g_spoolReader.tag = nullptr;
  else if (!strcmp(what, "key")) g_station.setSalt(spooltags::SALT);
  else if (!strcmp(what, "nokey")) { g_store.erase(spool::KEY_NS, "k"); g_station.load(); }
  else if (!strcmp(what, "json")) spool::json(g_station.log(), putOut, nullptr);
  else if (!strcmp(what, "csv")) spool::csv(g_station.log(), putOut, nullptr);
  else if (!strcmp(what, "clear")) g_station.clear();
  else if (!strcmp(what, "lan")) {
    for (int i = 0; i < spool::LAN_COUNT; i++)
      if (!strcmp(arg, spool::lanName((spool::Lan)i))) g_spoolServer.when = (spool::Lan)i;
  } else fprintf(stderr, "unknown command: spool %s\n", what);
}
static SimSystem g_sys;
static Shell& g_shell = psram::make<Shell>();   // as the firmware builds it
static InputTracker g_tracker;
bool SimFeed::spot(double* la, double* lo) {
  shell::Home h;
  const bool set = g_sys.home(h);
  *la = h.lat; *lo = h.lon;
  return set;
}
static uint32_t g_ms = 0, g_epoch = 0;
static uint32_t simulatedMs() { return g_ms; }
static uint32_t g_pal[TINT_COUNT][C_COUNT];
static uint16_t g_pal565[TINT_COUNT][C_COUNT];   // the same, as the firmware hands it to board::present
// The panel's two buffers, as on the device: every present flips them, an indexed frame's too (upscaled into the one it
// presents), so an RGB565 render's target holds the frame from two presents ago. Magenta once at start, never cleared:
// a pixel a render forgets shows up.
static uint16_t g_fb565[2][gfx565::W * gfx565::H];
static int g_shown = 0;                          // the buffer presented last: what the glass shows
static bool g_hires = false;                     // that frame was an RGB565 app's
static int16_t g_gravity[3] = {0, 1000, 0};      // the motion sensor: held upright
static int g_shakeFrames = 0;                    // frames of shaking left
static double g_updateMs = 0, g_renderMs = 0; static int g_perfFrames = 0;

static uint32_t utcNow() { return g_epoch + g_ms / 1000; }
static uint32_t now() { return timezones::local(utcNow()); }

void SimFeed::read(air::Snapshot& out) {
  static const air::Plane PLANES[] = {
    {-9.0f, 6.0f, 95, 420, 12300, "ASA1234", "SEA-SFO", air::K_AIRLINER},
    {4.0f, -11.0f, 340, 310, 8650, "DAL88", "SEA-ATL", air::K_AIRLINER},
    {12.0f, 9.0f, 220, 120, 2500, "N512SP", "", air::K_SMALL},
    {-3.0f, -4.0f, 45, 160, 4100, "", "", air::K_SMALL},
    {6.5f, 14.5f, 180, 380, 21000, "RCH401", "", air::K_MILITARY},
    {-18.0f, 1.5f, 70, 450, 35000, "UAL905", "SFO-NRT", air::K_AIRLINER},
    {22.0f, -6.0f, 270, 400, 30000, "SWA77", "OAK-SEA", air::K_AIRLINER},
  };
  out = air::Snapshot{};
  out.state = state;
  if (state != air::S_LIVE) return;
  const uint32_t step = g_ms / 5000;
  out.gen = step + 1;
  if (empty) return;
  for (const air::Plane& p : PLANES) {
    air::Plane q = p;
    const float km = q.knots * 1.852f / 3600 * 5 * (float)(step % 24);   // 5 s a step, wrapping every 2 minutes
    q.eastKm += sinf(q.trackDeg * 3.14159265f / 180) * km;
    q.northKm += cosf(q.trackDeg * 3.14159265f / 180) * km;
    out.planes[out.n++] = q;
  }
}
static void setUtcNow(uint32_t epoch) { g_epoch = epoch - g_ms / 1000; }
static void wipe() {   // every namespace, every key: all the .sav files
  DIR* d = opendir("build/host"); if (!d) return;
  while (dirent* e = readdir(d)) {
    size_t n = strlen(e->d_name);
    if (n > 4 && !strcmp(e->d_name + n - 4, ".sav")) remove((std::string("build/host/") + e->d_name).c_str());
  }
  closedir(d);
}
static bool g_dark = false;   // the top strip's sleep hold: a dark glass until a touch, swallowed as on the board (WakeGate)
static WakeGate g_wakeGate;
static void boot(bool seedClock) {
  g_dark = false;   // a board boots lit
  for (int k = 0; k < N_APPS; k++) {   // every game's name fits the launcher's press caption; every picture fits its tile
    assert(launcher::nameFits(APPS[k]->name()));
    assert(APPS[k]->icon().w <= launcher::TILE_W - 2 && APPS[k]->icon().h <= launcher::TILE_H - 2);
  }
  g_sys.powerOn();
  air::setFeed(&g_feed);
#ifndef __EMSCRIPTEN__
  lan::setRadio(g_chaos ? (lan::Radio*)g_chaos : &g_lan);
#endif
  g_station.attach(&g_spoolReader, &g_spoolFlash, &g_spoolServer);
  g_station.load();
  spool::setScanner(g_hasReader ? &g_station : nullptr);   // as the firmware does after its boot probe
  static App* apps[N_APPS];
  static uint8_t ids[N_APPS];
  const int n = boardApps(apps, ids);
  g_shell.begin(g_store, apps, n, &g_sys, ids);
  if (seedClock) g_shell.update(now(), g_ms, Input{});   // fixture creation must see the current local play window
}
// The browser demo (make web) starts on a guest's launcher, not on making a profile; a board always asks.
static void demoProfile() {
#ifdef __EMSCRIPTEN__
  g_shell.createProfile("Guest", 8, "");
#endif
}
// A chapter of The Wrong Island is longer than the guest's 15-minute break allows, so a page that has it takes no breaks.
static void longVisit() {
#ifdef __EMSCRIPTEN__
  if (island::web::art()) shell::saveLimitsOn(g_store, false);
#endif
}
static void reset() { wipe(); longVisit(); boot(); demoProfile(); }

// Physical pixel (x, y) of the panel as RGB888: the indexed frame upscaled 3x through the tint's palette, or the RGB565
// surface as is, with the round glass masked, under the active backlight (Shell::backlight(); the firmware's idle
// dimming is not modelled). Snapshots, the web emulator and the window all show this.
static uint32_t dimmed(uint32_t c) {
  static int pct = 100, k = 256;
  if (g_shell.backlight() >= 100) return c;
  // The backlight scales light, not sRGB values: each channel by pct^(1/2.2), so Soft's 40% looks like the glass does.
  if (g_shell.backlight() != pct) { pct = g_shell.backlight(); k = (int)(256 * powf(pct / 100.0f, 1 / 2.2f)); }
  return (uint32_t)(((c >> 16 & 255) * k >> 8) << 16 | ((c >> 8 & 255) * k >> 8) << 8 | ((c & 255) * k >> 8));
}
static uint32_t framePixel(int x, int y) {
  int dx = x - 240, dy = y - 240;
  if (dx * dx + dy * dy > 240 * 240) return 0x202020;   // outside the round glass: dark
  if (g_dark) return 0;
  if (g_hires) return dimmed(gfx565::rgb888(g_fb565[g_shown][y * gfx565::W + x]));
  return dimmed(g_pal[g_shell.tint()][gfx::fb[(y / 3) * gfx::W + x / 3]]);   // at full RGB888, as snapshots always were
}

static void writeBMP(const char* path) {
  const int W = gfx565::W, H = gfx565::H;
  FILE* f = fopen(path, "wb"); if (!f) { perror(path); return; }
  uint32_t rowBytes = (uint32_t)W * 3, fileSize = 54 + rowBytes * (uint32_t)H;
  uint8_t hdr[54] = {'B', 'M'}; memcpy(hdr + 2, &fileSize, 4); uint32_t off = 54; memcpy(hdr + 10, &off, 4);
  uint32_t dib = 40; memcpy(hdr + 14, &dib, 4); int32_t w = W, h = H; memcpy(hdr + 18, &w, 4); memcpy(hdr + 22, &h, 4);
  uint16_t planes = 1, bpp = 24; memcpy(hdr + 26, &planes, 2); memcpy(hdr + 28, &bpp, 2);
  fwrite(hdr, 1, 54, f);
  std::vector<uint8_t> row(rowBytes);
  for (int y = H - 1; y >= 0; y--) {
    for (int x = 0; x < W; x++) {
      uint32_t c = framePixel(x, y);
      row[x * 3 + 0] = c & 255; row[x * 3 + 1] = (c >> 8) & 255; row[x * 3 + 2] = (c >> 16) & 255;
    }
    fwrite(row.data(), 1, rowBytes, f);
  }
  fclose(f);
}

// board::expand: the 160x160 indexed frame, 3x, into the buffer about to be shown, only the rows that buffer does not
// already hold; an RGB565 render into a buffer forgets what it held, as on the board.
static gfx565::Expanded g_expanded[2] = {};
// Snapshots read gfx::fb, so every frame is also checked against a whole expansion: a row the bookkeeping wrongly
// skips stops the run here instead of showing only on the board.
static void upscale(uint16_t* dst, const uint16_t* pal) {
  static uint16_t whole[gfx565::W * gfx565::H];
  gfx565::target(whole);
  gfx565::expandIndexed3(gfx::fb, pal);
  gfx565::target(dst);
  gfx565::expandIndexed3(gfx::fb, pal, &g_expanded[g_shown]);
  if (memcmp(dst, whole, sizeof whole)) { fprintf(stderr, "sim: a skipped indexed row is stale\n"); abort(); }
}
static double since(std::chrono::steady_clock::time_point t) {
  return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
}
// What the glass shows, for --record: framePixel()'s view, so only the pixels inside the round glass, and none when dark.
static uint64_t frameHash() {
  const int state[] = {g_dark, g_hires, g_shell.backlight(), g_shell.tint()};
  uint64_t h = record::hash(0xCBF29CE484222325ull, state, g_dark ? sizeof state[0] : sizeof state);
  if (g_dark) return h;
  if (!g_hires) h = record::hash(h, g_pal[g_shell.tint()], sizeof g_pal[0]);
  const int step = g_hires ? 1 : 3, r = 240;   // an indexed row is three of the panel's: the one nearest the middle is widest
  for (int y = 0; y < 2 * r; y += step) {
    const int dy = y + step <= r ? r - (y + step - 1) : y - r, half = (int)sqrtf((float)(r * r - dy * dy));
    const int x0 = (r - half) / step, n = std::min(r + half, 2 * r - 1) / step - x0 + 1;
    h = g_hires ? record::hash(h, g_fb565[g_shown] + y * gfx565::W + x0, (size_t)n * 2)
                : record::hash(h, gfx::fb + y / 3 * gfx::W + x0, (size_t)n);
  }
  return h;
}
// Play the board's sparse DMA list into the simulator framebuffer.
static void drawUpdate(board::UpdateProgress progress) {
  using Picture = board::UpdatePicture;
  alignas(64) static uint16_t chunks[Picture::PIECES][Picture::CHUNK];
  static Picture picture{};
  canvas::clip(canvas::FULL);
  if (!picture.navy) {
    int i = 0;
    picture.eachChunk([&](uint16_t*& c) { c = chunks[i++]; });
    picture.prepare(Picture::BACK_TOP);
  }
  picture.drawProgress(0, progress, 54, 78);
  uint16_t* out = gfx565::fb;
  picture.scan(0, progress, g_ms / 200 % Picture::DOTS, [&](uint16_t* pixels, int n) {
    memcpy(out, pixels, n * sizeof(*out)); out += n;
  });
}
static void renderFrame(bool updating, board::UpdateProgress progress) {
  g_shown ^= 1;
  g_hires = updating || g_shell.surface() == SURFACE_RGB565;
  if (g_hires) { gfx565::target(g_fb565[g_shown]); g_expanded[g_shown].palette = nullptr; }
  if (updating) drawUpdate(progress); else g_shell.render();
}
static void frame(bool down, int x, int y) {   // the shell writes saves itself, through g_store
#ifndef __EMSCRIPTEN__
  if (g_touch) { const board::Touch t = g_touch->step(down, x, y); down = t.down; x = t.x; y = t.y; }
#endif
  const bool dark = g_dark;
  if (g_dark && g_wakeGate.wakes(down, g_ms)) { g_dark = false; g_shell.woke(g_ms); }
  Input in = g_tracker.step(g_wakeGate.pass(down, dark, g_ms), x, y, g_ms);
  in.gx = g_gravity[0]; in.gy = g_gravity[1]; in.gz = g_gravity[2];
  if (g_shakeFrames > 0) { in.gx = (int16_t)(g_shakeFrames-- & 1 ? 1800 : -1800); in.gz = 900; }   // hard jolts side to side
  auto t = std::chrono::steady_clock::now();
  g_sys.tickClockRetry();
#ifndef __EMSCRIPTEN__
  if (g_chaos) g_chaos->pump(g_ms);
#endif
  board::UpdateProgress progress;
  const bool updating = g_sys.updateDisplay(in, progress);
  if (!updating) g_shell.update(now(), g_ms, in);
#ifdef __EMSCRIPTEN__
  island::web::pump();   // the reads of this frame are what the page on show still needs
#endif
  if (g_shell.takeSleep()) { g_dark = true; g_wakeGate.quiet(g_ms); printf("[sim] sleep\n"); }
  g_updateMs += since(t);
  t = std::chrono::steady_clock::now();
  renderFrame(updating, progress);
  g_renderMs += since(t); g_perfFrames++;
  if (!g_hires) upscale(g_fb565[g_shown], g_pal565[g_shell.tint()]);
  const bool sound = g_shell.soundOn(g_ms);   // the firmware asks every frame (board::buzzer): the playtests and the monkey run that path too
  if (record::out) record::frame(g_ms, g_shell.screenName(), frameHash(), sound);
  if (g_sys.rebootDue && !g_sys.radioHeld) { g_sys.rebootDue = false; boot(); }   // restart(): the board reboots between frames
}
// Clamped to the sensor's +-4 g full scale: nothing past it ever reaches Input on the device.
static int16_t mg(const char* s) { int v = atoi(s); return (int16_t)(v < -4000 ? -4000 : v > 4000 ? 4000 : v); }
static void setTilt(const char* x, const char* y, const char* z) { g_gravity[0] = mg(x); g_gravity[1] = mg(y); g_gravity[2] = mg(z); }
static void perf() {
  const int n = g_perfFrames ? g_perfFrames : 1;
  printf("perf frames=%d update=%.3fms render=%.3fms\n", g_perfFrames, g_updateMs / n, g_renderMs / n);
  g_updateMs = g_renderMs = 0; g_perfFrames = 0;
}

// The same frame as writeBMP, as raw RGB triples (PPM order) to stdout.
static void writePPM() {
  const int W = gfx565::W, H = gfx565::H;
  std::vector<uint8_t> buf((size_t)W * H * 3);
  size_t i = 0;
  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) {
      uint32_t c = framePixel(x, y);
      buf[i++] = (c >> 16) & 255; buf[i++] = (c >> 8) & 255; buf[i++] = c & 255;
    }
  }
  printf("PPM %zu\n", buf.size());
  fwrite(buf.data(), 1, buf.size(), stdout);
  fflush(stdout);
}

static bool serveExtra(const char* cmd, const char* a, const char* b) {
  if (!strcmp(cmd, "perf")) { perf(); return false; }
  if (!strcmp(cmd, "sys")) { g_sys.set(a, b); puts("ok"); return true; }
#ifndef __EMSCRIPTEN__
  if (!strcmp(cmd, "apart")) { g_lan.apart = atoi(a) != 0; puts("ok"); return false; }   // out of the other sims' range, or back
#endif
  puts("ok"); return false;
}

// dbg passes its argument on too, so a game fixture can take one ("dbg track 2").
static void dbg(const char* a, const char* b) {
  char cmd[130];
  snprintf(cmd, sizeof cmd, "%s%s%s", a, b[0] ? " " : "", b);
  g_shell.debugCmd(cmd);
}

static void scriptLine(const char* line);   // one --script command, below
// --serve mode: newline-delimited commands on stdin, one response on stdout per command (flushed).
// down/move/up/tick/skip/reset all print "ok"; frame prints a binary PPM (P6) preceded by "PPM <bytes>".
// serveLine runs one command; the browser build (web_cmd below) calls it directly, with no stdin.
static void serveLine(const char* line) {
  static bool down = false; static int cx = 0, cy = 0;
  char cmd[32] = {0}; char a[64] = {0}, b[64] = {0};
  if (sscanf(line, "%31s %63s %63s", cmd, a, b) < 1) return;
  if (!strcmp(cmd, "down")) { down = true; cx = atoi(a); cy = atoi(b); frame(true, cx, cy); g_ms += 33; puts("ok"); }
  else if (!strcmp(cmd, "move")) { cx = atoi(a); cy = atoi(b); frame(down, cx, cy); g_ms += 33; puts("ok"); }
  else if (!strcmp(cmd, "up")) { down = false; frame(false, cx, cy); g_ms += 33; puts("ok"); }
  else if (!strcmp(cmd, "tick")) { int ms = atoi(a); for (int t = 0; t < ms; t += 33) { frame(down, cx, cy); g_ms += 33; } puts("ok"); }
  else if (!strcmp(cmd, "skip")) { g_epoch += (uint32_t)atol(a); frame(down, cx, cy); g_ms += 33; puts("ok"); }
  else if (!strcmp(cmd, "reset")) { reset(); down = false; puts("ok"); }
  else if (!strcmp(cmd, "frame")) writePPM();
  else if (!strcmp(cmd, "dbg")) { dbg(a, b); puts("ok"); }
  else if (!strcmp(cmd, "tilt")) { char c[64] = {0}; sscanf(line, "%*s %*s %*s %63s", c); setTilt(a, b, c); puts("ok"); }
  else if (!strcmp(cmd, "shake")) { g_shakeFrames = 6; puts("ok"); }
  else if (!strcmp(cmd, "do")) { scriptLine(line + 3); puts("ok"); }   // any --script command (two sims in step)
  else if (serveExtra(cmd, a, b)) { frame(down, cx, cy); g_ms += 33; }
}
static void runServe() {
  char line[256];
  while (fgets(line, sizeof line, stdin)) { serveLine(line); fflush(stdout); }
}

#ifdef __EMSCRIPTEN__
// A failed piece waits before it is asked for again. The rest of the page carries on.
EM_JS(void, island_fetch, (const char* path, uint32_t piece), {
  const url = UTF8ToString(path), stop = new AbortController(), late = setTimeout(() => stop.abort(), 60000);
  fetch(url, { signal: stop.signal })
    .then(answer => answer.ok ? answer.arrayBuffer() : Promise.reject(new Error(answer.status)))
    .then(body => {
      const bytes = new Uint8Array(body), at = _island_arrive(piece, bytes.length);
      if (!at) throw new Error("size");
      HEAPU8.set(bytes, at);
    })
    .catch(() => setTimeout(() => _island_lost(piece), 2000))
    .finally(() => clearTimeout(late));
});
// The browser build (make web, a release asset that porthole.games plays): the page sends --serve commands through web_cmd and paints web_frame, the
// panel as RGBA, every animation frame.
extern "C" EMSCRIPTEN_KEEPALIVE void web_cmd(const char* line) {
  if (!strcmp(line, "checkpoint")) g_shell.checkpoint();
  else serveLine(line);
}
extern "C" EMSCRIPTEN_KEEPALIVE const uint8_t* web_frame() {
  static uint8_t rgba[gfx565::W * gfx565::H * 4];
  uint8_t* p = rgba;
  for (int y = 0; y < gfx565::H; y++)
    for (int x = 0; x < gfx565::W; x++, p += 4) {
      const uint32_t c = framePixel(x, y);
      p[0] = (c >> 16) & 255; p[1] = (c >> 8) & 255; p[2] = c & 255; p[3] = 255;
    }
  return rgba;
}
#endif

// ---- script mode. step() advances one 40 ms frame exactly like `wait`, so playtest runs replay identically.
struct Finger { bool down = false; int x = 0, y = 0; };
static void step(bool down, int x, int y) { frame(down, x, y); g_ms += 40; }
static uint32_t g_rng = 1;  // own LCG: a monkey seed replays the same gestures on every platform
static int mrand(int n) { g_rng = g_rng * 1664525u + 1013904223u; return (int)((g_rng >> 8) % (uint32_t)n); }
static void monkeyPoint(int& x, int& y) { do { x = 2 + mrand(157); y = 2 + mrand(157); } while ((x - 80) * (x - 80) + (y - 80) * (y - 80) > 78 * 78); }
static void press(int x, int y, int ms) { for (int t = 0; t < ms; t += 40) step(true, x, y); step(false, x, y); }  // 80 ms = the script `tap`
static void drag(int x, int y) {
  int ex, ey, k = 4 + mrand(5); monkeyPoint(ex, ey);
  step(true, x, y); for (int j = 1; j <= k; j++) step(true, x + (ex - x) * j / k, y + (ey - y) * j / k); step(false, ex, ey);
}
// Chaos monkey: a kid mashing the glass. 65% taps, 10% double taps, 10% drags, 10% slow taps (30-200 ms), 5% long presses.
static void monkey(int n, uint32_t seed) {
#ifndef __EMSCRIPTEN__
  if (g_touch && g_touchMonkey) g_touch->settle(false);
#endif
  g_rng = seed;
  for (int i = 1; i <= n; i++) {
    int x, y, r = mrand(100); monkeyPoint(x, y);
    if (r < 65) press(x, y, 80);
    else if (r < 75) { press(x, y, 80); press(x, y, 80); }  // double tap: the second press starts 120 ms after the first
    else if (r < 85) drag(x, y);
    else if (r < 95) press(x, y, 30 + mrand(171));
    else press(x, y, 700);
    for (int t = 0, w = 40 + mrand(461); t < w; t += 40) step(false, x, y);
    if (i % 100 == 0) printf("monkey %d screen=%s\n", i, g_shell.screenName());
  }
#ifndef __EMSCRIPTEN__
  if (g_touch && g_touchMonkey) g_touch->settle(true);
#endif
  puts("monkey done");
}
// Steps frames like `wait` and reports each trick-lesson glow: the orange (C_ORANGE) ring at the lit zone. Rows above
// y=26 are skipped (the home button); a dozen pixels minimum so stray confetti does not count.
static void watch(int ms, const Finger& f) {
  bool was = false;
  for (int t = 0; t < ms; t += 40) {
    step(f.down, f.x, f.y);
    long sx = 0, sy = 0, n = 0;
    for (int py = 26; py < gfx::H; py++) for (int px = 0; px < gfx::W; px++) if (gfx::fb[py * gfx::W + px] == C_ORANGE) { sx += px; sy += py; n++; }
    if (n >= 12 && !was) printf("glow %ld %ld\n", (sx + n / 2) / n, (sy + n / 2) / n);
    was = n >= 12;
  }
}
static void audit(const Finger& f) {  // one audited frame: every hit region and text box the screen touched
  UiAudit::enabled = true; gfx::textLogEnabled = true; UiAudit::reset(); gfx::textLogReset();
  step(f.down, f.x, f.y);
  const char* screen = g_sys.verifying() ? "sys_verifying" : g_shell.screenName();
  printf("ui screen=%s regions=%d texts=%d\n", screen, UiAudit::count, gfx::textLogCount);
  for (int i = 0; i < UiAudit::count; i++) printf("region %d %d %d %d\n", UiAudit::regions[i].x, UiAudit::regions[i].y, UiAudit::regions[i].w, UiAudit::regions[i].h);
  for (int i = 0; i < gfx::textLogCount; i++) {
    const gfx::TextBox& t = gfx::textLog[i];
    if (t.rgb) printf("text %d %d %d %d rgb=%06X bg=%06X\n", t.x, t.y, t.w, t.h, (unsigned)t.color, (unsigned)t.bg);
    else printf("text %d %d %d %d color=%u bg=%u\n", t.x, t.y, t.w, t.h, (unsigned)t.color, (unsigned)t.bg);
  }
  UiAudit::enabled = false; gfx::textLogEnabled = false;
}
// newgame KID PET: a fresh device with one profile (age 8) whose pup is already adopted, opened in Pets Club (splash).
static void newgame(const char* kid, const char* pup) {
  reset();
  int id = g_shell.createProfile(kid, 8, "");
  Save s; pet::adopt(s, now(), kid, pup); s.kidAge = 8; pet::seal(s);
  g_store.save(g_pets.store(), shell::key('s', id), &s, sizeof s);
  g_shell.openApp(g_pets.name());
}

// Each script command gets the finger (it persists between lines for down/move/up/wait) and up to three words.
using Cmd = void (*)(Finger&, const char*, const char*, const char*);
struct Named { const char* name; Cmd fn; };
static const Named COMMANDS[] = {
  {"tap", [](Finger&, const char* a, const char* b, const char*) { press(atoi(a), atoi(b), 80); }},
  {"hold", [](Finger&, const char* a, const char* b, const char*) { press(atoi(a), atoi(b), 1000); }},   // a long press fires at 600 ms
  {"down", [](Finger& f, const char* a, const char* b, const char*) { f = {true, atoi(a), atoi(b)}; step(true, f.x, f.y); }},
  {"move", [](Finger& f, const char* a, const char* b, const char*) { f.x = atoi(a); f.y = atoi(b); step(f.down, f.x, f.y); }},
  {"up", [](Finger& f, const char*, const char*, const char*) { f.down = false; step(false, f.x, f.y); }},
  {"wait", [](Finger& f, const char* a, const char*, const char*) { for (int t = 0; t < atoi(a); t += 40) step(f.down, f.x, f.y); }},
  {"skip", [](Finger& f, const char* a, const char*, const char*) { g_epoch += (uint32_t)atol(a); step(f.down, f.x, f.y); }},
  {"snap", [](Finger& f, const char* a, const char*, const char*) {
     char p[256]; snprintf(p, sizeof p, "build/host/%s.bmp", a[0] ? a : "snap"); frame(f.down, f.x, f.y); writeBMP(p); printf("wrote %s\n", p);
     const App* on = g_shell.onGlass();   // tools/pixel_audit.py measures the shot against this game's look
     printf("look %s %s\n", g_shell.surface() == SURFACE_RGB565 ? "rgb565" : "indexed", on ? on->name() : "shell"); }},
  {"reset", [](Finger& f, const char*, const char*, const char*) { reset(); f.down = false; }},
  {"profile", [](Finger&, const char* a, const char* b, const char* c) { g_shell.createProfile(a, (uint8_t)atoi(b), c); }},
  {"app", [](Finger&, const char* a, const char*, const char*) { if (!g_shell.openApp(a)) printf("app %s: not opened\n", a); }},
  {"newgame", [](Finger& f, const char* a, const char* b, const char*) { newgame(a, b); f.down = false; }},
  {"debug", [](Finger&, const char*, const char*, const char*) { g_shell.debugPrint(); g_sys.print(); g_feed.print(); printf("[sim dark=%d]\n", g_dark); }},
  {"ui", [](Finger& f, const char*, const char*, const char*) { audit(f); }},
  {"dbg", [](Finger&, const char* a, const char* b, const char*) { dbg(a, b); }},
  {"screen", [](Finger&, const char*, const char*, const char*) { printf("screen=%s\n", g_shell.screenName()); }},
  {"echo", [](Finger&, const char* a, const char*, const char*) { puts(a); }},
  {"watch", [](Finger& f, const char* a, const char*, const char*) { watch(atoi(a), f); }},
  {"monkey", [](Finger& f, const char* a, const char* b, const char*) { monkey(atoi(a), (uint32_t)strtoul(b, nullptr, 10)); f.down = false; }},
  {"tilt", [](Finger&, const char* a, const char* b, const char* c) { setTilt(a, b, c); }},
  {"shake", [](Finger& f, const char*, const char*, const char*) { g_shakeFrames = 6; while (g_shakeFrames) step(f.down, f.x, f.y); }},
  {"perf", [](Finger&, const char*, const char*, const char*) { perf(); }},
  {"reboot", [](Finger& f, const char*, const char*, const char*) { boot(); f.down = false; }},
  {"sys", [](Finger&, const char* a, const char* b, const char*) { g_sys.set(a, b); }},
  {"feed", [](Finger&, const char* a, const char* b, const char*) { g_feed.set(a, b); }},
  {"spool", [](Finger&, const char* a, const char* b, const char*) { spoolCmd(a, b); }},
  {"env", [](Finger&, const char* a, const char* b, const char*) { setenv(a, b, 1); }},
  {"batches", [](Finger&, const char*, const char*, const char*) {
     auto& q = SimSystem::telem();
     if (strcmp(q.config().token, "phc_sim")) { fprintf(stderr, "batches requires sys telemetry\n"); exit(1); }
     while (q.size()) {
       char body[8192]; int taken = 0;
       if (!q.batch(body, sizeof body, &taken) || !taken) { fprintf(stderr, "cannot serialize batch\n"); exit(1); }
       puts(body); q.drop(taken);
     }
  }},
  {"store", [](Finger& f, const char* a, const char*, const char*) { g_store.shut_ = !strcmp(a, "shut"); boot(); f.down = false; }},
};
static void scriptLine(const char* line) {
  static Finger finger;
  char cmd[32] = {0}, a[64] = {0}, b[64] = {0}, c[64] = {0};
  if (sscanf(line, "%31s %63s %63s %63s", cmd, a, b, c) < 1 || cmd[0] == '#') return;
  const Named* hit = nullptr;
  for (const Named& n : COMMANDS) if (!strcmp(cmd, n.name)) hit = &n;
  if (hit) hit->fn(finger, a, b, c); else fprintf(stderr, "unknown command: %s\n", cmd);
}
static void runScript(const char* path) {
  FILE* f = fopen(path, "r"); if (!f) { perror(path); exit(1); }
  setvbuf(stdout, nullptr, _IOLBF, 0);  // keep every line written before a sanitizer abort
  char line[256];
  while (fgets(line, sizeof line, f)) scriptLine(line);
  fclose(f);
}

#ifndef __EMSCRIPTEN__
// ---- the touch sweep (sim --touch-sweep [--seed N | --seeds A-B] [--profile ROOM] [--keep-going]): each seed boots a
// fresh board with two kids (Sam with a code, Oki without), puts it somewhere (the picker, the launcher, a game, Sam's
// code pad in a wait) and lets one of host/touch_noise.h's rooms at the glass, then checks what noise must never do:
//   - crash, or leave a screen with no way out: once the room calms, a kid pressing the top button gets home;
//   - with nobody touching (`ghosts`), anything that takes a hold: sleep, Admin, delete, a game's held way out during
//     play (`palms` counts those instead: a resting palm is a hand on the glass);
//   - a profile gone without its "Hold to delete" screen first;
//   - a code typed while a kid taps through the end of a wait (PIN_CALM_MS: the keys stay away until the glass rests).
static bool is(const char* a, const char* b) { return !strcmp(a, b); }
static bool home() { return is(g_shell.screenName(), "launcher") || is(g_shell.screenName(), "picker"); }
static uint8_t strikes() { return shell::loadPinLocks(g_store).lock[0].strikes; }

// Two kids; Sam (id 0) has the code 1234, and an admin code 2468 is set unless `codes` is false (a tap on the
// picker's New then asks it: a ghost's tap would reach a grown-ups' screen without any hold). Lands on Oki's launcher.
static void family(bool codes) {
  wipe();
  if (codes) { const uint16_t admin = shell::pinCode("2468"); g_store.save("sys", "admin", &admin, sizeof admin); }
  boot();
  g_shell.createProfile("Sam", 8, codes ? "1234" : "");   // no codes: a row's delete hold shows no_delete, seen
  g_shell.createProfile("Oki", 7, "");
  step(false, 0, 0);
}
static void tapAt(int x, int y, int ms = 80) { press(x, y, ms); for (int i = 0; i < 15; i++) step(false, x, y); }
// Sam's pad, its keys away for a 5 s wait (four wrong tries) that started this second.
static void padInAWait() {
  family(true);
  shell::PinLocks l;
  l.lock[0] = {now(), 4, 0, shell::pinCode("1234")};
  shell::savePinLocks(g_store, l);
  boot();
  step(false, 0, 0);
  const ui::Box sam = launcher::picker(0, 3);
  tapAt(sam.x + sam.w / 2, sam.y + sam.h / 2);
}
enum Scene { SC_PICKER, SC_LAUNCHER, SC_PAD, SC_GAME };
static Scene setScene(chaos::Rng& rng, const chaos::Fingers& f) {
  const uint32_t r = rng.below(10);   // half the seeds in a game (more in an empty room: holds), the rest at the shell
  const Scene at = r < (f.kid ? 5u : 7u) ? SC_GAME : r < 8 ? SC_PICKER : r < 9 || !f.kid ? SC_LAUNCHER : SC_PAD;
  if (at == SC_PAD) { padInAWait(); return at; }
  family(f.kid);
  if (at == SC_PICKER) { boot(); step(false, 0, 0); }
  if (at == SC_GAME) {
    g_shell.openApp(APPS[rng.below(N_APPS)]->name());
    for (int i = 0; i < 60; i++) step(false, 0, 0);
  }
  return at;
}

// The kid's next gesture: the monkey's mix (taps, double taps, drags, slow taps, long presses) plus the room's very
// quick and very long presses, then a pause. On the pad, quick taps on the keys and nothing longer.
struct Hand { int x = 80, y = 80, ex = 80, ey = 80, left = 0, len = 0, gap = 0; bool down = false; };
static void nextGesture(Hand& h, chaos::Rng& rng, const chaos::Fingers& f, bool pad) {
  do { h.x = (int)rng.below(160); h.y = (int)rng.below(160); } while (!gfx::inCircle(h.x, h.y, 2));
  if (pad) { h.x = 40 + (int)rng.below(81); h.y = 45 + (int)rng.below(95); }
  h.ex = h.x; h.ey = h.y;
  const int r = (int)rng.below(100);
  if (pad) h.len = (int)rng.range(1, 4);
  else if (r < f.quick) h.len = 1;
  else if (r < f.quick + f.slow) h.len = (int)rng.range(50, 150);
  else if (r < 70) h.len = 2;
  else if (r < 80) { h.len = (int)rng.range(4, 9); h.ex = (int)rng.below(160); h.ey = (int)rng.below(160); }   // a drag
  else if (r < 95) h.len = (int)rng.range(1, 5);
  else h.len = 18;
  h.left = h.len;
  h.gap = pad ? (int)rng.range(2, 8) : (int)rng.range(1, 12);
}
static void kidFrame(Hand& h, chaos::Rng& rng, const chaos::Fingers& f, bool pad) {
  if (!h.left && !h.gap) nextGesture(h, rng, f, pad);
  if (h.left) {
    const int k = h.len - h.left--;
    step(true, h.x + (h.ex - h.x) * k / h.len, h.y + (h.ey - h.y) * k / h.len);
    return;
  }
  h.gap--;
  step(false, h.ex, h.ey);
}

struct Seen { char was[32]; int kids; bool dark; int heldMs; };   // heldMs: UiAudit's, a frame ago
// Something only a hold does, seen since the last frame (`ghosts`: nothing else touched the glass).
static const char* heldBy(const Seen& w) {
  const char* now = g_shell.screenName();
  if (!w.dark && g_dark) return "the board went to sleep";
  if (!strncmp(now, "sys_", 4) && strncmp(w.was, "sys_", 4)) return "Admin opened";
  if ((is(now, "delete") || is(now, "no_delete")) && !is(w.was, now)) return "a delete hold";
  constexpr int FULL = ui::HOLD_MS;
  if (UiAudit::heldMs >= FULL && w.heldMs < FULL) return "a sign held its whole time";
  return nullptr;
}
static void checkFrame(Seen& w, const chaos::Fingers& f, chaos::TouchStats& st) {
  const char* now = g_shell.screenName();
  assert(now && *now);
  if (!f.kid) {
    const char* held = heldBy(w);
    if (held && !strcmp(f.name, "palms")) {
      st.held++;
      if (getenv("CHAOS_TRACE")) fprintf(stderr, "a palm: %s (%s -> %s)\n", held, w.was, now);
    }
    else if (held) { fprintf(stderr, "touch: %s from noise alone (%s -> %s)\n", held, w.was, now); abort(); }
  }
  if (g_shell.profileCount() < w.kids && !is(w.was, "delete")) {
    fprintf(stderr, "touch: a profile went without its confirmation (%s -> %s)\n", w.was, now);
    abort();
  }
  snprintf(w.was, sizeof w.was, "%s", now);
  w.kids = g_shell.profileCount();
  w.dark = g_dark;
  w.heldMs = UiAudit::heldMs;
}
// One frame with the UI audit on: the screen's targets land in UiAudit::regions.
template <class F> static void audited(F frame) {
  UiAudit::enabled = true; UiAudit::reset();
  frame();
  UiAudit::enabled = false;
}
// Once the room calms, a kid looking for home: wakes the glass, then presses the screen's targets one after another
// (held 760 ms where the game starts a ui::Hold under the finger, tapped elsewhere), the one nearest the top's middle
// first (the back or home button), then the biggest, each once a screen, until the launcher or the picker shows. A
// screen none of them leaves is stuck.
struct Tried { char screen[32]; int x, y; };
static bool tried(const std::vector<Tried>& t, int x, int y) {
  for (const Tried& a : t) if (is(a.screen, g_shell.screenName()) && a.x == x && a.y == y) return true;
  return false;
}
static long rank(const UiAudit::Rect& r) {
  const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
  return cy <= 30 ? (long)(cx - 80) * (cx - 80) + (long)(cy - 12) * (cy - 12) : (1L << 20) - (long)r.w * r.h;
}
static bool target(int& x, int& y, const std::vector<Tried>& done) {
  audited([&] { step(false, x, y); });
  long best = 1L << 30;
  for (int i = 0; i < UiAudit::count; i++) {
    const UiAudit::Rect& r = UiAudit::regions[i];
    const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    if (gfx::inCircle(cx, cy) && !tried(done, cx, cy) && rank(r) < best) { best = rank(r); x = cx; y = cy; }
  }
  return best < (1L << 30);
}
// A finger comes down on (x, y): is it on something that takes a hold?
static bool takesHold(int x, int y) { audited([&] { step(true, x, y); }); return UiAudit::heldMs >= 0; }
// Before the room: a kid starting the game, tapping its biggest target (Play, Go, OK) until a page with a held way out
// shows, so the noise meets the pages where holds matter. Gives up after a few: the room plays wherever it is.
static void intoPlay() {
  for (int tries = 0; tries < 8 && !home(); tries++) {
    int sx = 80, sy = 12;
    if (target(sx, sy, {}) && sy <= 30) {
      const bool held = takesHold(sx, sy);
      step(true, 80, 60); step(false, 80, 60);   // slides off: no tap
      if (held) return;
    }
    audited([] { step(false, 0, 0); });
    int x = -1, y = -1, area = 0;
    for (int i = 0; i < UiAudit::count; i++) {
      const UiAudit::Rect& r = UiAudit::regions[i];
      if (r.w * r.h > area && gfx::inCircle(r.x + r.w / 2, r.y + r.h / 2) && r.y + r.h / 2 > 30) {
        area = r.w * r.h; x = r.x + r.w / 2; y = r.y + r.h / 2;
      }
    }
    if (x < 0) return;
    tapAt(x, y);
  }
}
static void wayOut() {
  for (int i = 0; i < 25; i++) step(false, 0, 0);
  std::vector<Tried> done;
  for (int tries = 0; tries < 150 && !home(); tries++) {
    if (g_dark) { tapAt(80, 80); continue; }
    int x = 80, y = 12;
    if (!target(x, y, done)) {   // every target on this screen tried: round again here
      std::erase_if(done, [](const Tried& t) { return is(t.screen, g_shell.screenName()); });
      target(x, y, done);
    }
    Tried t = {{}, x, y};
    snprintf(t.screen, sizeof t.screen, "%s", g_shell.screenName());
    done.push_back(t);
    if (getenv("CHAOS_TRACE")) fprintf(stderr, "way out: %s, press %d %d\n", t.screen, x, y);
    tapAt(x, y, takesHold(x, y) ? 720 : 40);   // after takesHold's own 40 ms
  }
  if (!home()) { fprintf(stderr, "touch: no way out of %s\n", g_shell.screenName()); abort(); }
}

// The ghosts' aim: the targets this frame's screen tested (the UI audit's regions), where a phantom touch matters.
static void aimGhosts() {
  auto& at = g_touch->aims();
  at.clear();
  for (int i = 0; i < UiAudit::count; i++) at.push_back({UiAudit::regions[i].x + UiAudit::regions[i].w / 2, UiAudit::regions[i].y + UiAudit::regions[i].h / 2});
}
static uint32_t g_sweepEpoch = 0, g_sweepMs = 0;   // every seed starts on the same clock: a replay is the sweep's run
static void touchRoom(uint32_t seed, const chaos::Fingers& f, chaos::TouchStats& st) {
  chaos::Rng rng(seed ^ 0x70C4u);
  g_ms = g_sweepMs; g_epoch = g_sweepEpoch;
  delete g_touch; g_touch = nullptr;
  g_tracker = InputTracker{}; g_wakeGate = WakeGate{};
  const Scene scene = setScene(rng, f);
  if (scene == SC_GAME && rng.pct(60)) intoPlay();
  g_touch = new chaos::Touch(f, seed, &st);
  Seen w = {};
  snprintf(w.was, sizeof w.was, "%s", g_shell.screenName());
  w.kids = g_shell.profileCount(); w.dark = g_dark; w.heldMs = -1;
  const bool pad = scene == SC_PAD && is(w.was, "pin");
  char at[32];
  snprintf(at, sizeof at, "%s", w.was);
  const int frames = pad ? 175 : (int)rng.range(150, 400);   // the pad: 7 s, through the 5 s wait's end
  Hand h;
  bool stayed = pad;   // on the pad all through: a kid who went back and opened it again starts afresh
  for (int i = 0; i < frames; i++) {
    audited([&] { if (f.kid) kidFrame(h, rng, f, pad); else step(false, 0, 0); });
    if (f.aim) aimGhosts();
    checkFrame(w, f, st);
    stayed = stayed && is(w.was, "pin");
  }
  st.frames += (uint64_t)frames;
  if (getenv("CHAOS_TRACE")) fprintf(stderr, "seed %u %s: scene %d from %s, after %d frames %s\n", seed, f.name, (int)scene, at,
                                     frames, g_shell.screenName());
  if (stayed && strikes() != 4) { fprintf(stderr, "touch: a code was typed while the kid tapped through the wait (strikes %u)\n", strikes()); abort(); }
  g_touch->settle(true);
  wayOut();
}
static int touchSweep(int argc, char** argv) {
  static char cmd[200];   // the sweep's argv[0]: what its replay line prints
  snprintf(cmd, sizeof cmd, "%s --touch-sweep", argv[0]);
  argv[1] = cmd;
  g_sweepEpoch = g_epoch; g_sweepMs = g_ms;
  const int rc = chaos::sweep(argc - 1, argv + 1, 30, chaos::FINGERS,
                              chaos::Job<chaos::Fingers, chaos::TouchStats>{touchRoom, chaos::report});
  wipe(); rmdir("build/host"); rmdir("build");
  if (chdir("../..") == 0) rmdir(g_sweepDir);
  return rc;
}
#endif

#ifdef HAVE_SDL
static void onKey(SDL_Keycode k, bool& run) {
  if (k == SDLK_q || k == SDLK_ESCAPE) run = false;
  if (k == SDLK_h) g_epoch += 3600;            // +1 hour
  if (k == SDLK_d) g_epoch += 86400;           // +1 day
  if (k == SDLK_n) g_epoch += 8 * 3600;        // +8 hours (a night)
  if (k == SDLK_s) { writeBMP("build/host/shot.bmp"); printf("wrote build/host/shot.bmp\n"); }
  if (k == SDLK_r) reset();
  if (k == SDLK_p) g_shell.debugPrint();
  if (k == SDLK_b) g_shell.debugCmd("light");   // the next brightness, as the launcher's sun picks it
  if (k == SDLK_SPACE) g_shakeFrames = 6;
}
// The motion sensor: left/right turn gravity, up lays the board flatter, down stands it up.
static void onArrow(SDL_Keycode k) {
  if (k != SDLK_LEFT && k != SDLK_RIGHT && k != SDLK_UP && k != SDLK_DOWN) return;
  float a = atan2f(g_gravity[0], g_gravity[1]), m = fminf(1, hypotf(g_gravity[0], g_gravity[1]) / 1000);
  a += k == SDLK_LEFT ? -0.15f : k == SDLK_RIGHT ? 0.15f : 0;
  m = fminf(1, fmaxf(0, m + (k == SDLK_DOWN ? 0.1f : k == SDLK_UP ? -0.1f : 0)));
  g_gravity[0] = (int16_t)(sinf(a) * m * 1000); g_gravity[1] = (int16_t)(cosf(a) * m * 1000); g_gravity[2] = (int16_t)(-sqrtf(1 - m * m) * 1000);
}
static void runWindow() {
  SDL_Init(SDL_INIT_VIDEO);
  SDL_Window* win = SDL_CreateWindow("Porthole", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 480, 480, SDL_WINDOW_ALLOW_HIGHDPI);
  SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  SDL_Texture* tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, gfx565::W, gfx565::H);
  bool run = true, down = false; int mx = 0, my = 0; uint32_t start = SDL_GetTicks();
  static uint32_t pix[gfx565::W * gfx565::H];
  while (run) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT) run = false;
      if (e.type == SDL_MOUSEBUTTONDOWN) { down = true; mx = e.button.x / 3; my = e.button.y / 3; }
      if (e.type == SDL_MOUSEBUTTONUP) down = false;
      if (e.type == SDL_MOUSEMOTION) { mx = e.motion.x / 3; my = e.motion.y / 3; }
      if (e.type == SDL_KEYDOWN) { onKey(e.key.keysym.sym, run); onArrow(e.key.keysym.sym); }
    }
    g_ms = SDL_GetTicks() - start;
    frame(down, mx, my);
    for (int i = 0; i < gfx565::W * gfx565::H; i++) pix[i] = 0xFF000000u | framePixel(i % gfx565::W, i / gfx565::W);   // the panel's own pixels
    SDL_UpdateTexture(tex, nullptr, pix, gfx565::W * 4);
    SDL_RenderClear(ren); SDL_RenderCopy(ren, tex, nullptr, nullptr); SDL_RenderPresent(ren);
  }
  SDL_Quit();
}
#else
static void runWindow() { fprintf(stderr, "built without SDL; use --script\n"); }
#endif

static void initPanel() {
  for (int t = 0; t < TINT_COUNT; t++) {
    palette_build((Tint)t, g_pal[t]);
    for (int i = 0; i < C_COUNT; i++) g_pal565[t][i] = rgb888_to_565(g_pal[t][i]);
  }
  for (auto& b : g_fb565) for (uint16_t& p : b) p = 0xF81F;
  gfx565::target(g_fb565[0]);
}

struct Args { const char* script = nullptr; const char* log = nullptr; bool serve = false; };
static Args parseArgs(int argc, char** argv) {
  Args a;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--script") && i + 1 < argc) a.script = argv[++i];
    else if (!strcmp(argv[i], "--record") && i + 1 < argc) a.log = argv[++i];
    else if (!strcmp(argv[i], "--serve")) a.serve = true;
    else if (!strcmp(argv[i], "--now") && i + 1 < argc) g_epoch = (uint32_t)atol(argv[++i]);
    else if (!strcmp(argv[i], "--fresh")) wipe();
  }
  return a;
}
static bool startRecord(const char* path) {
  if (!path) return true;
  if (!record::begin(path)) return false;
  SimSystem::telem();   // on from the start, as on a board: here it otherwise waits for its first use, and events go nowhere
  return true;
}
static void endRecord() {
  App* open = nullptr;
  for (App* app : APPS) if (app == g_shell.onGlass()) open = app;
  record::end(open);
}

int main(int argc, char** argv) {
  initPanel();
  // Default clock: a fixed Tuesday 16:00 local so snapshots are deterministic; --now overrides.
  g_epoch = 1790000000u - (1790000000u % 86400u) + 16 * 3600;
  const Args args = parseArgs(argc, argv);
#ifndef __EMSCRIPTEN__
  if (!chaosArg(argc, argv)) return 2;
  g_lan.apart = args.script != nullptr;   // a script plays alone: playtests run side by side and must not meet on the radio
#endif
#ifdef __EMSCRIPTEN__
  mkdir("build", 0755); mkdir("build/host", 0755);   // FileStore lives in this tab's memory.
  longVisit();
#endif
  if (!startRecord(args.log)) return 2;
  boot(false);
  g_epoch = timezones::toUtc(g_epoch);   // --now and the deterministic default remain local-wall inputs
  g_shell.update(now(), g_ms, Input{});   // initial programmatic profile/newgame hooks run before the first rendered frame
#ifndef __EMSCRIPTEN__
  if (touchSweepAsked(argc, argv)) return touchSweep(argc, argv);
#endif
#ifdef __EMSCRIPTEN__
  demoProfile();
  return 0;   // the runtime stays up; the page drives it through web_cmd
#endif
  if (args.script) runScript(args.script);
  else if (args.serve) runServe();
  else runWindow();
  endRecord();
  return 0;
}
