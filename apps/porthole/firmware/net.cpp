// Wireless updates: once a local day, a minute after boot, a low-priority task on core 0 joins the saved wifi, asks
// GitHub for the newest release on the channel and, if it is newer, streams it into the spare OTA slot and sets that
// slot to start on the next power-on. The game keeps running on core 1 throughout. Wifi is off again afterwards.
// The system menu's wifi setup (a scan, a test join), its Home lookup (Nominatim) and Radar's plane feed (adsb.fi, routes
// from adsbdb.com) run the same way, one job on the radio at a time.
#include "net.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <SD_MMC.h>
#include <Update.h>
#include "update_gate.h"
#include "island_download.h"
#include "island_install.h"
#include "esp_vfs_fat.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <WiFiUdp.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <sys/time.h>
#include "esp_random.h"
#include <esp_efuse.h>
#include <esp_efuse_table.h>
#include <esp_mac.h>
#include "netclock.h"
#include "crc32.h"
#include "psram.h"
#include "telemetry_queue.h"
#include "timezone.h"
#include <algorithm>
#include <atomic>
#include <math.h>
#include <memory>
#include "board.h"
#include "fastmem.h"
#include "esp_heap_caps.h"
#include "esp_ota_ops.h"
#include "esp_rom_sys.h"
#include "esp_partition.h"
#include "nvs_stores.h"
#include "spool_scanner.h"

