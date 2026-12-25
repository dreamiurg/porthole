// The handheld's controller: reads a stick and two buttons, answers the puck over I2C. Wiring and protocol: README.md.
#include <Arduino.h>
#include "driver/gpio.h"
#include "driver/i2c_slave.h"
#include "esp_sleep.h"
#include "hal/i2c_ll.h"
#include "stick.h"

static const int PIN_X = 0, PIN_Y = 1, PIN_LEFT = 3, PIN_RIGHT = 4, PIN_SDA = 6, PIN_SCL = 7;
// Change a sign if pushing the stick right or toward the player does not print a positive number.
static const int SIGN_X = 1, SIGN_Y = 1;

static handheld::Axis g_x, g_y;
static bool g_i2c = false, g_watching = false;

// The chip answers from its transmit FIFO by itself. Clock stretching is off: the puck's touch screen is on the same
// two wires, and a slow or crashed controller must not hold them.
static bool startI2c() {
  i2c_slave_config_t cfg = {};
  cfg.i2c_port = I2C_NUM_0;
  cfg.sda_io_num = (gpio_num_t)PIN_SDA; cfg.scl_io_num = (gpio_num_t)PIN_SCL;
  cfg.clk_source = I2C_CLK_SRC_DEFAULT;
  cfg.send_buf_depth = 32;
  cfg.slave_addr = handheld::ADDRESS; cfg.addr_bit_len = I2C_ADDR_BIT_LEN_7;
  cfg.flags.stretch_en = 0;
  i2c_slave_dev_handle_t dev;
  return i2c_new_slave_device(&cfg, &dev) == ESP_OK;
}

// Replace what the FIFO holds with the newest frame, between transfers. The driver's own transmit call only queues
// behind older bytes, and one read cut short would shift every frame after it. A transfer that starts just after the
// check spends 22 us on its address first; the refill takes a few. Busy for BUSY_MS is a lost STOP, not a transfer.
static void offer(const handheld::Sample& s) {
  static const uint32_t BUSY_MS = 50;
  static uint32_t last = 0;
  static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  uint8_t f[handheld::FRAME];
  handheld::pack(s, f);
  i2c_dev_t* hw = I2C_LL_GET_HW(0);
  portENTER_CRITICAL(&mux);
  if (!i2c_ll_is_bus_busy(hw) || millis() - last > BUSY_MS) {
    i2c_ll_txfifo_rst(hw);
    i2c_ll_write_txfifo(hw, f, sizeof f);
    last = millis();
  }
  portEXIT_CRITICAL(&mux);
}

// The puck's battery feeds this board even while the puck sleeps. A puck that is awake talks to its touch screen many
// times a second, so a data line quiet for QUIET_MS means it sleeps, and so do we. Its first word to any chip pulls the
// line low and wakes us: this needs nothing from the puck, and a lost message cannot leave us running.
static const uint32_t QUIET_MS = 5000;   // also the time a computer has to show up on USB after power-on
static volatile bool g_talk = true;
static void onTalk(void*) {   // one interrupt per loop, not one per bit
  gpio_intr_disable((gpio_num_t)PIN_SDA);
  g_talk = true;
}
static bool watchBus() {
  const gpio_num_t sda = (gpio_num_t)PIN_SDA;
  return gpio_wakeup_enable(sda, GPIO_INTR_LOW_LEVEL) == ESP_OK && esp_sleep_enable_gpio_wakeup() == ESP_OK &&
         gpio_set_intr_type(sda, GPIO_INTR_LOW_LEVEL) == ESP_OK && gpio_install_isr_service(0) == ESP_OK &&
         gpio_isr_handler_add(sda, onTalk, nullptr) == ESP_OK;
}
static void sleepWithPuck() {
  static uint32_t last = 0;
  if (g_talk) { g_talk = false; last = millis(); gpio_intr_enable((gpio_num_t)PIN_SDA); }
  if (Serial.isPlugged()) last = millis();   // on the bench: sleep would drop the USB port
  if (millis() - last < QUIET_MS) return;
  esp_light_sleep_start();
  last = millis();
}

static int millivolts(int pin) {   // averaged: one reading of this converter wanders by tens of mV
  uint32_t sum = 0;
  for (int i = 0; i < 8; i++) sum += analogReadMilliVolts(pin);
  return (int)(sum / 8);
}

void setup() {
  setCpuFrequencyMhz(80);   // the puck's battery feeds this board; the radio is never started
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);   // no computer listening: never wait for one
  pinMode(PIN_LEFT, INPUT_PULLUP); pinMode(PIN_RIGHT, INPUT_PULLUP);
  g_i2c = startI2c();
  g_watching = g_i2c && watchBus();   // after the driver, which sets the pin up
}

void loop() {
  handheld::Sample s;
  const float x = g_x.read(millivolts(PIN_X)), y = g_y.read(millivolts(PIN_Y));
  if (g_x.ready() && g_y.ready()) handheld::shape(SIGN_X * x, SIGN_Y * y, s);
  s.buttons = (uint8_t)((digitalRead(PIN_LEFT) ? 0 : handheld::LEFT) | (digitalRead(PIN_RIGHT) ? 0 : handheld::RIGHT));
  if (g_i2c) offer(s);
  static uint32_t next = 0;
  if ((int32_t)(millis() - next) >= 0) {   // for the bench: what a puck would read
    next = millis() + 200;
    Serial.printf("[handheld] x=%d y=%d left=%d right=%d centred=%d i2c=%d\n", s.x, s.y, !!(s.buttons & handheld::LEFT),
                  !!(s.buttons & handheld::RIGHT), g_x.ready() && g_y.ready(), g_i2c);
  }
  if (g_watching) sleepWithPuck();   // unable to hear the puck: better awake than asleep for good
  delay(2);
}
