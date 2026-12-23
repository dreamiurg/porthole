// Tangle together's test room: two to four real tangle::Games, each on its own radio (host/chaos.h's bus, under a Link
// that can make the air bad), with unrelated clocks and frame periods, steered by tilting the board through the same
// input path a player's hands use. Each board's player looks for the longest clear way, as the rules' bots do, tilts
// the wheel toward it with seeded wobble, and hops when the way ahead is shut. Shared by host/test_tangle_together.cpp
// and host/test_chaos_tangle.cpp. Test-only, host-only.
#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <memory>
#include <vector>
#include "games/tangle/game.h"
#include "gfx565.h"
#include "host/chaos.h"
#include "host/grip.h"

namespace tangle_room {
using namespace tangle;
using Screen = Game::Screen;

// The steer of seven whose way runs longest before something stops this seat's head.
inline float wanted(const Round& r, int seat) {
  const Player& p = r.p[seat];
  static const float WAYS[7] = {0, -0.25f, 0.25f, -0.6f, 0.6f, -1, 1};   // straight first: a tie keeps it
  float best = -1, pick = 0;
  for (float s : WAYS) {
    float x = p.x, y = p.y, a = p.a, d = 0;
    for (; d < BOT_LOOK; d += BOT_STEP) {
      a += s * TURN * BOT_STEP / SPEED; x += cosf(a) * BOT_STEP; y += sinf(a) * BOT_STEP;
      if (blocked(r, x, y, seat)) break;
    }
    if (d > best + 4) { best = d; pick = s; }
  }
  return pick;
}
inline float degreesFor(float s) {   // the curve's inverse: how far to turn the wheel for a steer
  if (s == 0) return 0;
  float lo = STEER_DEAD_DEG, hi = STEER_FULL_DEG;
  for (int i = 0; i < 30; i++) { const float m = (lo + hi) / 2; (steer::curve(m, STEER_DEAD_DEG, STEER_FULL_DEG, STEER_EXPO) < fabsf(s) ? lo : hi) = m; }
  return copysignf((lo + hi) / 2 + 0.3f, s);
}

inline const char* NAMES[4] = {"Sam", "Oki", "Kai", "Mia"};   // the boards' profile names (a test may set them)
inline uint8_t AVATAR_PX[4][20 * 20];
inline const gfx::Sprite AVATARS[4] = {{20, 20, AVATAR_PX[0]}, {20, 20, AVATAR_PX[1]}, {20, 20, AVATAR_PX[2]}, {20, 20, AVATAR_PX[3]}};
inline std::vector<uint16_t>& fb() { static std::vector<uint16_t> f(480 * 480); return f; }

// The room's air, as a board joins it.
struct Air { chaos::Bus& bus; const chaos::Faults& f; chaos::Stats* st; chaos::Weather* w; uint64_t seed; Teach* teach; };

// A kid who has finished a match: the title, not the how-to card.
struct Learned final : Teach { bool due() const override { return false; } void done() override {} };
inline Learned learned;
struct Board {
  chaos::Port port;
  chaos::Link link;
  std::unique_ptr<Game> g = std::make_unique<Game>();
  InputTracker finger;
  Profile who;
  chaos::Rng rng;
  uint32_t clock0, period, next = 0;
  bool off = false;            // its power gone (or its kid took Home)
  bool silent = false;         // still running, its radio cut both ways
  float deg = 0, wobble = 0;
  float turn = 0;              // how far the wheel is turned off the play page (the how-to card's start)
  int press = 0, px = 80, py = 120;   // frames a finger stays down, and where
  uint32_t tapAt = 0;          // TOGETHER on the title
  bool tapped = false;
  // What it saw, for the checks: each round's start (its own Count), the last Win's scores.
  uint32_t roundStart = 0, longest = 0, rounds = 0, seen = 0;
  bool won = false, alive = false;
  uint32_t intoPuppet = 0;     // its own head went out on another board's trail
  uint8_t winScore[MAX_PLAYERS] = {};
  int winner = -1;
  Board(const Air& a, int i, uint32_t addr, uint32_t c0, uint32_t per)
      : port(&a.bus, addr), link(&port, a.f, a.seed * 31 + (uint64_t)i, a.st, a.w), who{(uint8_t)i, {}, (uint8_t)i, 18, 0},
        rng(chaos::stream((uint32_t)(a.seed * 7 + (uint64_t)i))), clock0(c0), period(per) {
    a.bus.ports.push_back(&port);
    snprintf(who.name, sizeof who.name, "%s", NAMES[i % 4]);
    open(a.teach, 0);
  }
  // The kid opens the game at `t`. learned: the title, not the how-to card (these boards go TOGETHER).
  void open(Teach* teach, uint32_t t) {
    lan::setRadio(&link);
    gfx565::target(fb().data());
    AppEnter e{&who, &who, nullptr, 1, 1790000000u, clock0 + t, false, nullptr, AVATARS, 4};
    e.teach = teach;
    g->enter(e);
    lan::setRadio(nullptr);   // each Game keeps the radio it entered with
    off = false;
  }
  Screen screen() const { return g->screen(); }
  // The player's hands this frame: the wheel toward the clear way (with a little wobble), a hop when the way is shut.
  tilt::Grav hands(bool* hop) {
    const Round& r = g->round();
    const int me = g->you();
    const bool playing = screen() == Screen::Play && r.p[me].alive;
    wobble += ((float)rng.below(1000) / 1000 - 0.5f - wobble * 0.1f) * 2;
    const float aim = playing ? degreesFor(wanted(r, me)) + wobble : turn;
    deg += (aim - deg) * 0.4f;
    const Player& p = r.p[me];
    *hop = playing && !p.hopped && blocked(r, p.x + cosf(p.a) * 12, p.y + sinf(p.a) * 12, me) && rng.pct(70);
    return grip::rolled(deg, grip::UPRIGHT);
  }
  void frame(uint32_t t, bool draw) {
    bool hop = false;
    const tilt::Grav gr = hands(&hop);
    if (!press && screen() == Screen::Title && !tapped && t >= tapAt) {
      press = 2; tapped = true;
      px = paint::TOGETHER.x + paint::TOGETHER.w / 2; py = paint::TOGETHER.y + paint::TOGETHER.h / 2;
    } else if (!press && hop) { press = 2; px = 80; py = 120; }
    const uint32_t ms = clock0 + t;
    Input in = finger.step(press > 0, px, py, ms);
    if (press) press--;
    in.gx = (int16_t)gr.x; in.gy = (int16_t)gr.y; in.gz = (int16_t)gr.z;
    g->update(1790000000u + t / 1000, ms, in);
    if (draw) { gfx565::target(fb().data()); g->render(); }
    watch(t);
    if (g->wantsHome()) { g->leave(); off = true; }
  }
  // Its own head just went out: on whose line (a puppet's counts).
  void crashed() {
    const Round& rd = g->round();
    const Player& me = rd.p[g->you()];
    const int cx = (int)floorf(me.x / CELL), cy = (int)floorf(me.y / CELL);
    const bool on = cx >= 0 && cy >= 0 && cx < GRID && cy < GRID;
    const int o = on ? rd.own[cy * GRID + cx] : -1;
    if (o >= 0 && o != g->you() && rd.p[o].remote) intoPuppet++;
    if (chaos::trace()) fprintf(stderr, "%s out at %.0f,%.0f owner %d ms %u\n", who.name, me.x, me.y, o, rd.ms);
  }
  void watch(uint32_t t) {
    const bool out = !g->round().p[g->you()].alive;
    if (alive && out && g->together()) crashed();
    alive = !out && screen() == Screen::Play;
    const uint32_t r = g->roundsPlayed();
    if (r != seen) {   // a round started here: the one before took this long, Count to Count
      if (seen && r == seen + 1 && t - roundStart > longest) longest = t - roundStart;
      seen = r; roundStart = t; rounds++;
    }
    if (screen() != Screen::Win || won) return;
    won = true;
    memcpy(winScore, g->score(), sizeof winScore);
    winner = leader(winScore);
  }
  void cut() { silent = true; link.stop(); }   // out of range for good: it hears nothing and nobody hears it
  void apart(int side) { port.away = side; }   // out of range a while, its radio on: the party splits, then heals
  void tap(const ui::Box& b) { press = 2; px = b.x + b.w / 2; py = b.y + b.h / 2; }   // over the next frames
  void quit() { g->leave(); off = true; }   // Home: out of the game and the party
};

struct Room {
  const chaos::Faults& f;
  chaos::Stats& st;
  chaos::Bus bus;
  chaos::Weather weather;
  chaos::Rng rng;
  uint32_t seed;
  std::vector<std::unique_ptr<Board>> b;
  Room(int n, uint32_t s, const chaos::Faults& faults, chaos::Stats& stats, Teach* teach = &learned) : f(faults), st(stats), rng(chaos::stream(s)), seed(s) {
    bus.stats = &st;
    for (int i = 0; i < n; i++) {
      const uint32_t c0 = rng.pct(25) ? 0xFFFFFFFFu - rng.below(60000) : rng.next();   // some near the uptime wrap
      const uint32_t addr = 0x100u * (uint32_t)(i + 1) + rng.below(0x100);   // board 0 lowest: it hosts
      b.push_back(std::make_unique<Board>(Air{bus, f, &st, &weather, s, teach}, i, addr, c0, rng.range(30, 45)));
      b.back()->tapAt = 600 + rng.below(1500);
    }
  }
  Board& operator[](int i) { return *b[(size_t)i]; }
  int n() const { return (int)b.size(); }
  // `ms` of the room's clock in 10 ms steps; each board runs on its own frame period (and draws now and then).
  void run(uint32_t from, uint32_t ms, bool draw = false) {
    for (uint32_t t = from; t < from + ms; t += 10) {
      chaos::strangers(bus, rng, f, 10, {party::MAGIC, party::VERSION, together::GAME});
      for (auto& p : b) {
        if (p->off) continue;
        if (!p->silent) p->link.pump(t);
        if (p->link.stalled() || t < p->next) continue;
        p->next = t + p->period;
        p->frame(t, draw && (t / 10) % 50 == 0);
      }
    }
  }
  bool allOn(Screen s) const {
    for (auto& p : b) if (!p->off && !p->silent && p->screen() != s) return false;
    return true;
  }
};
}  // namespace tangle_room
