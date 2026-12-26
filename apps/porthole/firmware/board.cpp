#include "board.h"
#include "display_frames.h"
#include "update_scanout.h"
#include "panel_feed.h"
#include "esp_cache.h"
#include "gfx565.h"
#include <Arduino.h>
#include <Wire.h>
#include <SD_MMC.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "driver/uart.h"
#include "driver/usb_serial_jtag.h"
#include "esp_sleep.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "esp_partition.h"
#include "esp_rom_sys.h"
#include "esp_attr.h"
#include "esp_task_wdt.h"
#include "esp_private/panic_internal.h"
#include "nvs_stores.h"
#include "hal/lcd_ll.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace board {
// ---- pins (from the Waveshare wiki / demo) ----
static const int PIN_I2C_SDA = 15, PIN_I2C_SCL = 7;
static const int PIN_LCD_SPI_CLK = 2, PIN_LCD_SPI_MOSI = 1;
static const int PIN_BL = 6;
static const int PIN_HSYNC = 38, PIN_VSYNC = 39, PIN_DE = 40, PIN_PCLK = 41;
static const int PIN_DATA[16] = {5, 45, 48, 47, 21, 14, 13, 12, 11, 10, 9, 46, 3, 8, 18, 17};
static const int PIN_TP_INT = 16;
static const int PIN_USB_DP = 20, PIN_UART_RX = 44;   // the S3's own USB, and the CH343's side of UART0
// TCA9554 expander (P0..P7 == EXIO1..EXIO8)
static const uint8_t EXP_ADDR = 0x20, EXP_OUT = 0x01, EXP_CFG = 0x03;
static const uint8_t EX_LCD_RST = 0, EX_TP_RST = 1, EX_LCD_CS = 2, EX_SD_CS = 3, EX_BUZZER = 7;
static const uint8_t TP_ADDR = 0x15, RTC_ADDR = 0x51;

static uint8_t g_expOut = 0xFF;
static esp_lcd_panel_handle_t g_panel = nullptr;
static uint16_t* g_fbs[2] = {nullptr, nullptr};
static const uint16_t* g_shown = nullptr;   // the frame the panel scans
static DisplayFrames g_frames;
static portMUX_TYPE g_frameMux = portMUX_INITIALIZER_UNLOCKED;
static SemaphoreHandle_t g_vsync = nullptr;
static SemaphoreHandle_t g_frameCopied = nullptr;

static void i2cWrite(uint8_t addr, uint8_t reg, const uint8_t* d, size_t n) {
  Wire.beginTransmission(addr); Wire.write(reg); for (size_t i = 0; i < n; i++) Wire.write(d[i]); Wire.endTransmission(true);
}
static bool i2cRead(uint8_t addr, uint8_t reg, uint8_t* d, size_t n) {
  Wire.beginTransmission(addr); Wire.write(reg);
  if (Wire.endTransmission(true) != 0) return false;
  size_t got = Wire.requestFrom((int)addr, (int)n);
  for (size_t i = 0; i < n; i++) d[i] = Wire.available() ? (uint8_t)Wire.read() : 0;
  return got == n;
}
static void expSet(uint8_t pin, bool level) {
  if (level) g_expOut |= (uint8_t)(1 << pin); else g_expOut &= (uint8_t)~(1 << pin);
  i2cWrite(EXP_ADDR, EXP_OUT, &g_expOut, 1);
}

