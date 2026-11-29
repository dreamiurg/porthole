#include "battest.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include "gfx.h"
#include "palette.h"

using namespace gfx;

namespace battest {

static bool g_on = false;
static uint32_t g_start = 0, g_lastPoint = 0;
static constexpr int N = 240;   // a point a minute: four hours
static uint16_t g_mv[N];
static uint8_t g_pct[N];
static int g_n = 0;

// Loads core 0 (the radio's core, at the lowest priority, so wifi still runs); yields a tick now and then so the idle
// task, and its watchdog, are fed.
static void spin(void*) {
  volatile uint32_t x = 1;
  for (;;) {
    for (int i = 0; i < 400000; i++) x = x * 1664525u + 1013904223u;
    vTaskDelay(1);
  }
}

void start(uint32_t ms) {
  if (g_on) return;
  g_on = true; g_start = g_lastPoint = ms; g_n = 0;
  xTaskCreatePinnedToCore(spin, "battest", 2048, nullptr, 1, nullptr, 0);
  Serial.println("[battest] started: lit, no sleep, core 0 busy; reset to end");
}
bool on() { return g_on; }

static void record(const battery::Reading& r, uint32_t ms) {
  if (g_n && ms - g_lastPoint < 60000) return;
  g_lastPoint = ms;
  if (g_n == N) { memmove(g_mv, g_mv + 1, sizeof g_mv - sizeof g_mv[0]); memmove(g_pct, g_pct + 1, N - 1); g_n--; }
  g_mv[g_n] = r.mv; g_pct[g_n] = r.pct; g_n++;
}

static void graph(int x, int y, int w, int h) {
  frame(x - 1, y - 1, w + 2, h + 2, C_DKGRAY);
  if (g_n < 2) return;
  uint16_t lo = g_mv[0], hi = g_mv[0];
  for (int i = 0; i < g_n; i++) { lo = g_mv[i] < lo ? g_mv[i] : lo; hi = g_mv[i] > hi ? g_mv[i] : hi; }
  lo = lo > 20 ? lo - 20 : 0; hi += 20;
  for (int i = 1; i < g_n; i++) {
    const int x0 = x + (i - 1) * (w - 1) / (N - 1), x1 = x + i * (w - 1) / (N - 1);
    line(x0, y + h - 1 - (g_mv[i - 1] - lo) * (h - 1) / (hi - lo), x1, y + h - 1 - (g_mv[i] - lo) * (h - 1) / (hi - lo), C_YELLOW);
  }
}

void draw(const battery::Reading& r, uint32_t ms) {
  record(r, ms);
  clear(C_NAVY);
  char s[32];
  textCentered(80, 20, "Battery test", C_LTGRAY);
  snprintf(s, sizeof s, "%u.%03u V", r.mv / 1000, r.mv % 1000);
  textCentered(80, 34, s, C_WHITE, 2);
  snprintf(s, sizeof s, "%u%%%s", r.pct, r.charging ? " charging" : "");
  textCentered(80, 56, s, r.charging ? C_GREEN : C_WHITE);
  const uint32_t min = (ms - g_start) / 60000;
  const int drop = g_n ? (int)r.mv - (int)g_mv[0] : 0;
  snprintf(s, sizeof s, "%lu:%02lu  %+d mV", (unsigned long)(min / 60), (unsigned long)(min % 60), drop);
  textCentered(80, 68, s, C_LTGRAY);
  graph(22, 82, 116, 44);
  textCentered(80, 134, "reset to end", C_DKGRAY);
}

void print() {
  Serial.println("min,mv,pct");
  for (int i = 0; i < g_n; i++) Serial.printf("%d,%u,%u\n", i, g_mv[i], g_pct[i]);
}

}  // namespace battest
