// Physical sparse scanout and the visible progress/back contract, without ESP32 headers.
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <type_traits>
#include <vector>
#include "firmware/update_picture.h"

using board::UpdatePicture;
using board::UpdateProgress;
using Frame = std::vector<uint16_t>;
static uint16_t scratch[UpdatePicture::W * UpdatePicture::SCRATCH_ROWS];

// The board's allocation, on the host: every chunk on its own, zeroed and 64-byte aligned.
struct Picture : UpdatePicture {
  Picture() : UpdatePicture{} {
    eachChunk([](uint16_t*& c) {
      c = (uint16_t*)aligned_alloc(64, CHUNK_BYTES);
      assert(c);
      memset(c, 0, CHUNK_BYTES);
    });
    gfx565::target(scratch);
    prepare();
  }
  ~Picture() { eachChunk([](uint16_t*& c) { free(c); }); }
  Picture(const Picture&) = delete;
  Picture& operator=(const Picture&) = delete;
};

static bool inCircle(int x, int y, int center, int radius) {
  int dx = x - center, dy = y - center;
  return dx * dx + dy * dy <= radius * radius;
}

static void checkBack() {
  assert(UpdatePicture::BACK_W >= 24 && UpdatePicture::BACK_H >= 22);
  for (int y : {UpdatePicture::BACK_TOP, UpdatePicture::BACK_TOP + UpdatePicture::BACK_H - 1}) {
    for (int x : {UpdatePicture::BACK_X, UpdatePicture::BACK_X + UpdatePicture::BACK_W - 1}) {
      assert(UpdatePicture::hitBack(x, y));
      assert(inCircle(x, y, 80, 80));
    }
  }
  assert(!UpdatePicture::hitBack(UpdatePicture::BACK_X - 1, UpdatePicture::BACK_TOP));
  assert(!UpdatePicture::hitBack(UpdatePicture::BACK_X + UpdatePicture::BACK_W, UpdatePicture::BACK_TOP));
  assert(!UpdatePicture::hitBack(UpdatePicture::BACK_X, UpdatePicture::BACK_TOP - 1));
  assert(!UpdatePicture::hitBack(UpdatePicture::BACK_X, UpdatePicture::BACK_TOP + UpdatePicture::BACK_H));
}

static Frame frame(Picture& picture, int bank, UpdateProgress p, int phase = 0) {
  Frame out;
  out.reserve(480 * 480);
  int nodes = 0;
  picture.scan(bank, p, phase, [&](uint16_t* ptr, int n) {
    assert((uintptr_t)ptr % 64 == 0 && n > 0 && n % 32 == 0 && n * 2 <= 4092);
    bool owned = false;
    picture.eachChunk([&](uint16_t* c) {
      uintptr_t offset = (uintptr_t)ptr - (uintptr_t)c;
      if (offset < picture.CHUNK_BYTES && offset + n * 2 <= picture.CHUNK_BYTES) owned = true;
    });
    assert(owned);
    out.insert(out.end(), ptr, ptr + n);
    nodes++;
  });
  assert(nodes == picture.NODES && out.size() == 480 * 480);
  return out;
}

static void checkRing(const Frame& pixels, int lit) {
  for (int i = 0; i < 25; i++) {
    double a = (i - 12) * 3.141592653589793 / 15;
    int x = 240 + (int)lround(196 * sin(a)), y = 240 - (int)lround(196 * cos(a));
    Col expected = i >= lit ? C_SLATE : i == lit - 1 ? C_WHITE : C_MINT;
    assert(pixels[y * 480 + x] == sysui::scol(expected));
  }
}

static void checkDownload(Picture& picture) {
  Frame prev;
  for (int pct = 0; pct <= 100; pct++) {
    UpdateProgress p{UpdateProgress::Downloading, (uint8_t)pct};
    picture.drawProgress(1, p);
    auto f = frame(picture, 1, p);
    assert(f != prev);
    for (int y = 156; y < 200; ++y) {
      assert(f[y * 480 + 160] == sysui::scol(C_NAVY));
      assert(f[y * 480 + 319] == sysui::scol(C_NAVY));
    }
    checkRing(f, pct / 4);
    assert(f[328 * 480 + 185] == sysui::scol(C_SKY));
    prev.swap(f);
  }
}

static void checkScanout() {
  Picture picture;
  int pieces = 0;
  picture.eachChunk([&](uint16_t*&) { pieces++; });
  assert(pieces == UpdatePicture::PIECES);
  picture.drawProgress(0, {});
  auto initial = frame(picture, 0, {});
  assert(initial != frame(picture, 0, {}, 1));
  checkDownload(picture);
  assert(initial == frame(picture, 0, {}));   // preparing a new frame never paints over the active one
  for (auto stage : {UpdateProgress::Verifying, UpdateProgress::Stopping}) {
    UpdateProgress p{stage};
    picture.drawProgress(1, p);
    auto f = frame(picture, 1, p);
    assert((f != frame(picture, 1, p, 1)) == (stage == UpdateProgress::Verifying));
    for (int y = 294; y < 366; y++) for (int x = 160; x < 320; x++) {
      assert(f[y * 480 + x] == sysui::scol(C_NAVY));
      if (initial[y * 480 + x] != sysui::scol(C_NAVY)) assert(picture.hitBack(x / 3, y / 3));
    }
  }
}

static void preview(const char* path) {
  Picture picture;
  UpdateProgress p{UpdateProgress::Downloading, 64};
  picture.drawProgress(0, p);
  auto pixels = frame(picture, 0, p);
  FILE* output = fopen(path, "wb");
  assert(output);
  fprintf(output, "P6\n480 480\n255\n");
  for (int y = 0; y < 480; y++) {
    for (int x = 0; x < 480; x++) {
      uint32_t c = gfx565::inCircle(x, y) ? gfx565::rgb888(pixels[y * 480 + x]) : 0x202020;
      unsigned char rgb[3] = {uint8_t(c >> 16), uint8_t(c >> 8), uint8_t(c)};
      assert(fwrite(rgb, sizeof rgb, 1, output) == 1);
    }
  }
  assert(fclose(output) == 0);
}

int main(int argc, char** argv) {
  static_assert(std::is_trivial<UpdatePicture>::value && std::is_aggregate<UpdatePicture>::value,
                "The board keeps one zeroed UpdatePicture of chunk pointers");
  checkBack();
  checkScanout();
  if (argc == 3 && strcmp(argv[1], "--preview") == 0) preview(argv[2]);
  puts("update picture: dial, cancel target and full sparse scanout passed");
}
