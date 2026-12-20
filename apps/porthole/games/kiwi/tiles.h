// The start tiles: the kid picks a "who" and then a "doing" word, and Kiwi finishes the line. tools/corpus.py reads
// these two lists (the lines Kiwi's model learned start with them), so a tile changed here is a corpus to rebuild.
#pragma once

namespace kiwi {
inline constexpr const char* WHO[] = {"The dog", "My cat", "A big frog", "Grandma", "Kiwi", "The fish", "A little bear",
                                      "My friend"};
inline constexpr const char* DOING[] = {"likes", "sees", "wants", "eats", "jumps", "sings", "found", "can"};
constexpr int N_WHO = sizeof WHO / sizeof WHO[0], N_DOING = sizeof DOING / sizeof DOING[0];
}  // namespace kiwi