// ---- ST7701 init over 9-bit SPI (D/C bit + 8 data), CS on the expander ----
static spi_device_handle_t g_spi = nullptr;
static void lcdCmd(uint8_t c) { spi_transaction_t t = {}; t.cmd = 0; t.addr = c; spi_device_transmit(g_spi, &t); }
static void lcdDat(uint8_t d) { spi_transaction_t t = {}; t.cmd = 1; t.addr = d; spi_device_transmit(g_spi, &t); }
// Init table: {cmd, nargs, args...}; 0xFF/0x00 marker rows for delays are encoded as cmd=0xFE.
static const uint8_t ST7701_INIT[] = {
  0xFF,5,0x77,0x01,0x00,0x00,0x10, 0xC0,2,0x3B,0x00, 0xC1,2,0x0B,0x02, 0xC2,2,0x07,0x02, 0xCC,1,0x10, 0xCD,1,0x08,
  0xB0,16,0x00,0x11,0x16,0x0e,0x11,0x06,0x05,0x09,0x08,0x21,0x06,0x13,0x10,0x29,0x31,0x18,
  0xB1,16,0x00,0x11,0x16,0x0e,0x11,0x07,0x05,0x09,0x09,0x21,0x05,0x13,0x11,0x2a,0x31,0x18,
  0xFF,5,0x77,0x01,0x00,0x00,0x11, 0xB0,1,0x6d, 0xB1,1,0x37, 0xB2,1,0x81, 0xB3,1,0x80, 0xB5,1,0x43, 0xB7,1,0x85, 0xB8,1,0x20,
  0xC1,1,0x78, 0xC2,1,0x78, 0xD0,1,0x88, 0xE0,3,0x00,0x00,0x02,
  0xE1,11,0x03,0xA0,0x00,0x00,0x04,0xA0,0x00,0x00,0x00,0x20,0x20,
  0xE2,13,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0xE3,4,0x00,0x00,0x11,0x00, 0xE4,2,0x22,0x00,
  0xE5,16,0x05,0xEC,0xA0,0xA0,0x07,0xEE,0xA0,0xA0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0xE6,4,0x00,0x00,0x11,0x00, 0xE7,2,0x22,0x00,
  0xE8,16,0x06,0xED,0xA0,0xA0,0x08,0xEF,0xA0,0xA0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0xEB,7,0x00,0x00,0x40,0x40,0x00,0x00,0x00,
  0xED,16,0xFF,0xFF,0xFF,0xBA,0x0A,0xBF,0x45,0xFF,0xFF,0x54,0xFB,0xA0,0xAB,0xFF,0xFF,0xFF,
  0xEF,6,0x10,0x0D,0x04,0x08,0x3F,0x1F,
  0xFF,5,0x77,0x01,0x00,0x00,0x13, 0xEF,1,0x08,
  0xFF,5,0x77,0x01,0x00,0x00,0x00, 0x36,1,0x00, 0x3A,1,0x66,
};
// The bus lives only while commands go out: GPIO1/2 are the SD card's otherwise (mountSd).
static bool lcdSpiOpen() {
  spi_bus_config_t bus = {}; bus.mosi_io_num = PIN_LCD_SPI_MOSI; bus.miso_io_num = -1; bus.sclk_io_num = PIN_LCD_SPI_CLK;
  bus.quadwp_io_num = -1; bus.quadhd_io_num = -1; bus.max_transfer_sz = 64;
  if (spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) return false;
  spi_device_interface_config_t dev = {}; dev.command_bits = 1; dev.address_bits = 8; dev.mode = 0;
  dev.clock_speed_hz = 40000000; dev.spics_io_num = -1; dev.queue_size = 1;
  if (spi_bus_add_device(SPI2_HOST, &dev, &g_spi) == ESP_OK) { expSet(EX_LCD_CS, false); delay(10); return true; }
  spi_bus_free(SPI2_HOST); return false;
}
static void lcdSpiClose() {
  expSet(EX_LCD_CS, true); delay(10);
  spi_bus_remove_device(g_spi); spi_bus_free(SPI2_HOST); g_spi = nullptr;
}
// The DMA engine reads PSRAM itself, not through the cache. In pieces: each holds the interrupts off while it runs.
static void writeBack(const uint16_t* fb) {
  for (int y = 0; y < LCD_H; y += BOUNCE_ROWS)
    ESP_ERROR_CHECK(esp_cache_msync((void*)(fb + y * LCD_W), BOUNCE_ROWS * LCD_W * 2, ESP_CACHE_MSYNC_FLAG_DIR_C2M));
}
// The driver wants the next rows. Runs while flash is busy too (panel_feed.h): no code in flash, no CPU read of PSRAM.
static IRAM_ATTR bool nextRows(esp_lcd_panel_handle_t, void* buf, int pos, int, void*) {
  BaseType_t hp = pdFALSE;
  if (!pos) {   // the top of a frame: the last rows of the one before are copied, so its buffer is free
    panel_feed::finish();
    portENTER_CRITICAL_ISR(&g_frameMux);
    const bool next = g_frames.frameCopied();
    if (next) g_shown = g_fbs[g_frames.back()];
    portEXIT_CRITICAL_ISR(&g_frameMux);
    if (next) xSemaphoreGiveFromISR(g_frameCopied, &hp);
  }
  panel_feed::refill(buf, g_shown + pos);
  return hp == pdTRUE;
}
static void lcdInitPanel() {
  expSet(EX_LCD_RST, false); delay(10); expSet(EX_LCD_RST, true); delay(50);
  if (lcdSpiOpen()) {
    for (size_t i = 0; i < sizeof ST7701_INIT;) {
      uint8_t cmd = ST7701_INIT[i++], n = ST7701_INIT[i++];
      lcdCmd(cmd); for (uint8_t k = 0; k < n; k++) lcdDat(ST7701_INIT[i++]);
    }
    lcdCmd(0x11); delay(120); lcdCmd(0x20); delay(20); lcdCmd(0x29); delay(20);
    lcdSpiClose();
  } else Serial.println("[board] ST7701 SPI bus failed: panel not initialised");

  esp_lcd_rgb_panel_config_t cfg = {};
  cfg.clk_src = LCD_CLK_SRC_DEFAULT;
  cfg.timings.pclk_hz = 16 * 1000 * 1000;
  cfg.timings.h_res = LCD_W; cfg.timings.v_res = LCD_H;
  cfg.timings.hsync_pulse_width = 8; cfg.timings.hsync_back_porch = 10; cfg.timings.hsync_front_porch = 50;
  cfg.timings.vsync_pulse_width = 3; cfg.timings.vsync_back_porch = 8; cfg.timings.vsync_front_porch = 8;
  cfg.timings.flags.pclk_active_neg = 0;
  cfg.data_width = 16; cfg.bits_per_pixel = 16;
  // Scan from internal RAM while the DMA engine copies ahead from PSRAM (panel_feed.h). The local driver backports the missed-EOF
  // recovery fix and restarts only on underrun/request, rather than disturbing every healthy frame.
  cfg.bounce_buffer_size_px = BOUNCE_ROWS * LCD_W;
  cfg.dma_burst_size = 64;
  cfg.hsync_gpio_num = PIN_HSYNC; cfg.vsync_gpio_num = PIN_VSYNC; cfg.de_gpio_num = PIN_DE; cfg.pclk_gpio_num = PIN_PCLK; cfg.disp_gpio_num = -1;
  for (int i = 0; i < 16; i++) cfg.data_gpio_nums[i] = PIN_DATA[i];
  cfg.flags.no_fb = 1;   // the frames are ours: the driver asks for each piece
  for (auto& fb : g_fbs) {
    fb = (uint16_t*)heap_caps_aligned_calloc(64, 1, LCD_W * LCD_H * 2, MALLOC_CAP_SPIRAM);
    ESP_ERROR_CHECK(fb ? ESP_OK : ESP_ERR_NO_MEM);
    writeBack(fb);
  }
  panel_feed::init();
  ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&cfg, &g_panel));
  ESP_ERROR_CHECK(esp_lcd_panel_reset(g_panel));
  g_vsync = xSemaphoreCreateBinary();
  g_frameCopied = xSemaphoreCreateBinary();
  ESP_ERROR_CHECK(g_vsync && g_frameCopied ? ESP_OK : ESP_ERR_NO_MEM);
  esp_lcd_rgb_panel_event_callbacks_t cbs = {};
  cbs.on_vsync = [](esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t*, void*) -> bool {
    panel_feed::vsync();
    BaseType_t hp = pdFALSE; xSemaphoreGiveFromISR(g_vsync, &hp); return hp == pdTRUE;
  };
  cbs.on_bounce_empty = nextRows;
  g_shown = g_fbs[0];
  esp_lcd_rgb_panel_register_event_callbacks(g_panel, &cbs, nullptr);
  ESP_ERROR_CHECK(esp_lcd_panel_init(g_panel));
}

