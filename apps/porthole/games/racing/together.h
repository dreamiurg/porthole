// Rally together: up to four kids race the same race on Portholes near each other (AGENTS.md, Together). Like
// friends at an arcade: while Rally's track cards are open, a board shows the faces of the boards near it and Race!;
// everyone who taps it within a few seconds is in (os/api/party.h: the lobby, the lock, the host). Locked, each board sends
// its whole state as one small payload (Wire) about 20 times a second, so a lost one changes nothing. The host (the
// race's lowest address still there) runs the rivals and sends them along; the others drive their own cars and show
// the host's rivals. What goes over the air: the profile's name and avatar (the party's), the levels, the car's place
// on the track, and nothing else about the kid (AGENTS.md rule 4).
#pragma once
#include <stdint.h>
#include "party.h"
#include "track.h"
#include "tune.h"

namespace racing::together {
constexpr uint32_t MAGIC = 0x33594C52;   // "RLY3"
constexpr uint8_t VERSION = 5;   // 5: a late host stays in and another board starts the race (Stage::Late)
// Rally's id in the party's frames: Rally in the high nibble, its Wire version in the low, so boards on different Rally
// versions never meet in the lobby (0.45.9 sent 1 with Wire version 2).
constexpr uint8_t GAME = 0x10 | VERSION;
static_assert(VERSION < 16, "the version fits GAME's low nibble");
constexpr uint32_t NOTICE_MS = 4000, GUESS_MS = 300;   // GUESS_MS: a car carried on between frames, then frozen
constexpr float BLEND = 0.3f;            // a host frame closes this share of a rival's gap on a guest: ~0.5 s at 20 Hz
constexpr float FIX_M = 2;               // a friend's car on the screen closes at most this much of its gap a frame
constexpr float RIVAL_FIX_M = 15;        // a rival closes at most this much a host frame (a split healed: far apart)
constexpr uint32_t READY_WAIT_MS = 30000;   // a kid whose grip is not set this long after another's is left out
constexpr uint32_t START_BY_MS = 5000;   // a race due (all ready, or two after READY_WAIT_MS) this long and none came: give up
constexpr int FIELD = 5;                 // kids plus rivals, always
constexpr int PAUSES = 2;                  // pause holds a kid gets each race (losing the grip always pauses)
constexpr uint32_t HOLD_ALL_MS = 10000;    // the others wait this long for a kid who paused, then race on
constexpr int STARS = 2, STAR_RACES = 5;   // stars for each finish together, for the first STAR_RACES a day
// The tailwind: a kid behind the leading kid gets up to TAILWIND more top speed, from WIND_FROM_S s behind, full at
// WIND_FULL_S s.
constexpr float TAILWIND = 0.08f, WIND_FROM_S = 1, WIND_FULL_S = 5;

// What a board is doing, as the others see it. Late: on Results, its kid did not tap Again in time, and another board
// starts the next race.
enum class Stage : uint8_t { Idle, Grip, Ready, Race, Done, Late };

// finishMs: when it crossed the line on the race clock of the board that runs it (ms since its GO, holds included).
struct Bot { float dist, x, vx, speed; uint32_t finishMs; uint16_t boostMs, airMs; uint8_t finished, pad[3]; };
struct Wire {
  uint32_t magic;
  uint8_t version, stage, track, paused;   // track: the last one this kid picked (the first kid in's is raced)
  uint32_t seed;           // the host's race: seed, level and track, the same field on every board
  uint8_t raceId;
  uint8_t racers;          // the host's: the member slots (bits) in this race
  uint16_t seq;            // counts up each frame the board fills: one heard late, after a newer one, is stale
  int8_t level[TRACKS];    // the level each track would race at for this kid: the rivals race at the weakest kid's
  int8_t raceLevel;
  uint8_t hits[CARS - 1];  // this kid's rockets that found each rival this race, counted up (the host applies them)
  float dist, x, speed;
  // Each member's finish (by party slot) as its own board timed it on its race clock (ms since the host's GO reached
  // it, holds included), passed on by every board that heard it: 0 not yet. Every board ranks from these same numbers.
  uint32_t line[party::MAX];
  Bot bot[CARS - 1];       // the host's rivals
};
static_assert(sizeof(Bot) == 28 && sizeof(Wire) == 136, "the wire layout: every end is little-endian 32-bit");
static_assert(sizeof(Wire) <= party::PAYLOAD, "one party payload");
static_assert(FIELD - 2 == CARS - 1 && FIELD - party::MAX == 1, "two kids race three rivals, four kids one");

// The rivals in a race of `kids`: the field stays five.
constexpr int rivalsFor(int kids) { return FIELD - kids; }   // 2..4 kids: 3..1 rivals
// A payload from the air: this game's, this version, whole.
bool valid(const void* p, uint16_t len);
}  // namespace racing::together
