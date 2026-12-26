#include "packed_image.h"
#include "gfx565.h"
#include <algorithm>
#include <memory>
#include <new>
#include <string.h>
#ifdef HOST_BUILD
#include <zlib.h>
#else
#include <miniz.h>
#endif

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; this draws every frame
#endif

namespace packed565 {
namespace {
constexpr size_t WINDOW = 32768;
// Large scratch buffers belong on the heap (PSRAM on the board), leaving
// internal DMA RAM available for the update display and Wi-Fi/TLS.
static std::unique_ptr<uint8_t[]> dictionary;
bool noMemory(bool* outOfMemory) {
  if (outOfMemory) *outOfMemory = true;
  return false;
}
bool prepareDictionary() {
  if (!dictionary) dictionary.reset(new (std::nothrow) uint8_t[WINDOW]);
  return dictionary != nullptr;
}
struct Origin { int x, y, scale; };

struct ImageSink {
  const Image& image;
  Origin at;
  uint32_t total = 0;
  size_t filled = 0;
  uint8_t row[gfx565::W * 2] = {};

  void drawRow(int sourceY) const {
    int top = std::max(0, at.y + sourceY * at.scale);
    int bottom = std::min(gfx565::H, at.y + (sourceY + 1) * at.scale);
    if (bottom <= top) return;
    int left = std::max(0, at.x), right = std::min(gfx565::W, at.x + image.width * at.scale);
    uint16_t* target = gfx565::fb + top * gfx565::W;
    int sourceX = (left - at.x) / at.scale;
    for (int x = left; x < right;) {
      uint16_t color = row[sourceX * 2] | (uint16_t)row[sourceX * 2 + 1] << 8;
      int end = std::min(right, at.x + (sourceX + 1) * at.scale);
      std::fill(target + x, target + end, color);
      x = end; ++sourceX;
    }
    for (int y = top + 1; y < bottom; ++y)
      memcpy(gfx565::fb + y * gfx565::W + left, target + left, (size_t)(right - left) * 2);
  }

