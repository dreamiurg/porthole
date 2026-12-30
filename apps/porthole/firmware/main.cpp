// Porthole firmware entry point: the shell (profiles, launcher) hosting the games in APPS.
#include <Arduino.h>
#include <nvs.h>
#include "battest.h"
#include "battery.h"
#include "lines_writer.h"
#include "board.h"
#include "esp_heap_caps.h"
#include "esp_ota_ops.h"
#include "both.h"
#include "fastmem.h"
#include "installed.h"
#include "games/apps.h"
#include "gfx565.h"
#include "net.h"
#include "nvs.h"
#include "panel_feed.h"
#include "pn532.h"
#include "shell.h"
#include "telemetry_queue.h"
#include "timezone.h"
#include "trace.h"
#include "update_picture.h"
#include "update_scanout.h"
#include "usb_host.h"
#include "hal/dma_types.h"

#if !CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE || !CONFIG_APP_ROLLBACK_ENABLE
#error "Porthole requires OTA rollback and deferred boot confirmation"
#endif

// The shell's storage is the board's NVS, addressed by (namespace, key).
struct NvsStore : shell::Store {
  size_t load(const char* ns, const char* key, void* buf, size_t max) override { return board::loadBlob(ns, key, buf, max, &failed_); }
  bool failed() const override { return failed_; }
  bool shut() const override { return board::nvsInit() != 0; }
  bool save(const char* ns, const char* key, const void* data, size_t len) override { return board::saveBlob(ns, key, data, len); }
  void erase(const char* ns, const char* key) override { board::eraseBlob(ns, key); }
  bool failed_ = false;
};

static NvsStore g_store;
// The Spools app's scanner: always built (serial spoolkey and spools work without a reader), shown only after the
// boot probe finds the PN532.
struct SpoolFlash final : spool::Flash {
  size_t load(const char* ns, const char* key, void* buf, size_t max) override { return board::loadBlob(ns, key, buf, max); }
  bool save(const char* ns, const char* key, const void* data, size_t len) override { return board::saveBlob(ns, key, data, len); }
  void erase(const char* ns, const char* key) override { board::eraseBlob(ns, key); }
};
static SpoolFlash g_spoolFlash;
static pn532::Reader g_spoolReader;
static net::SpoolServer g_spoolServer;
static spool::Scanner& g_station = psram::make<spool::Scanner>();
static App* g_apps[MAX_APPS];
static uint8_t g_appIds[MAX_APPS];
static net::Updater g_sys;
static net::Radar g_feed;   // Radar's planes; shares the radio with g_sys
static net::Nearby g_nearby;// games played together (Rally) over ESP-NOW; shares the radio too
static Shell& g_shell = psram::make<Shell>();   // ~12 KB kept off static internal RAM
static InputTracker g_input;
static uint16_t g_pal[TINT_COUNT][C_COUNT];
static ActivityTracker g_activity;   // raw touch (even a swallowed one) or a move of the board: wakes and keeps it lit
static uint8_t g_backlight = 0;   // board::init() leaves it off; the first lit frame goes through dimWhenIdle, like a wake
static bool g_touchLog = false;
static bool g_hires = false;   // the last frame was an RGB565 app's
static uint32_t g_bootUtcEpoch = 0, g_bootMillis = 0;
static bool g_rtcUtcReady = false;
static uint32_t g_nextCheckpoint = 3600000u;
// Test harness (tools/devctl.py): a synthetic finger held at logical (x, y) until `until`, then released.
static struct { bool on; int x, y; uint32_t until; } g_fake = {};
// Gravity for Input (milli-g, screen frame): the last good sensor reading, or the harness's "G" override while it is on.
static int16_t g_grav[3] = {0, 0, -1000};
static bool g_gravFake = false;
// Frame metrics for "M": per frame, in us, the loop period and the time spent in shell update, render and present, over
// the last MT_N frames; and the longest present since boot (the wait for the driver's frame ack: board::presentHires).
enum { MT_FRAME, MT_UPDATE, MT_RENDER, MT_PRESENT, MT_COUNT };
static const int MT_N = 64;
struct Metrics { uint32_t frame[MT_N][MT_COUNT]; uint32_t presentMax; };
static Metrics& g_mt = psram::make<Metrics>();   // 1 KB of debug counters: not worth static internal RAM
static int g_mtAt = 0;
// Every frame while the trace (V) is on, printed when it goes off: percentiles and the odd slow frame, which "M"'s mean
// hides. Printing each frame as it happens would slow the frames it measures.
struct FrameLog { uint32_t at, update, render, total; bool down; char screen[19]; };
static const int LOG_N = 4096;   // over a minute at the panel's rate; the newest stay
static FrameLog* g_log = nullptr;
static uint32_t g_logged = 0;

// RTC and running base are UTC. Only the main core derives local-wall seconds for shell/game day and time rules.
static uint32_t utcNow() {
  const uint32_t seconds = (millis() - g_bootMillis) / 1000u;
  g_bootUtcEpoch += seconds; g_bootMillis += seconds * 1000u;
  return g_bootUtcEpoch;
}
static uint32_t nowSec() { return timezones::local(utcNow()); }

// Compile-time fallback clock: release builds use UTC; it is a lower bound when no trustworthy RTC/sample survives.
static uint32_t buildEpoch() {
  static const char* months = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char mon[4] = {0}; int d, y, hh, mm, ss;
  sscanf(__DATE__, "%3s %d %d", mon, &d, &y); sscanf(__TIME__, "%d:%d:%d", &hh, &mm, &ss);
  int m = (int)((strstr(months, mon) - months) / 3) + 1;
  // days from civil
  int yy = y - (m <= 2); int era = yy / 400; unsigned yoe = (unsigned)(yy - era * 400);
  unsigned doy = (153u * (unsigned)(m + (m > 2 ? -3 : 9)) + 2u) / 5u + (unsigned)d - 1u;
  unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
  uint32_t days = (uint32_t)(era * 146097 + (int)doe - 719468);
  return days * 86400u + (uint32_t)(hh * 3600 + mm * 60 + ss);
}