// What each buffer holds of an indexed frame, so expand() rewrites only the rows that changed. Anything else draws into
// a buffer through backBuffer() (an RGB565 app's render), which forgets what that buffer held.
static gfx565::Expanded g_expanded[2] = {};
void expand(const uint8_t* fb160, const uint16_t* pal565) {
  gfx565::target(g_fbs[g_frames.back()]);
  gfx565::expandIndexed3(fb160, pal565, &g_expanded[g_frames.back()]);
}
uint16_t* backBuffer() { g_expanded[g_frames.back()].palette = nullptr; return g_fbs[g_frames.back()]; }
bool beginUpdateDisplay() { return update_scanout::begin(); }
void drawUpdateProgress(const char* label, bool cancellable) { update_scanout::draw(label, cancellable); }
bool hitUpdateCancel(int x, int y) { return update_scanout::hitCancel(x, y); }
void endUpdateDisplay() {
  update_scanout::stop();
  ESP_ERROR_CHECK(esp_lcd_panel_init(g_panel));   // restore normal timings, vsync ISR and original framebuffer DMA
  update_scanout::release();   // normal DMA no longer references the sparse frame
  xSemaphoreTake(g_vsync, 0);
  g_expanded[0].palette = g_expanded[1].palette = nullptr;   // repaint both whole: nothing assumed across an update
}
const uint16_t* frontBuffer() { return g_fbs[g_frames.front()]; }
void presentHires() {
  panel_feed::yieldToFlash();
  writeBack(g_fbs[g_frames.back()]);
  // Submission and arming are atomic with the same-core DMA ISR. An earlier frame completion cannot acknowledge it.
  portENTER_CRITICAL(&g_frameMux);
  xSemaphoreTake(g_frameCopied, 0);
  ESP_ERROR_CHECK(g_frames.submit() ? ESP_OK : ESP_ERR_INVALID_STATE);
  portEXIT_CRITICAL(&g_frameMux);
  // A late ack is not a dead panel: an interrupt can be held back, and a flash erase takes up to 400 ms on a slow part.
  // Ask the driver to restart the scan and wait once more.
  if (xSemaphoreTake(g_frameCopied, pdMS_TO_TICKS(250)) != pdTRUE) {
    Serial.println("[board] frame ack late: panel restarted");
    ESP_ERROR_CHECK(esp_lcd_rgb_panel_restart(g_panel));
    // A missing ISR must never hand out a buffer that the driver may still read. Fail closed instead of tearing it.
    ESP_ERROR_CHECK(xSemaphoreTake(g_frameCopied, pdMS_TO_TICKS(1000)) == pdTRUE ? ESP_OK : ESP_ERR_TIMEOUT);
  }
  portENTER_CRITICAL(&g_frameMux);
  ESP_ERROR_CHECK(g_frames.finish() ? ESP_OK : ESP_ERR_INVALID_STATE);
  portEXIT_CRITICAL(&g_frameMux);
}