  bool accept(const uint8_t* data, size_t count) {
    uint32_t expected = (uint32_t)image.width * image.height * 2;
    if (count > expected - total) return false;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    // A native-size RGB565 buffer already has the byte layout of the stream.
    if (!at.x && !at.y && at.scale == 1 && gfx565::W == image.width && gfx565::H == image.height) {
      memcpy(reinterpret_cast<uint8_t*>(gfx565::fb) + total, data, count);
      total += count;
      return true;
    }
#endif
    size_t stride = image.width * 2;
    while (count) {
      size_t n = std::min(count, stride - filled);
      memcpy(row + filled, data, n);
      filled += n; total += n; data += n; count -= n;
      if (filled == stride) {
        drawRow((int)(total / stride) - 1);
        filled = 0;
      }
    }
    return true;
  }
  bool complete() const { return total == (uint32_t)image.width * image.height * 2; }
};

#ifdef HOST_BUILD
bool inflateImage(const Image& image, ImageSink& sink, bool* outOfMemory) {
  if (!prepareDictionary()) return noMemory(outOfMemory);
  z_stream stream = {};
  if (inflateInit(&stream) != Z_OK) return noMemory(outOfMemory);
  stream.next_in = const_cast<Bytef*>(image.data);
  stream.avail_in = image.byteCount;
  int status = Z_OK;
  bool valid = true;
  while (status == Z_OK && valid) {
    stream.next_out = dictionary.get();
    stream.avail_out = WINDOW;
    uInt before = stream.avail_in;
    status = inflate(&stream, Z_NO_FLUSH);
    size_t produced = WINDOW - stream.avail_out;
    valid = sink.accept(dictionary.get(), produced);
    if (status == Z_OK && produced == 0 && before == stream.avail_in) valid = false;
  }
  bool complete = valid && status == Z_STREAM_END && stream.avail_in == 0 && sink.complete();
  inflateEnd(&stream);
  return status == Z_MEM_ERROR ? noMemory(outOfMemory) : complete;
}
bool inflateWhole(const Packed& packed, uint8_t* out, bool* outOfMemory) {
  uLong input = packed.byteCount, output = packed.size;
  const int status = uncompress2(out, &output, packed.data, &input);
  if (status == Z_MEM_ERROR) return noMemory(outOfMemory);
  return status == Z_OK && input == packed.byteCount && output == packed.size;
}
#else
static std::unique_ptr<tinfl_decompressor> decoder;
static_assert(sizeof(tinfl_decompressor) + WINDOW + sizeof(ImageSink) < 49152, "bounded decoder scratch");
bool inflateImage(const Image& image, ImageSink& sink, bool* outOfMemory) {
  if (!prepareDictionary()) return noMemory(outOfMemory);
  if (!decoder) decoder.reset(new (std::nothrow) tinfl_decompressor);
  if (!decoder) return noMemory(outOfMemory);
  tinfl_init(decoder.get());
  size_t input = 0, output = 0;
  for (;;) {
    size_t available = image.byteCount - input, produced = WINDOW - output;
    tinfl_status status = tinfl_decompress(decoder.get(), image.data + input, &available,
      dictionary.get(), dictionary.get() + output, &produced, TINFL_FLAG_PARSE_ZLIB_HEADER);
    input += available;
    if (!sink.accept(dictionary.get() + output, produced)) return false;
    output = (output + produced) % WINDOW;
    if (status == TINFL_STATUS_DONE) return input == image.byteCount && sink.complete();
    if (status < 0 || (available == 0 && produced == 0)) return false;
    if (status == TINFL_STATUS_NEEDS_MORE_INPUT && input == image.byteCount) return false;
  }
}
// Straight into the output, which is its own dictionary. Nothing shared, so each core can unpack one.
bool inflateWhole(const Packed& packed, uint8_t* out, bool* outOfMemory) {
  std::unique_ptr<tinfl_decompressor> state(new (std::nothrow) tinfl_decompressor);
  if (!state) return noMemory(outOfMemory);
  tinfl_init(state.get());
  size_t input = packed.byteCount, output = packed.size;
  const tinfl_status status = tinfl_decompress(state.get(), packed.data, &input, out, out, &output,
    TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
  return status == TINFL_STATUS_DONE && input == packed.byteCount && output == packed.size;
}
#endif
}  // namespace

bool draw(const Image& image, int x, int y, int scale) {
  if (!image.data || !image.byteCount || image.byteCount > 2000000 || !gfx565::fb) return false;
  if (!image.width || !image.height || image.width > gfx565::W || image.height > gfx565::H) return false;
  if (scale <= 0 || scale > gfx565::W) return false;
  int64_t right = (int64_t)x + image.width * scale, bottom = (int64_t)y + image.height * scale;
  if (x >= gfx565::W || y >= gfx565::H || right <= 0 || bottom <= 0) return true;
  ImageSink sink{image, {x, y, scale}};
  return inflateImage(image, sink, nullptr);
}

bool decode(const Image& image, uint16_t* out) {
  return decode(image, out, nullptr);
}

bool decode(const Image& image, uint16_t* out, bool* outOfMemory) {
  if (outOfMemory) *outOfMemory = false;
  if (!out || !image.data || !image.byteCount || image.byteCount > 2000000) return false;
  if (!image.width || !image.height || image.width > gfx565::W || image.height > gfx565::H) return false;
  static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "the stream is little-endian RGB565");
  return inflateWhole({image.data, image.byteCount, (uint32_t)image.width * image.height * 2}, reinterpret_cast<uint8_t*>(out), outOfMemory);
}

bool unpack(const Packed& packed, uint8_t* out) {
  return out && packed.data && packed.byteCount && packed.size && inflateWhole(packed, out, nullptr);
}

const uint8_t* Kept::get(const Packed& packed) {
  if (packed.data == of_) return bytes_.get();
  of_ = packed.data;
  bytes_.reset(new (std::nothrow) uint8_t[packed.size]);
  if (!unpack(packed, bytes_.get())) bytes_.reset();
  return bytes_.get();
}
}  // namespace packed565
