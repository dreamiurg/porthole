// Kiwi's lines (os/lines.h): the same seed writes the same line, a word list holds, a cancel or a stop mid-line ends
// it cleanly, and the writer never runs two lines at once. Under ASan (make test-asan) it also proves stop() frees all.
#include "host/check.h"
#include <atomic>
#include <chrono>
#include <stdio.h>
#include <string.h>
#include <thread>
#include "lines.h"

static int checks = 0;

static lines::State settle() {
  while (lines::state() == lines::WORKING) std::this_thread::yield();
  return lines::state();
}

static const char* write(const lines::Ask& a) {
  CHECK(lines::ask(a));
  CHECK(settle() == lines::READY);
  return lines::line();
}

static lines::Ask cue(const char* start, uint64_t seed) {
  lines::Ask a;
  a.start = start; a.seed = seed;
  return a;
}

// Fixed lines: a game may store a seed and write its line again later, on another build or in the browser, so these
// must never change without a new model. The POC found the same text on x86, wasm and the board.
static void sameSeedSameLine() {
  CHECK(!strcmp(write(cue("[eat]", 1)), "Crunch crunch! Squawk squawk!"));
  CHECK(!strcmp(write(cue("[eat]", 3)), "I love my cracker! La la la!"));
  CHECK(!strcmp(write(cue("I want", 2)), "a banana! Yay!"));
  char again[256];
  strcpy(again, write(cue("Kiwi likes", 77)));
  CHECK(!strcmp(write(cue("Kiwi likes", 77)), again));
}

static const char* const WORDS[] = {"a", "cracker", "for", "i", "kiwi", "likes", "love", "me", "more", "my", "please", "seed", "want", "yum"};

static void wordList() {
  lines::Ask a = cue("I want", 3);
  a.words = WORDS; a.nWords = (int)(sizeof WORDS / sizeof WORDS[0]);
  CHECK(!strcmp(write(a), "a cracker!"));
  for (uint64_t seed = 1; seed <= 40; seed++) {
    a.seed = seed;
    a.maxTokens = seed <= 20 ? 32 : (int)(seed - 20) % 6 + 1;   // cut short too: a part-word is never left
    const char* line = write(a);
    char word[32]; int n = 0;
    for (const char* c = line;; c++) {   // every word on the list, lowercase
      const bool letter = (*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || *c == '\'';
      if (letter && n < 31) { word[n++] = (char)(*c | 0x20); continue; }
      if (n) {
        word[n] = 0; bool found = false;
        for (const char* w : WORDS) found |= !strcmp(w, word);
        CHECK(found);
        n = 0;
      }
      if (!*c) break;
    }
  }
}

// The writer, held after its token number g_at (a step: the start's tokens count too) until the loop has said what it
// wants.
static std::atomic<int> g_tokens{0}, g_at{3};
static std::atomic<bool> g_hold{false};
static void holdThere() {
  if (++g_tokens == g_at) while (g_hold.load()) std::this_thread::yield();
}
static void startHeld(const lines::Ask& a, int at = 3) {
  g_tokens = 0; g_at = at; g_hold = true;
  lines::test::onToken = holdThere;
  CHECK(lines::ask(a));
  while (g_tokens.load() < at) std::this_thread::yield();
}

// The typewriter: what sofar() shows while the line is written is always the start of the finished line.
static void typewriter() {
  startHeld(cue("[eat]", 3), 10);   // past the start's few tokens, mid-line
  char held[256];
  CHECK(lines::sofar(held, sizeof held) > 0);
  g_hold = false;
  CHECK(settle() == lines::READY);
  const char* line = lines::line();
  CHECK(!strncmp(line, held, strlen(held)) && strlen(held) < strlen(line));
  char all[256], cut[5];
  CHECK(lines::sofar(all, sizeof all) == (int)strlen(line) && !strcmp(all, line));
  CHECK(lines::sofar(cut, sizeof cut) == 4 && !strncmp(cut, line, 4) && !cut[4]);
  lines::cancel();
  CHECK(lines::sofar(all, sizeof all) == 0 && !all[0]);
  lines::test::onToken = nullptr;
}

static void cancelMidLine() {
  startHeld(cue("[eat]", 1));
  CHECK(lines::state() == lines::WORKING);
  CHECK(!lines::ask(cue("[eat]", 2)));   // one line at a time
  lines::cancel();
  CHECK(lines::state() == lines::IDLE && !*lines::line());
  CHECK(!lines::ask(cue("[eat]", 2)));   // the writer has not seen the cancel yet
  g_hold = false;
  while (!lines::ask(cue("[eat]", 1))) std::this_thread::yield();
  CHECK(settle() == lines::READY);
  CHECK(!strcmp(lines::line(), "Crunch crunch! Squawk squawk!"));   // a cancelled line leaves nothing behind
  CHECK(g_tokens.load() > 3);
  lines::test::onToken = nullptr;
}

// stop() is what sleep and a game closing call: it waits for the writer and frees the model; the next ask loads it.
static void stopMidLine() {
  startHeld(cue("I want", 2));
  std::thread release([] { std::this_thread::sleep_for(std::chrono::milliseconds(20)); g_hold = false; });
  lines::stop();   // returns only once the writer let go
  release.join();
  CHECK(lines::state() == lines::IDLE);
  lines::test::onToken = nullptr;
  CHECK(!strcmp(write(cue("I want", 2)), "a banana! Yay!"));
  lines::stop();
  lines::stop();   // twice, and with nothing loaded: harmless
  CHECK(lines::state() == lines::IDLE);
}

// A start that fills the model's memory: the line is cut to fit, never past it.
static void longStart() {
  char start[200];
  memset(start, 0, sizeof start);
  for (int i = 0; i < 94; i += 2) { start[i] = (char)0xD0; start[i + 1] = (char)0x96; }   // 47 x U+0416: byte tokens
  lines::Ask a = cue(start, 5);
  a.maxTokens = 200;
  write(a);
  for (int i = 0; i < 150; i++) start[i] = (char)('a' + i % 26);
  start[150] = 0;   // cut to 95 bytes
  write(cue(start, 6));
}

int main() {
  CHECK(lines::state() == lines::IDLE && !*lines::line());
  sameSeedSameLine();
  wordList();
  typewriter();
  longStart();
  cancelMidLine();
  stopMidLine();
  printf("test_lines: %d checks passed\n", checks);
  return 0;
}
