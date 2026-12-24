// The PN532 NFC reader (a HiLetgo V3 class module, switches set to I2C) on the board's I2C header: SDA GPIO15, SCL
// GPIO7, address 0x24, the bus touch, the IMU, the RTC and the expander share. Every call does at most one short
// transfer and comes back; an answer the chip has not finished is collected on a later call, so no frame waits on it.
// Main loop only (Wire is not shared across cores). Read by os/spool_scanner.h's Scanner; board::init() first.
#pragma once
#include "spool_scanner.h"

namespace pn532 {

// At boot: does a PN532 answer at 0x24? Then it is set up (normal mode, few retries) and the Spools app shows.
// Waits at most ~150 ms.
bool probe();

class Reader final : public spool::Reader {
 public:
  spool::Poll find(spool::Tag& t) override;
  spool::Poll read(uint8_t block, const uint8_t key[bambu::KEY], uint8_t out[16]) override;
  void idle() override;
};

}  // namespace pn532
