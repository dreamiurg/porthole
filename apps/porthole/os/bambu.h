// Bambu Lab spool tags: MIFARE Classic 1K, each sector's key A derived from the tag's UID with HKDF-SHA256, and what the
// readable blocks say (material, colours, weight, diameter, temperatures, production date, tray UID). The HKDF salt is
// Bambu's and is not in this repository: a board takes it once over serial (`spoolkey`, firmware/main.cpp) and keeps it
// in nvs2. Block layout from the public RFID-Tag-Guide (github.com/Bambu-Research-Group/RFID-Tag-Guide); no code from
// anywhere else. Pure, so the host tests run it. Used by os/spools.h.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace bambu {

constexpr int SALT = 16;     // bytes of the HKDF salt
constexpr int SECTORS = 16, KEY = 6;
// The blocks decode() reads, in reading order (sectors 0 to 4; a sector trailer is never read).
constexpr uint8_t BLOCKS[] = {1, 2, 4, 5, 6, 9, 12, 16};
constexpr int NBLOCKS = sizeof BLOCKS;

// SHA-256, HMAC-SHA256 and HKDF-SHA256 (RFC 6234, 2104, 5869): small and portable, the same code on the board and the
// host, so the tests check what ships.
void sha256(const uint8_t* data, size_t n, uint8_t out[32]);
void hmac(const uint8_t* key, size_t keyLen, const uint8_t* data, size_t n, uint8_t out[32]);
bool hkdf(const uint8_t* salt, size_t saltLen, const uint8_t* ikm, size_t ikmLen, const uint8_t* info, size_t infoLen,
          uint8_t* out, size_t outLen);   // false: outLen over 255 blocks

// Every sector's key A for a tag: HKDF(ikm = the UID, salt, info = "RFID-A\0"), 96 bytes cut into sixteen 6-byte keys.
void keys(const uint8_t* uid, int uidLen, const uint8_t salt[SALT], uint8_t out[SECTORS][KEY]);

// What a tag says, as decode() found it. Strings are the tag's ASCII, cut at the first NUL and kept printable.
struct Info {
  char type[17];        // block 4, the detailed type: "PLA Basic"
  char material[17];    // block 2, the filament type: "PLA"
  char materialId[9];   // block 1 bytes 8-15: "GFA00"
  char variantId[9];    // block 1 bytes 0-7: "A00-G1"
  char made[17];        // block 12, production date and time: "2022_10_15_09_36"
  uint8_t rgba[4];      // block 5 bytes 0-3
  uint8_t rgba2[4];     // block 16: a second colour, when colors is 2 or more
  uint8_t colors;       // 1, or block 16's count
  uint16_t weight;      // grams of filament, block 5 bytes 4-5
  uint16_t diameter;    // hundredths of a mm (175), from block 5's float at bytes 8-11
  uint16_t nozzleMin, nozzleMax, bed;   // degrees C, block 6
  uint8_t tray[16];     // block 9, the tray UID: the same on both of a spool's tags
};

// blocks[i] is block BLOCKS[i]. False when it does not read as a Bambu tag (no material and no tray UID).
bool decode(const uint8_t blocks[NBLOCKS][16], Info& out);

}  // namespace bambu
