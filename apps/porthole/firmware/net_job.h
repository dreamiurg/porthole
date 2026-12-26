// What the radio jobs share: one at a time, each a task on core 0 that joins wifi, does its work and lets the radio go.
// net.cpp owns all of it, and the jobs that have no file of their own yet.
//
// A job in its own file: its J_ entry below, its entry point at the end of this header and a line in net.cpp's task().
// Its main-loop side calls takeRadio(), then spawn(), or startFeed() for both; the job itself ends with wifiOff().
#pragma once
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <stdint.h>
#include <atomic>
#include "body.h"
#include "esp_heap_caps.h"

namespace net {
struct Wifi { char ssid[33]; char pass[65]; };

// Append only: crumb::jobName follows this order, and crash reports carry the names.
enum Job : uintptr_t { J_CHECK, J_SCAN, J_TEST, J_LOOK, J_RADAR, J_CLOCK, J_ZONE, J_NEARBY, J_TELEM, J_SPOOLS, J_ISLAND };

// Main loop. True: the radio is the caller's, whose job may start. False while a job runs or a restart waits for one.
bool takeRadio();
// Main loop, with the radio taken. False: no memory for the task, and the radio is free again.
bool spawn(Job job);
// Main loop, as often as it likes: starts the task of a feed an open app keeps going, once the screen is lit and the
// radio is free: it may be busy at first, or the dark may have sent the task away. At most a try a second (`tried`).
// The job clears `running` last. Read `running` before the feed's state: what the job left there is then final.
void startFeed(Job job, const std::atomic<bool>& wanted, std::atomic<bool>& running, uint32_t& tried);

using Stop = bool (*)();   // true: the job should end
bool dark();               // idle dimming wants the screen off: a job that holds the radio lets it go
bool restarting();         // a restart waits for the job to end: a Stop
bool loadWifi(Wifi& w);    // the saved network; false: none
bool joinWifi(const Wifi& w, Stop stopped = nullptr);
void wifiOff();
void syncConnected(Stop stopped = nullptr);   // the clock, over the wifi just joined
void syncIfDue();                             // the same for a job that stays, when the next sync is due
bool heapOk();                                // enough internal RAM for a TLS handshake
bool homeSpot(double* lat, double* lon);      // main loop only: the saved home, exact; false: none

// ArduinoJson's pools in PSRAM: the internal heap is kept for the TLS session.
struct Psram : ArduinoJson::Allocator {
  void* allocate(size_t n) override { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }
  void deallocate(void* p) override { heap_caps_free(p); }
  void* reallocate(void* p, size_t n) override { return heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }
};
extern Psram g_psram;

const uint16_t HTTP_MS = 15000;   // TCP connect, and the longest wait for the next bytes
const uint32_t BODY_MS = 8000;    // for a small answer; leaves Radar room to ask again before air::STALE_MS

// One HTTPS client set up the same way for every request: the CA bundle, timeouts, redirects and a User-Agent that
// names the firmware version. Redirects are followed here, not by HTTPClient: GitHub sends a release asset from github.com to
// another host, and on that reconnect Arduino-ESP32 3.2.1's NetworkClientSecure has lost its CA bundle
// (stop_ssl_socket() zeroes the context, bundle callback included), so the handshake fails with "No CA Chain is set".
// setCACertBundle() before every hop attaches it again.
struct Https {
  NetworkClientSecure tls;
  HTTPClient http;
  bool http10 = false;   // an HTTP/1.0 request: never a chunked body, so body() is the answer as it comes
  int get(const char* url, Stop stopped = nullptr);
  // The answer after a get() of 200. Never parse http.getStream() itself or call its readBytes(): they end early (body.h).
  Body<NetworkClient> body(Stop stopped) {
    return {http.getStream(), [] { return (uint32_t)millis(); }, [] { vTaskDelay(1); }, stopped, BODY_MS};
  }
  ~Https() { http.end(); }
};

// The jobs' entry points, called by net.cpp's task().
void radarJob();    // radar.cpp
void spoolsJob();   // spools_export.cpp
void lookupJob();   // lookups.cpp, with zoneJob()
void zoneJob();

// The time zone lookup, for net.cpp's main loop, which keeps the zone and decides if a guess still counts.
struct ZoneGuess { char zone[64] = {}; bool ok = false; uint32_t token = 0; };
bool startZone(uint32_t token);   // with the radio taken, like spawn(); the token comes back with the guess
bool takeZone(ZoneGuess& out);    // true once for each lookup that ended
}  // namespace net