// Journal the RTC's format change independently of profile/game saves. A failed prepared write never touches the
// RTC; a missing final commit remains recoverable at either recorded side after an interrupted conversion.
template <class T> static bool saveClockBlob(const char* key, const T& value) {
  T checked{};
  return board::saveBlob("sys", key, &value, sizeof value) &&
         board::loadBlob("sys", key, &checked, sizeof checked) == sizeof checked && !memcmp(&value, &checked, sizeof value);
}
static bool writeUtcRtc(uint32_t utc) {
  const uint32_t source = board::rtcValid() ? board::rtcNow() : utc;
  const auto prepared = timezones::journal(source, utc, false);
  if (!saveClockBlob("rtc_clock", prepared)) return false;
  board::rtcSet(utc);
  const uint32_t checked = board::rtcNow();
  if (!board::rtcValid() || checked < utc || checked - utc > 2) return false;
  g_rtcUtcReady = true; g_nextCheckpoint = millis() + 3600000u;
  const auto committed = timezones::journal(source, utc, true);
  if (!saveClockBlob("rtc_clock", committed)) Serial.println("[porthole] RTC UTC commit pending; recovery journal kept");
  return true;
}
static size_t clockJournalSize() {
  nvs_handle_t h; size_t size = 0;   // not Preferences: it crashes on a store that stays shut (board.cpp, Writer)
  if (nvs_open("sys", NVS_READONLY, &h) != ESP_OK) return 0;
  if (nvs_get_blob(h, "rtc_clock", nullptr, &size) != ESP_OK) size = 0;
  nvs_close(h); return size;
}
static uint32_t restoreRtc(bool& trusted) {
  trusted = false;
  if (!board::rtcValid()) return 0;
  const uint32_t raw = board::rtcNow(); uint32_t utc = 0;
  timezones::RtcJournal record{};
  const size_t size = clockJournalSize();
  if (size) {
    trusted = size == sizeof record && board::loadBlob("sys", "rtc_clock", &record, sizeof record) == sizeof record &&
              timezones::recoverRtc(raw, record, utc);
    if (trusted && !record.committed) writeUtcRtc(utc);
    else if (trusted) g_rtcUtcReady = true;
    return utc;
  }
  int16_t offset = 0;
  const bool hasOffset = board::loadBlob("sys", "utc_off", &offset, sizeof offset) == sizeof offset;
  utc = timezones::legacyUtc(raw, hasOffset, offset);   // the previous shipped default was UTC when utc_off was absent
  trusted = true;
  writeUtcRtc(utc);
  return utc;
}
static void beginClock() {
  bool trusted = false;
  uint32_t utc = restoreRtc(trusted);
  if (!trusted) {
    const uint32_t last = g_shell.lastSeen();
    timezones::RtcJournal oldClock{}; int16_t oldOffset = 0;
    const size_t oldSize = clockJournalSize();
    board::loadBlob("sys", "rtc_clock", &oldClock, sizeof oldClock);
    // Existing profile timestamps may mix legacy UTC and several local zones: a validated UTC checkpoint is the
    // conservative source after migration. A malformed journal uses build time instead of guessing its format.
    const uint32_t checkpoint = timezones::validJournal(oldClock) ? oldClock.target : oldSize ? buildEpoch() : 0;
    const bool hasOffset = board::loadBlob("sys", "utc_off", &oldOffset, sizeof oldOffset) == sizeof oldOffset;
    utc = timezones::fallbackUtc(last ? last + 60 : buildEpoch(), checkpoint, hasOffset, oldOffset);
    if (utc < buildEpoch()) utc = buildEpoch();
    writeUtcRtc(utc);
    g_shell.clockRestored();
    Serial.println("[porthole] RTC unavailable or migration uncertain; clock restored");
  }
  g_bootUtcEpoch = utc; g_bootMillis = millis();
}

// Rollback: the Arduino core marks a freshly updated firmware valid before setup() unless this says "later". setup()
// does it once the board has drawn a frame, so a new version that crashes or hangs first boots the old slot again.
extern "C" bool verifyRollbackLater() { return true; }

// Every update needs internal RAM (fastmem::UPDATE_RAM). A firmware short of it can never install the next one, so it
// locks the board out of updates for good: 0.26.1 and 0.27.0 did, once games kept big buffers in internal RAM. Such a
// firmware is never marked valid.
static_assert(fastmem::UPDATE_PICTURE >= board::UpdatePicture::PIECES * board::UpdatePicture::CHUNK_BYTES +
              2 * board::UpdatePicture::NODES * sizeof(dma_descriptor_align4_t),
              "Update pixels and both DMA lists must fit the reserved RAM");
static bool canUpdate() {
  const size_t need = fastmem::UPDATE_RAM;
  const size_t have = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
  const bool ok = have >= need && update_scanout::probe(net::STACK, fastmem::UPDATE_HEADROOM, fastmem::TLS_BLOCK);
  Serial.printf("[porthole] update ram: %u free, %u needed, probe=%s\n", (unsigned)have, (unsigned)need, ok ? "ok" : "failed");
  return ok;
}

static void markValid() {
  const bool ok = canUpdate();
  if (!ok) Serial.println("[porthole] WARNING: too little internal RAM to install the next update");
  const auto* running = esp_ota_get_running_partition();
  esp_ota_img_states_t st;
  ESP_ERROR_CHECK(esp_ota_get_state_partition(running, &st));
  // A USB install writes boot_app0.bin (UNDEFINED). An OTA must pass its pending boot before any save changes.
  if (st == ESP_OTA_IMG_VALID || st == ESP_OTA_IMG_UNDEFINED) return;
  ESP_ERROR_CHECK(st == ESP_OTA_IMG_PENDING_VERIFY ? ESP_OK : ESP_ERR_INVALID_STATE);
  if (!ok) {
    Serial.println("[porthole] new firmware can't update itself: rolling back");
    esp_ota_mark_app_invalid_rollback_and_reboot();
    esp_restart();  // rollback returned an error. Never continue into migrations on an unconfirmed image.
  }
  ESP_ERROR_CHECK(esp_ota_mark_app_valid_cancel_rollback());
  ESP_ERROR_CHECK(esp_ota_get_state_partition(running, &st));
  ESP_ERROR_CHECK(st == ESP_OTA_IMG_VALID ? ESP_OK : ESP_ERR_INVALID_STATE);
  Serial.println("[porthole] new firmware started; marked valid");
}

static UsbHost g_usb;   // a computer on the chip's own USB port (batteryTick asks the chip, every pass)
static battery::Calibration g_batCal;   // the board's battery scale and full, loaded in setup (readBattery, below)
static battery::Gauge& g_battery = psram::make<battery::Gauge>();
static uint8_t g_batPct = 0xFF;   // the percent last kept in NVS "sys"/"batpct" (keepPct, below)

// "sys"/"ran": the release running here, as text (written on a change only). tools/safe_flash.py reads it with "tried" and
// refuses to USB-flash a build from before it. A test build records its release base. Plain "dev" leaves it alone.
static void recordRelease() {
  int v[3];
  const char* base = shell::releaseBase(PORTHOLE_VERSION);
  if (!shell::parseVersion(base, v)) return;
  char ran[16] = {0};
  board::loadBlob("sys", "ran", ran, sizeof ran - 1);
  if (strcmp(ran, base)) board::saveBlob("sys", "ran", base, strlen(base));
}

