// What Kiwi says, as text: the start built from the tiles, which endings may be shown, and how a line types out.
// Pure functions; host/test_kiwi.cpp checks them.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace kiwi {
constexpr int MAX_ENDING_WORDS = 8;   // words Kiwi adds after the start (the corpus never has more)
constexpr int MAX_TRIES = 3;          // seeds tried for one line before Kiwi says STOCK_LINE
constexpr int REPEAT_TRIES = 4;       // more seeds for a line on a recent topic; then the repeat is said anyway
inline constexpr const char* STOCK_LINE = "Squawk! Let me think...";

// "The dog likes": a who tile and a doing tile (-1: not picked yet, left out).
void startOf(int who, int doing, char* out, size_t cap);
// An ending may be shown when it has 1..MAX_ENDING_WORDS words, every one on WORDS (case ignored), only letters
// and apostrophes inside a word, ". , ! ?" and spaces between them, no capital past a word's first letter, and it
// ends with "." or "!". The mask already keeps every word on the list; this catches what it cannot (a broken
// token, a line cut off before its end). After "eats" (doing, a DOING index) the first word must be on FOODS.
bool usable(const char* ending, int doing = -1);
// What a line is about, for telling repeats apart: a hash of its first word that is not a little word ("pizza" in
// "pizza and cookies", "yellow" in "the yellow bell"). 0 when it has none.
uint32_t topicOf(const char* ending);
// The last few topics Kiwi said for this start: an ending on one of them is asked again with the next seed.
struct Recent {
  static constexpr int N = 3;
  uint32_t k[N] = {};
  int n = 0;
  bool has(uint32_t t) const { for (int i = 0; i < N; i++) if (t && k[i] == t) return true; return false; }
  void add(uint32_t t) { k[n++ % N] = t; }
};
// The first n words of s (and what follows the last of them up to the next space), for the typewriter.
size_t wordsPrefix(const char* s, int n);
}  // namespace kiwi
