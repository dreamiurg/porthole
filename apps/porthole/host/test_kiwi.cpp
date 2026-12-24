// Kiwi: the start tiles, which endings may be shown, the typewriter, the pages through a kid's taps, and the model's
// lines: every start finished over many seeds, how many are usable and how many copy a corpus line whole.
// Run: make test (`build/host/test_kiwi --lines` prints 20 lines a start)
#include "host/check.h"
#include <stdio.h>
#include <string.h>
#include <set>
#include <vector>
#include <string>
#include <fstream>
#include <thread>
#include "lines_writer.h"
#include "games/kiwi/game.h"
#include "games/kiwi/generated/words.h"
#include "games/kiwi/tiles.h"
#include "gfx565.h"

using namespace kiwi;
static int checks = 0;

static void text() {
  char s[48];
  startOf(2, 0, s, sizeof s);
  CHECK(!strcmp(s, "A big frog likes"));
  startOf(3, -1, s, sizeof s);
  CHECK(!strcmp(s, "Grandma"));
  startOf(-1, -1, s, sizeof s);
  CHECK(!strcmp(s, ""));
  CHECK(usable("to swim at the beach."));
  CHECK(usable("pizza for lunch! Yay!"));
  CHECK(usable("cookies and jam!"));
  CHECK(!usable("to swim at the beach"));         // cut off before its end
  CHECK(!usable("reD!"));                         // a broken token
  CHECK(!usable("to swim at the beachy."));       // a word off the list
  CHECK(!usable("a big big big big big big big big cake."));   // past eight words
  const int eats = 3;
  CHECK(usable("pizza for lunch.", eats));
  CHECK(!usable("a bunny for lunch.", eats));       // after "eats", only food
  CHECK(usable("a bunny at the zoo.", 1));
  CHECK(!usable(""));
  CHECK(!usable("."));
  CHECK(!usable("cake-pie."));
  CHECK(wordsPrefix("to swim at", 0) == 0 && wordsPrefix("to swim at", 1) == 3 && wordsPrefix("to swim at", 9) == 10);
  for (int i = 1; i < N_WORDS; i++) CHECK(strcmp(WORDS[i - 1], WORDS[i]) < 0);   // sorted: usable() halves it
}

// One line, start to end, the way the game asks for it.
static std::string say(const char* start, uint32_t seed) {
  lines::Ask a;
  a.start = start; a.seed = seed; a.words = WORDS; a.nWords = N_WORDS;
  while (!lines::ask(a)) std::this_thread::yield();
  while (lines::state() == lines::WORKING) std::this_thread::yield();
  CHECK(lines::state() == lines::READY);
  const char* e = lines::line();
  while (*e == ' ') e++;
  return e;
}

static void allLines(bool print) {
  std::set<std::string> corpus;
  std::ifstream f("games/kiwi/model/corpus.txt");
  for (std::string ln; std::getline(f, ln);) corpus.insert(ln);
  CHECK(corpus.size() > 1000);
  int all = 0, ok = 0, copies = 0;
  std::set<std::string> distinct;
  for (int w = 0; w < N_WHO; w++)
    for (int d = 0; d < N_DOING; d++) {
      char start[48];
      startOf(w, d, start, sizeof start);
      if (print) printf("== %s\n", start);
      for (uint32_t seed = 1; seed <= 20; seed++) {
        const std::string e = say(start, seed * 2654435761u);
        all++;
        if (usable(e.c_str(), d)) ok++;
        if (corpus.count(std::string(start) + " " + e)) copies++;
        distinct.insert(std::string(start) + " " + e);
        if (print) printf("  %s%s\n", e.c_str(), usable(e.c_str(), d) ? "" : "   [not shown]");
      }
    }
  printf("kiwi lines: %d, usable %d, distinct %zu, copied whole from the corpus %d\n", all, ok, distinct.size(), copies);
  CHECK(ok * 100 >= all * 95);   // a kid almost never meets the stock line (3 tries each)
  CHECK(distinct.size() * 100 >= (size_t)all * 60);   // the same start rarely says the same thing
  CHECK(say("The dog likes", 7) == say("The dog likes", 7));   // same seed, same line
}

static uint16_t panel[gfx565::W * gfx565::H];
static uint32_t ms = 1000;
static void frame(Game& g, Input in = Input{}) {
  g.update(1790000000u, ms, in);
  gfx565::target(panel);
  g.render();
  ms += 40;
}
static void tap(Game& g, const ui::Box& b) {
  Input in; in.down = in.pressed = true; in.x = in.downX = b.x + b.w / 2; in.y = in.downY = b.y + b.h / 2;
  frame(g, in);
  in.down = in.pressed = false; in.released = in.tap = true;
  frame(g, in);
}
static void settle(Game& g, int frames = 15) { for (int i = 0; i < frames; i++) frame(g); }
static bool on(const Game& g, const char* s) { return !strcmp(g.screenName(), s); }

