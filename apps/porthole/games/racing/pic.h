// The picture type every generated header shares (tools/pictures.py).
#pragma once
#include <stdint.h>
namespace racing::pic {
// Row-major 1-byte indices into pal, an RGB565 palette shared by a group of pictures (a track's scenery, or the cars,
// pickups and clouds); index 0 is transparent.
struct Pic { uint16_t w, h; const uint8_t* px; const uint16_t* pal; };
constexpr uint8_t CLEAR = 0;
}  // namespace racing::pic