// ---- touch (CST820) ----
static TouchHold g_touch;
Touch readTouch() {
  uint8_t b[6];
  Touch t = {false, 0, 0};
  if (!i2cRead(TP_ADDR, 0x01, b, 6)) return g_touch.step(false, t);
  uint8_t points = b[1] & 0x0F;
  if (points) {
    int x = ((b[2] & 0x0F) << 8) | b[3], y = ((b[4] & 0x0F) << 8) | b[5];
    if (x < LCD_W && y < LCD_H) { t.down = true; t.x = x; t.y = y; }
  }
  return g_touch.step(true, t);
}
uint32_t touchMisses() { return g_touch.misses(); }

// ---- RTC (PCF85063) ----
static uint8_t bcd2(uint8_t v) { return (uint8_t)((v >> 4) * 10 + (v & 15)); }
static uint8_t dec2(uint8_t v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }
static uint32_t daysFromCivil(int y, int m, int d) {  // Howard Hinnant's algorithm
  y -= m <= 2; int era = (y >= 0 ? y : y - 399) / 400; unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (uint32_t)(era * 146097 + (int)doe - 719468);
}
static void civilFromDays(uint32_t z0, int& y, int& m, int& d) {
  int z = (int)z0 + 719468; int era = (z >= 0 ? z : z - 146096) / 146097; unsigned doe = (unsigned)(z - era * 146097);
  unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; y = (int)yoe + era * 400;
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100); unsigned mp = (5 * doy + 2) / 153;
  d = (int)(doy - (153 * mp + 2) / 5 + 1); m = (int)(mp < 10 ? mp + 3 : mp - 9); y += (m <= 2);
}
bool rtcValid() {
  uint8_t s; if (!i2cRead(RTC_ADDR, 0x04, &s, 1)) return false;
  if (s & 0x80) return false;  // oscillator-stop flag: time is garbage
  uint8_t yr; if (!i2cRead(RTC_ADDR, 0x0A, &yr, 1)) return false;
  return bcd2(yr) >= 25;  // year 2025+ (register counts from 2000)
}
uint32_t rtcNow() {
  uint8_t b[7]; if (!i2cRead(RTC_ADDR, 0x04, b, 7)) return 0;
  int sec = bcd2(b[0] & 0x7F), min = bcd2(b[1] & 0x7F), hr = bcd2(b[2] & 0x3F);
  int day = bcd2(b[3] & 0x3F), mon = bcd2(b[5] & 0x1F), yr = 2000 + bcd2(b[6]);
  return daysFromCivil(yr, mon, day) * 86400u + (uint32_t)(hr * 3600 + min * 60 + sec);
}
void rtcSet(uint32_t e) {
  int y, m, d; civilFromDays(e / 86400u, y, m, d);
  uint32_t s = e % 86400u;
  uint8_t ctrl = 0x01;  // 12.5pF, 24h, run
  i2cWrite(RTC_ADDR, 0x00, &ctrl, 1);
  uint8_t b[7] = {dec2((uint8_t)(s % 60)), dec2((uint8_t)((s / 60) % 60)), dec2((uint8_t)(s / 3600)),
                  dec2((uint8_t)d), (uint8_t)((e / 86400u + 4) % 7), dec2((uint8_t)m), dec2((uint8_t)(y - 2000))};
  i2cWrite(RTC_ADDR, 0x04, b, 7);
}

// ---- motion (QMI8658, accelerometer only) ----
// Registers: QST's QMI8658 datasheet as transcribed by SensorLib (github.com/lewisxhe/SensorLib,
// src/sensor/imu/qmi8658/SensorQMI8658_Reg.hpp); addresses 0x6B/0x6A (SA0) from Waveshare's demo driver for this board
// (Gyro_QMI8658.h). WHO_AM_I 0x00 = 0x05; soft reset: 0xB0 to 0x60, done when 0x4D bit 7 is set.
static const uint8_t IMU_WHO_AM_I = 0x00, IMU_CTRL1 = 0x02, IMU_CTRL2 = 0x03, IMU_CTRL5 = 0x06, IMU_CTRL7 = 0x08;
static const uint8_t IMU_AX_L = 0x35, IMU_RESET = 0x60, IMU_RST_RESULT = 0x4D;
static const int IMU_LSB_PER_G = 8192;   // +-4 g full scale
// Chip axis -> screen axis: screen x, y, z = sign * chip[axis]. Flip a sign or swap two axes here if a physical tilt test
// disagrees. The screen frame (x right, y down, z toward the viewer) is left-handed and the chip's is right-handed, so a
// valid table has an odd number of -1 signs without an x/y swap, or an even number with one.
// Measured on the board (2026-09-27, serial "A"): held upright with the home button on top, the chip read +1 g on its x;
// turned a quarter clockwise (right edge down), -1 g on its y; lying face up, -1 g on its z. So chip +x points to the
// screen's top, chip +y to its right, chip +z into the glass.
static const struct { uint8_t axis; int8_t sign; } SCREEN_FROM_CHIP[3] = {{1, +1}, {0, -1}, {2, -1}};
static uint8_t g_imu = 0;   // the chip's I2C address, 0 = not found

