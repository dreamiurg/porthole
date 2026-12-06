// Invisible Life's items: what each one is, which bin it goes in for each city, and the one thing a kid learns from it.
// Sorting rules come from each city's own pages (Seattle Public Utilities' "how to sort", and the solid waste pages of
// Kirkland, Bellevue and Tacoma, read Dec 2026); cities change their lists, so this table is the one place to fix.
#pragma once
#include <stdint.h>

namespace invisible {
enum Bin : uint8_t { COMPOST, RECYCLE, GARBAGE, BIN_COUNT };
enum City : uint8_t { SEATTLE, KIRKLAND, BELLEVUE, TACOMA, CITY_COUNT };
constexpr Bin NOT_HERE = BIN_COUNT;   // no curbside bin takes it in that city (Tacoma's glass): never dealt there
struct Item {
  const char* name;
  uint8_t art;                 // index into the art's ITEM_ART (tools/invisible_art.py ITEMS)
  Bin bin[CITY_COUNT];
  const char* fact[CITY_COUNT];   // one line each; the same text where the cities agree
};
extern const Item ITEMS[];
extern const int ITEM_COUNT;
extern const char* const CITY_NAMES[CITY_COUNT];
extern const char* const BIN_NAMES[BIN_COUNT];
// Dealt in this city: some curbside bin takes it there.
inline bool sortedIn(const Item& it, City c) { return it.bin[c] != NOT_HERE; }
// City c is an odd one out for it: of the other cities that take it, no more agree with c's bin than disagree (the
// point of the city choice; a Tacoma-only rule is Tacoma's lesson, not Seattle's).
inline bool citiesDiffer(const Item& it, City c) {
  if (!sortedIn(it, c)) return false;
  int same = 0, other = 0;
  for (int o = 0; o < CITY_COUNT; o++)
    if (o != c && sortedIn(it, (City)o)) (it.bin[o] == it.bin[c] ? same : other)++;
  return other > 0 && same <= other;
}
}  // namespace invisible
