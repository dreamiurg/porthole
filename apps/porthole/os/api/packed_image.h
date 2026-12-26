// Lossless zlib RGB565 little-endian images, with deflate windows up to 32 KiB.
#pragma once
#include <memory>
#include <stdint.h>

namespace packed565 {
struct Image { uint16_t width, height; const uint8_t* data; uint32_t byteCount; };
// Serial rendering only: draw() keeps one shared decoder and dictionary, no image-sized allocation.
// Clips to the current gfx565 target and draws every visible pixel on every call.
// Returns false for invalid metadata or a corrupt/incomplete stream; a failed draw may be partial.
bool draw(const Image& image, int x, int y, int scale);
// The pixels themselves, row-major into out (width * height words), for a game that draws them its own way.
// Shares nothing between calls (each allocates its decoder), so both cores may decode at once.
bool decode(const Image& image, uint16_t* out);
// Callers that can repair damaged media must distinguish allocation failure from bad data.
bool decode(const Image& image, uint16_t* out, bool* outOfMemory);

// Any other bytes packed the same way, such as a picture's palette indices: byteCount packed, size once unpacked.
struct Packed { const uint8_t* data; uint32_t byteCount, size; };
bool unpack(const Packed& packed, uint8_t* out);   // out holds packed.size bytes; false: a broken stream or no memory
// One picture unpacked at its first draw, not every frame, and kept on the heap until another is asked for or drop().
// A game drops what it kept in leave().
class Kept {
 public:
  const uint8_t* get(const Packed& packed);   // nullptr: broken, or no memory; not tried again before drop()
  void drop() { bytes_.reset(); of_ = nullptr; }

 private:
  std::unique_ptr<uint8_t[]> bytes_;
  const uint8_t* of_ = nullptr;
};
}  // namespace packed565