static void imuInit() {
  for (uint8_t a : {(uint8_t)0x6B, (uint8_t)0x6A}) {
    uint8_t id = 0;
    if (i2cRead(a, IMU_WHO_AM_I, &id, 1) && id == 0x05) { g_imu = a; break; }
  }
  if (!g_imu) { Serial.println("[board] no QMI8658 motion sensor"); return; }
  Serial.printf("[board] QMI8658 at 0x%02X\n", g_imu);
  uint8_t v = 0xB0; i2cWrite(g_imu, IMU_RESET, &v, 1);
  for (int i = 0; i < 50 && !(i2cRead(g_imu, IMU_RST_RESULT, &v, 1) && (v & 0x80)); i++) delay(2);
  v = 0x40; i2cWrite(g_imu, IMU_CTRL1, &v, 1);   // register auto-increment, little endian, oscillator on
  v = 0x15; i2cWrite(g_imu, IMU_CTRL2, &v, 1);   // +-4 g, 224 Hz
  v = 0x07; i2cWrite(g_imu, IMU_CTRL5, &v, 1);   // accel low-pass on, mode 3 (13.37% of ODR, ~30 Hz)
  v = 0x01; i2cWrite(g_imu, IMU_CTRL7, &v, 1);   // accelerometer only
}

static uint32_t g_imuMisses = 0;   // reads that failed or repeated the last raw sample exactly (a stuck sensor)
uint32_t imuMisses() { return g_imuMisses; }
bool readAccel(int16_t& gx, int16_t& gy, int16_t& gz, int16_t* raw) {
  static uint8_t last[6];
  uint8_t b[6];
  if (!g_imu || !i2cRead(g_imu, IMU_AX_L, b, 6)) { g_imuMisses++; return false; }
  int16_t chip[3];
  for (int i = 0; i < 3; i++) chip[i] = (int16_t)(b[2 * i] | b[2 * i + 1] << 8);
  const bool none = !chip[0] && !chip[1] && !chip[2];   // no sample yet (a real 0 g on all three is free fall)
  // A repeat is no new sample either: a still board's noise moves some bit at 224 Hz.
  if (none || !memcmp(b, last, sizeof b)) g_imuMisses++;
  memcpy(last, b, sizeof b);
  if (none) return false;
  if (raw) for (int i = 0; i < 3; i++) raw[i] = chip[i];
  int16_t* out[3] = {&gx, &gy, &gz};
  // The chip reports specific force (+1 g up at rest); gravity points the other way.
  for (int i = 0; i < 3; i++) *out[i] = (int16_t)(-SCREEN_FROM_CHIP[i].sign * chip[SCREEN_FROM_CHIP[i].axis] * 1000 / IMU_LSB_PER_G);
  return true;
}

// ---- the handheld controller (handheld.h) ----
struct HandheldWires {
  static const uint16_t WAIT_MS = 5;   // a frame takes 0.15 ms; Wire's usual 50 would show as a stutter
  handheld::Bus probe() {
    Wire.beginTransmission(handheld::ADDRESS);
    const uint8_t e = Wire.endTransmission(true);
    return e == 0 ? handheld::OK : e == 2 ? handheld::NOBODY : handheld::STUCK;
  }
  handheld::Bus read(uint8_t* f) {   // Wire does not say why a read failed
    if (Wire.requestFrom((int)handheld::ADDRESS, handheld::FRAME) != (size_t)handheld::FRAME) return handheld::STUCK;
    for (int i = 0; i < handheld::FRAME; i++) f[i] = (uint8_t)Wire.read();
    return handheld::OK;
  }
  void recover() {   // clocks SCL until a chip stopped mid-byte lets SDA go, then a STOP
    i2c_master_bus_handle_t bus;
    if (i2c_master_get_bus_handle(I2C_NUM_0, &bus) == ESP_OK) i2c_master_bus_reset(bus);
  }
};
const handheld::Link& readHandheld(uint32_t ms) {
  static handheld::Link link;
  static HandheldWires wires;
  const uint16_t usual = Wire.getTimeOut();
  Wire.setTimeOut(HandheldWires::WAIT_MS);
  link.step(wires, ms);
  Wire.setTimeOut(usual);
  return link;
}

void setBacklight(uint8_t pct) { if (pct > 100) pct = 100; ledcWrite(PIN_BL, pct == 100 ? 1023 : pct * 10); }
bool settlePanel() {
  ESP_ERROR_CHECK(esp_lcd_rgb_panel_restart(g_panel));
  xSemaphoreTake(g_vsync, 0);   // discard a notification left over from the download
  // The first ISR restarts DMA; by the second vsync an entire clean frame has been scanned out.
  for (int i = 0; i < 2; i++) if (xSemaphoreTake(g_vsync, pdMS_TO_TICKS(100)) != pdTRUE) return false;
  return true;
}