// ESP-IDF's built-in root CA bundle (CONFIG_MBEDTLS_CERTIFICATE_BUNDLE_DEFAULT_FULL), linked in from libmbedtls.
extern const uint8_t CA_BUNDLE[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t CA_BUNDLE_END[] asm("_binary_x509_crt_bundle_end");

namespace net {
namespace {
// NVS namespace "sys" (new with wireless updates; never reuse a shipped one). Keys: "ssid", "pass" (raw bytes, no
// NUL; no "pass" = open network), "chan" (one byte, shell::Channel), "last" (uint32 local epoch of the last attempt:
// its day is the once-a-day gate), "home" (Radar's center: shell::Home's 112 bytes as they are), "tried" (the version
// the last finished download put in the spare slot, as text: shell::rolledBack). "lite" is the shell's. "ran" is firmware/main.cpp's recordRelease (the shell's, until Kid news).
const char* const NS = "sys";
#define RELEASES "https://github.com/dreamiurg/porthole/releases/"
// Each channel's newest version as plain "X.Y.Z". Stable: GitHub's Latest release (pre-releases never are). Beta: the
// rolling porthole-beta pre-release, which the release workflow re-points at every new release. The releases API is no
// help for beta: it does not list releases newest first.
const char* const STABLE_VERSION = RELEASES "latest/download/porthole-version.txt";
const char* const BETA_VERSION = RELEASES "download/porthole-beta/porthole-version.txt";
const uint32_t FIRST_MS = 60000, POLL_MS = 60000;   // first check a minute after boot, then a look once a minute
const uint32_t CLOCK_MS = 5000, CLOCK_POLL_MS = 6 * 3600000u, CLOCK_RETRY_MS = 15 * 60000u;
const uint32_t WIFI_MS = 20000;                    // to join the network
const uint16_t HTTP_MS = 15000;                    // TCP connect, and the longest wait for the next bytes
const unsigned long TLS_S = 15;                    // TLS handshake, seconds
const size_t CHUNK = 4096;                         // one flash sector per write

struct Wifi { char ssid[33]; char pass[65]; };

uint32_t (*g_now)() = nullptr;
bool g_sd = false;
uint32_t g_nextPoll = FIRST_MS;
// RAM copies of "sys"/ssid and "sys"/chan, so the menu can read them every frame without opening NVS. Main loop only.
char g_ssid[33] = {0};
shell::Channel g_chan = shell::CH_STABLE;
std::atomic<bool> g_busy{false};   // a check task exists
std::atomic<bool> g_dark{false};   // idle dimming wants the screen off (daily-check gate)
std::atomic<bool> g_forced{false}; // Check now continues even when touch or motion requests a lit screen
UpdateGate g_screen;
RestartGate g_restart;
bool restarting() { return g_restart.pending(); }   // a Stop for the jobs
bool takeRadio() { return !restarting() && !g_busy.exchange(true); }   // main loop: true and the caller's job may start
std::atomic<bool> g_woke{false};   // the screen came on mid-download: stopped, to resume in the next dark spell
portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;
shell::ClockStatus g_clock;
bool g_clockPending = false;
uint32_t g_clockUtc = 0, g_clockAt = 0;
std::atomic<uint32_t> g_nextClock{3000};
timezones::Settings g_zoneSettings = timezones::settings(timezones::DEFAULT_ZONE, true);
uint32_t g_zoneGeneration = 0, g_zoneJobToken = 0;
std::atomic<uint32_t> g_clockSequence{0};
timezones::DetectionRetry g_zoneRetry;
bool g_zoneNeeded = true, g_zonePending = false, g_zoneResultOk = false;
char g_zoneResult[64] = {};
uint32_t g_zoneResultToken = 0;
uint32_t g_checkNow = 0;   // main-loop snapshot; workers never read the main-loop clock variables
shell::UpdStatus g_st;             // written by the task, read by the main loop: only under g_mux
// The radio's jobs, one task at a time (g_busy): the update check (on g_checkChan, set before it starts), a scan or a
// test join from the menu's Wifi screens. g_scanCount and g_tested are -1 while theirs runs; g_found belongs to the scan
// task until it sets g_scanCount, and g_try (the network to test) to the test task while it runs. The Home lookup and
// Radar's feed (below) are the other two.
enum Job : uintptr_t { J_CHECK, J_SCAN, J_TEST, J_LOOK, J_RADAR, J_CLOCK, J_ZONE, J_NEARBY, J_TELEM, J_SPOOLS, J_ISLAND };
shell::Channel g_checkChan = shell::CH_STABLE;
shell::Network g_found[shell::MAX_NETWORKS];
std::atomic<int> g_scanCount{0}, g_tested{0};
Wifi g_try;

void setState(shell::UpdState s, uint8_t pct = 0) {
  portENTER_CRITICAL(&g_mux); g_st.state = s; g_st.pct = pct; portEXIT_CRITICAL(&g_mux);
}

size_t loadStr(const char* key, char* buf, size_t max) {   // NUL-terminated; 0 if missing
  size_t n = board::loadBlob(NS, key, buf, max - 1);
  buf[n] = 0;
  return n;
}
bool loadWifi(Wifi& w) { loadStr("pass", w.pass, sizeof w.pass); return loadStr("ssid", w.ssid, sizeof w.ssid) > 0; }

// A saved network change also invalidates a successful guess from the previous network, including across reboot.
// Write this first: if storage fails, keep the old credentials rather than retaining a falsely valid cache for new wifi.
bool invalidateDetectedZone() {
  ++g_zoneGeneration;
  if (!g_clock.automaticZone) return true;
  g_zoneNeeded = true;
  if (!g_zoneSettings.reserved[0]) return true;
  const auto pending = timezones::settings(g_zoneSettings.zone, true);
  timezones::Settings checked{};
  if (!board::saveBlob(NS, "tz", &pending, sizeof pending) ||
      board::loadBlob(NS, "tz", &checked, sizeof checked) != sizeof checked || memcmp(&pending, &checked, sizeof pending)) return false;
  g_zoneSettings = pending;
  return true;
}

bool storeWifi(const char* ssid, const char* pass) {
  size_t n = strlen(ssid), p = strlen(pass);
  if (!n || n > 32 || p > 64) return false;
  if (!board::saveBlob(NS, "ssid", ssid, n)) return false;
  snprintf(g_ssid, sizeof g_ssid, "%s", ssid);
  if (p) return board::saveBlob(NS, "pass", pass, p);
  board::eraseBlob(NS, "pass");
  return true;
}

// "sys"/home: shell::Home as raw bytes (two doubles, then the NUL-terminated ASCII name). Never resized.
static_assert(sizeof(shell::Home) == 112, "the \"sys\"/home blob's layout");
shell::Home g_home;     // RAM copy of "sys"/home, for the menu (every frame) and Radar's spot(); main loop only
bool g_homeSet = false;
bool validSpot(double lat, double lon) { return lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180; }   // NaN: false

void wifiOff() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

// ArduinoJson's pools in PSRAM: the internal heap is kept for the TLS session.
struct Psram : ArduinoJson::Allocator {
  void* allocate(size_t n) override { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }
  void deallocate(void* p) override { heap_caps_free(p); }
  void* reallocate(void* p, size_t n) override { return heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }
} g_psram;

bool hasReleaseBase() { int v[3]; return shell::parseVersion(shell::releaseBase(PORTHOLE_VERSION), v); }

// One HTTPS client set up the same way for every request: the CA bundle, timeouts, redirects and a User-Agent that
// names the firmware version. Redirects are followed here, not by HTTPClient: GitHub sends a release asset from github.com to
// another host, and on that reconnect Arduino-ESP32 3.2.1's NetworkClientSecure has lost its CA bundle
// (stop_ssl_socket() zeroes the context, bundle callback included), so the handshake fails with "No CA Chain is set".
// setCACertBundle() before every hop attaches it again.
using Stop = bool (*)();
struct Https {
  NetworkClientSecure tls;
  HTTPClient http;
  bool http10 = false;   // an HTTP/1.0 request: never a chunked body, so deserializeJson can read the raw stream
  int get(const char* url, Stop stopped = nullptr) {
    String at = url;
    int code = -1;
    for (int hop = 0; hop < 5; hop++) {
      if (stopped && stopped()) return -1;
      tls.setCACertBundle(CA_BUNDLE, (size_t)(CA_BUNDLE_END - CA_BUNDLE));
      tls.setHandshakeTimeout(TLS_S);
      if (!http.begin(tls, at)) return -1;
      http.setConnectTimeout(HTTP_MS);
      http.setTimeout(HTTP_MS);
      http.useHTTP10(http10);
      // Nominatim's usage policy asks for a User-Agent naming the application and a way to reach it.
      http.setUserAgent("porthole/" PORTHOLE_VERSION " (+https://github.com/dreamiurg/porthole)");
      code = http.GET();
      if (code < 300 || code > 399 || !http.getLocation().length()) break;
      String next = http.getLocation();
      if (next.startsWith("/")) next = at.substring(0, at.indexOf('/', 8)) + next;   // relative: same scheme and host
      if (!next.startsWith("https://")) return -1;
      at = next;
      http.end();
      tls.stop();   // now, before the bundle is attached again: begin() on a new host would stop it after
    }
    // The host only: a lookup's query is the typed address, adsb.fi's path is home.
    if (code != 200) Serial.printf("[net] GET %s -> %d\n", at.substring(0, (unsigned)at.indexOf('/', 8)).c_str(), code);
    return code;
  }
  ~Https() { http.end(); }
};

enum Found { F_ERROR, F_NONE, F_VERSION };

// The newest version on the channel into out ("X.Y.Z"). A 404 (no promoted release with the file yet, or no beta pointer
// yet) is nothing to offer, not a failure.
Found fetchAvailable(shell::Channel ch, char out[16]) {
  Https c;
  int code = c.get(ch == shell::CH_BETA ? BETA_VERSION : STABLE_VERSION);
  if (code == 404) return F_NONE;
  if (code != 200) return F_ERROR;
  String body = c.http.getString();
  body.trim();
  int v[3];
  if (body.length() >= 16 || !shell::parseVersion(body.c_str(), v)) { Serial.println("[net] bad version text"); return F_ERROR; }
  strcpy(out, body.c_str());
  return F_VERSION;
}

bool checkStopped() {
  if (!g_screen.cancelled() && (g_forced || g_dark)) return false;
  g_woke = true;
  return true;
}

// Check now keeps its SRAM display through abort, final verification and wifi cleanup.
template<class Writer>
bool stream(HTTPClient& http, size_t size, Stop stopped, Writer write) {
  std::unique_ptr<uint8_t[]> buf(new (std::nothrow) uint8_t[CHUNK]);
  NetworkClient* s = http.getStreamPtr();
  if (!buf || !s) return false;
  size_t got = 0;
  for (uint32_t last = millis(); got < size && millis() - last < HTTP_MS;) {
    if (stopped()) return false;
    const int n = s->available();
    if (n <= 0) { if (!http.connected()) break; vTaskDelay(pdMS_TO_TICKS(5)); continue; }
    int r = s->read(buf.get(), std::min(std::min(size_t(n), CHUNK), size - got));
    if (r <= 0) { vTaskDelay(pdMS_TO_TICKS(5)); continue; }
    got += (size_t)r;
    if (stopped() || !write(buf.get(), size_t(r), unsigned(uint64_t(got) * 100 / size))) return false;
    last = millis();
    vTaskDelay(pdMS_TO_TICKS(2));
  }
  return got == size;
}

bool writeFirmware(uint8_t* bytes, size_t n, unsigned pct) {
  if (Update.write(bytes, n) != n) return false;
  setState(shell::UP_DOWNLOADING, uint8_t(pct));
  return true;
}

bool finishDownload() {
  if (checkStopped()) return false;
  // Cancel and the commit race through one atomic state: a tap can never promise cancellation after this point.
  if (!g_screen.beginCommit()) { g_woke = true; return false; }
  return Update.end();
}

// porthole-<ver>-ota.bin into the spare slot. Update.end() then sets that slot to boot, and esp_ota_set_boot_partition
// first verifies the whole image, its appended SHA256 included; a failure leaves the running firmware's slot booting.
bool download(const char* ver) {
  char url[128];
  snprintf(url, sizeof url, "%sdownload/porthole-v%s/porthole-%s-ota.bin", RELEASES, ver, ver);
  Https c;
  int code = c.get(url), size = c.http.getSize();
  if (checkStopped()) return false;
  const auto* slot = esp_ota_get_next_update_partition(nullptr);
  if (!slot || slot == esp_ota_get_running_partition() || !fitsUpdate(code, size, slot->size)) {
    Serial.printf("[net] update refused: HTTP %d, %d bytes, spare %lu\n", code, size, slot ? (unsigned long)slot->size : 0UL);
    return false;
  }
  Serial.printf("[net] downloading %s: %d bytes\n", ver, size);
  setState(shell::UP_DOWNLOADING);
  // A known size, never UPDATE_SIZE_UNKNOWN: that erases the whole 7.9 MB slot first, stalling both cores.
  bool ok = Update.begin((size_t)size) && stream(c.http, (size_t)size, checkStopped, writeFirmware) && finishDownload();
  if (ok) return true;
  if (!g_woke) Serial.printf("[net] download failed: %s\n", Update.errorString());   // a wake is not a failure
  if (Update.isRunning()) Update.abort();   // never begun, abort() would drive Update's unset LED pin: GPIO0
  return false;
}

bool joinWifi(const Wifi& w, Stop stopped = nullptr) {
  WiFi.mode(WIFI_STA);
  // Arduino-ESP32 3.2.1: begin() says WL_CONNECT_FAILED when the station would not start or take the network; after it,
  // the disconnect reason sets WL_NO_SSID_AVAIL (no such network heard) or WL_CONNECT_FAILED (a wrong password, after
  // the one retry of the first connect since boot). Each is final: no need to wait out WIFI_MS. Mode OFF -> STA resets
  // the status (STA_STOP, STA_START), so neither is left over from the last attempt.
  if (WiFi.begin(w.ssid, w.pass[0] ? w.pass : nullptr) == WL_CONNECT_FAILED) {
    Serial.printf("[net] could not start joining %s\n", w.ssid);
    return false;
  }
  for (uint32_t t0 = millis(); WiFi.status() != WL_CONNECTED; vTaskDelay(pdMS_TO_TICKS(250))) {
    if (stopped && stopped()) return false;
    const wl_status_t s = WiFi.status();
    const bool gaveUp = s == WL_NO_SSID_AVAIL || s == WL_CONNECT_FAILED;
    if (!gaveUp && millis() - t0 <= WIFI_MS) continue;
    Serial.printf("[net] could not join %s%s\n", w.ssid, s == WL_NO_SSID_AVAIL ? ": not found" : s == WL_CONNECT_FAILED ? ": refused" : "");
    return false;
  }
  Serial.printf("[net] joined %s rssi=%d heap_internal=%lu largest_internal=%lu\n", w.ssid, (int)WiFi.RSSI(),
                (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  return true;
}

void clockState(shell::TimeState state) {
  if (state == shell::TIME_FAILED || state == shell::TIME_NO_WIFI) g_nextClock = millis() + CLOCK_RETRY_MS;
  portENTER_CRITICAL(&g_mux); g_clock.state = state; portEXIT_CRITICAL(&g_mux);
}

// A fresh request on every connection. The random token distinguishes this request even when the RTC is wrong.
// DNS and UDP run only on the worker: neither a missing network nor an unavailable time service stalls the UI.
bool fetchClock(uint32_t& utc, Stop stopped) {
  IPAddress server;
  if (WiFi.hostByName("pool.ntp.org", server) != 1) return false;
  WiFiUDP udp;
  if (!udp.begin(0)) return false;
  uint8_t packet[48] = {}, token[8];
  packet[0] = 0x23;   // version 4, client
  esp_fill_random(token, sizeof token);
  memcpy(packet + 40, token, sizeof token);
  if (!udp.beginPacket(server, 123) || udp.write(packet, sizeof packet) != sizeof packet || !udp.endPacket()) return false;
  for (uint32_t start = millis(); millis() - start < CLOCK_MS; vTaskDelay(pdMS_TO_TICKS(20))) {
    if (stopped && stopped()) return false;
    const int n = udp.parsePacket();
    if (!n) continue;
    const bool source = udp.remoteIP() == server && udp.remotePort() == 123;
    const int got = udp.read(packet, sizeof packet);
    if (source && got >= 0 && netclock::reply(packet, (size_t)got, token, utc)) return true;
  }
  return false;
}

void syncConnected(Stop stopped = nullptr) {
  clockState(shell::TIME_SYNCING);
  uint32_t utc = 0;
  if (!fetchClock(utc, stopped)) { clockState(shell::TIME_FAILED); return; }
  const uint32_t ms = millis();
  // POSIX time is UTC for TLS certificate verification. The shell and the physical RTC keep local wall time.
  const timeval tv = {(time_t)utc, 0};
  settimeofday(&tv, nullptr);
  portENTER_CRITICAL(&g_mux);
  g_clockUtc = utc; g_clockAt = ms; g_clockPending = true;
  g_clock.state = shell::TIME_OK;
  g_clock.lastSync = utc;   // raw UTC internally; main-core clockStatus derives local display time
  portEXIT_CRITICAL(&g_mux);
  ++g_clockSequence;   // UTC success handoff only; timezone retry decisions stay on the main core
  g_nextClock = ms + CLOCK_POLL_MS;
  Serial.printf("[net] clock synchronized utc=%lu\n", (unsigned long)utc);
}

void clockJob() {
  Wifi w;
  if (!loadWifi(w) || !joinWifi(w, restarting)) clockState(shell::TIME_NO_WIFI);
  else syncConnected(restarting);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

// True when this very release was already installed here and the bootloader went back to the running firmware.
bool alreadyRolledBack(const char* avail) {
  char tried[16];
  loadStr("tried", tried, sizeof tried);
  return shell::rolledBack(avail, tried, esp_ota_get_last_invalid_partition() != nullptr);
}

void checkAndDownload(shell::Channel ch) {
  char avail[16] = {0};
  Found f = fetchAvailable(ch, avail);
  if (checkStopped()) return;
  if (f == F_ERROR) { setState(shell::UP_FAILED); return; }
  portENTER_CRITICAL(&g_mux); strcpy(g_st.available, avail); portEXIT_CRITICAL(&g_mux);
  Serial.printf("[net] %s channel: %s, running %s\n", ch == shell::CH_BETA ? "beta" : "stable", f == F_VERSION ? avail : "none",
                PORTHOLE_VERSION);
  if (!shell::newer(avail, PORTHOLE_VERSION)) { setState(shell::UP_CURRENT); return; }
  if (alreadyRolledBack(avail)) {   // not again every day: only another release is tried
    Serial.printf("[net] %s started here and rolled back: waiting for another release\n", avail);
    setState(shell::UP_FAILED);
    return;
  }
  if (checkStopped()) return;
  bool ok = download(avail);
  // After the slot is set to boot, never before: a download that failed was not tried. A write that does not land
  // only loses the protection for this release.
  if (ok) board::saveBlob(NS, "tried", avail, strlen(avail));
  if (ok) setState(shell::UP_READY, 100); else setState(shell::UP_FAILED);   // a ready image is all there
  if (ok) Serial.printf("[net] %s ready: it starts on the next power-on\n", avail);
}

void run(shell::Channel ch) {
  g_woke = false;
  if (checkStopped()) { setState(shell::UP_IDLE); return; }
  Wifi w;
  if (!loadWifi(w)) { setState(shell::UP_NO_WIFI); return; }
  uint32_t now = g_checkNow, prev = 0;
  board::loadBlob(NS, "last", &prev, sizeof prev);
  board::saveBlob(NS, "last", &now, sizeof now);   // before connecting: a crash below can't retry on every boot
  portENTER_CRITICAL(&g_mux); g_st.lastCheck = now; portEXIT_CRITICAL(&g_mux);
  setState(shell::UP_CHECKING);
  if (joinWifi(w, checkStopped)) {
    if (!checkStopped()) syncConnected();
    if (!checkStopped()) checkAndDownload(ch);
  } else if (!g_woke) setState(shell::UP_NO_WIFI);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  if (!g_woke) return;
  // Not today's attempt after all: put the last check back so the next dark spell tries again.
  board::saveBlob(NS, "last", &prev, sizeof prev);
  portENTER_CRITICAL(&g_mux); g_st.lastCheck = prev; portEXIT_CRITICAL(&g_mux);
  setState(shell::UP_IDLE);
  Serial.println("[net] check cancelled or screen woke: download stopped");
}

// Wifi setup from the system menu, each a task like the update check. A scan lists what the radio hears; a test joins
// a network the grown-up picked (not saved yet) and reports whether it could. Neither touches g_st.
void scan() {
  int16_t n = WiFi.scanNetworks();   // blocking, here on core 0: every channel, a few seconds; it turns the station on
  int count = 0;
  for (int i = 0; i < n; i++)
    count = shell::addNetwork(g_found, count, WiFi.SSID(i).c_str(), (int)WiFi.RSSI(i),
                              WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
  WiFi.scanDelete();
  WiFi.mode(WIFI_OFF);
  Serial.printf("[net] scan: %d heard, %d listed\n", (int)n, count);
  g_scanCount = count;   // last: it hands g_found to the main loop
}
void test() {
  const bool ok = joinWifi(g_try, restarting);   // logs the network, never the password
  if (ok) syncConnected(restarting);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  memset(g_try.pass, 0, sizeof g_try.pass);
  g_tested = ok ? 1 : 0;
}

// The only request is for the public-IP timezone, with no location/SSID/profile fields in its URL or body.
// ipapi.co/timezone/ returns one plain IANA identifier. No live development probe is required or performed.
bool fetchZone(char (&out)[64]) {
  Https c; c.http10 = true;
  if (c.get("https://ipapi.co/timezone/", restarting) != 200) return false;
  const int length = c.http.getSize();
  if (length <= 0 || length >= 64) return false;
  char body[64] = {};
  if (c.http.getStream().readBytes(body, (size_t)length) != (size_t)length) return false;
  return timezones::detectedZone(body, (size_t)length, out);
}
void zoneJob() {
  Wifi w; char zone[64] = {};
  const bool joined = loadWifi(w) && joinWifi(w, restarting);
  if (joined) syncConnected(restarting);   // establish UTC before the first HTTPS certificate validation after boot
  const bool ok = joined && fetchZone(zone);
  wifiOff();
  portENTER_CRITICAL(&g_mux);
  memcpy(g_zoneResult, zone, sizeof zone); g_zoneResultOk = ok;
  g_zoneResultToken = g_zoneJobToken; g_zonePending = true;
  portEXIT_CRITICAL(&g_mux);
}

void lookup();
void radar();
void nearbyJob();
void telemJob();
void spoolsJob();
void islandJob();
bool waitForProgress() {
  for (uint32_t start = millis(); !g_screen.ready(); vTaskDelay(1)) {
    if (g_screen.cancelled()) { setState(shell::UP_IDLE); return false; }
    if (!g_screen.failed() && millis() - start < 2000) continue;
    Serial.println("[net] progress display unavailable: update deferred");
    setState(shell::UP_FAILED);
    return false;
  }
  return true;
}

static_assert(J_ISLAND + 1 == crumb::JOB_COUNT, "crumb::jobName follows Job");
void task(void* arg) {
  const Job job = (Job)(uintptr_t)arg;
  board::job((uint8_t)job);
  if (job == J_SCAN) scan();
  else if (job == J_TEST) test();
  else if (job == J_LOOK) lookup();
  else if (job == J_RADAR) radar();
  else if (job == J_NEARBY) nearbyJob();
  else if (job == J_CLOCK) clockJob();
  else if (job == J_ZONE) zoneJob();
  else if (job == J_TELEM) telemJob();
  else if (job == J_SPOOLS) spoolsJob();
  else if (job == J_ISLAND) islandJob();
  else if (waitForProgress()) run(g_checkChan);
  g_screen.release();
  g_forced = false;
  board::job(crumb::NO_JOB);
  g_busy = false;
  vTaskDelete(nullptr);
}

// Starts a job on core 0. The caller holds g_busy (the radio); without memory for the task it lets go and says so.
// Idle priority: it time-slices with IDLE0, so a long stretch without a yield (a TLS handshake, Update.end()'s image
// check) cannot starve IDLE0 into the 5 s task watchdog. Wifi and lwIP run in their own, higher-priority tasks.
bool spawn(Job job) {
  if (xTaskCreatePinnedToCore(task, "porthole-net", STACK, (void*)(uintptr_t)job, tskIDLE_PRIORITY, nullptr, 0) == pdPASS) return true;
  g_screen.release();
  if (job == J_CHECK) setState(shell::UP_FAILED);
  g_forced = false;
  g_busy = false;
  Serial.println("[net] no memory for the wifi task");
  return false;
}

// Home from a street address: one GET to OpenStreetMap's Nominatim (its policy: at most a request a second, a
// User-Agent naming the app; a grown-up's single tap is far under). The address is held only until the lookup ends
// and is never logged; what comes back is the place's coordinates and name.
char g_addr[128];          // the address, the lookup task's while it runs; wiped after
shell::Home g_looked;      // what it found; the main loop's once g_lookState is 1
std::atomic<int> g_lookState{0};

void urlEncode(const char* s, String& out) {   // RFC 3986: only the unreserved characters stay as they are
  static const char DIGITS[] = "0123456789ABCDEF";
  for (; *s; s++) {
    const unsigned char c = (unsigned char)*s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') { out += (char)c; continue; }
    out += '%'; out += DIGITS[c >> 4]; out += DIGITS[c & 15];
  }
}

// The geocoder's UTF-8 name as printable ASCII, cut to max-1: Latin-1 letters (U+00C0..U+00FF, lead byte 0xC3) lose
// their accents, any other non-ASCII character becomes '?', control bytes go.
void foldAscii(const char* s, char* out, size_t max) {
  static const char LATIN1[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  size_t n = 0;
  for (const unsigned char* p = (const unsigned char*)s; *p && n + 1 < max; p++) {
    if (*p >= 0x20 && *p < 0x7F) out[n++] = (char)*p;
    else if (*p == 0xC3 && (p[1] & 0xC0) == 0x80) out[n++] = LATIN1[*++p & 0x3F];
    else if (*p >= 0xC0) out[n++] = '?';   // the lead byte of another character; its continuation bytes are dropped
  }
  out[n] = 0;
}

// Only the town, the region and the country: the street address is never kept, not even as the place's name.
void placeName(JsonObjectConst a, char* out, size_t max) {
  const char* town = a["city"] | a["town"] | a["village"] | a["hamlet"] | a["suburb"] | "";
  char utf8[160];
  snprintf(utf8, sizeof utf8, "%s%s%s%s%s", town, *town ? ", " : "", a["state"] | "", a["state"].is<const char*>() ? ", " : "",
           a["country"] | "");
  foldAscii(utf8, out, max);
}

bool geocode(const char* address, shell::Home& out) {
  String url = "https://nominatim.openstreetmap.org/search?format=jsonv2&limit=1&addressdetails=1&accept-language=en&q=";
  urlEncode(address, url);
  Https c;
  c.http10 = true;
  if (c.get(url.c_str(), restarting) != 200) return false;
  JsonDocument filter(&g_psram), doc(&g_psram);
  filter[0]["lat"] = filter[0]["lon"] = true;
  for (const char* k : {"city", "town", "village", "hamlet", "suburb", "state", "country"}) filter[0]["address"][k] = true;
  if (deserializeJson(doc, c.http.getStream(), DeserializationOption::Filter(filter))) return false;
  const char* lat = doc[0]["lat"].as<const char*>();   // strings in Nominatim's answer; [] when nothing matched
  const char* lon = doc[0]["lon"].as<const char*>();
  if (!lat || !lon) return false;
  out.lat = strtod(lat, nullptr);
  out.lon = strtod(lon, nullptr);
  placeName(doc[0]["address"], out.name, sizeof out.name);
  return validSpot(out.lat, out.lon);
}
void lookup() {
  Wifi w;
  const bool joined = loadWifi(w) && joinWifi(w, restarting);
  if (joined) syncConnected(restarting);
  const bool ok = joined && geocode(g_addr, g_looked);
  wifiOff();
  memset(g_addr, 0, sizeof g_addr);
  Serial.printf("[net] home lookup: %s\n", ok ? "found" : "nothing");
  g_lookState = ok ? 1 : 0;   // last: it hands g_looked to the main loop
}

// ---------------------------------------------------------------------------------------------------- Radar's feed
// While Radar is open (g_want) and the screen is lit, a radar task holds the radio: joins the saved wifi once, then
// every RADAR_MS asks adsb.fi for the planes around home, rounded to 2 decimals (~1 km: the only thing about the
// household that leaves the device), and adsbdb.com for one new callsign's route. Joining with the screen lit can
// write flash (the wifi driver's PHY calibration, when it has none yet), like the menu's scan and test join do.
const char* const ADSB = "https://opendata.adsb.fi/api/v3/lat/%.2f/lon/%.2f/dist/%d";   // dist: nautical miles
const char* const ROUTES = "https://api.adsbdb.com/v0/callsign/";
const uint32_t RADAR_MS = 5000;      // a poll every 5 s (adsb.fi allows one a second)
const double KM_PER_DEG = 111.0, DEG = M_PI / 180;

std::atomic<bool> g_want{false};     // started and not stopped (main loop writes)
std::atomic<bool> g_airRun{false};   // a radar task exists
std::atomic<uint8_t> g_phase{air::S_JOINING};   // S_JOINING, S_LIVE, or the dead ends S_NO_WIFI / S_NO_SPOT
std::atomic<float> g_km{0};          // the radius start() asked for
std::atomic<uint32_t> g_goodMs{0};   // millis() of the last good fetch
double g_airLat = 0, g_airLon = 0;   // home, exact: set on the main loop before the task starts, then the task's
uint32_t g_airTry = 0;               // main loop: the last try to start the task
// The planes: the task fills g_snap[g_front ^ 1], then flips g_front under g_airMux; read() copies g_snap[g_front]
// under it. Only the task writes g_front.
portMUX_TYPE g_airMux = portMUX_INITIALIZER_UNLOCKED;
air::Snapshot g_snap[2];
int g_front = 0;

// The radar task's: this fetch's nearest planes (nearest first) with their positions, and the routes seen.
// Both tables live in PSRAM (psram.h): 3.6 KB only this task reads, off the static internal RAM an update needs.
struct Seen { air::Plane p; float d2; double lat, lon; };
struct SeenTable { Seen at[air::MAX_PLANES]; };
Seen (&g_seen)[air::MAX_PLANES] = psram::make<SeenTable>().at;
int g_nSeen = 0;
// ponytail: a 32-callsign round-robin cache; grow it if a busy hub's sky keeps evicting routes it still shows.
struct Route { char call[9]; char route[8]; };
struct RouteTable { Route at[32]; };
Route (&g_routes)[32] = psram::make<RouteTable>().at;
int g_routeNext = 0;

const Route* cachedRoute(const char* call) {
  for (const Route& r : g_routes)
    if (r.call[0] && !strcmp(r.call, call)) return &r;
  return nullptr;
}
void remember(const char* call, const char* route) {   // route "" = none known (a 404 or an unlikely one)
  Route& r = g_routes[g_routeNext];
  g_routeNext = (g_routeNext + 1) % (int)(sizeof g_routes / sizeof g_routes[0]);
  snprintf(r.call, sizeof r.call, "%s", call);
  snprintf(r.route, sizeof r.route, "%s", route);
}

double centralAngle(double la1, double lo1, double la2, double lo2) {
  const double c = sin(la1) * sin(la2) + cos(la1) * cos(la2) * cos(lo2 - lo1);
  return acos(c < -1 ? -1 : c > 1 ? 1 : c);
}
double bearing(double la1, double lo1, double la2, double lo2) {
  return atan2(sin(lo2 - lo1) * cos(la2), cos(la1) * sin(la2) - sin(la1) * cos(la2) * cos(lo2 - lo1));
}
// Airlines reuse flight numbers, and adsbdb can name another day's route: trusted only with the plane within 200 km of
// the origin-destination great circle and not past the destination. Airports without coordinates: trusted.
bool onRoute(const Seen& s, JsonObject o, JsonObject d) {
  if (!o["latitude"].is<double>() || !o["longitude"].is<double>() || !d["latitude"].is<double>() ||
      !d["longitude"].is<double>())
    return true;
  const double alat = o["latitude"].as<double>() * DEG, alon = o["longitude"].as<double>() * DEG;
  const double blat = d["latitude"].as<double>() * DEG, blon = d["longitude"].as<double>() * DEG;
  const double plat = s.lat * DEG, plon = s.lon * DEG, max = 200.0 / 6371.0;
  const double ap = centralAngle(alat, alon, plat, plon), ab = centralAngle(alat, alon, blat, blon);
  const double xt = asin(sin(ap) * sin(bearing(alat, alon, plat, plon) - bearing(alat, alon, blat, blon)));
  return fabs(xt) <= max && ap <= ab + max;
}

// One callsign's route from adsbdb: "SEA-SFO", cached; a 404 or any other failure is cached as none.
void lookupRoute(const Seen& s) {
  const char* call = s.p.call;
  for (const char* q = call; *q; q++)
    if (!isalnum((unsigned char)*q)) { remember(call, ""); return; }   // nothing odd goes into a URL
  Https c;
  c.http10 = true;
  const int code = c.get((String(ROUTES) + call).c_str());
  // ponytail: any failure counts as no route until the cache rolls over (a 404 for good): a struggling adsbdb is not
  // asked again every poll, at the cost of a route that stays missing for a while.
  if (code != 200) { remember(call, ""); return; }
  JsonDocument filter(&g_psram), doc(&g_psram);
  JsonObject a = filter["response"]["flightroute"]["origin"].to<JsonObject>();
  for (const char* k : {"iata_code", "latitude", "longitude"}) a[k] = true;
  filter["response"]["flightroute"]["destination"] = a;
  if (deserializeJson(doc, c.http.getStream(), DeserializationOption::Filter(filter))) { remember(call, ""); return; }
  JsonObject o = doc["response"]["flightroute"]["origin"], d = doc["response"]["flightroute"]["destination"];
  const char* oc = o["iata_code"] | "";
  const char* dc = d["iata_code"] | "";
  char route[8] = "";
  if (strlen(oc) == 3 && strlen(dc) == 3 && onRoute(s, o, d)) snprintf(route, sizeof route, "%.3s-%.3s", oc, dc);
  remember(call, route);
}

// The rest of a plane: callsign (space-padded in adsb.fi's answer), altitude and kind.
void describe(JsonObject a, air::Plane& p) {
  const char* fl = a["flight"] | "";
  while (*fl == ' ') fl++;
  size_t n = strnlen(fl, sizeof p.call - 1);
  while (n && fl[n - 1] == ' ') n--;
  memcpy(p.call, fl, n);
  p.call[n] = 0;
  JsonVariant baro = a["alt_baro"], geom = a["alt_geom"];
  auto ft = [](double v) { return v > -2000 && v < 100000 ? (int32_t)lround(v) : air::NO_ALT; };   // NaN/inf: none
  p.altFt = baro.is<double>() ? ft(baro.as<double>()) : geom.is<double>() ? ft(geom.as<double>()) : air::NO_ALT;
  const char* cat = a["category"] | "";
  p.kind = ((a["dbFlags"] | 0) & 1) ? air::K_MILITARY
           : (!strcmp(cat, "A1") || !strcmp(cat, "A2")) ? air::K_SMALL : air::K_AIRLINER;
}
// One adsb.fi aircraft as a plane around home; false if it has no position or is on the ground.
bool toPlane(JsonObject a, Seen& s) {
  if (!a["lat"].is<double>() || !a["lon"].is<double>()) return false;
  JsonVariant baro = a["alt_baro"];
  if (baro.is<const char*>() && !strcmp(baro.as<const char*>(), "ground")) return false;
  s = Seen{};
  s.lat = a["lat"].as<double>();
  s.lon = a["lon"].as<double>();
  if (!(fabs(s.lat) <= 90 && fabs(s.lon) <= 180)) return false;   // network data: also refuses NaN and infinity
  double dlon = s.lon - g_airLon;
  if (dlon > 180) dlon -= 360; else if (dlon < -180) dlon += 360;   // across the antimeridian
  s.p.eastKm = (float)(dlon * KM_PER_DEG * cos(g_airLat * DEG));   // flat earth: fine for a few hundred km
  s.p.northKm = (float)((s.lat - g_airLat) * KM_PER_DEG);
  s.d2 = s.p.eastKm * s.p.eastKm + s.p.northKm * s.p.northKm;
  s.p.trackDeg = a["track"].is<float>() ? a["track"].as<float>() : a["true_heading"] | 0.0f;
  const float gs = a["gs"] | 0.0f;
  s.p.knots = (uint16_t)(gs < 0 ? 0 : gs > 65535 ? 65535 : gs);
  describe(a, s.p);
  return true;
}
void keepNearest(const Seen& s) {   // into g_seen, nearest first; when full the farthest falls off
  int at = g_nSeen;
  while (at > 0 && g_seen[at - 1].d2 > s.d2) at--;
  if (at >= air::MAX_PLANES) return;
  const int n = g_nSeen < air::MAX_PLANES ? g_nSeen : air::MAX_PLANES - 1;
  memmove(g_seen + at + 1, g_seen + at, (size_t)(n - at) * sizeof *g_seen);
  g_seen[at] = s;
  g_nSeen = n + 1;
}

bool fetchPlanes() {
  char url[112];
  const float nm = g_km.load() / 1.852f;
  snprintf(url, sizeof url, ADSB, g_airLat, g_airLon, (int)ceilf(nm < 1 ? 1 : nm > 250 ? 250 : nm));
  Https c;
  c.http10 = true;
  if (c.get(url) != 200) return false;
  JsonDocument filter(&g_psram), doc(&g_psram);
  JsonObject f = filter["ac"].add<JsonObject>();
  for (const char* k : {"lat", "lon", "track", "true_heading", "gs", "alt_baro", "alt_geom", "flight", "category", "dbFlags"})
    f[k] = true;
  const DeserializationError e = deserializeJson(doc, c.http.getStream(), DeserializationOption::Filter(filter));
  if (e || !doc["ac"].is<JsonArray>()) { Serial.printf("[radar] bad answer: %s\n", e.c_str()); return false; }
  g_nSeen = 0;
  Seen s;
  for (JsonObject a : doc["ac"].as<JsonArray>())
    if (toPlane(a, s)) keepNearest(s);
  return true;
}

void publish() {   // g_seen, with the routes known so far, becomes what read() hands out
  static uint32_t gen = 0;
  air::Snapshot& s = g_snap[g_front ^ 1];
  s.n = g_nSeen;
  for (int i = 0; i < g_nSeen; i++) {
    s.planes[i] = g_seen[i].p;
    const Route* r = s.planes[i].call[0] ? cachedRoute(s.planes[i].call) : nullptr;
    memcpy(s.planes[i].route, r ? r->route : "", r ? sizeof r->route : 1);
  }
  s.gen = ++gen;
  portENTER_CRITICAL(&g_airMux); g_front ^= 1; portEXIT_CRITICAL(&g_airMux);
  g_goodMs = millis();
  g_phase = air::S_LIVE;
}

// A TLS handshake needs one big block, not just enough free bytes in all: hours of polling can fragment the heap.
bool heapOk() {
  if (heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) >= fastmem::TLS_BLOCK) return true;
  Serial.println("[net] heap low: request skipped");
  return false;
}

// Island uses the same radio and authenticated HTTPS transport, but writes only to the SD card.
using island::Media;
bool islandStopped() { return island::download::cancelled.load(); }

using ShowProgress = void (*)(assets::Status);

Media fetchAsset(assets::Update& update, const char* tag, Stop stop, ShowProgress show) {
  const auto request = update.request();
  char url[160];
  const int n = snprintf(url, sizeof url, RELEASES "download/%s/%s.bin", tag, request.id);
  if (n < 0 || size_t(n) >= sizeof url) return Media::Damaged;
  Https c;
  c.http10 = true;
  const int code = c.get(url, stop);
  if (code == 404) return update.unavailable();
  if (code != 200) return Media::Wifi;
  if (c.http.getSize() != int(request.bytes)) return update.unavailable();
  auto save = [&](uint8_t* bytes, size_t len, unsigned) {
    update.write(bytes, len);
    if (!update.status().busy()) return false;
    show(update.status());
    return true;
  };
  if (!stream(c.http, request.bytes, stop, save))
    return update.status().busy() ? Media::Wifi : update.status().state;
  return update.status().state;
}

Media installAssets(const assets::Bundle& bundle, const char* tag, Stop stop, ShowProgress show) {
  assets::Update update("/sdcard", bundle);
  uint64_t total, available = 0;
  while (update.status().busy()) {
    if (update.needsSpaceCheck() && esp_vfs_fat_info("/sdcard", &total, &available) != ESP_OK) return Media::Write;
    const auto status = update.poll(available, stop);
    if (!status.busy()) return status.state;
    show(status);
    if (update.request().id) {
      auto result = fetchAsset(update, tag, stop, show);
      if (result != Media::Fetch && result != Media::Verify) return result;
    }
    vTaskDelay(1);
  }
  return update.status().state;
}

Media installIsland() {
  Wifi w;
  if (islandStopped() || !loadWifi(w) || !joinWifi(w, islandStopped)) return Media::Wifi;
  if (!islandStopped()) syncConnected(islandStopped);
  if (islandStopped() || !heapOk()) return Media::Wifi;
  island::download::writing = true;
  Media result = Media::Card;
  if (!islandStopped() && board::mountSd()) {
    result = installAssets(island::bundle, island::RELEASE_TAG, islandStopped, [](assets::Status status) {
      island::download::percent = status.percent;
      island::download::state = status.state;
    });
    SD_MMC.end();
  }
  island::download::writing = false;
  return result;
}

void islandJob() {
  const Media result = installIsland();
  wifiOff();
  // A rapid reopen can now safely mount the card, even if the old request was cancelled.
  island::download::state = islandStopped() ? Media::Cancelled : result;
}

void poll() {
  if ((int32_t)(millis() - g_nextClock) >= 0) syncConnected();   // the long-running feed already holds the radio
  if (!heapOk() || !fetchPlanes()) return;
  publish();
  if (!g_want || g_dark || !heapOk()) return;   // let the radio go without waiting on a route lookup
  for (int i = 0; i < g_nSeen; i++)   // at most one route lookup a poll, the nearest plane without one; shown next poll
    if (g_seen[i].p.call[0] && !cachedRoute(g_seen[i].p.call)) { lookupRoute(g_seen[i]); break; }
}

void radar() {
  Wifi w;
  if (!loadWifi(w) || !joinWifi(w)) g_phase = air::S_NO_WIFI;   // a dead end until Radar starts the feed again
  else {
    syncConnected();
    // ponytail: stop() can't cut a GET short; the radio comes back after the one in flight (up to its timeouts), and a
    // menu scan started in that window is refused (the menu waits and retries).
    for (uint32_t next = millis(); g_want && !g_dark; vTaskDelay(pdMS_TO_TICKS(100))) {
      if ((int32_t)(millis() - next) < 0) continue;
      next = millis() + RADAR_MS;
      poll();
    }
    if (g_want) g_phase = air::S_JOINING;   // the dark sent it away: it joins again when the screen wakes
  }
  wifiOff();
  Serial.printf("[radar] radio released, stack to spare %u\n", (unsigned)uxTaskGetStackHighWaterMark(nullptr));
  g_airRun = false;
}

// Main loop: starts the radar task when the feed is wanted, the screen lit and the radio free. Covers a radio busy at
// start (an update or a wifi job) and the screen waking after the dark sent the task away. At most a try a second.
// ------------------------------------------------------------------------------------------------- boards nearby
// Games played together (os/api/party.h): ESP-NOW broadcasts on a fixed channel, wifi in station mode joining no network.
// What came in goes to a small ring (the oldest dropped when full), what goes out to another; both under g_nearMux. The
// receive callback runs in the wifi task; only the job's task sends.
const uint8_t NEAR_CHANNEL = 1;
constexpr int NEAR_IN = 12, NEAR_OUT = 4;   // in: four boards at 20 Hz, a few frames a loop each
struct NearPkt { uint32_t addr; uint16_t len; int8_t rssi; uint8_t data[lan::MAX_PACKET]; };
// A ring of frames, the oldest dropped when full (each frame is a whole state). Used under g_nearMux.
template <int N> struct NearRing {
  NearPkt p[N];
  int head = 0, count = 0;
  NearPkt& push() {
    NearPkt& slot = p[(head + count) % N];
    if (count < N) count++;
    else head = (head + 1) % N;
    return slot;
  }
  NearPkt* front() { return count ? &p[head] : nullptr; }
  void pop() { head = (head + 1) % N; count--; }
};
std::atomic<bool> g_nearWant{false}, g_nearRun{false};
std::atomic<uint8_t> g_nearState{lan::S_OFF};
std::atomic<uint32_t> g_nearSelf{0};
uint32_t g_nearTry = 0;
portMUX_TYPE g_nearMux = portMUX_INITIALIZER_UNLOCKED;
struct NearBufs { NearRing<NEAR_IN> in; NearRing<NEAR_OUT> out; };
NearBufs& g_near = psram::make<NearBufs>();   // ~4 KB kept off static internal RAM
int8_t g_nearRssi = 0;   // the main loop's: the frame recv() last returned

// A board's address: the low 32 bits of its MAC (never 0).
uint32_t nearAddr(const uint8_t* mac) {
  const uint32_t a = (uint32_t)mac[2] << 24 | (uint32_t)mac[3] << 16 | (uint32_t)mac[4] << 8 | mac[5];
  return a ? a : 1;
}
void nearReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len <= 0 || len > (int)lan::MAX_PACKET) return;
  portENTER_CRITICAL(&g_nearMux);
  NearPkt& p = g_near.in.push();
  p.addr = nearAddr(info->src_addr); p.len = (uint16_t)len; p.rssi = (int8_t)info->rx_ctrl->rssi;
  memcpy(p.data, data, (size_t)len);
  portEXIT_CRITICAL(&g_nearMux);
}
const uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
bool nearSend() {
  uint8_t buf[lan::MAX_PACKET];
  uint16_t len = 0;
  portENTER_CRITICAL(&g_nearMux);
  if (NearPkt* p = g_near.out.front()) { len = p->len; memcpy(buf, p->data, len); g_near.out.pop(); }
  portEXIT_CRITICAL(&g_nearMux);
  if (len) esp_now_send(BROADCAST, buf, len);   // no retry: a lost frame is replaced by the next
  return len;
}
bool nearStart() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(false, false);   // station mode for the radio, never a network
  WiFi.setSleep(false);            // power save would sleep through broadcasts
  if (esp_wifi_set_channel(NEAR_CHANNEL, WIFI_SECOND_CHAN_NONE) != ESP_OK || esp_now_init() != ESP_OK) return false;
  esp_now_peer_info_t peer{};
  memcpy(peer.peer_addr, BROADCAST, 6);
  peer.channel = NEAR_CHANNEL; peer.ifidx = WIFI_IF_STA; peer.encrypt = false;
  return esp_now_add_peer(&peer) == ESP_OK && esp_now_register_recv_cb(nearReceive) == ESP_OK;
}
void nearbyJob() {
  g_nearState = lan::S_JOINING;
  if (!nearStart()) {
    g_nearState = lan::S_NO_WIFI;   // a dead end until the game starts it again
  } else {
    uint8_t mac[6];
    esp_wifi_get_mac(WIFI_IF_STA, mac);
    g_nearSelf = nearAddr(mac);
    g_nearState = lan::S_READY;
    while (g_nearWant && !g_dark) { while (nearSend()) {} vTaskDelay(pdMS_TO_TICKS(5)); }
    while (nearSend()) {}   // a game's goodbyes, queued just before it stopped the radio
    g_nearSelf = 0;
    if (g_nearWant) g_nearState = lan::S_JOINING;   // the dark sent it away: it starts again when the screen wakes
  }
  WiFi.setSleep(true);   // power save back on for the jobs after this one (Arduino keeps the flag)
  esp_now_unregister_recv_cb();
  esp_now_deinit();
  wifiOff();
  Serial.printf("[nearby] radio released, stack to spare %u\n", (unsigned)uxTaskGetStackHighWaterMark(nullptr));
  g_nearRun = false;
}
// Main loop: like pokeRadar, starts the task when a game wants it, the screen is lit and the radio is free.
void pokeNearby() {
  if (!g_nearWant || g_nearRun || g_dark || g_nearState == lan::S_NO_WIFI) return;
  const uint32_t ms = millis();
  if (ms - g_nearTry < 1000) return;
  g_nearTry = ms;
  if (!takeRadio()) return;
  g_nearRun = true;
  if (!spawn(J_NEARBY)) g_nearRun = false;
}

void pokeRadar() {
  const uint8_t ph = g_phase;
  if (!g_want || g_airRun || g_dark || ph == air::S_NO_WIFI || ph == air::S_NO_SPOT) return;
  const uint32_t ms = millis();
  if (ms - g_airTry < 1000) return;
  g_airTry = ms;
  if (!takeRadio()) return;
  g_airLat = g_home.lat;
  g_airLon = g_home.lon;
  g_airRun = true;
  if (!spawn(J_RADAR)) g_airRun = false;
}

bool startCheck(shell::Channel ch, bool forced) {   // false: dropped
  if (!takeRadio()) return false;   // a check, a scan or a test is running
  // Downloaded already: a second run would rewrite the slot that is set to boot, and a failure would leave it broken.
  portENTER_CRITICAL(&g_mux); bool ready = g_st.state == shell::UP_READY; portEXIT_CRITICAL(&g_mux);
  if (ready) { g_busy = false; return false; }
  g_forced = forced;
  g_checkNow = timezones::local(g_now());
  g_checkChan = ch;
  g_screen.request(); setState(shell::UP_CHECKING);
  return spawn(J_CHECK);
}

// /porthole/wifi.txt on the card: line 1 the network, line 2 its password. Saved when it differs from "sys".
void wifiFromSd() {
  File f = SD_MMC.open("/porthole/wifi.txt");
  if (!f) return;
  String ssid = f.readStringUntil('\n'), pass = f.readStringUntil('\n');
  f.close();
  for (String* s : {&ssid, &pass}) while (s->endsWith("\r") || s->endsWith("\n")) s->remove(s->length() - 1);
  Wifi w;
  if (loadWifi(w) && ssid == w.ssid && pass == w.pass) return;
  if (invalidateDetectedZone() && storeWifi(ssid.c_str(), pass.c_str())) {
    Serial.printf("[net] wifi from SD card saved: %s\n", ssid.c_str());
  }
}

// Telemetry (os/telemetry_queue.h), on by default (opt-out, 2026-11-21): a board with no "sys"/telem key yet starts with Usage
// stats on; an Off saved from the menu, the SD card's /porthole/telemetry.txt or serial Y stays off. Its salt is random,
// made when it is turned on and wiped when it is turned off; its device id comes from the chip (chipBoardId); its fileCrc is the card file last taken,
// so the menu's Off holds until the file changes. Events wait in
// PSRAM and go out as one radio job a minute after boot, then every 2 minutes, during play too. What is not sent yet
// goes to a flash log every 30 s and before a sleep (Queue::save), so a board played offline and switched off sends
// it on its next boot with wifi. The log lives in the coredump partition's lower half (os/nvs_stores.h LOG_BYTES; the
// upper half is the second save store, nvs2): no core dump is written any more (board.cpp), and a crash is the
// `crashed` event.
const char* resetName(esp_reset_reason_t r);
// Between sends, lit or dark (kids unplug a battery-powered board right after playing: the flash log keeps the queue,
// but it would wait for the next boot); sooner while a send left some behind.
const uint32_t TELEM_MS = 2 * 60000u, TELEM_MORE_MS = 5000;
const size_t TELEM_BODY = 32 * 1024;
const uint32_t TELEM_SAVE_MS = 30000;
// The flash log's place (os/telemetry_queue.h, telemetry::Flash): the partition's first LOG_BYTES, never past them.
struct PartitionFlash final : telemetry::Flash {
  const esp_partition_t* p = nullptr;
  uint32_t size() const override { return p && p->size >= stores::LOG_BYTES ? stores::LOG_BYTES : 0; }
  bool in(uint32_t at, size_t n) const { return at + n <= size(); }
  bool read(uint32_t at, void* out, size_t n) override { return in(at, n) && esp_partition_read(p, at, out, n) == ESP_OK; }
  bool write(uint32_t at, const void* d, size_t n) override { return in(at, n) && esp_partition_write(p, at, d, n) == ESP_OK; }
  bool erase(uint32_t at) override { return in(at, SECTOR) && esp_partition_erase_range(p, at, SECTOR) == ESP_OK; }
};
PartitionFlash g_tflash;
uint32_t g_nextSave = TELEM_SAVE_MS;
telemetry::Queue& g_tq = psram::make<telemetry::Queue>();
char* g_tbody = nullptr;            // the request body: the main loop's until spawn, then the job's until g_tresult
size_t g_tlen = 0;
int g_ttaken = 0;
uint32_t g_tgen = 0, g_tsentGen = 0;   // a new setting since the send started: its result drops nothing
char g_turl[160], g_tauth[112];
std::atomic<int> g_tresult{0};      // the job's answer: 1 taken, 2 try again later, 3 refused for good (dropped)
uint32_t g_nextTelem = FIRST_MS;
bool g_toldBoot = false;

// The board id from the chip's read-only eFuses (telemetry::boardId): the same after any reinstall or erase.
void chipBoardId(uint8_t out[8]) {
  static uint8_t id[8];
  static bool made = false;
  if (!made) {
    uint8_t unique[16] = {0}, mac[6] = {0};
    if (esp_efuse_read_field_blob(ESP_EFUSE_OPTIONAL_UNIQUE_ID, unique, 128) != ESP_OK) memset(unique, 0, sizeof unique);
    esp_efuse_mac_get_default(mac);
    telemetry::boardId(unique, mac, id);
    made = true;
  }
  memcpy(out, id, sizeof id);
}
char g_oldDevice[telemetry::ID] = {0};   // the random id an older build stored, "" when none
// False when nothing usable is stored: the board has never had a setting.
bool loadTelemetry(telemetry::Config& c) {
  const bool kept = board::loadBlob(NS, "telem", &c, sizeof c) == sizeof c && c.version == 1 && c.level <= telemetry::PERSONAL;
  if (!kept) c = telemetry::Config{};
  c.url[sizeof c.url - 1] = c.token[sizeof c.token - 1] = 0;
  if (c.level) {
    uint8_t chip[8]; chipBoardId(chip);
    static const uint8_t none[8] = {0};
    // Older builds stored a random id: kept until the next settings change, told once a boot (tellBoot) so the
    // backend can join the board's history to its chip id.
    if (!g_oldDevice[0] && memcmp(c.device, none, 8) && memcmp(c.device, chip, 8))
      for (int i = 0; i < 8; i++) snprintf(g_oldDevice + 2 * i, 3, "%02x", c.device[i]);
    memcpy(c.device, chip, sizeof chip);
  }
  return kept;
}
// The owner's settings (level, format, url, token) over what is stored, saved and read back before they take effect:
// a failed flash write must not report a change that did not land. Ids stay while it stays on.
bool storeTelemetry(const telemetry::Config& owner, uint32_t fileCrc) {
  telemetry::Config was, c = owner, back;
  loadTelemetry(was);
  c.fileCrc = fileCrc;
  if (!c.level) memset(c.device, 0, sizeof c.device + sizeof c.salt);
  else if (was.level) memcpy(c.salt, was.salt, sizeof c.salt);
  else esp_fill_random(c.salt, sizeof c.salt);
  if (c.level) chipBoardId(c.device);
  if (!board::saveBlob(NS, "telem", &c, sizeof c)) return false;
  loadTelemetry(back);
  if (memcmp(&back, &c, sizeof c)) return false;
  g_tq.configure(c); g_tgen++;
  return true;
}
void telemetryFromSd() {
  File f = SD_MMC.open("/porthole/telemetry.txt");
  if (!f) return;
  char text[512] = {0};
  const size_t n = f.read((uint8_t*)text, sizeof text - 1);
  f.close();
  const uint32_t crc = os::crc32(text, n);
  if (g_tq.config().fileCrc == crc) return;   // taken before: a grown-up's Off in the menu stays off
  telemetry::Config c;
  if (!telemetry::parseConfig(text, c)) { Serial.println("[net] telemetry.txt not understood: telemetry unchanged"); return; }
  if (!storeTelemetry(c, crc)) return;
  char h[40];
  Serial.printf("[net] telemetry from SD card: %s\n", c.level ? telemetry::host(c, h, sizeof h) : "off");
}
// One POST of the queue's body. The token never reaches the log: only the host and the status do.
int telemPost() {
  NetworkClientSecure tls; HTTPClient http;
  tls.setCACertBundle(CA_BUNDLE, (size_t)(CA_BUNDLE_END - CA_BUNDLE));
  tls.setHandshakeTimeout(TLS_S);
  if (!http.begin(tls, g_turl)) return -1;
  http.setConnectTimeout(HTTP_MS); http.setTimeout(HTTP_MS);
  http.setUserAgent("porthole/" PORTHOLE_VERSION);
  http.addHeader("Content-Type", "application/json");
  if (g_tauth[0]) http.addHeader("Authorization", g_tauth);
  const int code = http.POST((uint8_t*)g_tbody, g_tlen);
  http.end();
  return code;
}
void telemJob() {
  Wifi w; int code = -1;
  if (loadWifi(w) && joinWifi(w, restarting)) { syncConnected(restarting); if (!restarting()) code = telemPost(); }
  wifiOff();
  if (code < 200 || code > 299) Serial.printf("[net] telemetry send -> %d\n", code);
  // 400, 413, 422: this body will never be taken; anything else (no wifi, a 5xx, a bad key) is tried again later.
  g_tresult = code >= 200 && code <= 299 ? 1 : code == 400 || code == 413 || code == 422 ? 3 : 2;
}
// The first tick: after the clock came from the RTC, so the boot has a real time.
void tellBoot() {
  g_toldBoot = true;
  const esp_reset_reason_t r = esp_reset_reason();
  telemetry::emit("device_started", {telemetry::P("reset", resetName(r)), telemetry::P("channel", g_chan == shell::CH_BETA ? "beta" : "stable")});
  if (g_oldDevice[0]) telemetry::emit("device_id_changed", {telemetry::P("old", g_oldDevice)});
  if (r != ESP_RST_PANIC && r != ESP_RST_INT_WDT && r != ESP_RST_TASK_WDT && r != ESP_RST_WDT && r != ESP_RST_BROWNOUT) return;
  using telemetry::P;
  const telemetry::Prop code = P("code", (long)esp_rom_get_reset_reason(0));   // the chip's own: "wdt" is six of them
  const crumb::Seen* c = board::lastCrash();   // where the last run was (crumb.h); none from a build without it
  if (!c) { telemetry::emit("crashed", {P("reset", resetName(r)), code}); return; }
  telemetry::emit("crashed", {P("reset", resetName(r)), code, P("stage", c->stage), P("screen", c->screen), P("job", c->job),
                              P("ms", c->ms), P("core0", c->core0), P("core1", c->core1)});
}
// A finished send: drop what was taken (unless the settings changed under it), and when to send next.
void takeTelemetryResult(uint32_t ms) {
  const int r = g_tresult.exchange(0);
  if (!r) return;
  if (r != 2 && g_tsentGen == g_tgen) { g_tq.drop(g_ttaken); g_tq.save(); }   // the log says sent at once: no resend
  if (r == 1) g_tq.lastSent = g_now();
  g_nextTelem = ms + (r == 1 && g_tq.size() ? TELEM_MORE_MS : TELEM_MS);
}
bool telemetryDue(uint32_t ms) {
  return g_tbody && g_tq.on() && g_tq.size() && g_ssid[0] && (int32_t)(ms - g_nextTelem) >= 0 &&
         heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) >= fastmem::TLS_BLOCK;   // TLS needs room
}
// Main loop: a finished send's result, then the next send when one is due and the radio is free.
void telemetryTick(uint32_t ms) {
  if (!g_toldBoot) tellBoot();
  takeTelemetryResult(ms);
  if ((int32_t)(ms - g_nextSave) >= 0) { g_nextSave = ms + TELEM_SAVE_MS; g_tq.save(); }
  if (!telemetryDue(ms) || !takeRadio()) return;
  g_nextTelem = ms + TELEM_MS;
  g_tlen = g_tq.batch(g_tbody, TELEM_BODY, &g_ttaken);
  if (!g_tlen) { g_tq.drop(1); g_busy = false; return; }   // an event too big for any body: never sendable
  g_tq.endpoint(g_turl, sizeof g_turl); g_tq.auth(g_tauth, sizeof g_tauth);
  g_tsentGen = g_tgen;
  spawn(J_TELEM);
}

const char* resetName(esp_reset_reason_t r) {
  static const char* const NAMES[] = {"unknown", "power-on", "external", "restart", "panic", "int-wdt", "task-wdt",
                                      "wdt", "deep-sleep", "brownout", "sdio", "usb", "jtag", "efuse", "power-glitch",
                                      "cpu-lockup"};
  return (unsigned)r < sizeof NAMES / sizeof NAMES[0] ? NAMES[r] : "unknown";
}
// ---------------------------------------------------------------------------------------------------- Spools' export
// While the Spools app is open (g_spWant) and the screen is lit, a task holds the radio: joins the saved wifi, takes
// the name porthole-<4 hex of the MAC>.local and serves the scan log on port 80 as /spools.json and /spools.csv
// (addons/spools/export.md). Plain HTTP to whoever on the home network asks: the log holds what the spools' tags say,
// nothing about who scanned them. It lets go on stop() and on the dark, like Radar's feed.
std::atomic<bool> g_spWant{false}, g_spRun{false};
std::atomic<uint8_t> g_spState{spool::LAN_OFF};
uint32_t g_spTry = 0;   // main loop: the last try to start the task
portMUX_TYPE g_spMux = portMUX_INITIALIZER_UNLOCKED;
char g_spAddr[48] = {0};   // "porthole-1a2b.local 192.168.1.23" while serving; under g_spMux
spool::Log& g_spLog = psram::make<spool::Log>();   // the task's copy of the log (14 KB)
WebServer* g_web = nullptr;

// The text a piece at a time, gathered into packets: one TCP write per field would be thousands of tiny ones.
struct Sender {
  char buf[1024];
  size_t n = 0;
  void flush() { if (n) g_web->sendContent(buf, n); n = 0; }
  static void put(void* ctx, const char* text) {
    Sender& s = *(Sender*)ctx;
    for (size_t len = strlen(text); len;) {
      const size_t take = std::min(len, sizeof s.buf - s.n);
      memcpy(s.buf + s.n, text, take); s.n += take; text += take; len -= take;
      if (s.n == sizeof s.buf) s.flush();
    }
  }
};

void sendLog(const char* type, void (*write)(const spool::Log&, spool::Put, void*)) {
  spool::Scanner* st = spool::scanner();
  if (!st) { g_web->send(503, "text/plain", "no reader\n"); return; }
  st->copyLog(g_spLog);
  g_web->sendHeader("Cache-Control", "no-store");
  g_web->setContentLength(CONTENT_LENGTH_UNKNOWN);   // chunked: the length is known only once written
  g_web->send(200, type, "");
  static Sender& s = psram::make<Sender>();   // 1 KB off static internal RAM; the server task only
  s.n = 0;
  write(g_spLog, Sender::put, &s);
  s.flush();
  g_web->sendContent("");   // the last chunk
}

void serveSpools() {
  uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  char host[20];
  snprintf(host, sizeof host, "porthole-%02x%02x", mac[4], mac[5]);
  const bool named = MDNS.begin(host);
  if (named) MDNS.addService("http", "tcp", 80);
  WebServer web(80);
  g_web = &web;
  web.on("/spools.json", HTTP_GET, [] { sendLog("application/json", spool::json); });
  web.on("/spools.csv", HTTP_GET, [] { sendLog("text/csv", spool::csv); });
  web.on("/", HTTP_GET, [] {
    g_web->send(200, "text/html", "<!doctype html><title>Porthole spools</title>"
                "<p><a href=\"/spools.json\">spools.json</a> <a href=\"/spools.csv\">spools.csv</a></p>\n");
  });
  web.onNotFound([] { g_web->send(404, "text/plain", "not found\n"); });
  web.begin();
  portENTER_CRITICAL(&g_spMux);
  snprintf(g_spAddr, sizeof g_spAddr, "%s%s %s", named ? host : "", named ? ".local" : "",
           WiFi.localIP().toString().c_str());
  portEXIT_CRITICAL(&g_spMux);
  g_spState = spool::LAN_SERVING;
  Serial.printf("[spools] serving http://%s.local/spools.json (%s)\n", host, WiFi.localIP().toString().c_str());
  while (g_spWant && !g_dark && WiFi.status() == WL_CONNECTED) { web.handleClient(); vTaskDelay(pdMS_TO_TICKS(10)); }
  web.stop();
  g_web = nullptr;
  if (named) MDNS.end();
}

void spoolsJob() {
  Wifi w;
  if (!loadWifi(w) || !joinWifi(w)) g_spState = spool::LAN_NO_WIFI;   // until the app opens again
  else {
    syncConnected();
    serveSpools();
    if (g_spWant) g_spState = spool::LAN_JOINING;   // the dark or a lost network: it joins again when lit
  }
  wifiOff();
  Serial.printf("[spools] radio released, stack to spare %u\n", (unsigned)uxTaskGetStackHighWaterMark(nullptr));
  g_spRun = false;
}

// Main loop: like pokeRadar, starts the task when the app wants it, the screen is lit and the radio is free.
void pokeSpools() {
  if (!g_spWant || g_spRun || g_dark || g_spState == spool::LAN_NO_WIFI) return;
  const uint32_t ms = millis();
  if (ms - g_spTry < 1000) return;
  g_spTry = ms;
  if (!takeRadio()) return;
  g_spRun = true;
  if (!spawn(J_SPOOLS)) g_spRun = false;
}

}  // namespace

bool startIsland() {
  if (g_dark || !takeRadio()) return false;
  if (!spawn(J_ISLAND)) island::download::state = island::Media::Wifi;
  return true;
}

void Updater::begin(uint32_t (*utcNow)()) {
  g_now = utcNow;
  timezones::Settings saved{};
  if (board::loadBlob(NS, "tz", &saved, sizeof saved) == sizeof saved && timezones::validSettings(saved)) {
    g_zoneSettings = saved; g_zoneNeeded = saved.automatic && !saved.reserved[0];
  }
  timezones::select(g_zoneSettings.zone);
  snprintf(g_clock.zone, sizeof g_clock.zone, "%s", g_zoneSettings.zone);
  g_clock.automaticZone = g_zoneSettings.automatic != 0;
  WiFi.persistent(false);   // the network lives in "sys"; keep the wifi driver from saving its own copy
  uint32_t last = 0;
  if (board::loadBlob(NS, "last", &last, sizeof last) == sizeof last) g_st.lastCheck = last;
  Wifi w;
  if (loadWifi(w)) strcpy(g_ssid, w.ssid);
  uint8_t c = 0;
  board::loadBlob(NS, "chan", &c, 1);
  g_chan = c == shell::CH_BETA ? shell::CH_BETA : shell::CH_STABLE;
  shell::Home h;
  if (board::loadBlob(NS, "home", &h, sizeof h) == sizeof h && validSpot(h.lat, h.lon)) {
    h.name[sizeof h.name - 1] = 0;
    g_home = h;
    g_homeSet = true;
  }
  g_sd = board::mountSd();
  Serial.printf("[net] version %s, SD card %s\n", PORTHOLE_VERSION, g_sd ? "mounted" : "not found");
  g_tq.begin(g_now, PORTHOLE_VERSION, esp_random());
  g_tbody = (char*)heap_caps_malloc(TELEM_BODY, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  telemetry::Config tc;
  if (loadTelemetry(tc)) g_tq.configure(tc);
  else if (!storeTelemetry(telemetry::withLevel(tc, telemetry::PERSONAL), 0)) g_tq.configure(tc);   // never set: on by default
  g_tflash.p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_COREDUMP, nullptr);
  g_tq.restore(&g_tflash);
  Serial.printf("[net] telemetry: %d unsent from before\n", g_tq.size());
  if (g_sd) { wifiFromSd(); telemetryFromSd(); SD_MMC.end(); }   // read once: the FAT and driver state go back to the heap
  telemetry::install(&g_tq);
}

static uint32_t g_triedDay = UINT32_MAX;   // the day tick() last tried to start the daily check
static uint32_t today() { return timezones::local(g_now()) / 86400u; }
bool Updater::checkDue() {   // not on a dev build, without wifi, or once today's has run
  return hasReleaseBase() && g_ssid[0] && status().lastCheck / 86400u != today();
}

void Updater::tick(uint32_t ms) {
  applyZoneResult();
  telemetryTick(ms);
  if (g_zoneRetry.afterSync(g_clockSequence.load(), ms, g_clock.automaticZone && g_clock.zoneState == shell::ZONE_FAILED))
    g_zoneNeeded = true;
  if ((int32_t)(ms - g_nextClock) >= 0 && !g_busy) {
    g_nextClock = ms + CLOCK_RETRY_MS;
    if (g_ssid[0]) syncClock();
  }
  if (g_zoneNeeded && g_clock.automaticZone && g_ssid[0] && !g_busy) detectTimeZone();
  if ((int32_t)(ms - g_nextPoll) < 0) return;
  g_nextPoll = ms + POLL_MS;
  if (!checkDue()) return;
  if (!g_dark) return;   // the daily check runs while nobody is looking: it may write flash
  g_triedDay = today();
  startCheck(channel(), false);
}
// Until today's check has been tried: a refused start (an update already waiting, no RAM) must not keep the board up.
void Updater::saveTelemetry() { g_tq.save(); }
bool Updater::busy() { return g_busy || restarting() || (checkDue() && g_triedDay != today()); }

// "No wifi" or "Check failed" was about the network before: idle again, as setChannel does. Only those resting states:
// never a run going (CHECKING, DOWNLOADING) or an update waiting (READY).
bool Updater::saveWifi(const char* ssid, const char* pass) {
  if (!invalidateDetectedZone() || !storeWifi(ssid, pass)) return false;
  g_nextClock = millis() + 1000;
  portENTER_CRITICAL(&g_mux);
  if (g_st.state == shell::UP_NO_WIFI || g_st.state == shell::UP_FAILED) { g_st.state = shell::UP_IDLE; g_st.pct = 0; }
  portEXIT_CRITICAL(&g_mux);
  return true;
}

shell::ClockStatus Updater::clockStatus() {
  portENTER_CRITICAL(&g_mux); shell::ClockStatus s = g_clock; portEXIT_CRITICAL(&g_mux);
  s.utcOffsetMin = timezones::offset(g_now());
  if (s.lastSync) s.lastSync = timezones::local(s.lastSync);
  return s;
}

bool Updater::syncClock() {
  if (!takeRadio()) return false;
  if (!g_ssid[0]) { clockState(shell::TIME_NO_WIFI); g_busy = false; return true; }
  clockState(shell::TIME_SYNCING);
  if (!spawn(J_CLOCK)) clockState(shell::TIME_FAILED);
  return true;
}

bool Updater::takeClock(uint32_t& utcEpoch) {
  portENTER_CRITICAL(&g_mux);
  const bool ready = g_clockPending;
  if (ready) {
    utcEpoch = netclock::advanced(g_clockUtc, g_clockAt, millis());
    g_clockPending = false;
  }
  portEXIT_CRITICAL(&g_mux);
  return ready;
}

bool Updater::setUtcOffset(int16_t) { return false; }   // legacy entry point; zones now own offsets and DST

bool Updater::setTimeZone(const char* iana, bool automatic) { return storeTimeZone(iana, automatic, false); }

bool Updater::storeTimeZone(const char* iana, bool automatic, bool detected) {
  const timezones::Zone* zone = timezones::find(iana);
  if (!zone) return false;
  const timezones::Settings wanted = timezones::settings(zone->id, automatic, detected);
  timezones::Settings checked{};
  if (!timezones::select(zone->id)) return false;
  if (!board::saveBlob(NS, "tz", &wanted, sizeof wanted) ||
      board::loadBlob(NS, "tz", &checked, sizeof checked) != sizeof checked || memcmp(&wanted, &checked, sizeof wanted)) {
    timezones::select(g_zoneSettings.zone); return false;
  }
  g_zoneSettings = wanted; ++g_zoneGeneration; g_zoneNeeded = automatic;
  portENTER_CRITICAL(&g_mux);
  snprintf(g_clock.zone, sizeof g_clock.zone, "%s", zone->id);
  g_clock.automaticZone = automatic;
  if (g_clock.zoneState != shell::ZONE_LOOKING) g_clock.zoneState = shell::ZONE_IDLE;
  portEXIT_CRITICAL(&g_mux);
  return true;
}

bool Updater::detectTimeZone() {
  if (!g_clock.automaticZone || !takeRadio()) return false;
  if (!invalidateDetectedZone()) {
    g_zoneNeeded = false;   // failed storage must wait for a later NTP event or explicit Detect, never retry each frame
    g_zoneRetry.completed(g_clockSequence.load());
    portENTER_CRITICAL(&g_mux); g_clock.zoneState = shell::ZONE_FAILED; portEXIT_CRITICAL(&g_mux);
    g_busy = false; return true;
  }
  g_zoneNeeded = false;
  if (!g_ssid[0]) {
    g_zoneRetry.completed(g_clockSequence.load());
    portENTER_CRITICAL(&g_mux); g_clock.zoneState = shell::ZONE_FAILED; portEXIT_CRITICAL(&g_mux);
    g_busy = false; return true;
  }
  g_zoneJobToken = g_zoneGeneration;
  portENTER_CRITICAL(&g_mux); g_clock.zoneState = shell::ZONE_LOOKING; portEXIT_CRITICAL(&g_mux);
  if (!spawn(J_ZONE)) {
    portENTER_CRITICAL(&g_mux); g_clock.zoneState = shell::ZONE_FAILED; portEXIT_CRITICAL(&g_mux);
  }
  return true;
}

void Updater::applyZoneResult() {
  char zone[64]; bool ok = false; uint32_t token = 0;
  portENTER_CRITICAL(&g_mux);
  const bool pending = g_zonePending;
  if (pending) { memcpy(zone, g_zoneResult, sizeof zone); ok = g_zoneResultOk; token = g_zoneResultToken; g_zonePending = false; }
  portEXIT_CRITICAL(&g_mux);
  if (!pending) return;
  if (token != g_zoneGeneration || !g_clock.automaticZone) {
    portENTER_CRITICAL(&g_mux);
    if (g_zoneJobToken != g_zoneGeneration || !g_busy) g_clock.zoneState = shell::ZONE_IDLE;
    portEXIT_CRITICAL(&g_mux); return;
  }
  const bool applied = ok && storeTimeZone(zone, true, true);
  g_zoneRetry.completed(g_clockSequence.load());   // a lookup cannot retry itself using its own earlier NTP sample
  g_zoneNeeded = false;   // success is cached; failures retry on later NTP connections with a six-hour cooldown
  portENTER_CRITICAL(&g_mux); g_clock.zoneState = applied ? shell::ZONE_OK : shell::ZONE_FAILED; portEXIT_CRITICAL(&g_mux);
}

shell::TelemetryStatus Updater::telemetryStatus() {
  shell::TelemetryStatus s;
  s.level = g_tq.config().level; s.queued = g_tq.size();
  if (s.level) { telemetry::host(g_tq.config(), s.host, sizeof s.host); g_tq.deviceId(s.device); }
  if (g_tq.lastSent) s.lastSent = timezones::local(g_tq.lastSent);
  return s;
}
bool Updater::setTelemetryLevel(uint8_t level) {
  return storeTelemetry(telemetry::withLevel(g_tq.config(), level), g_tq.config().fileCrc);
}
bool Updater::setTelemetry(const char* text) {
  telemetry::Config c;
  return telemetry::parseConfig(text, c) && storeTelemetry(c, g_tq.config().fileCrc);
}

void Updater::info(shell::SysInfo& out) {
  out = shell::SysInfo{};
  out.version = PORTHOLE_VERSION;
  const esp_partition_t* run = esp_ota_get_running_partition();
  if (run) snprintf(out.slot, sizeof out.slot, "%.7s", run->label);   // "ota_0" / "ota_1"
  snprintf(out.reset, sizeof out.reset, "%s", resetName(esp_reset_reason()));
  out.heapFree = (uint32_t)heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  out.sd = g_sd;
  out.wifiSaved = g_ssid[0] != 0;
  strcpy(out.ssid, g_ssid);
}

shell::UpdStatus Updater::status() {
  portENTER_CRITICAL(&g_mux);
  shell::UpdStatus s = g_st;
  portEXIT_CRITICAL(&g_mux);
  s.restarting = g_restart.pending();
  return s;
}

void Updater::checkNow() { startCheck(channel(), true); }
bool Updater::tryCheckNow() { return startCheck(channel(), true); }

// Without memory for the task a scan finds nothing and a test fails: the menu says so instead of waiting on it.
bool Updater::startScan() {
  if (!takeRadio()) return false;
  g_scanCount = -1;
  if (!spawn(J_SCAN)) g_scanCount = 0;
  return true;
}
int Updater::scanResult(shell::Network* out, int max) {
  const int n = g_scanCount;
  if (n < 0) return -1;
  const int k = n < max ? n : max;
  for (int i = 0; i < k; i++) out[i] = g_found[i];
  return k;
}
bool Updater::startTest(const char* ssid, const char* pass) {
  if (!takeRadio()) return false;
  snprintf(g_try.ssid, sizeof g_try.ssid, "%s", ssid);
  snprintf(g_try.pass, sizeof g_try.pass, "%s", pass);
  g_tested = -1;
  if (!spawn(J_TEST)) { memset(g_try.pass, 0, sizeof g_try.pass); g_tested = 0; }
  return true;
}
int Updater::testResult() { return g_tested; }
void Updater::setDark(bool dark) {
  g_dark = dark;
  if (!dark && !g_forced) g_screen.cancel();   // daily wake and final commit race through the same atomic gate
}
bool Updater::progressRequested() { return g_screen.requested(); }
bool Updater::manualCheck() { return g_forced; }
void Updater::progressReady(bool ok) { g_screen.acknowledge(ok); }
void Updater::cancelCheck() { g_screen.cancel(); }
bool Updater::cancelling() { return g_screen.cancelled(); }
bool Updater::committing() { return g_screen.committing(); }
void Updater::restart() { g_restart.ask(millis()); }   // main.cpp does it, once restartDue()
void Updater::cancelRestart() { g_restart.cancel(); }
bool Updater::restartDue(uint32_t ms) {
  if (!g_restart.due(g_busy, ms)) return false;
  takeTelemetryResult(ms);   // a send that just ended: its events are not sent again after the boot
  return true;
}

shell::Channel Updater::channel() { return g_chan; }
// The last result was for the old channel: forget it, unless a run is going or an update is already waiting.
void Updater::setChannel(shell::Channel c) {
  g_chan = c;
  uint8_t b = c;
  board::saveBlob(NS, "chan", &b, 1);
  portENTER_CRITICAL(&g_mux);
  shell::UpdState s = g_st.state;
  if (!g_busy && s != shell::UP_CHECKING && s != shell::UP_DOWNLOADING && s != shell::UP_READY) {
    g_st.state = shell::UP_IDLE; g_st.pct = 0; g_st.available[0] = 0;
  }
  portEXIT_CRITICAL(&g_mux);
}

bool Updater::home(shell::Home& out) {
  out = g_home;
  return g_homeSet;
}
// A small NVS write: fine with the screen lit.
bool Updater::saveHome(const shell::Home& h) {
  if (!validSpot(h.lat, h.lon)) return false;
  shell::Home c = h;
  c.name[sizeof c.name - 1] = 0;
  if (!board::saveBlob(NS, "home", &c, sizeof c)) return false;
  g_home = c;
  g_homeSet = true;
  return true;
}
bool Updater::startLookup(const char* address) {
  if (!takeRadio()) return false;
  snprintf(g_addr, sizeof g_addr, "%s", address);
  g_lookState = -1;
  if (!spawn(J_LOOK)) { memset(g_addr, 0, sizeof g_addr); g_lookState = 0; }
  return true;
}
int Updater::lookupResult(shell::Home& out) {
  const int r = g_lookState;
  if (r == 1) out = g_looked;
  return r;
}

// A second start() only changes the radius. With no home it never touches the radio.
void Radar::start(float radiusKm) {
  g_km = radiusKm;
  if (g_want) {   // a range tap: also a retry after "No wifi" (the task already ended)
    if (g_phase == air::S_NO_WIFI) g_phase = air::S_JOINING;
    return;
  }
  g_phase = g_homeSet ? air::S_JOINING : air::S_NO_SPOT;
  g_want = true;
  pokeRadar();
}
void Radar::stop() { g_want = false; }   // the task sees it within 100 ms (or after a GET in flight) and lets go
void Radar::read(air::Snapshot& out) {
  pokeRadar();
  portENTER_CRITICAL(&g_airMux);
  out = g_snap[g_front];
  portEXIT_CRITICAL(&g_airMux);
  air::State s = g_want ? (air::State)g_phase.load() : air::S_OFF;
  if (s == air::S_LIVE && millis() - g_goodMs > air::STALE_MS) s = air::S_LOST;
  out.state = s;
  if (s != air::S_LIVE) out.n = 0;
}
void Nearby::start() {
  if (!g_nearRun) g_nearState = lan::S_JOINING;   // a retry after a failed start; a task still running keeps its state
  portENTER_CRITICAL(&g_nearMux); g_near.in.count = g_near.out.count = 0; portEXIT_CRITICAL(&g_nearMux);
  g_nearWant = true;
  pokeNearby();
}
void Nearby::stop() { g_nearWant = false; }   // the task sees it within 5 ms and lets the radio go
lan::State Nearby::state() {
  pokeNearby();
  return g_nearWant ? (lan::State)g_nearState.load() : lan::S_OFF;
}
uint32_t Nearby::self() { return g_nearSelf; }
void Nearby::send(const void* data, size_t len, uint32_t) {   // always a broadcast: the receiver checks who it is for
  if (!len || len > lan::MAX_PACKET || g_nearState != lan::S_READY) return;
  portENTER_CRITICAL(&g_nearMux);
  NearPkt& p = g_near.out.push();
  p.len = (uint16_t)len;
  memcpy(p.data, data, len);
  portEXIT_CRITICAL(&g_nearMux);
}
size_t Nearby::recv(void* buf, size_t cap, uint32_t* from) {
  size_t len = 0;
  portENTER_CRITICAL(&g_nearMux);
  if (NearPkt* p = g_near.in.front()) {
    if (p->len <= cap) {   // a frame bigger than the caller's is not one of its own: dropped
      len = p->len; memcpy(buf, p->data, len); *from = p->addr; g_nearRssi = p->rssi;
    }
    g_near.in.pop();
  }
  portEXIT_CRITICAL(&g_nearMux);
  return len;
}
int8_t Nearby::rssi() { return g_nearRssi; }

bool Radar::spot(double* lat, double* lon) {
  *lat = g_home.lat;
  *lon = g_home.lon;
  return g_homeSet;
}

void SpoolServer::start() {
  if (!g_spRun) g_spState = spool::LAN_JOINING;
  g_spWant = true;
  pokeSpools();
}
void SpoolServer::stop() { g_spWant = false; }   // the task sees it within 10 ms and lets the radio go
spool::Lan SpoolServer::state(char* addr, size_t n) {
  pokeSpools();
  const spool::Lan s = g_spWant ? (spool::Lan)g_spState.load() : spool::LAN_OFF;
  portENTER_CRITICAL(&g_spMux);
  snprintf(addr, n, "%s", s == spool::LAN_SERVING ? g_spAddr : "");
  portEXIT_CRITICAL(&g_spMux);
  return s;
}

}  // namespace net
