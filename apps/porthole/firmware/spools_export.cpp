// Spools' export.
// While the Spools app is open (g_spWant) and the screen is lit, a task holds the radio: joins the saved wifi, takes
// the name porthole-<4 hex of the MAC>.local and serves the scan log on port 80 as /spools.json and /spools.csv
// (addons/spools/export.md). Plain HTTP to whoever on the home network asks: the log holds what the spools' tags say,
// nothing about who scanned them. It lets go on stop() and on the dark, like Radar's feed.
#include "net.h"
#include <Arduino.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_mac.h>
#include <atomic>
#include "net_job.h"
#include "packets.h"
#include "psram.h"
#include "spool_scanner.h"

namespace net {
namespace {
std::atomic<bool> g_spWant{false}, g_spRun{false};
std::atomic<uint8_t> g_spState{spool::LAN_OFF};
uint32_t g_spTry = 0;   // main loop: the last try to start the task
portMUX_TYPE g_spMux = portMUX_INITIALIZER_UNLOCKED;
char g_spAddr[48] = {0};   // "porthole-1a2b.local 192.168.1.23" while serving; under g_spMux
spool::Log& g_spLog = psram::make<spool::Log>();   // the task's copy of the log (14 KB)
WebServer* g_web = nullptr;

void sendLog(const char* type, void (*write)(const spool::Log&, spool::Put, void*)) {
  spool::Scanner* st = spool::scanner();
  if (!st) { g_web->send(503, "text/plain", "no reader\n"); return; }
  st->copyLog(g_spLog);
  g_web->sendHeader("Cache-Control", "no-store");
  g_web->setContentLength(CONTENT_LENGTH_UNKNOWN);   // chunked: the length is known only once written
  g_web->send(200, type, "");
  static Packets& p = psram::make<Packets>();   // 1 KB off static internal RAM; the server task only
  p.send = [](const char* data, size_t len) { g_web->sendContent(data, len); };
  p.n = 0;
  write(g_spLog, Packets::put, &p);
  p.flush();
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
  while (g_spWant && !dark() && WiFi.status() == WL_CONNECTED) { web.handleClient(); vTaskDelay(pdMS_TO_TICKS(10)); }
  web.stop();
  g_web = nullptr;
  if (named) MDNS.end();
}

void pokeSpools() {
  if (g_spRun || g_spState == spool::LAN_NO_WIFI) return;
  startFeed(J_SPOOLS, g_spWant, g_spRun, g_spTry);
}
}  // namespace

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
