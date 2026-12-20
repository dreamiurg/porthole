#include "line.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "crc32.h"
#include "generated/words.h"
#include "tiles.h"

namespace kiwi {
void startOf(int who, int doing, char* out, size_t cap) {
  snprintf(out, cap, "%s%s%s", who >= 0 ? WHO[who] : "", who >= 0 && doing >= 0 ? " " : "", doing >= 0 ? DOING[doing] : "");
}

static bool onList(const char* w, size_t n, const char* const* list, int count) {
  char low[24];
  if (n == 0 || n >= sizeof low) return false;
  for (size_t i = 0; i < n; i++) low[i] = (char)tolower((unsigned char)w[i]);
  low[n] = 0;
  int lo = 0, hi = count - 1;
  while (lo <= hi) {
    const int mid = (lo + hi) / 2, c = strcmp(low, list[mid]);
    if (!c) return true;
    if (c < 0) hi = mid - 1; else lo = mid + 1;
  }
  return false;
}

// The end of the word at w, or nullptr for a capital inside it.
static const char* wordEnd(const char* p) {
  const char* w = p;
  while (isalpha((unsigned char)*p) || *p == '\'') {
    if (p > w && isupper((unsigned char)*p)) return nullptr;
    p++;
  }
  return p;
}

static bool endsLine(const char* s) {
  size_t n = strlen(s);
  while (n && s[n - 1] == ' ') n--;
  return n && (s[n - 1] == '.' || s[n - 1] == '!');
}

bool usable(const char* s, int doing) {
  const bool eats = doing >= 0 && !strcmp(DOING[doing], "eats");
  int words = 0;
  const char* p = s;
  while (*p) {
    if (strchr(" .,!?", *p)) { p++; continue; }
    const char* w = p;
    p = wordEnd(w);
    if (!p || p == w || !onList(w, (size_t)(p - w), WORDS, N_WORDS)) return false;   // a character no gap has, or a word off the list
    if (++words > MAX_ENDING_WORDS) return false;
    if (words == 1 && eats && !onList(w, (size_t)(p - w), FOODS, N_FOODS)) return false;
  }
  return words > 0 && endsLine(s);
}

uint32_t topicOf(const char* s) {
  static const char* const LITTLE[] = {"a",  "about", "after", "all",  "and",  "at",   "before", "by",
                                       "can", "down", "every", "for", "in",   "like", "my",     "on",
                                       "over", "the", "to",    "under", "up",  "with"};
  for (const char* p = s; *p;) {
    while (*p && !isalpha((unsigned char)*p)) p++;
    char w[24];
    size_t n = 0;
    while (isalpha((unsigned char)*p) || *p == '\'') {
      if (n + 1 < sizeof w) w[n++] = (char)tolower((unsigned char)*p);
      p++;
    }
    w[n] = 0;
    if (!n) break;
    bool little = false;
    for (const char* l : LITTLE) little = little || !strcmp(w, l);
    if (!little) return os::crc32(w, n) | 1;   // never 0
  }
  return 0;
}

size_t wordsPrefix(const char* s, int n) {
  int seen = 0;
  for (const char* p = s; *p; p++)
    if (*p != ' ' && (p == s || p[-1] == ' ') && seen++ == n) return (size_t)(p - s);
  return strlen(s);
}
}  // namespace kiwi