void setup() {
  Serial.begin(115200);
  trace::sink() = [](const char* line) { Serial.println(line); };   // a game's trace (V) goes to both USB ports
  delay(50);
  Serial.printf("\n[porthole] boot v=%s slot=%s\n", PORTHOLE_VERSION, esp_ota_get_running_partition()->label);
  // On for good: a loop stuck 5 s panics and restarts (before markValid, the bootloader then goes back to the old
  // slot). Arduino feeds it before every loop(); anything that blocks longer feeds it itself.
  enableLoopWDT();
  board::init();
  if (const crumb::Seen* c = board::lastCrash())
    Serial.printf("[porthole] last run: stage=%s screen=%s job=%s ms=%ld core0=%s core1=%s\n", c->stage, c->screen,
                  c->job, c->ms, c->core0, c->core1);
  board::presentHires();   // the first frame: the panel path works
  // Valid before anything can write a save: a rollback to an older firmware would reject a newer save and lose it.
  markValid();
  board::openNvs2();
  recordRelease();
  feedLoopWDT();
  for (int t = 0; t < TINT_COUNT; t++) {
    uint32_t rgb[C_COUNT]; palette_build((Tint)t, rgb);
    for (int i = 0; i < C_COUNT; i++) g_pal[t][i] = rgb888_to_565(rgb[i]);
  }
  g_bootUtcEpoch = buildEpoch(); g_bootMillis = millis();
  board::loadBlob("sys", "batcal", &g_batCal, sizeof g_batCal);   // missing: the vendor's formula, the default full
  if (g_batCal.scale < battery::SCALE_MIN || g_batCal.scale > battery::SCALE_MAX) g_batCal = {};   // garbled
  if (!g_batCal.manual && g_batCal.scale != 10000) {   // an older build learned it from a 4.20 V the charger never reaches
    g_batCal.scale = 10000; board::saveBlob("sys", "batcal", &g_batCal, sizeof g_batCal);
  }
  g_battery.full(g_batCal.fullMv());
  if (board::loadBlob("sys", "batpct", &g_batPct, 1) == 1) g_battery.seed(g_batPct);   // the percent before the power-off
  g_sys.begin(utcNow);   // SD card's wifi.txt and the "sys" settings, before the shell can ask info(); nowSec is read later
  feedLoopWDT();
  air::setFeed(&g_feed);
  lan::setRadio(&g_nearby);
  g_station.attach(&g_spoolReader, &g_spoolFlash, &g_spoolServer);
  g_station.load();
  const bool reader = pn532::probe();
  spool::setScanner(reader ? &g_station : nullptr);   // no reader, no Spools app
  Serial.printf("[spools] reader=%d count=%d key=%d\n", reader, g_station.log().count(), g_station.hasSalt());
  const int nApps = boardApps(g_apps, g_appIds);
  g_shell.begin(g_store, g_apps, nApps, &g_sys, g_appIds);   // first boot after Pets Club: its houses become profiles here
  beginClock();
  Serial.printf("[porthole] profiles=%d now=%lu utc=%lu heap=%lu\n", g_shell.profileCount(), (unsigned long)nowSec(),
                (unsigned long)utcNow(), (unsigned long)board::freeHeap());
  if (psram::fallbacks)   // the games and the shell belong in PSRAM; in internal RAM they eat an update's share
    Serial.printf("[porthole] WARNING: %d app objects in internal RAM, not PSRAM\n", psram::fallbacks);
  g_activity.step(Input{}, true, millis());   // boot counts as activity
}

// Idle dimming (no physical buttons: the screen is the only power control): shell::backlightFor and shell::sleepFor,
// tested on the host.
static void dimWhenIdle(uint8_t want, bool progress) {
  fastmem::setDark(want == 0 || progress);   // a game's internal-RAM loan comes home before an update starts...
  if (want == 0 || progress) both::stop();   // ...and its second drawing task's stack; the next lit frame starts it again
  g_sys.setDark(want == 0);
  if (progress && g_sys.manualCheck()) want = g_shell.backlight();
  if (want != g_backlight) {
    if (g_backlight == 0 && !progress && !board::settlePanel()) return;
    if (g_backlight == 0) g_shell.woke(millis());
    g_backlight = want; board::setBacklight(want);
    g_battery.load(utcNow(), want);   // its load steps the reading: not a plug-in or a charge
  }
}

// The battery (os/battery.h): a reading every 10 s for the picker's icon and Admin's line; for PostHog, one every 5 min
// while awake and one each side of a light sleep, at the same load (dark, radio idle): docs/telemetry-events.md.
static const uint32_t BATTERY_MS = 10000, BATTERY_TELL_MS = 5 * 60000u;
// The board's scale and resting full (battery::Calibration, NVS "sys"/"batcal"): the scale from a meter over serial
// (B<mV>), the full learned from the charger finishing or a charge done asleep (Gauge::learned). Readings are scaled
// before the gauge sees them; PostHog gets the scale, so the raw reading is mv * 10000 / scale.
static uint16_t g_batRaw = 0;
// The percent shown, kept for the next boot (g_batPct, Gauge::seed): the power switch gives no warning, so it is written
// as it moves, only when the picker's figure (rounded to 5) changes: a few writes a day.
static void keepPct(const battery::Reading& r) {
  if (!r.present() || g_battery.lifted(g_batPct) || (r.pct + 2) / 5 == (g_batPct + 2) / 5) return;
  g_batPct = r.pct;
  board::saveBlob("sys", "batpct", &g_batPct, 1);
}
static void saveBatCal() { board::saveBlob("sys", "batcal", &g_batCal, sizeof g_batCal); }
static void learnFull() {
  const uint16_t mv = g_battery.learned();
  if (!mv || abs((int)mv - (int)g_batCal.fullMv()) <= 5) return;   // not worth a flash write
  g_batCal.full = (uint8_t)(mv - 4000); saveBatCal();
  Serial.printf("[battery] learned full=%u mV\n", mv);
}
static void tellBattery(const battery::Reading& r, const char* at, long sleptS = -1);
// One `battery_charge` per charge, sent when it ends (the charger's stop or an unplug): the fleet's capacity over the
// months is the minutes a percent takes, at the charger's fixed current. From the last reading before the charge to the
// last one in it, so neither the plug-in lift nor the stop step is in it. A charge already running at boot is not sent.
static void trackCharge(const battery::Reading& r, uint32_t utc) {
  static battery::Reading prev;
  static battery::Reading from;
  static uint32_t fromUtc = 0;
  static bool usb = false;   // a computer on the USB port at any point of the charge: its current, not the charger's
  if (!r.present()) return;
  if (r.charging && !prev.charging && prev.present()) { from = prev; fromUtc = utc; usb = false; }
  usb = usb || g_usb.here();
  if (!r.charging && prev.charging && fromUtc && utc > fromUtc && telemetry::active()) {
    using telemetry::P;
    const telemetry::Prop p[] = {P("minutes", (long)((utc - fromUtc) / 60)), P("from_mv", from.mv), P("from_pct", from.pct),
                                 P("to_mv", prev.mv), P("to_pct", prev.pct), P("full", g_battery.full()),
                                 P("usb", usb ? 1 : 0)};
    telemetry::slot()->record("battery_charge", p, sizeof p / sizeof p[0]);
  }
  if (!r.charging) fromUtc = 0;
  prev = r;
}
static battery::Reading readBattery() {
  const uint32_t utc = utcNow();
  g_batRaw = board::batteryMv();
  g_battery.powered(g_usb.here());
  g_battery.sample(utc, battery::calibrated(g_batRaw, g_batCal.scale));
  learnFull();
  const battery::Reading r = g_battery.now();
  static int8_t was = -1;   // the bolt coming or going, at the moment the gauge decides (not at boot)
  if (r.present() && was >= 0 && r.charging != (bool)was) tellBattery(r, r.charging ? "charge_on" : "charge_off");
  if (r.present()) was = r.charging;
  g_sys.batteryNow = r;
  keepPct(r);
  trackCharge(r, utc);
  return r;
}
static void tellBattery(const battery::Reading& r, const char* at, long sleptS) {   // slept_s only on a wake
  using telemetry::P;
  // raw left out for vpct (telemetry::MAX_PROPS): it is mv * 10000 / scale.
  const telemetry::Prop p[] = {P("mv", r.mv), P("pct", r.pct), P("vpct", battery::percent(r.mv, g_battery.full())),
                               P("charging", r.charging ? 1 : 0), P("backlight", g_backlight), P("scale", g_batCal.scale),
                               P("full", g_battery.full()), P("usb", g_usb.here() ? 1 : 0), P("at", at),
                               P("slept_s", sleptS)};
  if (r.present() && telemetry::active()) telemetry::slot()->record("battery", p, sizeof p / sizeof p[0] - (sleptS < 0));   // slept_s last
}
static void batteryTick(uint32_t ms) {
  static uint32_t next = 0, tell = 0;
  g_usb.step(board::usbHost(), millis());   // not ms: a slow pass would count as quiet
  if (os::before(ms, next) || g_usb.unsure()) return;
  next = ms + BATTERY_MS;
  const battery::Reading r = readBattery();
  // Lit only: a board kept awake in the dark (a computer on USB) would fill the queue with nothing new.
  if (g_backlight && !os::before(ms, tell)) { tell = ms + BATTERY_TELL_MS; tellBattery(r, "awake"); }
}
static void printBattery(const char* line, const battery::Reading& r) {
  Serial.printf("%s battery_mv=%u battery_pct=%u charging=%d left_min=%d battery_raw=%u scale=%u%s full=%u%s\n", line, r.mv,
                r.pct, r.charging, r.minutesLeft, g_batRaw, g_batCal.scale, g_batCal.manual ? " (meter)" : "",
                g_battery.full(), g_batCal.full ? " (learned)" : "");
}