// ---- light sleep ----
// ST7701 timing: 120 ms after Sleep In before the clock stops or Sleep Out may follow, 120 ms after Sleep Out.
static void lcdSleep(bool in) {
  if (!lcdSpiOpen()) return;
  lcdCmd(in ? 0x10 : 0x11); delay(120);
  lcdSpiClose();
}
// The CST820 pulses INT low with its reports while touched, so the pin may be high again by now: ask the chip instead.
// A wake with no finger on the glass and no computer on either USB port is noise, and the board sleeps again.
// Bytes that arrive around the wake may be cut, so none is kept to be read as a command, and only a newline counts as
// typing: a charger on that port can make the CH343 send junk.
static bool typedAfterWake() {
  bool typed = false;
  for (int i = 0; i < 100 && Serial0.available(); i++) {
    while (Serial0.available()) typed = Serial0.read() == '\n' || typed;
    delay(5);
  }
  return typed;
}
static Woken wokenBy() {
  for (int i = 0; i < 15; i++) {   // 150 ms: a kid's quick tap
    if (readTouch().down) return Woken::TOUCH;
    if (typedAfterWake()) return Woken::SERIAL_LINE;
    if (usbHost()) return Woken::USB;
    delay(10);
  }
  return Woken::NOISE;
}
// The pins keep their awake config (pull-ups) through the sleep. The USB line rests high and a computer that comes
// back pulls it low; the UART wakes on edges, whose bytes are lost (tools/devctl.py sends a run of newlines first).
static void wakeSources(bool on) {
  for (int pin : {PIN_TP_INT, PIN_USB_DP}) {
    if (on) { gpio_sleep_sel_dis((gpio_num_t)pin); gpio_wakeup_enable((gpio_num_t)pin, GPIO_INTR_LOW_LEVEL); }
    else gpio_wakeup_disable((gpio_num_t)pin);
  }
  if (!on) { esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO); esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_UART); return; }
  gpio_input_enable((gpio_num_t)PIN_USB_DP);
  gpio_sleep_sel_dis((gpio_num_t)PIN_UART_RX);
  esp_sleep_enable_gpio_wakeup();
  ESP_ERROR_CHECK(uart_set_wakeup_threshold(UART_NUM_0, 3));
  ESP_ERROR_CHECK(esp_sleep_enable_uart_wakeup(UART_NUM_0));
}
Woken sleepUntilWoken() {
  buzzer(false);
  lcdSleep(true);   // the scan still runs: the panel discharges over its last frames
  lcd_ll_enable_interrupt(&LCD_CAM, LCD_LL_EVENT_VSYNC_END, false);   // the driver's ISR, same core: no restart behind us
  update_scanout::stop();
  panel_feed::finish();   // no copy may be cut by the sleep
  wakeSources(true);
  Woken by;
  do { feedLoopWDT(); esp_light_sleep_start(); by = wokenBy(); } while (by == Woken::NOISE);
  wakeSources(false);
  ESP_ERROR_CHECK(esp_lcd_panel_init(g_panel));   // the scan again, vsync ISR included, as endUpdateDisplay() restores it
  xSemaphoreTake(g_vsync, 0);
  lcdSleep(false);
  feedLoopWDT();
  return by;
}
uint16_t batteryMv() {
  uint32_t mv = 0;
  for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(4);
  return (uint16_t)(mv * 3 / 16 * 1000 / 992.857f);   // the Waveshare demo's calibration of the divider
}
bool usbHost() { return usb_serial_jtag_is_connected(); }
void buzzer(bool on) { static int last = -1; if ((int)on == last) return; last = on; expSet(EX_BUZZER, on); }

