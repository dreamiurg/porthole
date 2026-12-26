#include "panel_feed.h"
#include "board.h"
#include "update_scanout.h"
#include <Arduino.h>
#include "esp_cpu.h"
#include "esp_private/cache_utils.h"
#include "esp_private/gdma.h"
#include "hal/dma_types.h"
#include "esp_intr_alloc.h"
#include "hal/gdma_ll.h"
#include "soc/gdma_periph.h"

extern "C" esp_err_t __real_gdma_register_tx_event_callbacks(gdma_channel_handle_t channel, gdma_tx_event_callbacks_t* cbs, void* ctx);

namespace panel_feed {
constexpr uint32_t BYTES = board::BOUNCE_ROWS * board::LCD_W * 2, PARTS = 3, PART = BYTES / PARTS;
constexpr uint32_t REFILLS = board::LCD_H / board::BOUNCE_ROWS;   // in a refresh
static_assert(PART % 64 == 0 && PART < DMA_DESCRIPTOR_BUFFER_MAX_SIZE);   // 64: a PSRAM burst
static dma_descriptor_t g_out[PARTS], g_in[PARTS];   // internal RAM, as the engine needs
static int g_pair = 0;            // the engine's channel pair for these copies
static bool g_copying = false;
static bool g_hung = false;       // the engine never finished a refill: the CPU copies from then on, as a stuck interrupt restarts the board
static bool g_scanning = false;   // called for a buffer the scan has just left; else the driver starts the scan at once and needs it full

// late: a refill still running when the next was due (old rows on the glass). shorts: refreshes with a refill missing
// (every row below it moved until the next refresh). gapMax: the longest wait between two refills inside a refresh.
struct Counts { uint32_t refreshes, shorts, late, gapMax; uint8_t shortStage, lateStage; };   // the loop's phase at the last one
static Counts g_now = {};
static uint32_t g_refills = 0, g_lastAt = 0;
static gdma_event_callback_t g_refilled = nullptr;
static gdma_channel_handle_t g_scan = nullptr;   // the panel's own DMA channel, its number and the driver's context
static int g_scanPair = 0;
static void* g_scanCtx = nullptr;
static intr_handle_t g_onScan = nullptr;   // null once it waits for flash (yieldToFlash)

void init() {
  gdma_channel_handle_t out, in;
  gdma_channel_alloc_config_t c = {};
  c.direction = GDMA_CHANNEL_DIRECTION_TX; c.flags.reserve_sibling = 1;
  ESP_ERROR_CHECK(gdma_new_ahb_channel(&c, &out));
  c = {}; c.direction = GDMA_CHANNEL_DIRECTION_RX; c.sibling_chan = out;
  ESP_ERROR_CHECK(gdma_new_ahb_channel(&c, &in));
  // Memory to memory never moves a byte unless it borrows a real peripheral's number. Nothing here uses UHCI0.
  gdma_trigger_t memory = GDMA_MAKE_TRIGGER(GDMA_TRIG_PERIPH_M2M, 0);
  memory.instance_id = SOC_GDMA_TRIG_PERIPH_UHCI0;
  ESP_ERROR_CHECK(gdma_connect(in, memory));
  ESP_ERROR_CHECK(gdma_connect(out, memory));
  const gdma_transfer_config_t burst = {.max_data_burst_size = 64, .access_ext_mem = true};
  ESP_ERROR_CHECK(gdma_config_transfer(out, &burst));
  ESP_ERROR_CHECK(gdma_config_transfer(in, &burst));
  ESP_ERROR_CHECK(gdma_get_channel_id(out, &g_pair));
}

static IRAM_ATTR bool copyDone() { return !g_copying || (gdma_ll_rx_get_interrupt_status(&GDMA, g_pair, true) & GDMA_LL_EVENT_RX_SUC_EOF); }
bool IRAM_ATTR finish() {
  const uint32_t t0 = esp_cpu_get_cycle_count(), limit = 2000 * esp_rom_get_cpu_ticks_per_us();
  while (!copyDone())
    if (esp_cpu_get_cycle_count() - t0 > limit) {
      gdma_ll_rx_reset_channel(&GDMA, g_pair); gdma_ll_tx_reset_channel(&GDMA, g_pair);
      g_copying = false; g_hung = true;
      return false;
    }
  g_copying = false;
  return true;
}
static IRAM_ATTR void link(dma_descriptor_t* d, uint8_t* at) {
  for (uint32_t i = 0; i < PARTS; i++) {
    const bool last = i == PARTS - 1;
    d[i].dw0 = {.size = PART, .length = PART, .reversed24_27 = 0, .err_eof = 0, .reserved29 = 0, .suc_eof = last,
                .owner = DMA_DESCRIPTOR_BUFFER_OWNER_DMA};
    d[i].buffer = at + i * PART;
    d[i].next = last ? nullptr : &d[i + 1];
  }
}
void IRAM_ATTR refill(void* to, const void* from) {
  if (g_scanning && !copyDone()) { g_now.late++; g_now.lateStage = board::stageNow(); }
  finish();
  if (!g_scanning) g_refills = 0;   // a new scan: after a sleep, an update or a missed refill
  if (!g_scanning || g_hung) {
    if (spi_flash_cache_enabled()) memcpy(to, from, BYTES);   // else the CPU can't read PSRAM (hung, and not yet noticed below)
    return;
  }
  link(g_out, (uint8_t*)from); link(g_in, (uint8_t*)to);
  gdma_ll_rx_clear_interrupt_status(&GDMA, g_pair, UINT32_MAX);
  gdma_ll_rx_set_desc_addr(&GDMA, g_pair, (uint32_t)g_in); gdma_ll_tx_set_desc_addr(&GDMA, g_pair, (uint32_t)g_out);
  g_copying = true;
  gdma_ll_rx_start(&GDMA, g_pair); gdma_ll_tx_start(&GDMA, g_pair);
}

static IRAM_ATTR bool scanned() {
  const uint32_t now = esp_cpu_get_cycle_count();
  if (g_refills % REFILLS && now - g_lastAt > g_now.gapMax) g_now.gapMax = now - g_lastAt;   // not over the blank rows
  g_refills++; g_lastAt = now;
  g_scanning = true;
  gdma_event_data_t event = {};
  const bool yield = g_refilled(g_scan, &event, g_scanCtx);
  g_scanning = false;
  return yield;
}
static IRAM_ATTR void onScan(void*) {
  const uint32_t what = gdma_ll_tx_get_interrupt_status(&GDMA, g_scanPair, false);
  gdma_ll_tx_clear_interrupt_status(&GDMA, g_scanPair, what);
  if ((what & GDMA_LL_EVENT_TX_EOF) && scanned()) portYIELD_FROM_ISR();
}
static esp_err_t watch(gdma_channel_handle_t channel, gdma_event_callback_t refilled, void* ctx) {
  g_scan = channel; g_refilled = refilled; g_scanCtx = ctx;
  ESP_ERROR_CHECK(gdma_get_channel_id(channel, &g_scanPair));
  gdma_ll_tx_clear_interrupt_status(&GDMA, g_scanPair, UINT32_MAX);
  gdma_ll_tx_enable_interrupt(&GDMA, g_scanPair, GDMA_LL_EVENT_TX_EOF, true);
  return esp_intr_alloc(gdma_periph_signals.groups[0].pairs[g_scanPair].tx_irq_id, ESP_INTR_FLAG_IRAM, onScan, nullptr, &g_onScan);
}
void yieldToFlash() {
  if (!g_hung || !g_onScan) return;
  ESP_ERROR_CHECK(esp_intr_set_in_iram(g_onScan, false));
  g_onScan = nullptr;
}
void IRAM_ATTR vsync() {
  g_now.refreshes++;
  if (g_refills < REFILLS) { g_now.shorts++; g_now.shortStage = board::stageNow(); }
  g_refills %= REFILLS;   // not 0: a flash erase holds vsync back into the next refresh
}
void print() {
  static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  portENTER_CRITICAL(&mux);   // the interrupts run on this core
  const Counts c = g_now;
  g_now = {};
  portEXIT_CRITICAL(&mux);
  Serial.printf("[panel] refreshes=%lu short=%lu (%s) late=%lu (%s) gap_max=%luus copy=%s\n", (unsigned long)c.refreshes,
                (unsigned long)c.shorts, crumb::stageName(c.shortStage), (unsigned long)c.late, crumb::stageName(c.lateStage),
                (unsigned long)(c.gapMax / getCpuFrequencyMhz()), g_hung ? "cpu" : "dma");
}
}  // namespace panel_feed

extern "C" esp_err_t __wrap_gdma_register_tx_event_callbacks(gdma_channel_handle_t channel, gdma_tx_event_callbacks_t* cbs, void* ctx) {
  if (channel != update_scanout::lcdDma() || !cbs->on_trans_eof) return __real_gdma_register_tx_event_callbacks(channel, cbs, ctx);
  return panel_feed::watch(channel, cbs->on_trans_eof, ctx);   // the SDK's own interrupt waits out every flash erase
}
