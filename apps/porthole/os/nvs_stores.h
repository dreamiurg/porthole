// Which NVS store a save namespace lives in. The board has two (partitions.csv): "nvs", the 20 KB partition every
// namespace that shipped before the split is in, and "nvs2", the coredump partition's upper 32 KB, opened by
// firmware/board.cpp; the partition's lower 32 KB is telemetry's flash log (os/telemetry_log.cpp). board::saveBlob,
// loadBlob and erase go by this list; host/test_nvs_budget.cpp and the power chaos (host/power.h) count by it.
// A namespace's store is chosen once, like its name: only a new namespace goes in NVS2, appended, never moved after it
// shipped (its saves would be left behind in the other store).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace stores {
constexpr uint32_t LOG_BYTES = 0x8000, NVS2_BYTES = 0x8000;   // the coredump partition (64 KB): the log, then nvs2
static_assert(LOG_BYTES + NVS2_BYTES == 0x10000, "partitions.csv's coredump size");

// The namespaces in nvs2. "nvs2probe": the serial N command's test key (firmware/main.cpp), for the board check.
// "rimshot": Rimshot's best score per player. "parrot": Pets Club's parrot, one blob a kid (its App::sideStore).
// "spools": the Spools app's scan log (os/spool_scanner.h). "spoolkey": the salt of the Bambu tags' keys, set over serial.
// "howto": what each kid has finished and when they last opened each game, for the how-to card (shell/teach.h).
// "device": device-wide switches added after the split (Settings > Device 3/3's "Sleep face down").
// "windup": Windup's solved levels and gold keys per player.
// "dawn": Dawn's chapter progress per player.
// "island": The Wrong Island chapter and puzzles per player.
// "whereabouts": Whereabouts' passport per player.
// "playlog": active play time per player.
// "fifty": Fifty's plate wall per player.
// "lemon": Lemon Lane's cart and progress per player.
// "goldwake": a voyage per player. "howto2": teaching rows for game ids above 24.
constexpr const char* NVS2[] = {"nvs2probe", "rimshot", "parrot", "spools", "spoolkey", "howto", "device", "windup", "dawn", "island", "whereabouts", "fifty", "playlog", "lemon", "goldwake", "howto2"};
inline bool second(const char* ns) {
  for (const char* n : NVS2)
    if (!strcmp(n, ns)) return true;
  return false;
}

// An erase the board refuses (firmware/board.cpp): more than one page of an NVS partition. NVS erases a page at a time;
// a bigger erase is a wipe (nvs_flash_erase, or the Arduino core's at boot) and would take every kid's saves.
constexpr uint32_t PAGE = 4096;
constexpr bool wipes(bool nvsPartition, size_t bytes) { return nvsPartition && bytes > PAGE; }
}  // namespace stores
