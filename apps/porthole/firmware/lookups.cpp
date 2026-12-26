// The menu's two lookups, each a short radio job: Home from a street address, and the time zone from the public IP.
// What they ask and how they read the answers: lookup_answers.h, host-tested. The radio and its one-job rule: net_job.h.
#include "net.h"
#include <Arduino.h>
#include <atomic>
#include <string.h>
#include "lookup_answers.h"
#include "net_job.h"

namespace net {
namespace {
// Home from a street address: one GET to OpenStreetMap's Nominatim (its policy: at most a request a second, a
// User-Agent naming the app; a grown-up's single tap is far under). The address is held only until the lookup ends
// and is never logged; what comes back is the place's coordinates and name.
char g_addr[128];          // the address, the lookup task's while it runs; wiped after
shell::Home g_looked;      // what it found; the main loop's once g_lookState is 1
std::atomic<int> g_lookState{0};

portMUX_TYPE g_zoneMux = portMUX_INITIALIZER_UNLOCKED;
ZoneGuess g_guess;            // under g_zoneMux, with g_guessed
bool g_guessed = false;       // a guess the main loop has not taken
uint32_t g_zoneToken = 0;     // startZone()'s; set before the task starts

bool geocode(const char* address, shell::Home& out) {
  String url;
  placeUrl(address, url);
  Https c;
  c.http10 = true;
  if (c.get(url.c_str(), restarting) != 200) return false;
  auto in = c.body(restarting);
  return readPlace(in, &g_psram, out);
}

// The only request is for the public-IP timezone, with no location/SSID/profile fields in its URL or body.
// ipapi.co/timezone/ returns one plain IANA identifier. No live development probe is required or performed.
bool fetchZone(char (&out)[64]) {
  Https c; c.http10 = true;
  if (c.get("https://ipapi.co/timezone/", restarting) != 200) return false;
  auto in = c.body(restarting);
  return readZone(in, c.http.getSize(), out);
}
}  // namespace

void lookupJob() {
  Wifi w;
  const bool joined = loadWifi(w) && joinWifi(w, restarting);
  if (joined) syncConnected(restarting);
  const bool ok = joined && geocode(g_addr, g_looked);
  wifiOff();
  memset(g_addr, 0, sizeof g_addr);
  Serial.printf("[net] home lookup: %s\n", ok ? "found" : "nothing");
  g_lookState = ok ? 1 : 0;   // last: it hands g_looked to the main loop
}

void zoneJob() {
  Wifi w;
  ZoneGuess guess;
  const bool joined = loadWifi(w) && joinWifi(w, restarting);
  if (joined) syncConnected(restarting);   // establish UTC before the first HTTPS certificate validation after boot
  guess.ok = joined && fetchZone(guess.zone);
  wifiOff();
  guess.token = g_zoneToken;
  portENTER_CRITICAL(&g_zoneMux); g_guess = guess; g_guessed = true; portEXIT_CRITICAL(&g_zoneMux);
}
bool startZone(uint32_t token) {
  g_zoneToken = token;
  return spawn(J_ZONE);
}
bool takeZone(ZoneGuess& out) {
  portENTER_CRITICAL(&g_zoneMux);
  const bool fresh = g_guessed;
  if (fresh) { out = g_guess; g_guessed = false; }
  portEXIT_CRITICAL(&g_zoneMux);
  return fresh;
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
}  // namespace net
