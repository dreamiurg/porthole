// Tangle's look, Phosphor: neon vector lines on black, drawn in code at native 480x480. Every line is a core and two
// flat glow bands of its own colour, and where lines cross the brighter band wins, so the glass only ever shows the
// look's own flat shades (no runtime blending). Text is a stroke font drawn the same way. The trails are stamped into
// a layer that holds the arena; each frame copies only what moved from it into the panel buffer (canvas::Frames).
#pragma once
#include <stdint.h>
#include "canvas.h"
#include "rules.h"
#include "ui.h"

namespace tangle::paint {
// Logical px (the 160 grid the touch and the UI audit use). Every corner sits inside the glass.
constexpr ui::Box EXIT{68, 6, 24, 24};     // the home sign: a tap off the race, a hold during it
constexpr ui::Box MAIN{46, 104, 68, 26};   // Play / Again, the lobby's Back
// With Race together on, the title has two: PLAY a little higher and TOGETHER under it, both inside the glass.
constexpr ui::Box PLAY_UP{46, 96, 68, 24}, TOGETHER{40, 122, 80, 24};
constexpr const ui::Box& playBox(bool radio) { return radio ? PLAY_UP : MAIN; }
constexpr int LOBBY_ROWS = 3;              // the other boards a lobby lists (a party is four)

enum class Page : uint8_t { Title, Count, Play, Over, Win, Lobby };
struct View {
  Page page = Page::Title;
  const Round* round = nullptr;
  uint32_t roundNo = 0;        // changes with every new round: the arena starts over
  const uint8_t* score = nullptr;
  int you = 0;                 // the player on this board, -1 on the title's bots
  uint32_t ms = 0;             // the game's clock, for pulses
  uint32_t countLeftMs = 0;    // Count: until the round starts
  uint32_t pageMs = 0;         // how long this page has shown
  float holding = 0;           // Count: the hold-still ring, 0..1
  float exitHold = 0;          // Play: the home sign's hold, 0..1
  bool fast = false;           // you are out and the bots finish quick
  bool firstRound = false;     // the controls' hint
  bool hopLeft = false;        // your hop is not used yet
  bool noHop = false;          // a tap just now found it used
  bool holdHome = false;       // a tap on the home sign just now: it needs a hold
  int matchWinner = -1;        // Win
  bool pressedMain = false;
  bool radio = false;          // Race together is on: the title's TOGETHER
  bool together = false;       // a match together: time is shared, no skip
  bool pressedTogether = false;
  // Together: each seat's player's profile name (nullptr: a bot, or solo; label() falls back to the colour word), a
  // board just gone (its notice), one wanting AGAIN, and the host this board's AGAIN waits for. -1: none.
  const char* name[MAX_PLAYERS] = {};
  int leftSeat = -1, againSeat = -1, waitSeat = -1;
  bool apart = false;          // back after a split: the host's bot plays this seat this round
  bool waiting = false;        // back after a split mid-round: the round card waits for the party's next
  struct Lobby {               // the lobby page
    int n = 0;
    const char* name[LOBBY_ROWS] = {};
    bool in[LOBBY_ROWS] = {};
    uint8_t goIn = 0;          // the gather's seconds left, 0 none
    bool ready = false;   // ready: the radio listens
  } lobby;
};
void draw(const View& v);
// What a seat is called: its player's name when the stroke font draws every letter of it (capitals), else its colour.
const char* label(const char* name, int seat);
void forget();                 // both panel buffers are unknown (enter, another screen drew over them)
void release();                // the layer goes back (leave)
const gfx::Sprite& icon();
}  // namespace tangle::paint
