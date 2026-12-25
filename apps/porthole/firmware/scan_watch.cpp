#include "scan_watch.h"
#include "board.h"
#include "update_scanout.h"
#include <Arduino.h>
#include "esp_cpu.h"
#include "esp_private/gdma.h"
#include "hal/gdma_ll.h"

extern "C" esp_err_t __real_gdma_register_tx_event_callbacks(gdma_channel_handle_t channel, gdma_tx_event_callbacks_t* cbs, void* ctx);

namespace scan_watch {
struct Counts {
  uint32_t refreshes, shorts, late;   // shorts: refreshes with a refill missing; late: refills that ended too late
  uint32_t gapMax, fillMax;           // cycles between two refills inside a refresh, and in one
  uint64_t fillSum; uint32_t fills;
  uint8_t shortStage, lateStage;      // the loop's phase (crumb.h) at the last of each
};
static Counts g_now = {};
static uint32_t g_refills = 0, g_lastAt = 0;
static bool g_inside = false;   // a refill of this refresh came before: the wait over the blank rows is no gap
static int g_channel = 0;
static gdma_event_callback_t g_refill = nullptr;
constexpr uint32_t PER_REFRESH = board::LCD_H / board::BOUNCE_ROWS;

static IRAM_ATTR bool refill(gdma_channel_handle_t channel, gdma_event_data_t* event, void* ctx) {
  const uint32_t t0 = esp_cpu_get_cycle_count();
  if (g_inside && t0 - g_lastAt > g_now.gapMax) g_now.gapMax = t0 - g_lastAt;
  g_inside = true; g_lastAt = t0;
  const bool yield = g_refill(channel, event, ctx);
  const uint32_t took = esp_cpu_get_cycle_count() - t0;
  g_refills++; g_now.fills++; g_now.fillSum += took;
  if (took > g_now.fillMax) g_now.fillMax = took;
  // The driver cleared this flag before calling: set again, the other buffer has run out and the scan is in this one.
  if (gdma_ll_tx_get_interrupt_status(&GDMA, g_channel, true) & GDMA_LL_EVENT_TX_EOF) { g_now.late++; g_now.lateStage = board::stageNow(); }
  return yield;
}
void IRAM_ATTR vsync() {
  g_now.refreshes++;
  if (g_refills < PER_REFRESH) { g_now.shorts++; g_now.shortStage = board::stageNow(); }
  g_refills = 0; g_inside = false;
}
void print() {
  static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  portENTER_CRITICAL(&mux);   // the interrupts run on this core
  const Counts c = g_now;
  g_now = {};
  portEXIT_CRITICAL(&mux);
  const float us = getCpuFrequencyMhz();
  Serial.printf("[scan] refreshes=%lu short=%lu (%s) late=%lu (%s) gap_max=%.0fus fill=%.0fus fill_max=%.0fus\n",
                (unsigned long)c.refreshes, (unsigned long)c.shorts, crumb::stageName(c.shortStage), (unsigned long)c.late,
                crumb::stageName(c.lateStage), c.gapMax / us, c.fills ? c.fillSum / us / c.fills : 0.0, c.fillMax / us);
}
}  // namespace scan_watch

extern "C" esp_err_t __wrap_gdma_register_tx_event_callbacks(gdma_channel_handle_t channel, gdma_tx_event_callbacks_t* cbs, void* ctx) {
  if (channel != update_scanout::lcdDma() || !cbs->on_trans_eof) return __real_gdma_register_tx_event_callbacks(channel, cbs, ctx);
  scan_watch::g_refill = cbs->on_trans_eof;
  ESP_ERROR_CHECK(gdma_get_channel_id(channel, &scan_watch::g_channel));
  gdma_tx_event_callbacks_t watched = *cbs;
  watched.on_trans_eof = scan_watch::refill;
  return __real_gdma_register_tx_event_callbacks(channel, &watched, ctx);
}
