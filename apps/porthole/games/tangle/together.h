// Tangle together: two to four boards near each other play one match, each player steering on their own board
// (games/tangle/AGENTS.md, Together). The lobby, the lock and the host are os/api/party.h's; this is Tangle's payload. Each
// board moves its own trail (and the host the bots too) and sends its newest points about 20 times a second, the last
// TAIL each time, so a few lost frames lose nothing; every other trail on a board is a puppet that goes where its
// board says. What goes over the air: the profile's name and avatar (the party's), the trails' points, the seats and
// the scores, and nothing else about the player (AGENTS.md rule 4).
#pragma once
#include <stdint.h>
#include "party.h"
#include "rules.h"

namespace tangle::together {
constexpr uint32_t MAGIC = 0x31474E54;   // "TNG1"
constexpr uint8_t VERSION = 2;   // 2: Stage::Again
// Tangle's id in the party's frames: Tangle in the high nibble (Rally's is 1), its Wire version in the low, so boards
// on different versions never meet in the lobby.
constexpr uint8_t GAME = 0x20 | VERSION;
static_assert(VERSION < 16, "the version fits GAME's low nibble");
constexpr int TAIL = 10;                 // points a track carries: 200 ms of a trail, sent every 50 ms
constexpr int TRACKS = 3;                // a board's own trail, and the host's bots (two boards: three tracks)
constexpr uint32_t QUIET_MS = 3000;      // a puppet with no word of its trail this long in a round is out here
constexpr uint32_t TAKE_MS = 500;        // a bot's is this much longer: its host is gone at DROP_MS, and the next one moves it on
// The lobby listens this long before its board is in: a board whose radio just started hears the others unlocked
// first, or a party that locks at once (four in) would be one it never saw gathering, and it would not take it.
constexpr uint32_t LOOK_MS = 1000;
constexpr uint32_t CALL_MS = 1000;       // the how-to card says a board is here (no name) this long, then only listens
constexpr uint32_t BRING_MS = 400;       // the host's Stage::Lobby on the air before it goes to the lobby
constexpr uint32_t LEFT_MS = 3000;       // "<NAME> LEFT  A BOT PLAYS" shows this long

// What a board is doing, as the others see it. The host's says where the match is.
// Again: on the Win page, AGAIN tapped (a guest's waits for the host's). Lobby: the host is off to the lobby, where a
// friend waits, and everyone comes (a board on older firmware reads it as Again, and follows once the lobby is on the air).
enum class Stage : uint8_t { Idle, Count, Play, Over, Win, Again, Lobby };
enum : uint8_t { ALIVE = 1, HOPPED = 2, AIR_SHIFT = 2 };   // a track's flags; above them its hop's airMs / 20

// One trail this board moves: its newest TAIL points, newest first, each x * 8 with the pen in the low bit and y * 8.
struct Track {
  uint8_t seat, flags;
  uint16_t newest;         // the index of pt[0] among the trail's points this round (the start is 0)
  uint32_t outMs;          // when it went out, on its board's round clock
  int16_t pt[TAIL][2];
};
struct Wire {
  uint32_t magic;
  uint8_t version, stage, tracks, bots;   // bots: the seats the host runs this round (a bit a seat)
  uint16_t seq;            // counts up each frame: one heard late, after a newer one, is stale
  uint16_t roundId;        // the host's round (never 0), the same on every board in it
  uint32_t seed;           // the host's seed for it: every board starts it the same
  uint8_t score[MAX_PLAYERS];   // the host's: the match's truth
  Track track[TRACKS];
};
static_assert(sizeof(Track) == 48 && sizeof(Wire) == 164, "the wire layout: every end is little-endian 32-bit");
static_assert(sizeof(Wire) <= party::PAYLOAD, "one party payload");
static_assert(TAIL < MAX_STEPS && TAIL <= INK_RING, "a frame's points from the air never outrun the ink ring");
static_assert(party::MAX == MAX_PLAYERS, "a member a seat");

// A payload from the air: this game's, this version, whole.
bool valid(const void* p, uint16_t len);
// Whatever came from the air, held to what can be drawn and played: points on the glass, seats that exist.
void held(Wire& w);
void pack(int16_t* xy, const Ink& k);
Ink unpack(const int16_t* xy);
}  // namespace tangle::together