// The second NVS store (os/nvs_stores.h): the coredump partition's upper half, as a partition of its own made here.
// Every write it takes stays in [coredump + LOG_BYTES, coredump + 64 KB): NVS reads, writes and erases only inside
// the esp_partition_t it is given. The lower half is telemetry's log (net.cpp), and no core dump is written any more
// (__wrap_esp_core_dump_write below), so nothing else writes there.
static esp_partition_t g_nvs2;
// True when a sector of the upper half starts with a word no NVS page header has (its state: all ones but the low four
// bits, or 0): the old 64 KB telemetry log, or an old crash's core dump, is there. NVS itself would take such a sector
// for a corrupt page, return ESP_OK and leave its bytes until it needs the page, so it is looked for here.
static bool foreignBytes(const esp_partition_t* cd) {
  for (uint32_t at = stores::LOG_BYTES; at < cd->size; at += stores::PAGE) {   // a flash sector, an NVS page
    uint32_t w = 0;
    if (esp_partition_read(cd, at, &w, sizeof w) != ESP_OK) return false;   // in doubt: never erase
    if ((w & 0xfffffff0u) != 0xfffffff0u && w) return true;
  }
  return false;
}
bool openNvs2() {
  const esp_partition_t* cd = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_COREDUMP, nullptr);
  if (!cd || cd->size != stores::LOG_BYTES + stores::NVS2_BYTES) return false;   // another table: no second store
  g_nvs2 = *cd;
  g_nvs2.subtype = ESP_PARTITION_SUBTYPE_DATA_NVS;
  g_nvs2.address = cd->address + stores::LOG_BYTES;
  g_nvs2.size = stores::NVS2_BYTES;
  strlcpy(g_nvs2.label, "nvs2", sizeof g_nvs2.label);
  if (foreignBytes(cd)) {
    // The first boot of the split: the whole partition was the telemetry log. Erased whole, once: the log's lower half
    // too, so its restore never meets a ring cut in two (events whose 'sent' mark was in the upper half would go again)
    // and no old event stays on flash past an Off. At most one batch of unsent events is lost. Before net.cpp opens the
    // log: setup() calls this first. A real nvs2 never has such bytes, so this never erases a kid's save.
    Serial.println("[nvs2] the old telemetry log is there: erasing the coredump partition once");
    if (esp_partition_erase_range(cd, 0, cd->size) != ESP_OK) return false;
  }
  // Any error (a newer NVS format after a rollback, no free page) leaves nvs2 shut, never erased: its loads say
  // unreadable, its saves fail, and what it holds is still there for a newer build or a backup.
  const esp_err_t e = nvs_flash_init_partition_ptr(&g_nvs2);
  if (e != ESP_OK) Serial.printf("[nvs2] not opened: %s\n", esp_err_to_name(e));
  return e == ESP_OK;
}
// The store a namespace is in. Unopened, nvs2's namespaces fail to open: a load says unreadable, a save fails.
static const char* part(const char* ns) { return stores::second(ns) ? "nvs2" : NVS_DEFAULT_PART_NAME; }

// A namespace open for writing (created if missing) until the end of the call; saves come at most every few seconds, so
// the open is cheap. NVS itself, not Arduino's Preferences: that logs an open's error by a table that ends before
// NO_FREE_PAGES and NEW_VERSION_FOUND, so with a store that stays shut the first save crashed every boot.
struct Writer {
  nvs_handle_t h = 0;
  const bool ok;
  explicit Writer(const char* ns) : ok(nvs_open_from_partition(part(ns), ns, NVS_READWRITE, &h) == ESP_OK) {}
  ~Writer() { if (ok) nvs_close(h); }
  bool keep(esp_err_t e) { return e == ESP_OK && nvs_commit(h) == ESP_OK; }
};
bool saveBlob(const char* ns, const char* key, const void* d, size_t n) { Writer w(ns); return w.ok && w.keep(nvs_set_blob(w.h, key, d, n)); }
// A key that is not there and a read that failed are told apart (Preferences answers 0 for both):
// a kid's record that could not be read must not look free (shell::loadRetry).
size_t loadBlob(const char* ns, const char* key, void* d, size_t n, bool* failed) {
  nvs_handle_t h; size_t have = 0;
  esp_err_t e = nvs_open_from_partition(part(ns), ns, NVS_READONLY, &h);   // a namespace never written: not found
  if (e == ESP_OK) {
    e = nvs_get_blob(h, key, nullptr, &have);
    if (e == ESP_OK && have && have <= n) e = nvs_get_blob(h, key, d, &have);
    nvs_close(h);
  }
  if (failed) *failed = e != ESP_OK && e != ESP_ERR_NVS_NOT_FOUND;
  return e == ESP_OK && have <= n ? have : 0;   // bigger than the buffer: not loaded at all, as before
}
void eraseBlob(const char* ns, const char* key) { Writer w(ns); if (w.ok) w.keep(nvs_erase_key(w.h, key)); }
void eraseNamespace(const char* ns) { Writer w(ns); if (w.ok) w.keep(nvs_erase_all(w.h)); }
static esp_err_t g_nvsInit = ESP_OK;
int nvsInit() { return g_nvsInit; }
uint32_t freeHeap() { return (uint32_t)ESP.getFreeHeap(); }

// ---- microSD (1-bit SDMMC; pins from the Waveshare wiki's table, not their demo code) ----
// CLK and CMD are GPIO2/GPIO1, the ST7701's SPI during init and sleep. Between commands, with the panel's CS
// (expander P2) held high it ignores the card's traffic. D3 is expander P3, held high since init(), so the card starts
// in SD mode rather than SPI.
static const int PIN_SD_CLK = PIN_LCD_SPI_CLK, PIN_SD_CMD = PIN_LCD_SPI_MOSI, PIN_SD_D0 = 42;
bool mountSd() { return SD_MMC.setPins(PIN_SD_CLK, PIN_SD_CMD, PIN_SD_D0) && SD_MMC.begin("/sdcard", true); }