// Serial K: a bench of Kiwi's lines (os/lines_writer.h) on core 0, a line after line from seed 1 on with the given start
// ("[eat]" without one), each printed with its time; M meanwhile shows the frame rate. K again stops it.
static struct { bool on; uint64_t seed; uint32_t t0; char start[32]; } g_kiwi;
static void kiwiCommand() {
  String arg = Serial.readStringUntil('\n'); arg.trim();
  if (g_kiwi.on) { g_kiwi.on = false; lines::stop(); Serial.println("[kiwi] bench off"); return; }
  snprintf(g_kiwi.start, sizeof g_kiwi.start, "%s", arg.length() ? arg.c_str() : "[eat]");
  g_kiwi.on = true; g_kiwi.seed = 0;
  Serial.printf("[kiwi] bench on: \"%s\"\n", g_kiwi.start);
}
static void kiwiTick() {
  if (!g_kiwi.on) return;
  const lines::State st = lines::state();
  if (st == lines::WORKING) return;
  if (g_kiwi.seed && st != lines::IDLE)
    Serial.printf("[kiwi] seed=%u %lu ms %s: %s\n", (unsigned)g_kiwi.seed, (unsigned long)(millis() - g_kiwi.t0),
                  st == lines::READY ? "ok" : "failed", lines::line());
  lines::Ask a; a.start = g_kiwi.start; a.seed = g_kiwi.seed + 1;
  if (lines::ask(a)) { g_kiwi.seed = a.seed; g_kiwi.t0 = millis(); }
}

// Light sleep a while into the dark (shell::sleepFor), until a tap: never during an update, while the radio has work
// (the daily check runs only in the dark) or with a computer on USB (the serial harness would lose the board).
// Demo mode (shell/demo.cpp) keeps the glass lit: a meetup table never dims or darkens by itself, only when asked.
static bool g_sleepAsked = false;   // the top strip's sleep hold, or laid face down: dark at once, demo mode or not
static uint32_t lightIdleMs(uint32_t ms) { return g_shell.keepLit() && !g_sleepAsked ? 0 : g_activity.idleMs(ms); }
static WakeGate g_wakeGate;   // the touch that wakes the glass, and a double tap after it or after the sleep hold
// Just after the sleep hold: a tap of a double tap neither wakes the glass nor counts as activity. After a wake
// g_sleepAsked is false, so the same window there only swallows the touch (the screen is lit anyway).
static bool sleepQuiet(uint32_t ms) { return g_sleepAsked && g_wakeGate.quieting(ms); }
// A computer on the S3's own USB port, or one that sent a byte through the CH343 in the last 10 minutes (that port
// can't be seen), or that asked for longer ("E"). Light sleep stops the chip's USB and leaves the port listed but dead,
// so the board only stays dark.
static const uint32_t HEARD_MS = 600000;
static bool g_awake = false;
static uint32_t g_awakeUntil = 0;   // RAM only: a restart forgets it
static void awakeFor(uint32_t ms) { g_awake = true; g_awakeUntil = millis() + ms; }
static bool awakeLeft(uint32_t ms) { return g_awake && (int32_t)(g_awakeUntil - millis()) > (int32_t)ms; }
static void heard() { if (!awakeLeft(HEARD_MS)) awakeFor(HEARD_MS); }
static bool computerHere() {
  g_awake = awakeLeft(0);
  return g_awake || g_usb.here();
}
static void sleepWhenIdle(bool progress, uint32_t ms) {
  if (g_backlight) g_sleepAsked = false;   // lit again before it could sleep: the ask is spent
  if (progress || g_backlight || !shell::sleepFor(g_shell.asleep(), lightIdleMs(ms)) || g_sys.busy()) return;
  if (computerHere()) return;   // asked or not: g_sleepAsked stays, and the board sleeps once the cable is out
  if (sleepQuiet(ms)) return;
  const bool asked = g_sleepAsked;
  g_sleepAsked = false;
  const uint32_t before = utcNow();
  const battery::Reading r = readBattery();
  tellBattery(r, "sleep");
  g_sys.saveTelemetry();   // the sleep event too: a board put to sleep is often switched off next
  printBattery("[porthole] sleep", r); Serial.flush();
  g_kiwi.on = false; lines::stop();   // a line being written on core 0 would hold the chip awake; it and the model's RAM go
  g_shell.suspend();   // release the SD card before the display borrows its pins for the sleep commands
  const board::Woken by = board::sleepUntilWoken();
  Input now{}; now.gx = g_grav[0]; now.gy = g_grav[1]; now.gz = g_grav[2];
  // Lit even if the finger is gone; the touch itself is swallowed (g_backlight 0).
  if (by == board::Woken::TOUCH) g_activity.step(now, true, millis());
  else g_sleepAsked = asked;   // for a computer it stays dark
  if (by == board::Woken::SERIAL_LINE) heard();
  g_wakeGate.quiet(millis());   // the finger may be up before the loop sees it: a double tap's second touch still waits
  // millis() counts the sleep on the RC slow clock, which drifts: hours of it are worth the RTC's word.
  if (g_rtcUtcReady && board::rtcValid()) { g_bootUtcEpoch = board::rtcNow(); g_bootMillis = millis(); }
  g_usb.step(by == board::Woken::USB || board::usbHost(), millis());
  const battery::Reading w = readBattery();
  tellBattery(w, "wake", (long)(utcNow() - before));
  char line[40]; snprintf(line, sizeof line, "[porthole] woke after %lu s", (unsigned long)((millis() - ms) / 1000));
  printBattery(line, w);
}

