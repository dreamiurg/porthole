# The board

Every app targets one board, and only this board is supported: the flat
**Waveshare ESP32-S3-Touch-LCD-2.1**
([product page](https://www.waveshare.com/esp32-s3-touch-lcd-2.1.htm),
[wiki](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.1)). Porting to
other hardware is welcome; see [Other boards](#other-boards) below.

| Part | Detail |
| --- | --- |
| SoC | ESP32-S3R8: dual-core 240 MHz, 8 MB octal PSRAM, 16 MB flash |
| Display | 2.1" round IPS, 480x480, ST7701S driven as 16-bit RGB565 parallel |
| Touch | CST820 capacitive, I2C `0x15` |
| I/O expander | TCA9554, I2C `0x20` |
| Clock | PCF85063 RTC, I2C `0x51`, keeps time on the backup cell |
| Buzzer | Single-tone piezo on the expander. It is harsh: use it rarely. |
| USB | Two USB-C ports: "USB to UART" through a CH343 bridge (UART0), and the ESP32-S3's own USB (USB-Serial-JTAG, shows up as 303A:1001). Both flash; Porthole's console (`firmware/console.h`) logs to and reads commands from both |
| Radio | 2.4 GHz Wi-Fi (802.11 b/g/n) and Bluetooth 5 LE, onboard antenna |
| Motion | QMI8658 6-axis accelerometer and gyroscope, I2C `0x6B`; Porthole reads the accelerometer as gravity (`board::readAccel`) |
| Storage | microSD (TF) card slot, mounted as 1-bit SDMMC. The card must be FAT32. The Wrong Island keeps its picture pack on it; saves stay on the board, and every other game runs without a card. |
| Battery | MX1.25 header for a 3.7 V lithium cell, with a charging chip onboard |

Buy the flat version, `ESP32-S3-Touch-LCD-2.1`
([Amazon](https://www.amazon.com/dp/B0DDPQSKJD?tag=dreamiurg-20),
[Waveshare](https://www.waveshare.com/esp32-s3-touch-lcd-2.1.htm)). The
`ESP32-S3-Touch-LCD-2.1B` has curved 2.5D glass over the same size screen; no
app here has been tested on it. Round boards in other sizes won't run these apps.

Why this board works well for toys: the round screen feels like a toy, not a small phone; touch is the only
input, so it fits a case with no buttons; it has enough memory to double-buffer the full screen; a real-time
clock keeps time while it is off; and one USB-C cable gives power, flashing and the serial console.

The [hardware and assembly guide](https://porthole.games/hardware/) lists the battery and fasteners and shows how the handheld fits together. Parts on Amazon: [EEMB 103454 LiPo](https://www.amazon.com/dp/B08214DJLJ?tag=dreamiurg-20), [M3 heat-set inserts](https://www.amazon.com/dp/B0D5V3TZLB?tag=dreamiurg-20), [self-tapping screw kit](https://www.amazon.com/dp/B0H8CK9QVW?tag=dreamiurg-20), [insert pliers](https://www.amazon.com/dp/B08ZCCCV8V?tag=dreamiurg-20). The [puck](../hardware/puck/) and [steering wheel](../hardware/steering-wheel/) folders each contain a complete Bambu Studio project. The wheel project has a separate plate for each size.

## Other boards

The apps support one board only, and there is no plan to port them. To use another board, fork the repo and
ask Claude Code or Codex to adapt the code, starting from this page. Most board-specific code is in
`apps/porthole/firmware/board.cpp` and `platform/waveshare-round.ini`. A screen of a different size or shape
also needs new layouts, because the games are drawn for a 480x480 circle. If you make another board work,
send a pull request. If you are stuck, open an issue.

## Not used yet

Bluetooth LE is on the board but no app uses it yet: two devices near each other
could let pets meet, play together or trade stickers.

## Accessories

The board's 4-pin I2C socket (GND, 3V3, SCL, SDA) is the way in for extra hardware: no other pin is free. It is the same
bus as touch, so an accessory needs an address of its own (see the table above; `0x24` is the NFC reader's) and must
never hold a line. A [handheld controller](../accessories/handheld/) with a stick and two buttons is at `0x42`.

## Pins that matter

| Signal | Where |
| --- | --- |
| I2C SDA / SCL (touch, expander, RTC, motion) | GPIO15 / GPIO7 |
| ST7701 init SPI: CLK / MOSI | GPIO2 / GPIO1 (9-bit SPI) |
| ST7701 CS | expander P2 |
| LCD reset | expander P0 |
| Touch reset | expander P1 |
| Buzzer | expander P7 |
| Backlight | GPIO6 (LEDC PWM) |
| microSD CLK / CMD / D0 | GPIO2 / GPIO1 / GPIO42; D3 on expander P3, held high. CLK and CMD are the ST7701 SPI pins. |

The display comes up in two steps: an init sequence over 9-bit SPI, then the
RGB panel through ESP-IDF's `esp_lcd` RGB driver with frame buffers in PSRAM.
`apps/porthole/firmware/board.cpp` feeds the panel through internal SRAM bounce buffers, which the DMA engine refills from PSRAM, and waits for copy completion before reusing a framebuffer. The pinned driver and recovery fixes live in `firmware/vendor/rgb/` under that app, with provenance in its README. Healthy frames do not reset the DMA at each VSYNC. Update writes use a separate sparse SRAM scan-out so flash access cannot starve the panel.

## Toolchain

`platform/waveshare-round.ini` pins the PlatformIO platform (pioarduino 54.03.21,
Arduino-ESP32 3.x on ESP-IDF 5.4) and the board settings every app shares.
`platform/requirements.txt` pins PlatformIO Core 6.1.19 and the Python modules
that builder imports. Install them into a virtualenv or with pipx:

```sh
pip install -r platform/requirements.txt
```

PlatformIO auto-detects the serial port when one board is plugged in, on either USB-C port. Pass
`PORT=/dev/cu.usbmodemXXXX` or `/dev/cu.usbserial-XXXX` (macOS), or `PORT=/dev/ttyACM0` / `/dev/ttyUSB0` (Linux),
to pick one.

## Designing for a round screen

- The visible area is a circle. A rectangle that fits the 480x480 square can
  still lose its corners behind the bezel. Check every corner of every text box
  and button against the circle.
- There are no physical buttons. Every screen needs a visible way back.
- Fingers are big: aim for touch targets of at least 8 mm (72 physical px).

<sub>Some links here are Amazon affiliate links: same price for you, a little Claude and filament money for me. I appreciate it if you use them when you pick something up. Thank you!</sub>
