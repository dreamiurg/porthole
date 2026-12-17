// The serial console on both of the board's USB-C ports. The "USB to UART" port goes through the CH343 to UART0;
// the other is the ESP32-S3's own USB (USB-Serial-JTAG, CDC). Whichever one is plugged in, logs show up there and
// serial commands are read from it: every write goes to both, reads take whichever has bytes waiting.
//
// `Serial` is redefined to this console, so every Serial.print / readStringUntil / parseInt in the firmware (and
// tools/devctl.py on either port) keeps working unchanged. Arduino.h comes first: its own `#define Serial Serial0`
// runs once (pragma once), so the redefinition below sticks wherever this header is included.
#pragma once
#include <Arduino.h>
#include <HWCDC.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class Console : public Stream {
 public:
  void begin(unsigned long baud) {
    lock_ = xSemaphoreCreateRecursiveMutex();
    // UART0 has no TX buffer by default: a write waits on the wire (115200 baud: ~10 ms for a 120 B line, the trace's
    // every frame). A ring makes it a copy; only a burst over 2 KB waits.
    Serial0.setTxBufferSize(2048);
    Serial0.begin(baud);
    // Waits only while a write makes no progress, then drops output until a host reads again: a board on a USB port
    // with no terminal open stalls one write by this much, not every frame. Long enough for a frame dump to drain.
    usb_.setTxTimeoutMs(20);
    usb_.setTxBufferSize(4096);   // the default 256 B overflows mid-reply (an S answer is ~300 B) and drops bytes
    usb_.begin();
  }
  size_t write(uint8_t c) override { Hold h(*this); usb_.write(c); return Serial0.write(c); }
  size_t write(const uint8_t* b, size_t n) override { Hold h(*this); usb_.write(b, n); return Serial0.write(b, n); }
  int available() override { return Serial0.available() + usb_.available(); }
  int read() override { return Serial0.available() ? Serial0.read() : usb_.read(); }
  int peek() override { return Serial0.available() ? Serial0.peek() : usb_.peek(); }
  void flush() override { Serial0.flush(); usb_.flush(); }
  using Print::write;

  // Keeps other tasks' prints out of a run of writes (a frame dump, binary, for tools/devctl.py): they wait for it.
  struct Hold {
    Console& c;
    explicit Hold(Console& con) : c(con) { if (c.lock_) xSemaphoreTakeRecursive(c.lock_, portMAX_DELAY); }
    ~Hold() { if (c.lock_) xSemaphoreGiveRecursive(c.lock_); }
  };

 private:
  SemaphoreHandle_t lock_ = nullptr;
  HWCDC usb_;
};

inline Console console;

#undef Serial
#define Serial console