// The radio's jobs, or Restart now once none runs.
static void radioTick(uint32_t ms) {
  if (!g_sys.restartDue(ms)) { g_sys.tick(ms); return; }
  g_shell.suspend();
  g_sys.saveTelemetry();
  Serial.flush();   // the console's TX ring drained first
  ESP.restart();
}

// The top strip's sleep hold, let go: dark at once, and asleep this pass when sleepWhenIdle may (not while the radio is
// busy). The finger is already up.
static void sleepWhenAsked(uint32_t ms) {
  if (!g_shell.takeSleep()) return;
  g_activity.idleFor(ms, shell::DARK_MS + shell::SLEEP_AFTER_DARK_MS + 1);
  g_sleepAsked = true; g_wakeGate.quiet(ms);
}

static bool updateDisplay(Input& in) {
  static bool active = false;
  static ui::FreshGate gate;
  if (g_sys.progressRequested()) {
    if (!active) {
      active = board::beginUpdateDisplay();
      if (active) gate.shown(millis());
    }
    g_sys.progressReady(active);   // no flash writes until scan-out is independent of PSRAM
  } else if (active) {
    board::endUpdateDisplay(); active = false; gate.shown(millis());
  }
  gate.filter(in, millis());   // Check now, Cancel and Restart now share the same spot
  if (!active) return false;
  if (in.tap && board::hitUpdateCancel(in.x, in.y)) g_sys.cancelCheck();
  shell::UpdStatus status = g_sys.status();
  using Progress = board::UpdateProgress;
  Progress progress;
  if (g_sys.cancelling()) progress.stage = Progress::Stopping;
  else if (g_sys.committing()) progress.stage = Progress::Verifying;
  else if (status.state == shell::UP_DOWNLOADING) progress = {Progress::Downloading, status.pct};
  board::drawUpdateProgress(progress);
  return true;
}

// The frame on the glass for tools/devctl.py. Indexed: "FB 160 160 idx\n", 160*160 palette indices, then the tint's 32
// RGB565 colours. RGB565: "FB 480 480 565 <runs>\n", then <runs> (count, color) uint16 pairs, little endian: the raw
// 460 KB would take 40 s at 115200 baud, flat UI art compresses to a few seconds.
static void dumpFrame() {
  Console::Hold hold(Serial);   // a core-0 task's log line inside the binary frame would break its parse
  if (!g_hires) {
    Serial.printf("FB %d %d idx\n", gfx::W, gfx::H);
    for (int y = 0; y < gfx::H; y++) { Serial.write(gfx::fb + y * gfx::W, gfx::W); feedLoopWDT(); }   // 25 KB: ~2 s at 115200
    Serial.write((const uint8_t*)g_pal[g_shell.tint()], sizeof g_pal[0]);
    Serial.flush();
    return;
  }
  const uint16_t* px = board::frontBuffer();
  const int n = gfx565::W * gfx565::H;
  for (int pass = 0, runs = 0; pass < 2; pass++) {   // count the runs, then send them
    if (pass) Serial.printf("FB %d %d 565 %d\n", gfx565::W, gfx565::H, runs);
    for (int i = 0; i < n;) {
      int j = i + 1;
      while (j < n && j - i < 65535 && px[j] == px[i]) j++;
      if (pass) { uint16_t run[2] = {(uint16_t)(j - i), px[i]}; Serial.write((const uint8_t*)run, sizeof run); }
      else runs++;
      if (i / gfx565::W != j / gfx565::W) feedLoopWDT();   // once a row: a busy frame's runs take far over 5 s to send
      i = j;
    }
  }
  Serial.flush();
}

