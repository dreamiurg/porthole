// The picture under a page, kept in both of the panel's buffers (os/api/app.h). Copying the whole panel takes the board
// 38 ms, so a page's picture is copied once into each buffer, then only the tiles that something drew over.
#pragma once
#include <cstdint>

namespace ground {
constexpr int TILE = 16, TILES = 30;   // 480 px a side
void forget();                         // another picture may sit at the same address: a page was loaded
void show(const uint16_t* picture);    // the whole picture back on gfx565::fb; nullptr: a globe as wide as the glass is all there is
void mark(int x, int y, int w, int h);  // whatever is drawn over it between two show()s says where
void keep();                            // this page keeps drawing of its own there, unmarked, and mends it itself (the globe)
int buffer();                          // which of the two buffers gfx565::fb is: 0 or 1
uint32_t touched(int row);             // the tiles of a row that this frame has copied or drawn over, a bit each
}  // namespace ground
