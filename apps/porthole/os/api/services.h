/* The services a game reaches through the device: telemetry, the radio, Radar's feed, Kiwi's lines, the spool scanner,
 * the trace line and Island’s art pack, as one table of plain C functions. The shell hands it to the game in AppEnter::svc. Every entry works on
 * every build: where a board (or the sim, the tests, the browser) lacks the hardware, it says so or does nothing.
 *
 * Plain C, no C++ type in a signature, so a game built apart from the firmware could call it. New entries go at the
 * end only: `size` tells a game which ones there are. Anything else changes PT_API (README.md).
 * Main loop only. Drawing, tilt, saves and the lobby (party.h) are libraries a game compiles in, not services. */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "version.h"

#ifdef __cplusplus
extern "C" {
#endif

/* One property of an event: key is a string literal, str a short text, or NULL for the number num. */
struct pt_prop {
  const char* key;
  const char* str;
  int32_t num;
};

/* A round, race, match or level that ended (telemetry.h, Round, says what each field means). Zero is the usual. */
struct pt_round {
  const char* game;
  const char* result; /* "won", "lost" or "done" */
  int32_t level, secs, score;
  const struct pt_prop* more; /* the game's further props */
  int32_t n_more;
  uint8_t no_pause; /* nothing may come between this round and the next: a race together */
  uint8_t teach;    /* a teaching round */
};

/* An aircraft (air.h, Plane). kind is air::Kind. */
struct pt_plane {
  float east_km, north_km, track_deg;
  uint16_t knots;
  int32_t alt_ft; /* INT32_MIN when unknown */
  char call[9], route[8];
  uint8_t kind;
};
#define PT_MAX_PLANES 48
struct pt_sky {
  uint8_t state; /* air::State */
  uint32_t gen;  /* +1 on every good fetch */
  int32_t n;
  struct pt_plane planes[PT_MAX_PLANES];
};

/* What Kiwi is asked (lines.h, Ask). words may be NULL. */
struct pt_ask {
  const char* start;
  uint64_t seed;
  const char* const* words;
  int32_t n_words;
  int32_t max_tokens; /* 0: the usual 32 */
};

/* A spool in the scanner's log (os/spool_scanner.h, Spool, byte for byte). */
struct pt_spool {
  uint8_t uid[7], uid_len, tray[16];
  char type[16], material[8], material_id[8], variant_id[8], made[16];
  uint8_t rgba[4], rgba2[4];
  uint32_t seq, scanned;
  uint16_t weight, diameter, nozzle_min, nozzle_max, bed;
  uint8_t state, colors, reserved[4];
};

struct pt_services {
  uint32_t abi;  /* PT_API of the firmware */
  uint32_t size; /* sizeof(struct pt_services) of the firmware */

  /* Telemetry (telemetry.h). */
  void (*emit)(const char* name, const struct pt_prop* props, int32_t n);
  void (*round_finished)(const struct pt_round* round);
  uint32_t (*personal_period)(void);

  /* The radio between boards in one room (lan.h). radio_present is 0 where there is none: the rest then does nothing. */
  int32_t (*radio_present)(void);
  void (*radio_start)(void);
  void (*radio_stop)(void);
  int32_t (*radio_state)(void); /* lan::State */
  uint32_t (*radio_self)(void);
  void (*radio_send)(const void* data, size_t len, uint32_t to);
  size_t (*radio_recv)(void* buf, size_t cap, uint32_t* from);
  int32_t (*radio_rssi)(void);

  /* Aircraft around home (air.h). */
  void (*air_start)(float radius_km);
  void (*air_stop)(void);
  void (*air_read)(struct pt_sky* out);
  int32_t (*air_spot)(double* lat, double* lon); /* 0: no home set */

  /* Kiwi's lines (lines.h). */
  int32_t (*lines_ask)(const struct pt_ask* ask); /* 0: still busy, try again next frame */
  int32_t (*lines_state)(void);                   /* lines::State */
  const char* (*lines_line)(void);
  void (*lines_cancel)(void);
  void (*lines_stop)(void);

  /* The spool scanner (spools.h). spools_present is 0 on a board with no reader: the log is then empty. */
  int32_t (*spools_present)(void);
  void (*spools_open)(uint32_t ms);
  void (*spools_close)(void);
  void (*spools_update)(uint32_t ms, uint32_t now_sec);
  int32_t (*spools_status)(void); /* spool::Status */
  int32_t (*spools_replaced)(void);
  int32_t (*spools_again)(void);
  int32_t (*spools_has_salt)(void);
  int32_t (*spools_count)(void);
  int32_t (*spools_newest)(void);                          /* -1 when empty */
  int32_t (*spools_at)(int32_t i, struct pt_spool* out);   /* 0: no such spool, out untouched */
  int32_t (*spools_lan)(char* addr, size_t n);             /* spool::Lan */

  /* The one loan of internal RAM (fastmem.h), which leaves a wireless update its share. mem_take is NULL when there is
   * none to lend; back(owner) asks for the block home. */
  void* (*mem_take)(size_t n, void (*back)(void* owner), void* owner);
  void (*mem_give)(void* p);
  int32_t (*mem_spare)(size_t n); /* room for n more bytes, a task's stack */

  /* A game's per-frame trace on the serial line (trace.h). */
  int32_t (*trace_on)(void);
  void (*trace_set)(int32_t on);
  void (*trace_line)(const char* line);

  /* Island's read-only art pack (island.h). No path or filesystem access. One reader at a time.
   * manual: nonzero to skip the cache, set on return for the manually installed copy. */
  uint32_t (*island_run)(void);
  void* (*island_open)(int32_t* manual);
  int32_t (*island_size)(void* pack);  /* -1 on error */
  int32_t (*island_read)(void* pack, uint32_t offset, void* dst, uint32_t bytes);  /* 1 exact read, 0 error,
    * -1 pending: ask again (browser only, a board never returns it) */
  void (*island_close)(void* pack);
  int32_t (*island_status)(uint32_t* percent);  /* island::Media */
  void (*island_poll)(void);
  void (*island_repair)(void);
  int32_t (*island_cancel)(void);  /* 1 once it is safe to remove the card */
};

/* The table of this build (os/services.cpp), what AppEnter::svc is unless a test sets another. A game uses the svc it is
 * handed, never this, and never counts on AppEnter::svc's default: a game built apart from the firmware has only the
 * pointer it was given. */
const struct pt_services* pt_services_table(void);

#ifdef __cplusplus
}
#endif