// ---- crash breadcrumb (crumb.h) ----
RTC_NOINIT_ATTR static crumb::Record g_crumbRtc;
__NOINIT_ATTR static crumb::Record g_crumbRam;   // a second copy: a `wdt` reset came back without the RTC one (crumb.h)
static crumb::Record* const CRUMBS[] = {&g_crumbRtc, &g_crumbRam};
static crumb::Seen g_seen;
static bool g_hadCrumb = false;
void stage(crumb::Stage s) { const uint32_t ms = millis(); for (auto* r : CRUMBS) { r->stage = s; r->stageMs = ms; } }
uint8_t IRAM_ATTR stageNow() { return g_crumbRam.stage; }
void job(uint8_t j) { for (auto* r : CRUMBS) r->job = j; }
void screen(const char* name) {
  static const char* last = nullptr;
  if (name == last) return;
  last = name;
  for (auto* r : CRUMBS) crumb::copyName(r->screen, name);
}
const crumb::Seen* lastCrash() { return g_hadCrumb ? &g_seen : nullptr; }

void init() {
  g_hadCrumb = crumb::take(g_crumbRtc, g_crumbRam, g_seen);   // first: nothing has written a stage yet
  stage(crumb::ST_SETUP);
  // initArduino() opened nvs before setup() and kept no answer: asked again only when it is still shut (no erase here).
  nvs_stats_t st;
  if (nvs_get_stats(nullptr, &st) == ESP_ERR_NVS_NOT_INITIALIZED) g_nvsInit = nvs_flash_init();
  if (g_nvsInit != ESP_OK) Serial.printf("[nvs] not opened: %s; saves are off, nothing erased\n", esp_err_to_name(g_nvsInit));
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000);
  uint8_t cfg = 0x00; i2cWrite(EXP_ADDR, EXP_CFG, &cfg, 1);   // all expander pins output
  g_expOut = (uint8_t)((1 << EX_LCD_RST) | (1 << EX_TP_RST) | (1 << EX_LCD_CS) | (1 << EX_SD_CS));  // buzzer off
  i2cWrite(EXP_ADDR, EXP_OUT, &g_expOut, 1);
  pinMode(PIN_TP_INT, INPUT_PULLUP);
  ledcAttach(PIN_BL, 20000, 10); setBacklight(0);
  lcdInitPanel();
  // touch reset + disable auto-sleep
  expSet(EX_TP_RST, false); delay(10); expSet(EX_TP_RST, true); delay(60);
  uint8_t noSleep = 0xFF; i2cWrite(TP_ADDR, 0xFE, &noSleep, 1);
  imuInit();
  // The backlight stays off: the loop lights it at the saved brightness once a frame is on the glass (main.cpp).
}
}  // namespace board

// The task watchdog's ISR calls this (a weak hook in ESP-IDF) just before its panic: which task each core was running.
// ISR-safe calls only; the names stay in the records through the reset.
extern "C" void esp_task_wdt_isr_user_handler(void) {
  for (auto* r : board::CRUMBS) {
    for (int c = 0; c < 2; c++) crumb::copyName(r->core[c], pcTaskGetName(xTaskGetCurrentTaskHandleForCore(c)));
    r->firedMs = millis();
    r->fired = 1;
  }
}

// A crash writes no core dump (the framework's is on, into the coredump partition from its start): one bigger than the
// log's half would erase into nvs2. Nothing reads dumps anyway; a crash is the telemetry `crashed` event (net.cpp).
// Linked in by -Wl,--wrap=esp_core_dump_write (platformio.ini); the panic handler goes on to its reboot.
extern "C" void __wrap_esp_core_dump_write(panic_info_t*) {}

// The firmware never wipes a save store on its own. The pinned core's initArduino() erases the whole nvs partition
// before setup() when nvs_flash_init() answers NO_FREE_PAGES or NEW_VERSION_FOUND (platform/waveshare-round.ini), and
// nvs_flash_erase() does the same: each is one erase of more than a page of an NVS partition, which NVS itself never
// asks for (it erases a page at a time). That erase is refused here, for nvs and nvs2 alike: the store stays shut and
// its bytes stay (board::nvsInit). RESET clears namespaces (nvs_erase_all) and openNvs2's one-time erase is of the
// coredump partition, so neither comes here. esp_rom_printf: this can run before Serial exists.
// Linked in by -Wl,--wrap=esp_partition_erase_range (platformio.ini); without the flag __real_ is undefined and the
// link fails, so the guard cannot drop out unnoticed.
extern "C" esp_err_t __real_esp_partition_erase_range(const esp_partition_t* p, size_t at, size_t n);
extern "C" esp_err_t __wrap_esp_partition_erase_range(const esp_partition_t* p, size_t at, size_t n) {
  if (p && stores::wipes(p->type == ESP_PARTITION_TYPE_DATA && p->subtype == ESP_PARTITION_SUBTYPE_DATA_NVS, n)) {
    esp_rom_printf("[nvs] refused to erase %s\n", p->label);
    return ESP_ERR_NOT_ALLOWED;
  }
  return __real_esp_partition_erase_range(p, at, n);
}