// Serial maintenance: "T<epoch>" sets the clock (local wall-clock seconds), "RESET" wipes every profile and every game's
// saves, "S" prints stats, "D" toggles touch logging, "P<n>" clears profile n's secret code (a parent's escape hatch),
// "X<x>,<y>,<ms>" presses the screen and "F" dumps the frame (both for tools/devctl.py), "A" prints the accelerometer,
// "G<x>,<y>,<z>" holds gravity at that vector (milli-g, screen frame) until a bare "G", "M" prints frame metrics,
// "V" turns the trace on, and off again with a line for every frame since (tools/devctl.py profile),
// "W<ssid>\t<password>" saves the wifi network, "U" checks for an update now (and downloads it, in the background),
// "E<minutes>" keeps the board from sleeping for that long (tools/devctl.py awake),
// "L<lat>,<lon>" sets Radar's home without the menu, "pad" prints the handheld controller's stick and buttons.
static void printMetrics() {
  uint32_t sum[MT_COUNT] = {}, worst = 0;
  for (auto& f : g_mt.frame) { for (int k = 0; k < MT_COUNT; k++) sum[k] += f[k]; if (f[MT_FRAME] > worst) worst = f[MT_FRAME]; }
  auto ms = [&](int k) { return sum[k] / 1000.0 / MT_N; };
  Serial.printf("[metrics] frames=%d frame=%.2fms fps=%.1f max=%.2fms update=%.2fms render=%.2fms present=%.2fms "
                "present_max=%.2fms touch_miss=%lu imu_miss=%lu heap=%lu psram=%lu largest_internal=%lu\n",
                MT_N, ms(MT_FRAME), ms(MT_FRAME) > 0 ? 1000.0 / ms(MT_FRAME) : 0.0, worst / 1000.0, ms(MT_UPDATE),
                ms(MT_RENDER), ms(MT_PRESENT), g_mt.presentMax / 1000.0, (unsigned long)board::touchMisses(),
                (unsigned long)board::imuMisses(),
                (unsigned long)board::freeHeap(),
                (unsigned long)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
                (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  panel_feed::print();
}
static void gravityCommand() {  // "G" alone clears the override; parseInt would read it as 0,0,0 after a 1 s timeout
  String arg = Serial.readStringUntil('\n'); arg.trim();   // without a newline this stalls the loop up to 1 s (debug only)
  int x, y, z;
  if (!arg.length()) { g_gravFake = false; Serial.println("[porthole] gravity from sensor"); }
  else if (sscanf(arg.c_str(), "%d,%d,%d", &x, &y, &z) == 3) {
    // Clamped to the sensor's +-4 g full scale, so nothing past what the chip can report reaches Input.
    x = constrain(x, -4000, 4000); y = constrain(y, -4000, 4000); z = constrain(z, -4000, 4000);
    g_gravFake = true; g_grav[0] = (int16_t)x; g_grav[1] = (int16_t)y; g_grav[2] = (int16_t)z;
    Serial.printf("[porthole] gravity held at %d,%d,%d\n", x, y, z);
  } else Serial.println("[porthole] usage: G<x>,<y>,<z> or G");
}
static void accelCommand() {
  int16_t raw[3], g[3];
  if (!board::readAccel(g[0], g[1], g[2], raw)) { Serial.println("[accel] no sensor reading"); return; }
  Serial.printf("[accel] raw=%d,%d,%d g=%d,%d,%d%s\n", raw[0], raw[1], raw[2], g[0], g[1], g[2], g_gravFake ? " (G override on)" : "");
}
static void padCommand() {   // pad: the handheld controller, as last read
  String arg = Serial.readStringUntil('\n'); arg.trim();   // without a newline this stalls the loop up to 1 s
  if (!arg.equals("ad")) { Serial.println("[pad] usage: pad"); return; }
  const handheld::Link& pad = board::readHandheld(millis());
  const handheld::Sample& s = pad.now();
  Serial.printf("[pad] here=%d x=%d y=%d left=%d right=%d reads=%lu misses=%lu\n", pad.here(), s.x, s.y,
                !!(s.buttons & handheld::LEFT), !!(s.buttons & handheld::RIGHT), (unsigned long)pad.reads(),
                (unsigned long)pad.misses());
}
static void wifiCommand() {   // W<ssid>\t<password>: the tab is required; an open network has nothing after it
  String arg = Serial.readStringUntil('\n');
  if (arg.endsWith("\r")) arg.remove(arg.length() - 1);
  int tab = arg.indexOf('\t');
  if (tab < 0 || !g_sys.saveWifi(arg.substring(0, tab).c_str(), arg.substring(tab + 1).c_str())) {
    Serial.println("[porthole] usage: W<ssid><TAB><password> (ssid 1-32, password up to 64 characters)");
    return;
  }
  Serial.printf("[porthole] wifi saved: %s\n", arg.substring(0, tab).c_str());
}
static void updateCommand() {
  if (!g_sys.tryCheckNow()) {
    Serial.println("[porthole] update check dropped: one is running, wifi setup holds the radio, or an update is ready");
    return;
  }
  Serial.printf("[porthole] update check started (channel %s)\n", g_sys.channel() == shell::CH_BETA ? "beta" : "stable");
}
static void homeCommand() {   // L<lat>,<lon>: decimal degrees; the name says where it came from
  String arg = Serial.readStringUntil('\n'); arg.trim();
  char* end = nullptr;
  shell::Home h;
  h.lat = strtod(arg.c_str(), &end);
  const bool comma = end != arg.c_str() && *end == ',';   // "L,5" has no latitude
  if (comma) h.lon = strtod(end + 1, &end);
  snprintf(h.name, sizeof h.name, "%.4f, %.4f (set over serial)", h.lat, h.lon);
  if (!comma || *end || !g_sys.saveHome(h)) { Serial.println("[porthole] usage: L<lat>,<lon> (decimal degrees)"); return; }
  Serial.println("[porthole] home saved");
}
// Y<the telemetry.txt text on one line>: "Y posthog https://us.i.posthog.com phc_..." or "Y off". The key is never echoed.
static void telemetryCommand() {
  String arg = Serial.readStringUntil('\n'); arg.trim();
  if (!g_sys.setTelemetry(arg.c_str())) {
    Serial.println("[porthole] usage: Y posthog <https://host> <project key> [anonymous] | Y otlp <https://url> [token] | Y off");
    return;
  }
  const shell::TelemetryStatus t = g_sys.telemetryStatus();
  Serial.printf("[porthole] telemetry %s%s\n", t.level ? "on: " : "off", t.host);
}
static void logFrame(uint32_t start, bool down, const uint32_t* mt) {
  if (!g_log) return;
  FrameLog& f = g_log[g_logged++ % LOG_N];
  f = {start, mt[MT_UPDATE], mt[MT_RENDER], micros() - start, down, {}};
  strlcpy(f.screen, g_shell.screenName(), sizeof f.screen);
}
static void traceCommand() {   // V: a game's trace lines and the frame log
  trace::on() = !trace::on();
  Serial.printf("[porthole] trace %s\n", trace::on() ? "on" : "off");
  if (trace::on()) {
    g_logged = 0;
    if (!g_log) g_log = (FrameLog*)heap_caps_malloc(LOG_N * sizeof(FrameLog), MALLOC_CAP_SPIRAM);
    return;
  }
  for (uint32_t i = g_logged > LOG_N ? g_logged - LOG_N : 0; g_log && i < g_logged; i++) {
    const FrameLog& f = g_log[i % LOG_N];
    Serial.printf("FT %lu %lu %lu %lu %d %s\n", (unsigned long)f.at, (unsigned long)f.update, (unsigned long)f.render,
                  (unsigned long)f.total, f.down, f.screen);
    feedLoopWDT();
  }
  heap_caps_free(g_log); g_log = nullptr;
  Serial.println("FT end");
}
// E<minutes>: no sleep for that long, up to a day, whatever port asks; E0 ends it. The byte itself still counts for 10.
static void awakeCommand() {
  String arg = Serial.readStringUntil('\n'); arg.trim();
  if (!arg.length() || !isDigit(arg[0]) || arg.toInt() > 1440) { Serial.println("[porthole] usage: E<minutes, up to 1440>"); return; }
  awakeFor((uint32_t)arg.toInt() * 60000u);
  heard();
  Serial.printf("[porthole] awake for %lu min\n", (unsigned long)((g_awakeUntil - millis() + 59999) / 60000));
}
static void meterCommand();
static void nvs2Command();
static void motionCommand(int c) {   // A, E, p, G, M, W, U, L, Y, B, Z, V: split out of serialCommand for the complexity gate
  if (c == 'A') accelCommand();
  else if (c == 'E') awakeCommand();
  else if (c == 'p') padCommand();
  else if (c == 'G') gravityCommand();
  else if (c == 'M') printMetrics();
  else if (c == 'W') wifiCommand();
  else if (c == 'U') updateCommand();
  else if (c == 'L') homeCommand();
  else if (c == 'Y') telemetryCommand();
  else if (c == 'B') meterCommand();
  else if (c == 'N') nvs2Command();
  else if (c == 'Z') { if (battest::on()) battest::print(); else battest::start(millis()); }
  else if (c == 'V') traceCommand();
}
static void printSystem() {   // the tail of "S": version, slot and where the update stands
  shell::UpdStatus u = g_sys.status();
  const shell::ClockStatus clock = g_sys.clockStatus();
  nvs_stats_t nvs = {};
  nvs_get_stats(nullptr, &nvs);   // saves share the 5-page nvs partition with wifi and the clock; when it fills, saves fail
  nvs_stats_t nvs2 = {};
  const bool open2 = nvs_get_stats("nvs2", &nvs2) == ESP_OK;   // the second store (os/nvs_stores.h); -1: not open
  // stack_free: the least the 8 KB loop stack ever had left, in bytes. Boot's save migrations are its deepest known path.
  if (const int e = board::nvsInit()) Serial.printf("nvs_init=%s ", esp_err_to_name(e));   // only when nvs is shut
  Serial.printf("nvs_used=%u nvs_free=%u nvs2_used=%ld nvs2_free=%ld stack_free=%u ", (unsigned)nvs.used_entries,
                (unsigned)nvs.available_entries, open2 ? (long)nvs2.used_entries : -1L,
                open2 ? (long)nvs2.available_entries : -1L,
                (unsigned)uxTaskGetStackHighWaterMark(nullptr));
  Serial.printf("heap=%lu now=%lu version=%s slot=%s update=%d pct=%d available=%s last_check=%lu "
                "sys_time=%d sys_sync=%lu sys_off=%d\n",
                (unsigned long)board::freeHeap(), (unsigned long)nowSec(), PORTHOLE_VERSION,
                esp_ota_get_running_partition()->label, (int)u.state, u.pct, u.available, (unsigned long)u.lastCheck,
                (int)clock.state, (unsigned long)clock.lastSync, clock.utcOffsetMin);
}
// The whole word, never the one letter: line noise, a paste or a script aimed at the wrong port must not wipe a family.
static void resetCommand() {
  String arg = Serial.readStringUntil('\n'); arg.trim();   // without a newline this stalls the loop up to 1 s
  if (!arg.equals("ESET")) { Serial.println("[porthole] usage: RESET (erases every profile and every save)"); return; }
  if (board::nvsInit()) { Serial.println("[porthole] nvs did not open at boot (see S): nothing erased"); return; }
  board::eraseNamespace(shell::NS);
  board::eraseNamespace(shell::TEACH_MORE);
  board::eraseNamespace(shell::TEACH_NS);   // the how-to rows (shell/teach.h)
  board::eraseNamespace(shell::LOG_NS);   // play time per player (shell/profiles.h)
  for (App* a : APPS) { board::eraseNamespace(a->store()); if (a->sideStore()) board::eraseNamespace(a->sideStore()); }
  Serial.println("[porthole] all profiles erased, rebooting"); delay(100); ESP.restart();
}
// N<text>: the board check of the second store (os/nvs_stores.h): writes text to nvs2's probe key and reads it back;
// a bare N reads it (after a reboot: it must still be there).
static void nvs2Command() {
  String arg = Serial.readStringUntil('\n'); arg.trim();   // without a newline this stalls the loop up to 1 s
  if (arg.length() && !board::saveBlob("nvs2probe", "k", arg.c_str(), arg.length() < 63 ? arg.length() : 63)) {
    Serial.println("[nvs2] write failed"); return;
  }
  char got[64] = {0}; bool failed = false;
  board::loadBlob("nvs2probe", "k", got, sizeof got - 1, &failed);
  Serial.printf("[nvs2] probe=\"%s\"%s\n", got, failed ? " (unreadable)" : "");
}
// B<mV>: the battery's voltage from a meter, now; the board keeps the scale that makes its reading match. B0: back to
// the vendor's formula and the default full (learned again at the next charge).
static void meterCommand() {
  String arg = Serial.readStringUntil('\n'); arg.trim();   // digits required: a bare "B" would read as 0 and drop a meter's scale
  if (!arg.length() || !isDigit(arg[0])) { Serial.println("[battery] usage: B<mV from a meter>, or B0 to start over"); return; }
  const long mv = arg.toInt();
  const uint16_t raw = board::batteryMv();
  const uint32_t k = mv > 0 && raw ? (uint32_t)mv * 10000 / raw : 10000;
  if (k < battery::SCALE_MIN || k > battery::SCALE_MAX) { Serial.printf("[battery] %ld mV vs %u read: off by over 3%%, not kept\n", mv, raw); return; }
  g_batCal.scale = (uint16_t)k; g_batCal.manual = mv > 0;
  if (!mv) { g_batCal.full = 0; g_battery.full(0); }
  saveBatCal();
  Serial.printf("[battery] scale=%u%s\n", g_batCal.scale, g_batCal.manual ? " from the meter" : ", full forgotten");
}

// spoolkey <32 hex digits>: the Bambu tag key's salt, kept in nvs2 "spoolkey" (never printed). spools json | csv:
// the scan log over the serial line; spools clear: empties it (the salt stays).
static void serialPut(void*, const char* text) { Serial.print(text); feedLoopWDT(); }
static void spoolCommand() {
  String arg = Serial.readStringUntil('\n'); arg.trim();   // without a newline this stalls the loop up to 1 s
  if (arg.startsWith("poolkey")) {
    String hex = arg.substring(7); hex.trim();
    uint8_t salt[bambu::SALT];
    bool ok = hex.length() == 2 * bambu::SALT;
    for (int i = 0; ok && i < bambu::SALT; i++) {
      const char pair[3] = {hex[2 * i], hex[2 * i + 1], 0};
      ok = isxdigit((unsigned char)pair[0]) && isxdigit((unsigned char)pair[1]);
      salt[i] = (uint8_t)strtoul(pair, nullptr, 16);
    }
    if (!ok) Serial.println("[spools] usage: spoolkey <32 hex digits>");
    else Serial.println(g_station.setSalt(salt) ? "[spools] key saved" : "[spools] key not saved");
  } else if (arg == "pools json") { spool::json(g_station.log(), serialPut, nullptr); Serial.println(); }
  else if (arg == "pools csv") spool::csv(g_station.log(), serialPut, nullptr);
  else if (arg == "pools clear") { g_station.clear(); Serial.println("[spools] log cleared"); }
  else Serial.println("[spools] usage: spools json | spools csv | spools clear | spoolkey <32 hex digits>");
}

static void serialCommand(int c) {
  if (c == 'T') { uint32_t e = (uint32_t)Serial.parseInt(); if (e > 1600000000u) { const uint32_t utc = timezones::toUtc(e); writeUtcRtc(utc); g_battery.clockMoved((int32_t)(utc - utcNow())); g_bootUtcEpoch = utc; g_bootMillis = millis(); Serial.println("[porthole] local clock set; RTC stores UTC"); } }
  else if (c == 'R') resetCommand();
  else if (c == 'P') {  // a digit is required: parseInt reads a bare "P" as 0 and would clear profile 0's code
    String arg = Serial.readStringUntil('\n'); arg.trim();
    if (!arg.length() || !isDigit(arg[0])) { Serial.println("[porthole] usage: P<n>"); return; }
    int n = arg.toInt(); g_shell.clearPin(n); Serial.printf("[porthole] profile %d code cleared\n", n);
  }
  else if (c == 'S') { g_shell.debugPrint(); printSystem(); printBattery("[battery]", g_battery.now()); }
  else if (c == 'X') {  // X<x>,<y>,<ms>: press at logical (x, y) for ms (the harness's tap/hold)
    int x = Serial.parseInt(), y = Serial.parseInt(), dur = Serial.parseInt();
    g_fake = {true, x, y, millis() + (uint32_t)(dur > 0 ? dur : 80)};
  }
  else if (c == 'F') dumpFrame();
  else if (c == 'K') kiwiCommand();
  else if (c == 's') spoolCommand();
  else if (c == 'D') { g_touchLog = !g_touchLog; Serial.printf("[porthole] touch log %s\n", g_touchLog ? "on" : "off"); }
  else motionCommand(c);
}

// A few bytes a pass, the watchdog fed after each: a command may wait up to 1 s for its argument, and a host that keeps
// sending (a terminal echoing the board's own output back) must not hold the loop past the 5 s task watchdog.
static void serialCommands() {
  if (Serial0.available()) heard();   // the other port shows itself (board::usbHost())
  for (int n = 0; n < 16 && Serial.available(); n++) { serialCommand(Serial.read()); feedLoopWDT(); }
}
static void checkpointClock(uint32_t ms) {
  if (!g_rtcUtcReady || (int32_t)(ms - g_nextCheckpoint) < 0) return;
  g_nextCheckpoint = ms + 3600000u;
  const uint32_t utc = utcNow();
  const auto checkpoint = timezones::journal(utc, utc, true);
  saveClockBlob("rtc_clock", checkpoint);   // once an hour; no RTC write and no profile timestamp reinterpretation
}
static void applyClock(uint32_t ms) {
  checkpointClock(ms);
  uint32_t synchronized = 0;
  if (!g_sys.takeClock(synchronized)) return;
  g_battery.clockMoved((int32_t)(synchronized - utcNow()));   // a correction, not a sleep
  g_bootUtcEpoch = synchronized; g_bootMillis = ms;
  writeUtcRtc(synchronized);   // I2C, persistence and shell clock changes belong to this main core only
}

// The finger: the touch panel's, or the harness's press (physical px), which also wakes the screen.
static board::Touch touchNow(uint32_t ms) {
  board::Touch t = board::readTouch();
  if (!g_fake.on) return t;
  t = {ms < g_fake.until, g_fake.x * 3, g_fake.y * 3};
  if (!t.down) g_fake.on = false;
  return t;
}
static void renderFrame() {
  if (battest::on()) { battest::draw(g_battery.now(), millis()); board::expand(gfx::fb, g_pal[TINT_DAY]); return; }
  if (g_hires) gfx565::target(board::backBuffer());
  g_shell.render();
  if (!g_hires) board::expand(gfx::fb, g_pal[g_shell.tint()]);   // counted as render: present is the wait alone
}

static void present() {   // and, for "M", the longest wait for the driver's frame ack since boot
  const uint32_t t0 = micros();
  board::presentHires();
  const uint32_t waited = micros() - t0;
  if (waited > g_mt.presentMax) g_mt.presentMax = waited;
}

// The shell, or the battery test, which keeps the board lit (as a touch would) and takes the taps itself.
// The clock put right (wifi's time, a zone picked or guessed, serial T) moves local time by more than the frame took
// (an hour, or back at all: shell::clockJumped):
// the shell hears of it, so a new board's first day follows the corrected date. Per frame, so millis' whole seconds
// never add up.
static uint32_t followClock(uint32_t ms) {
  static uint32_t lastMs = 0, lastNow = 0;
  const uint32_t now = nowSec(), expected = lastNow + (ms - lastMs) / 1000;
  if (lastNow && shell::clockJumped((int32_t)(now - expected))) g_shell.clockMoved(expected, now);
  lastMs = ms; lastNow = now;
  return now;
}
static void updateShell(const Input& in, uint32_t ms, bool progress) {
  const uint32_t now = followClock(ms);
  if (battest::on()) { g_activity.step(Input{}, true, ms); battest::input(in, ms); return; }
  // Keep injected input through release, idle frames and the closing summary. A mixed game
  // stays a playtest until exit so a real tap cannot claim an automated run for a player.
  static bool test = false;
  if (g_fake.on || g_gravFake) test = true;
  if (telemetry::slot()) telemetry::slot()->playtest(test);
  g_shell.update(now, ms, progress ? Input{} : in);
  if (telemetry::slot()) telemetry::slot()->playtest(false);
  if (!g_shell.onGlass() && !g_fake.on) test = false;
}

void loop() {
  static uint32_t prevUs = micros();
  uint32_t* mt = g_mt.frame[g_mtAt];
  uint32_t t0 = micros();
  mt[MT_FRAME] = t0 - prevUs; prevUs = t0;
  uint32_t ms = millis();
  board::stage(crumb::ST_INPUT);
  applyClock(ms);
  board::Touch t = touchNow(ms);
  Input in = g_input.step(g_wakeGate.pass(t.down, g_backlight == 0, ms), t.x / 3, t.y / 3, ms);
  if (in.pressed && g_touchLog) Serial.printf("[touch] %d,%d\n", t.x, t.y);
  if (!g_gravFake) board::readAccel(g_grav[0], g_grav[1], g_grav[2]);   // keeps the last good value on a failed read
  tilt::Grav grav = {g_grav[0], g_grav[1], g_grav[2]};
  const handheld::Link& pad = board::readHandheld(ms);
  static handheld::Rest rest;
  const handheld::Sample stick = rest.pass(pad.now(), g_shell.onGlass());
  if (!g_gravFake) grav = handheld::tipped(grav, stick);
  in.gx = (int16_t)grav.x; in.gy = (int16_t)grav.y; in.gz = (int16_t)grav.z;
  // Picking up a dark board lights it, but not once sleep was asked: the radio may hold the sleep off for seconds (the
  // daily check starts in the dark, telemetry sends every 2 min), and a board held in the hand moved and lit again
  // (the blink-and-wake of 2026-12-09). Then only a new touch after the quiet window lights it.
  const bool touch = t.down && !sleepQuiet(ms);
  if (touch || !g_sleepAsked) g_activity.step(in, touch, ms);
  uint32_t t1 = micros();
  board::stage(crumb::ST_UPDATE_SCREEN);
  Input shellInput = in;
  bool progress = updateDisplay(shellInput);
  board::stage(crumb::ST_SHELL);
  updateShell(shellInput, ms, progress);
  sleepWhenAsked(ms);
  board::screen(g_shell.screenName());
  uint32_t t2 = micros();
  g_hires = g_shell.surface() == SURFACE_RGB565;
  // Dark and staying dark: nothing to draw for. The delay keeps the loop near its lit pace (touch and I2C polling).
  const uint8_t light = shell::backlightFor(g_shell.asleep(), lightIdleMs(ms), g_shell.backlight());
  const bool dark = !progress && g_backlight == 0 && light == 0;
  board::stage(crumb::ST_RENDER);
  if (!progress && !dark) renderFrame();
  uint32_t t3 = micros();
  board::stage(crumb::ST_PRESENT);
  if (progress || dark) delay(20);
  else present();
  mt[MT_UPDATE] = t2 - t1; mt[MT_RENDER] = t3 - t2; mt[MT_PRESENT] = micros() - t3;
  logFrame(t0, in.down, mt);
  g_mtAt = (g_mtAt + 1) % MT_N;
  board::stage(crumb::ST_LIGHT);
  board::buzzer(g_shell.soundOn(ms));
  dimWhenIdle(light, progress);
  board::stage(crumb::ST_RADIO);
  radioTick(ms);
  board::stage(crumb::ST_SERIAL);
  serialCommands();
  kiwiTick();
  board::stage(crumb::ST_BATTERY);
  batteryTick(ms);
  board::stage(crumb::ST_SLEEP);
  sleepWhenIdle(progress, ms);
  board::stage(crumb::ST_END);
}
