// Every game in the image, in launcher order: the one table the firmware (firmware/main.cpp) and the host sim
// (host/sim.cpp) both run. Include it from exactly one file per build. Append a new game here.
#pragma once
#include "games/biscuit/game.h"
#include "games/dawn/game.h"
#include "games/invisible-life/game.h"
#include "games/kaleidoscope/game.h"
#include "games/kiwi/game.h"
#include "games/lemon-lane/game.h"
#include "games/goldwake/game.h"
#include "games/living-kingdom/game.h"
#include "games/marble-kick/game.h"
#include "games/one-more-night/game.h"
#include "games/pets-club/game.h"
#include "games/plane-radar/game.h"
#include "games/pumpkin-hide-seek/game.h"
#include "games/starfighter/game.h"
#include "games/tilt-fc/game.h"
#include "games/toy-town-life/game.h"
#include "games/racing/game.h"
#include "games/rimshot/game.h"
#include "games/sand-jar/game.h"
#include "addons/spools/game.h"
#include "games/times-cards/game.h"
#include "games/tangle/game.h"
#include "games/fifty/game.h"
#include "games/whereabouts/game.h"
#include "games/windup/game.h"
#ifdef __EMSCRIPTEN__
#include "island_stream.h"
#endif
#include "psram.h"
#include "shell.h"
#include "spool_scanner.h"

// Each game is built in PSRAM at start-up (os/psram.h), so none of them takes static internal RAM.
static Game& g_pets = psram::make<Game>();
static biscuit::Game& g_biscuit = psram::make<biscuit::Game>();
static marble::Game& g_marble = psram::make<marble::Game>();
static fc::Game& g_tiltfc = psram::make<fc::Game>();
static pumpkin::Game& g_pumpkin = psram::make<pumpkin::Game>();
static radar::Game& g_radar = psram::make<radar::Game>();
static starfighter::Game& g_starfighter = psram::make<starfighter::Game>();
static kingdom::Game& g_kingdom = psram::make<kingdom::Game>();
static toytown::Game& g_toytown = psram::make<toytown::Game>();
static racing::Game& g_racing = psram::make<racing::Game>();
static sandjar::Game& g_sandjar = psram::make<sandjar::Game>();
static invisible::Game& g_invisible = psram::make<invisible::Game>();
static cards::Game& g_cards = psram::make<cards::Game>();
static rimshot::Game& g_rimshot = psram::make<rimshot::Game>();
static tangle::Game& g_tangle = psram::make<tangle::Game>();
static kiwi::Game& g_kiwigame = psram::make<kiwi::Game>();
static kaleido::Game& g_kaleido = psram::make<kaleido::Game>();
static windup::Game& g_windup = psram::make<windup::Game>();
static dawn::Game& g_dawn = psram::make<dawn::Game>();
static island::Game& g_island = psram::make<island::Game>();
static fifty::Game& g_fifty = psram::make<fifty::Game>();
static whereabouts::Game& g_whereabouts = psram::make<whereabouts::Game>();
static lemon::Game& g_lemon = psram::make<lemon::Game>();
static spools::Game& g_spools = psram::make<spools::Game>();
static goldwake::Game& g_goldwake = psram::make<goldwake::Game>();
static App* const APPS[] = {&g_pets, &g_kiwigame, &g_biscuit, &g_marble, &g_tiltfc, &g_pumpkin, &g_radar, &g_starfighter, &g_kingdom, &g_toytown, &g_racing, &g_sandjar, &g_cards, &g_invisible, &g_rimshot, &g_tangle, &g_windup, &g_kaleido, &g_dawn, &g_island, &g_whereabouts, &g_fifty, &g_lemon, &g_goldwake, &g_spools};
static constexpr int N_APPS = sizeof APPS / sizeof APPS[0];
static_assert(N_APPS <= MAX_APPS, "the launcher and Shell hold at most MAX_APPS games: raise it and its layouts first");
static_assert(PT_API == 1, "os/api changed for every game: move each one over (os/api/README.md), then say so here");
// Each game's stable id, in APPS order: the games a grown-up switched off
// ("sys"/"games", a bit each) keep these, so an id never changes and is never reused, even once its game is gone.
// A new game takes the next unused id.
static constexpr uint8_t APP_IDS[] = {1, 16, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 18, 19, dawn::ID, 21, 22, 23, 24, 25, 17};
static_assert(sizeof APP_IDS == N_APPS, "one id per game, in APPS order");
static_assert(shell::validIds(APP_IDS, N_APPS), "ids are unique and 1..shell::MAX_GAME_ID");

// The games this board shows: every one in APPS but Spools on a board with no NFC reader (no spool::scanner(), which
// the firmware sets only when a reader answered at boot, and the sim with `spool reader`). A hardware check, not a
// setting. Fills apps and ids in APPS order; returns how many.
inline int boardApps(App** apps, uint8_t* ids) {
  int n = 0;
  for (int k = 0; k < N_APPS; k++) {
#ifdef __EMSCRIPTEN__
    // Only on a page that has the artwork, as a mounted file or as pieces to fetch.
    if (APPS[k] == &g_island && !island::web::art()) continue;
#endif
    if (APPS[k] != &g_spools || spool::scanner()) { apps[n] = APPS[k]; ids[n++] = APP_IDS[k]; }
  }
  return n;
}
