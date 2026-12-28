// The RGB panel normally scans PSRAM, which is unavailable during flash writes. During an explicit update,
// circular DMA lists reuse navy gaps, dot chords and text rows in internal RAM. No ISR refill is needed.
// This integration targets the pinned IDF 5.4 driver; --wrap captures its LCD DMA channel without private structs.
#include "update_scanout.h"
#include "update_picture.h"
#include <Arduino.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "esp_private/gdma.h"
#include "esp_private/gdma_link.h"
#include "esp_rom_sys.h"
#include "hal/lcd_ll.h"

static gdma_channel_handle_t g_lcdDma = nullptr;
static int g_lcdCore = -1;
extern "C" esp_err_t __real_gdma_connect(gdma_channel_handle_t channel, gdma_trigger_t trigger);
extern "C" esp_err_t __wrap_gdma_connect(gdma_channel_handle_t channel, gdma_trigger_t trigger) {
  esp_err_t result = __real_gdma_connect(channel, trigger);
  if (result == ESP_OK && trigger.periph == GDMA_TRIG_PERIPH_LCD && trigger.instance_id == SOC_GDMA_TRIG_PERIPH_LCD0) {
    g_lcdDma = channel;
    g_lcdCore = xPortGetCoreID();
  }
  return result;
}

namespace update_scanout {
static board::UpdatePicture g_picture{};
static uint16_t* g_scratch = nullptr;   // sleeping games can retain pixels in both panel buffers
static gdma_link_list_handle_t g_links[2] = {};
static int g_bank = 0;
static uint32_t g_lastDraw = 0;
static board::UpdateProgress g_progress;
static int g_phase = 0;
// At 16 MHz the 548 x 499 timing is 17.1 ms/frame. Two frames let a tail link switch finish before reuse.
static constexpr uint32_t SCAN_SETTLE_MS = 40;

// Mount only while the panel is stopped or this list has been off the glass for two full frames.
static bool mount(int bank, board::UpdateProgress p, int phase) {
  int index = 0;
  auto list = g_links[bank];
  bool ok = true;
  g_picture.scan(bank, p, phase, [&](uint16_t* pixels, int n) {
    gdma_buffer_mount_config_t buffer = {};
    buffer.buffer = pixels;
    buffer.length = n * sizeof(*pixels);
    // TX does not give ownership back after a transfer.
    ok = ok && index < board::UpdatePicture::NODES &&
         gdma_link_set_owner(list, index, GDMA_LLI_OWNER_CPU) == ESP_OK &&
         gdma_link_mount_buffers(list, index, &buffer, 1, nullptr) == ESP_OK;
    index++;
  });
  return ok && index == board::UpdatePicture::NODES;
}

static bool makeList(int bank) {
  gdma_link_list_config_t config = {};
  config.num_items = board::UpdatePicture::NODES;
  config.item_alignment = 4; config.buffer_alignment = 64;
  config.flags.check_owner = true;
  return gdma_new_link_list(&config, &g_links[bank]) == ESP_OK;
}

static void paint(int bank, board::UpdateProgress p, bool prepare) {
  uint16_t* previous = gfx565::fb;
  auto clip = canvas::clipBox();
  gfx565::target(g_scratch);
  canvas::clip({0, 0, board::UpdatePicture::W, board::UpdatePicture::SCRATCH_ROWS});
  if (prepare) g_picture.prepare();
  g_picture.drawProgress(bank, p);
  canvas::clip(clip);
  gfx565::target(previous);
}

void release() {
  for (auto& list : g_links) if (list) { ESP_ERROR_CHECK(gdma_del_link_list(list)); list = nullptr; }
  g_picture.eachChunk([](uint16_t*& c) { heap_caps_free(c); c = nullptr; });
  heap_caps_free(g_scratch); g_scratch = nullptr;
}

static bool allocate() {
  if (!g_lcdDma || xPortGetCoreID() != g_lcdCore) return false;
  using Picture = board::UpdatePicture;
  g_scratch = (uint16_t*)heap_caps_malloc(Picture::W * Picture::SCRATCH_ROWS * sizeof(*g_scratch), MALLOC_CAP_SPIRAM);
  if (!g_scratch || !makeList(0) || !makeList(1)) { release(); return false; }
  bool allocated = true;
  g_picture.eachChunk([&](uint16_t*& c) {
    c = (uint16_t*)heap_caps_aligned_calloc(64, 1, board::UpdatePicture::CHUNK_BYTES, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    allocated = allocated && c;
  });
  if (!allocated) { release(); return false; }
  paint(0, {}, true);
  paint(1, {}, false);
  if (!mount(0, {}, 0) || !mount(1, {}, 0)) { release(); return false; }
  return true;
}

// Exercise the actual DMA allocations on the first boot without switching the live panel.
bool probe(size_t stack, size_t headroom, size_t tlsBlock) {
  constexpr auto caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  void* worker = heap_caps_malloc(stack, caps);
  if (!worker) return false;
  const bool allocated = allocate();
  const bool ok = allocated && heap_caps_get_free_size(caps) >= headroom && heap_caps_get_largest_free_block(caps) >= tlsBlock;
  if (allocated) release();
  heap_caps_free(worker);
  return ok;
}

bool begin() {
  if (!allocate()) return false;
  // Same core as the stock ISR: it cannot be in flight while we mask its peripheral source.
  // Its per-vsync DMA restart must stay disabled through flash writes, including delayed interrupts.
  lcd_ll_enable_interrupt(&LCD_CAM, LCD_LL_EVENT_VSYNC_END, false);
  lcd_ll_clear_interrupt_status(&LCD_CAM, UINT32_MAX);
  lcd_ll_stop(&LCD_CAM);
  ESP_ERROR_CHECK(gdma_stop(g_lcdDma)); ESP_ERROR_CHECK(gdma_reset(g_lcdDma));
  lcd_ll_reset(&LCD_CAM); lcd_ll_fifo_reset(&LCD_CAM);
  g_bank = 0; g_progress = {}; g_phase = 0; g_lastDraw = millis();
  ESP_ERROR_CHECK(gdma_start(g_lcdDma, gdma_link_get_head_addr(g_links[0])));
  esp_rom_delay_us(1); lcd_ll_start(&LCD_CAM);
  delay(SCAN_SETTLE_MS);   // show a complete SRAM frame before acknowledging that flash writes may start
  return true;
}

void draw(const board::UpdateProgress& progress) {
  if (!g_picture.navy) return;
  bool changed = progress.stage != g_progress.stage;
  if (!changed && (millis() - g_lastDraw < 200 || (!progress.animated() && progress.pct == g_progress.pct))) return;
  int next = 1 - g_bank;
  g_phase = changed ? 0 : (g_phase + 1) % board::UpdatePicture::DOTS;
  paint(next, progress, false);
  ESP_ERROR_CHECK(mount(next, progress, g_phase) ? ESP_OK : ESP_FAIL);
  // The inactive list loops on itself; switch only at the end of a whole frame, with no LCD/DMA reset.
  ESP_ERROR_CHECK(gdma_link_concat(g_links[next], -1, g_links[next], 0));
  ESP_ERROR_CHECK(gdma_link_concat(g_links[g_bank], -1, g_links[next], 0));
  delay(SCAN_SETTLE_MS);
  g_bank = next; g_progress = progress; g_lastDraw = millis();
}

void stop() {
  lcd_ll_stop(&LCD_CAM);
  ESP_ERROR_CHECK(gdma_stop(g_lcdDma)); ESP_ERROR_CHECK(gdma_reset(g_lcdDma));
  lcd_ll_clear_interrupt_status(&LCD_CAM, UINT32_MAX);   // do not replay a stale vsync on restoring the driver
}
gdma_channel_handle_t lcdDma() { return g_lcdDma; }
bool hitCancel(int x, int y) { return board::UpdatePicture::hitBack(x, y); }
}  // namespace update_scanout