static void pages() {
  static Game g;
  Profile p{1, "Ana", 0, 7, 0};
  SaveSlot none{};
  uint32_t stars = 0;
  AppEnter e{&p, &p, &none, 1, 1790000000u, ms, false, &stars};
  g.enter(e);
  settle(g);
  CHECK(on(g, "kiwi_who"));
  tap(g, paint::MORE); settle(g);                  // the next three who words
  tap(g, paint::TILE[0]); settle(g);               // Grandma
  CHECK(on(g, "kiwi_doing"));
  tap(g, paint::TILE[1]); settle(g);               // sees
  CHECK(on(g, "kiwi_ready"));
  tap(g, paint::GO);
  CHECK(on(g, "kiwi_think"));
  settle(g, 10);
  CHECK(on(g, "kiwi_think"));                      // Kiwi thinks a moment, however fast the line came
  settle(g, 20);
  CHECK(on(g, "kiwi_say"));
  settle(g);
  const std::string first = g.line();
  CHECK(usable(first.c_str()) || first == STOCK_LINE);
  for (int i = 0; i < STAR_LINES - 1; i++) { tap(g, paint::KIWI); settle(g, 40); CHECK(on(g, "kiwi_say")); }
  CHECK(stars == 1);                                 // the day's fifth line pays a play star
  tap(g, paint::AGAIN); settle(g, 40);
  CHECK(stars == 1);                                 // and only the fifth
  tap(g, paint::BUBBLE); settle(g, 2);
  CHECK(on(g, "kiwi_say"));                          // typed again
  tap(g, paint::NEW); settle(g);
  CHECK(on(g, "kiwi_who"));
  tap(g, paint::TILE[0]); settle(g);
  tap(g, paint::RESTART); settle(g);
  CHECK(on(g, "kiwi_who"));
  tap(g, paint::TILE[0]); settle(g); tap(g, paint::TILE[0]); settle(g);
  tap(g, paint::KIWI);                               // Kiwi itself goes too
  CHECK(on(g, "kiwi_think"));
  settle(g, 12);
  CHECK(on(g, "kiwi_think"));
  tap(g, paint::HOME);                               // home mid-thought: the line is dropped
  CHECK(g.wantsHome() && !g.wantsHome());
  g.leave();
}

// Again and again on every start: how often a line comes back to a topic of the last Recent::N lines, as plain seeds
// would say it and as the game does (it asks again for a fresh topic). The polish of playtest finding 7.
static int topicRepeats(const std::vector<std::string>& said) {
  int n = 0;
  for (size_t i = 0; i < said.size(); i++)
    for (size_t j = i > (size_t)Recent::N ? i - Recent::N : 0; j < i; j++)
      if (topicOf(said[i].c_str()) && topicOf(said[i].c_str()) == topicOf(said[j].c_str())) { n++; break; }
  return n;
}
static void pickTile(Game& g, int idx) {
  for (int i = 0; i < idx / paint::PER_PAGE; i++) { tap(g, paint::MORE); settle(g, 12); }
  tap(g, paint::TILE[idx % paint::PER_PAGE]); settle(g, 12);
}
static void variety() {
  CHECK(topicOf("pizza and cookies.") == topicOf("pizza for lunch!") && topicOf("pizza.") != topicOf("cake."));
  CHECK(topicOf("to the park.") == topicOf("the park!") && topicOf("a.") == 0);
  constexpr int LINES = 9;
  static Game g;
  Profile p{2, "Bo", 0, 7, 0};
  SaveSlot none{};
  AppEnter e{&p, &p, &none, 1, 1790000000u, ms, false, nullptr};
  int plain = 0, game = 0, all = 0;
  for (int w = 0; w < N_WHO; w++)
    for (int d = 0; d < N_DOING; d++) {
      char start[48];
      startOf(w, d, start, sizeof start);
      std::vector<std::string> seeds, kiwi;
      for (uint32_t s = 1; s <= LINES; s++) seeds.push_back(say(start, s * 2654435761u));
      g.enter(e); settle(g);
      pickTile(g, w); pickTile(g, d);
      tap(g, paint::GO); settle(g, 60);
      for (int i = 0; i < LINES; i++) {
        CHECK(on(g, "kiwi_say"));
        kiwi.push_back(g.line());
        CHECK(usable(g.line(), d) || !strcmp(g.line(), STOCK_LINE));   // the safety rule is untouched
        tap(g, paint::AGAIN); settle(g, 60);
      }
      g.leave();
      plain += topicRepeats(seeds); game += topicRepeats(kiwi); all += LINES;
    }
  printf("kiwi again x%d on every start: a recent topic again in %d of %d lines with plain seeds, %d in the game\n",
         LINES, plain, all, game);
  CHECK(game * 3 <= plain);   // at least two thirds of the repeats gone
}

int main(int argc, char** argv) {
  const bool print = argc > 1 && !strcmp(argv[1], "--lines");
  text();
  allLines(print);
  pages();
  variety();
  lines::stop();   // the model's RAM back (ASan)
  printf("test_kiwi: %d checks passed\n", checks);
  return 0;
}
