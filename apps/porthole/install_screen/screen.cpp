// The picture on the glass while the website installs Porthole over USB. Porthole is not running then: the chip runs
// esptool's flasher from RAM. The website loads this program into RAM the flasher leaves alone and calls it through the
// flasher. It starts the panel, leaves the picture to the DMA engine and returns. The backlight stays off: the website
// lights it once the person has agreed to install. Nothing here touches flash.
// The timings are the board layer's (firmware/board.cpp).
#include "picture.h"
#include "firmware/panel.h"
#include "esp_rom_gpio.h"
#include "esp_rom_sys.h"
#include "hal/dma_types.h"
#include "hal/gdma_ll.h"
#include "hal/gpio_ll.h"
#include "hal/lcd_ll.h"
#include "soc/gdma_channel.h"
#include "soc/gpio_sig_map.h"
#include <initializer_list>

using install_screen::Picture;
using namespace board;

namespace {
constexpr uint8_t LCD_RST = 1 << EX_LCD_RST, TP_RST = 1 << EX_TP_RST, LCD_CS = 1 << EX_LCD_CS, SD_CS = 1 << EX_SD_CS;
constexpr int DMA = 0;

Picture picture;
dma_descriptor_t list[Picture::H];
volatile uint32_t status;

void out(int pin, bool high) { gpio_ll_set_level(&GPIO, (gpio_num_t)pin, high); }

// ---- I2C by hand. Never waits for a chip, so a board without these ends quickly.
void sda(bool high) { out(PIN_I2C_SDA, high); esp_rom_delay_us(3); }
void scl(bool high) { out(PIN_I2C_SCL, high); esp_rom_delay_us(3); }
void i2cStart() { sda(true); scl(true); sda(false); scl(false); }
void i2cStop() { sda(false); scl(true); sda(true); }
bool i2cWrite(uint8_t byte) {   // true when a chip answered
  for (int bit = 7; bit >= 0; bit--) { sda(byte >> bit & 1); scl(true); scl(false); }
  sda(true); scl(true);
  const bool answered = !gpio_ll_get_level(&GPIO, (gpio_num_t)PIN_I2C_SDA);
  scl(false);
  return answered;
}
uint8_t i2cReadLast() {
  uint8_t byte = 0;
  sda(true);
  for (int bit = 0; bit < 8; bit++) { scl(true); byte = (uint8_t)(byte << 1 | gpio_ll_get_level(&GPIO, (gpio_num_t)PIN_I2C_SDA)); scl(false); }
  scl(true); scl(false);   // no answer: that was the last byte
  return byte;
}
void i2cInit() {
  for (int pin : {PIN_I2C_SDA, PIN_I2C_SCL}) {
    esp_rom_gpio_pad_select_gpio(pin);
    out(pin, true);
    gpio_ll_od_enable(&GPIO, (gpio_num_t)pin);
    gpio_ll_pullup_en(&GPIO, (gpio_num_t)pin);
    gpio_ll_input_enable(&GPIO, (gpio_num_t)pin);
    esp_rom_gpio_connect_out_signal(pin, SIG_GPIO_OUT_IDX, false, false);
    gpio_ll_output_enable(&GPIO, (gpio_num_t)pin);
  }
  for (int i = 0; i < 9; i++) { scl(false); scl(true); }   // the reset may have cut a chip off mid-byte
  i2cStop();
}
bool there(uint8_t address) { i2cStart(); const bool answered = i2cWrite((uint8_t)(address << 1)); i2cStop(); return answered; }
bool motionChip(uint8_t address) {   // a QMI8658 says 5 in its register 0
  i2cStart();
  const bool answered = i2cWrite((uint8_t)(address << 1)) && i2cWrite(0);
  i2cStart();
  const bool ours = answered && i2cWrite((uint8_t)(address << 1 | 1)) && i2cReadLast() == 5;
  i2cStop();
  return ours;
}
void expander(uint8_t reg, uint8_t value) {
  i2cStart(); i2cWrite(EXP_ADDR << 1); i2cWrite(reg); i2cWrite(value); i2cStop();
}

// ---- the panel
void output(int pin) {
  esp_rom_gpio_pad_select_gpio(pin);
  out(pin, false);
  esp_rom_gpio_connect_out_signal(pin, SIG_GPIO_OUT_IDX, false, false);
  gpio_ll_output_enable(&GPIO, (gpio_num_t)pin);
}
void spi(int word) {   // nine bits: data or command, then the byte
  for (int bit = 8; bit >= 0; bit--) { out(PIN_LCD_SPI_MOSI, word >> bit & 1); out(PIN_LCD_SPI_CLK, true); out(PIN_LCD_SPI_CLK, false); }
}
void ms(uint32_t n) { esp_rom_delay_us(n * 1000); }
void startPanel() {
  constexpr uint8_t IDLE = LCD_RST | TP_RST | LCD_CS | SD_CS;
  expander(EXP_OUT, IDLE & ~LCD_RST);   // the levels before the pins become outputs: the buzzer must not chirp
  expander(EXP_CFG, 0); ms(10);
  expander(EXP_OUT, IDLE); ms(50);
  output(PIN_LCD_SPI_CLK); output(PIN_LCD_SPI_MOSI);
  expander(EXP_OUT, IDLE & ~LCD_CS);
  for (size_t i = 0; i < sizeof ST7701_INIT;) {
    spi(ST7701_INIT[i++]);
    for (int n = ST7701_INIT[i++]; n > 0; n--) spi(0x100 | ST7701_INIT[i++]);
  }
  spi(0x11); ms(120); spi(0x20); ms(20); spi(0x29); ms(20);
  expander(EXP_OUT, IDLE);
  for (int pin : {PIN_LCD_SPI_CLK, PIN_LCD_SPI_MOSI}) gpio_ll_output_disable(&GPIO, (gpio_num_t)pin);   // the SD card's wires
}

void drawPicture() {
  __builtin_memset(&picture, 0, sizeof picture);
  picture.draw();
  for (int y = 0; y < Picture::H; y++) {
    dma_descriptor_t& d = list[y];
    d = {};
    d.dw0.size = d.dw0.length = Picture::W * 2;
    d.dw0.owner = DMA_DESCRIPTOR_BUFFER_OWNER_DMA;
    d.buffer = (void*)picture.row(y);
    d.next = &list[(y + 1) % Picture::H];   // a circle, so the DMA engine never needs the processor
  }
}

void startScan() {
  [[maybe_unused]] int __DECLARE_RCC_ATOMIC_ENV = 0, __DECLARE_RCC_RC_ATOMIC_ENV = 0;
  gdma_ll_enable_bus_clock(0, true); gdma_ll_reset_register(0);
  gdma_ll_force_enable_reg_clock(&GDMA, true);
  gdma_ll_tx_reset_channel(&GDMA, DMA);
  gdma_ll_tx_enable_data_burst(&GDMA, DMA, true); gdma_ll_tx_enable_descriptor_burst(&GDMA, DMA, true);
  gdma_ll_tx_connect_to_periph(&GDMA, DMA, GDMA_TRIG_PERIPH_LCD, SOC_GDMA_TRIG_PERIPH_LCD0);
  gdma_ll_tx_set_desc_addr(&GDMA, DMA, (uint32_t)list);

  lcd_cam_dev_t* lcd = &LCD_CAM;
  lcd_ll_enable_bus_clock(0, true); lcd_ll_reset_register(0);
  lcd_ll_enable_clock(lcd, true);
  lcd_ll_select_clk_src(lcd, LCD_CLK_SRC_XTAL);   // the flasher changes the processor's clock, never the crystal's
  lcd_ll_set_group_clock_coeff(lcd, 3, 1, 0);     // 13.3 MHz: 49 frames a second
  lcd_ll_set_pixel_clock_prescale(lcd, 1);
  lcd_ll_set_clock_idle_level(lcd, false); lcd_ll_set_pixel_clock_edge(lcd, false);
  lcd_ll_stop(lcd); lcd_ll_reset(lcd); lcd_ll_fifo_reset(lcd);
  lcd_ll_enable_interrupt(lcd, LCD_LL_EVENT_VSYNC_END, false);
  lcd_ll_enable_rgb_yuv_convert(lcd, false);
  lcd_ll_enable_rgb_mode(lcd, true);
  lcd_ll_set_data_wire_width(lcd, 16); lcd_ll_set_dma_read_stride(lcd, 16);
  lcd_ll_set_phase_cycles(lcd, 0, 0, 1);
  lcd_ll_enable_output_always_on(lcd, true);
  lcd_ll_set_idle_level(lcd, true, true, false);
  lcd_ll_set_blank_cycles(lcd, 1, 1);
  lcd_ll_set_horizontal_timing(lcd, 8, 10, Picture::W, 50);
  lcd_ll_set_vertical_timing(lcd, 3, 8, Picture::H, 8);
  lcd_ll_enable_output_hsync_in_porch_region(lcd, true); lcd_ll_set_hsync_position(lcd, 0);
  lcd_ll_enable_auto_next_frame(lcd, true);

  struct { int pin, signal; } const control[] = {
    {PIN_HSYNC, LCD_H_SYNC_IDX}, {PIN_VSYNC, LCD_V_SYNC_IDX}, {PIN_DE, LCD_H_ENABLE_IDX}, {PIN_PCLK, LCD_PCLK_IDX}};
  for (auto [pin, signal] : control) { output(pin); esp_rom_gpio_connect_out_signal(pin, signal, false, false); }
  for (int i = 0; i < 16; i++) { output(PIN_DATA[i]); esp_rom_gpio_connect_out_signal(PIN_DATA[i], LCD_DATA_OUT0_IDX + i, false, false); }

  gdma_ll_tx_start(&GDMA, DMA); esp_rom_delay_us(1); lcd_ll_start(lcd);
}

// Called by the flasher as a plain function, and returns to it.
extern "C" void showInstall() {
  status = install_screen::NOT_RUN;
  i2cInit();
  if (!there(EXP_ADDR) || !there(RTC_ADDR) || !(motionChip(0x6B) || motionChip(0x6A))) {
    status = install_screen::OTHER_BOARD;
    return;
  }
  output(PIN_BL);
  drawPicture();
  startPanel();
  startScan();
  status = install_screen::SHOWN;
}
}  // namespace

extern "C" const install_screen::Header HEADER;
__attribute__((section(".header"), used)) const install_screen::Header HEADER = {
  install_screen::MAGIC, (uint32_t)&showInstall, (uint32_t)&status, (uint32_t)&picture.bar[Picture::BAR_X], Picture::BAR_WORDS};
