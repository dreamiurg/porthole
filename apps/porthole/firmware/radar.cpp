// Radar's plane feed. While Radar is open (g_want) and the screen is lit, a radar task holds the radio: joins the saved
// wifi once, then every RADAR_MS asks adsb.fi for the planes around home, rounded to 2 decimals (~1 km: the only thing
// about the household that leaves the device), and adsbdb.com for one new callsign's route. Joining with the screen lit can
// write flash (the wifi driver's PHY calibration, when it has none yet), like the menu's scan and test join do.
// What it asks and how it reads the answers: radar_planes.h, host-tested. The radio and its one-job rule: net_job.h.
#include "net.h"
#include <Arduino.h>
#include <atomic>
#include <string.h>
#include "net_job.h"
#include "psram.h"
#include "radar_planes.h"

namespace net {
namespace {
const char* const ROUTES = "https://api.adsbdb.com/v0/callsign/";
const uint32_t RADAR_MS = 5000;      // a poll every 5 s (adsb.fi allows one a second)

std::atomic<bool> g_want{false};     // started and not stopped (main loop writes)
std::atomic<bool> g_airRun{false};   // a radar task exists
std::atomic<uint8_t> g_phase{air::S_JOINING};   // S_JOINING, S_LIVE, or the dead ends S_NO_WIFI / S_NO_SPOT
std::atomic<float> g_km{0};          // the radius start() asked for
std::atomic<uint32_t> g_goodMs{0};   // millis() of the last good fetch
planes::Spot g_airHome{};             // home, exact: set on the main loop before the task starts, then the task's
uint32_t g_airTry = 0;               // main loop: the last try to start the task
// The planes: the task fills g_snap[g_front ^ 1], then flips g_front under g_airMux; read() copies g_snap[g_front]
// under it. Only the task writes g_front.
portMUX_TYPE g_airMux = portMUX_INITIALIZER_UNLOCKED;
air::Snapshot g_snap[2];
int g_front = 0;

// The radar task's. Both tables live in PSRAM (psram.h): 3.6 KB only this task reads, off the static internal RAM an
// update needs.
planes::Nearest& g_seen = psram::make<planes::Nearest>();
planes::Routes& g_routes = psram::make<planes::Routes>();

bool leaving() { return !g_want || dark(); }

// One callsign's route from adsbdb: "SEA-SFO", cached; a 404 or any other failure is cached as none.
void lookupRoute(const planes::Seen& s) {
  const char* call = s.p.call;
  char route[8] = "";
  if (planes::plainCall(call)) {
    Https c;
    c.http10 = true;
    // ponytail: any failure counts as no route until the cache rolls over (a 404 for good): a struggling adsbdb is not
    // asked again every poll, at the cost of a route that stays missing for a while.
    if (c.get((String(ROUTES) + call).c_str()) == 200) {
      auto in = c.body(leaving);
      planes::readRoute(in, &g_psram, s, route);
    }
  }
  if (!route[0] && leaving()) return;   // perhaps cut short: asked again next time
  g_routes.remember(call, route);
}

bool fetchPlanes() {
  char url[112];
  planes::planesUrl(url, g_airHome, g_km.load());
  Https c;
  c.http10 = true;
  if (c.get(url) != 200) return false;
  DeserializationError e;
  auto in = c.body(leaving);
  if (planes::readPlanes(in, &g_psram, g_airHome, g_seen, e)) return true;
  if (leaving()) return false;   // cut short on purpose
  Serial.printf("[radar] bad answer: %s after %u bytes in %lu ms, connection %s\n", e.c_str(), (unsigned)in.got,
                (unsigned long)in.took(), in.client.connected() ? "open" : "closed");
  return false;
}

void publish() {   // g_seen, with the routes known so far, becomes what read() hands out
  static uint32_t gen = 0;
  air::Snapshot& s = g_snap[g_front ^ 1];
  s.n = g_seen.n;
  for (int i = 0; i < g_seen.n; i++) {
    s.planes[i] = g_seen.at[i].p;
    const planes::Route* r = s.planes[i].call[0] ? g_routes.find(s.planes[i].call) : nullptr;
    memcpy(s.planes[i].route, r ? r->route : "", r ? sizeof r->route : 1);
  }
  s.gen = ++gen;
  portENTER_CRITICAL(&g_airMux); g_front ^= 1; portEXIT_CRITICAL(&g_airMux);
  g_goodMs = millis();
  g_phase = air::S_LIVE;
}

void poll() {
  syncIfDue();   // the long-running feed already holds the radio
  if (!heapOk() || !fetchPlanes()) return;
  publish();
  if (!g_want || dark() || !heapOk()) return;   // let the radio go without waiting on a route lookup
  for (int i = 0; i < g_seen.n; i++)   // at most one route lookup a poll, the nearest plane without one; shown next poll
    if (g_seen.at[i].p.call[0] && !g_routes.find(g_seen.at[i].p.call)) { lookupRoute(g_seen.at[i]); break; }
}

void pokeRadar() {
  if (g_airRun || g_phase == air::S_NO_WIFI || g_phase == air::S_NO_SPOT) return;
  homeSpot(&g_airHome.lat, &g_airHome.lon);   // no task reads it now
  startFeed(J_RADAR, g_want, g_airRun, g_airTry);
}
}  // namespace

void radarJob() {
  Wifi w;
  if (!loadWifi(w) || !joinWifi(w)) g_phase = air::S_NO_WIFI;   // a dead end until Radar starts the feed again
  else {
    syncConnected();
    // ponytail: stop() can't cut a GET short; the radio comes back after the one in flight (up to its timeouts), and a
    // menu scan started in that window is refused (the menu waits and retries).
    for (uint32_t next = millis(); g_want && !dark(); vTaskDelay(pdMS_TO_TICKS(100))) {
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

// A second start() only changes the radius. With no home it never touches the radio.
void Radar::start(float radiusKm) {
  g_km = radiusKm;
  if (g_want) {   // a range tap: also a retry after "No wifi" (the task already ended)
    if (g_phase == air::S_NO_WIFI) g_phase = air::S_JOINING;
    return;
  }
  double lat, lon;
  g_phase = spot(&lat, &lon) ? air::S_JOINING : air::S_NO_SPOT;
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
bool Radar::spot(double* lat, double* lon) { return homeSpot(lat, lon); }
}  // namespace net
