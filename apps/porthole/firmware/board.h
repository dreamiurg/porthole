// Waveshare ESP32-S3-Touch-LCD-2.1 board layer.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include "console.h"   // Serial on both USB-C ports
#include "touch_hold.h"   // board::Touch
#include "handheld.h"   // handheld::Link
#include "crumb.h"   // crumb::Record, crumb::Seen

namespace board {
constexpr int LCD_W = 480, LCD_H = 480;
constexpr int BOUNCE_ROWS = 10;   // in each of the two internal buffers the panel scans from

void init();
bool openNvs2();   // only after OTA acceptance: may migrate the older telemetry partition
// Where the board is (crumb.h), kept through a reset for the boot after a crash. stage(): the loop's phase; job(): the
// radio job on core 0 (crumb::NO_JOB when none); screen(): the shell's screen name, copied only when it changes.
void stage(crumb::Stage s);
uint8_t stageNow();   // safe in an interrupt
void job(uint8_t j);
void screen(const char* name);
// What the run before this boot left, taken in init(); nullptr after a power-on or with nothing kept.
const crumb::Seen* lastCrash();
// Upscale a 160x160 indexed frame 3x through pal565 into backBuffer(), rewriting only the rows that changed since that
// buffer last held one; presentHires() then shows it.
void expand(const uint8_t* fb160, const uint16_t* pal565);
// RGB565 apps render into backBuffer() (asking for it forgets what expand() left there); presentHires() waits for the
// driver's SRAM-copy fence before buffer reuse.
uint16_t* backBuffer();
void presentHires();
const uint16_t* frontBuffer();   // the frame on the glass (the serial frame dump)
// Explicit updates keep a small SRAM-backed progress display scanning while flash is unavailable.
struct UpdateProgress;
bool beginUpdateDisplay();   // false: leave normal display intact and do not start the update
void drawUpdateProgress(const board::UpdateProgress& progress);
bool hitUpdateCancel(int logicalX, int logicalY);
void endUpdateDisplay();

// The finger (board::Touch, physical pixels). One failed read keeps the last sample; see touch_hold.h.
Touch readTouch();
uint32_t touchMisses();   // failed touch reads since boot
uint32_t imuMisses();     // accelerometer reads since boot that failed or repeated the last sample exactly

// RTC: seconds since 1970-01-01 00:00 in *local* wall-clock terms (no timezone handling).
bool rtcValid();
uint32_t rtcNow();
void rtcSet(uint32_t localEpoch);

// Motion sensor (QMI8658 accelerometer). Gravity -- where things fall -- in milli-g in screen terms: +x toward the right
// edge, +y toward the bottom edge, +z out of the glass toward the viewer (upright: 0,1000,0; face up: 0,0,-1000).
// False, outputs untouched, when the chip is absent or the read fails. `raw`, if given, gets the chip's own axes (LSB).
bool readAccel(int16_t& gx, int16_t& gy, int16_t& gz, int16_t* raw = nullptr);

// The handheld controller on the I2C socket, if one is there: looks for it or reads it, at most one short transfer
// outside of errors. Once a frame, main loop only, like every use of Wire.
const handheld::Link& readHandheld(uint32_t ms);

void setBacklight(uint8_t percent);
// After flash writes, wait for the DMA restart and a full fresh scan before lighting a dark screen. False on timeout.
bool settlePanel();
// Light sleep with the panel asleep and its scan stopped, until a touch or a computer; then the panel scans again, still
// dark (the caller lights it through settlePanel()). Unmount SD before this call. Its shared pins are free to mount
// again on return.
enum class Woken : uint8_t { NOISE, TOUCH, SERIAL_LINE, USB };   // never returns NOISE: it sleeps on
Woken sleepUntilWoken();
// The battery's voltage in mV (GPIO4 behind a 1:3 divider on the cell's side of the power switch), 16 reads averaged.
// The only battery reading the board has: os/battery.h infers the rest.
uint16_t batteryMv();
bool usbHost();   // a computer on the ESP32-S3's own USB port (its SOFs), this instant: os/usb_host.h decides; the CH343 port can't be seen
void buzzer(bool on);

// NVS blobs addressed by (namespace, key). Namespaces are at most 15 chars, keys at most 15.
bool saveBlob(const char* ns, const char* key, const void* data, size_t len);
// 0 if missing, bigger than maxLen or unreadable; *failed: it could not be read (an NVS error other than not found)
size_t loadBlob(const char* ns, const char* key, void* data, size_t maxLen, bool* failed = nullptr);
void eraseBlob(const char* ns, const char* key);
void eraseNamespace(const char* ns);  // every key in ns; each blob call goes to the store os/nvs_stores.h puts ns in
// Why the nvs partition did not open at boot (an esp_err_t; 0: it did). Then it stays shut and is never erased: every
// load says unreadable, every save fails, and its bytes wait for a USB backup or a newer build (board.cpp). Serial S shows it.
int nvsInit();

// The optional microSD card (1-bit SDMMC), mounted at SD_MMC's "/sdcard". False with no card. Only after init().
bool mountSd();

uint32_t freeHeap();
}  // namespace board
