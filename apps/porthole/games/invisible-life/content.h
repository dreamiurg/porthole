// Invisible Life's items: what each one is, which bin it goes in for each city, and the one thing a kid learns from it.
// Sorting rules come from each city's own pages (Seattle Public Utilities' "how to sort" and Kirkland's solid waste
// pages, read Dec 2026); cities change their lists, so this table is the one place to fix.
#pragma once
#include <stdint.h>

namespace invisible {
enum Bin : uint8_t { COMPOST, RECYCLE, GARBAGE, BIN_COUNT };
enum City : uint8_t { SEATTLE, KIRKLAND, CITY_COUNT };
struct Item {
  const char* name;
  uint8_t art;                 // index into the art's ITEM_ART (tools/invisible_art.py ITEMS)
  Bin bin[CITY_COUNT];
  const char* fact[CITY_COUNT];   // one line each; the same text twice where the cities agree
};
extern const Item ITEMS[];
extern const int ITEM_COUNT;
extern const char* const CITY_NAMES[CITY_COUNT];
extern const char* const BIN_NAMES[BIN_COUNT];
inline bool citiesDiffer(const Item& it) { return it.bin[SEATTLE] != it.bin[KIRKLAND]; }
}  // namespace invisible
