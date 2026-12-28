// The update display must scan entirely from internal RAM, even while a flash write stops both cores.
#pragma once
#include <stdint.h>
#include <string.h>
#include "shell/sysui.h"

namespace board {
struct UpdateProgress {
  enum Stage : uint8_t { Checking, Downloading, Verifying, Stopping };
  Stage stage = Checking;
  uint8_t pct = 0;
  bool cancellable() const { return stage == Checking || stage == Downloading; }
  bool animated() const { return stage == Checking || stage == Verifying; }
};

struct UpdatePicture {
  static constexpr int W = 480, H = 480, CHUNK_BYTES = 3840, CHUNK = CHUNK_BYTES / 2;
  static constexpr int WIDTH = 160, ROWS = CHUNK / WIDTH, PIECES = 13;
  static constexpr int BACK_X = 53, BACK_TOP = 98, BACK_W = 54, BACK_H = 22;
  static constexpr int SCRATCH_ROWS = BACK_H * 3;
  static constexpr int DOTS = 25, NODES = 949;   // same list length for every screen, checked by test_update_picture
  static constexpr int TITLE_Y = 165, TITLE_H = 26, CAPTION_Y = 235, CAPTION_H = 22;
  static_assert(TITLE_H + CAPTION_H == 4 * ROWS);
  using Strip = uint16_t* [4];

  // Keep each allocation small enough for a fragmented heap. Only the changing labels need two copies.
  uint16_t* navy;
  uint16_t* dots[2];
  uint16_t* back[2];
  Strip progress[2];

  template <class F> void eachChunk(F f) {
    f(navy);
    for (auto& c : dots) f(c);
    for (auto& c : back) f(c);
    for (auto& strip : progress) for (auto& c : strip) f(c);
  }

  static bool hitBack(int x, int y) {
    return x >= BACK_X && x < BACK_X + BACK_W && y >= BACK_TOP && y < BACK_TOP + BACK_H;
  }

  static uint16_t* row(uint16_t* const* strip, int y) { return strip[y / ROWS] + y % ROWS * WIDTH; }

  // Rasterize into a short off-screen strip. The simulator can use the real positions for its text audit.
  void prepare(int top = 0) {
    using namespace sysui;
    for (int x = 0; x < CHUNK; ++x) navy[x] = scol(C_NAVY);
    makeDots();
    srect(52, top, 56, BACK_H, C_NAVY);
    sbutton({54, top, 52, BACK_H - 2}, "Cancel", C_SKY, false);
    // The top, face and ledge can reuse rows. Keep every row of the label.
    for (int y = 0; y < BACK_H * 3; y++)
      memcpy(row(back, buttonRow(y)), gfx565::fb + (top * 3 + y) * W + 160, WIDTH * 2);
  }

  void drawProgress(int bank, UpdateProgress p, int top = 0, int caption = 12) {
    using namespace sysui;
    const int titleY = top * 3 + 2;
    srect(42, top, 76, 12, C_NAVY);
    srect(42, caption, 76, 10, C_NAVY);
    if (p.stage == UpdateProgress::Downloading) {
      char label[8];
      snprintf(label, sizeof label, "%u%%", (unsigned)p.pct);
      // The last write can report 100% just before the worker wins the commit gate.
      const auto& digits = p.pct >= 100 ? adult::FONT28 : adult::FONT32;
      font::text(digits, label, 240 - font::textWidth(digits, label) / 2, titleY + (p.pct >= 100 ? 2 : 0), scol(C_MINT));
      for (int y = 0; y < 22; y++)
        for (int x = 0; x < WIDTH; x++) row(progress[bank], y)[x] = gfx565::fb[(titleY + 2 + y) * W + 200 + x / 2];
      stextC(80, caption, "Downloading", C_WHITE);
    } else {
      const bool check = p.stage == UpdateProgress::Checking;
      const char* title = check ? "Checking" : p.stage == UpdateProgress::Verifying ? "Verifying update" : "Stopping";
      font::text(adult::FONT28, title, 240 - font::textWidth(adult::FONT28, title) / 2, titleY, scol(C_WHITE));
      copyText(progress[bank], titleY + 1, TITLE_H, 0, p.stage == UpdateProgress::Verifying ? 208 : WIDTH);
      if (p.animated()) stextC(80, caption, check ? "for updates" : "Keep Porthole on", C_SKY);
    }
    copyText(progress[bank], caption * 3 + 1, CAPTION_H, TITLE_H, p.stage == UpdateProgress::Verifying ? 192 : WIDTH);
  }

  // Every frame has the same spans. The inactive list can change sources without ever touching the live one.
  template<class Emit> void scan(int bank, UpdateProgress p, int phase, Emit emit) const {
    int pos = 0;
    auto span = [&](int at, uint16_t* src, int length) {
      while (pos < at) {
        int n = at - pos < CHUNK ? at - pos : CHUNK;
        emit(navy, n); pos += n;
      }
      if (length) emit(src, length);
      pos += length;
    };
    for (int y = 0; y < H; y++) {
      int i = side(y);
      if (i) dot(span, y, -i, p, phase);
      if (y >= 38 && y <= 50) dot(span, y, 0, p, phase);
      if (uint16_t* c = center(bank, y, p)) span(y * W + 160, c, WIDTH);
      if (i) dot(span, y, i, p, phase);
    }
    span(W * H, nullptr, 0);
  }

 private:
  // The two longer verification lines share the same narrow DMA strip. Keep their full height.
  static void copyText(Strip strip, int top, int height, int first, int width) {
    for (int y = 0; y < height; y++) {
      const auto* src = gfx565::fb + (top + y) * W + (W - width) / 2;
      auto* dst = row(strip, first + y);
      if (width == WIDTH) { memcpy(dst, src, WIDTH * 2); continue; }
      for (int x = 0; x < WIDTH; x++) {
        const int at = (2 * x + 1) * width / 2 - WIDTH / 2;
        int i = at / WIDTH, w = at % WIDTH;
        uint32_t a = gfx565::rgb888(src[i]), b = gfx565::rgb888(src[i + 1]);
        auto mix = [&](int shift) { return (((a >> shift) & 255) * (WIDTH - w) + ((b >> shift) & 255) * w) / WIDTH; };
        dst[x] = rgb888_to_565(mix(16) << 16 | mix(8) << 8 | mix(0));
      }
    }
  }

  uint16_t* center(int bank, int y, UpdateProgress p) const {
    // Center both lines once Cancel is gone, keeping the same number of DMA descriptors.
    if (!p.cancellable() && y < BACK_TOP * 3) y -= 32;
    if (y >= 156 && y < 200) {
      if (p.stage == UpdateProgress::Downloading) return row(progress[bank], (y - 156) / 2);
      return y >= TITLE_Y && y < TITLE_Y + TITLE_H ? row(progress[bank], y - TITLE_Y) : navy;
    }
    if (y >= CAPTION_Y && y < CAPTION_Y + CAPTION_H) return row(progress[bank], TITLE_H + y - CAPTION_Y);
    int d = y - BACK_TOP * 3;
    if (d < 0 || d >= BACK_H * 3) return nullptr;
    if (!p.cancellable()) return navy;
    return row(back, buttonRow(d));
  }

  static int buttonRow(int y) {
    if (y < 6) return y / 3;
    if (y >= 18 && y < 36) return y - 15;
    if (y < 51) return 2;
    return 21 + (y - 51) / 5;
  }

  // The halves mirror one another. Centers are 12 degrees apart with x rounded to a multiple of 8.
  static constexpr int X[] = {240, 280, 320, 352, 384, 408, 424, 432, 432, 424, 408, 384, 352};
  static constexpr int Y[] = {44, 48, 61, 81, 109, 142, 179, 220, 260, 301, 338, 371, 399};
  static int side(int y) {
    for (int i = 1; i <= 12; i++) if (y >= Y[i] - 6 && y <= Y[i] + 6) return i;
    return 0;
  }
  enum Ink { Track, Fill, Tip, Head, Tail };
  static Ink ink(UpdateProgress p, int phase, int index) {
    int age = (phase + DOTS - index) % DOTS;
    if (p.stage == UpdateProgress::Checking) return age < 2 ? Head : age < 4 ? Tail : Track;
    if (p.stage == UpdateProgress::Verifying) return age < 3 ? Tip : Fill;
    if (p.stage == UpdateProgress::Stopping || index >= p.pct / 4) return Track;
    return index + 1 == p.pct / 4 ? Tip : Fill;
  }

  // Four distinct chord widths per disc. A center on a 32-pixel boundary needs two adjacent DMA units.
  uint16_t* chord(int color, int offset, int shape) const {
    int unit = color * 20 + (offset == 0 ? 2 * shape : 8 + (offset / 8 - 1) * 4 + shape);
    return dots[unit / 60] + (unit % 60) * 32;
  }
  void makeDots() {
    static constexpr Col colors[] = {C_SLATE, C_MINT, C_WHITE, C_SKY, C_WATER};
    static constexpr int radius[] = {2, 4, 5, 6};
    for (int color = 0; color < 5; color++) for (int off = 0; off < 32; off += 8) {
      for (int k = 0; k < 4; k++) {
        uint16_t* line = chord(color, off, k);
        int x = off ? off : 32;
        memcpy(line, navy, off ? 64 : 128);
        for (int j = x - radius[k]; j <= x + radius[k]; ++j) line[j] = sysui::scol(colors[color]);
      }
    }
  }
  template<class F> void dot(F& span, int y, int index, UpdateProgress p, int phase) const {
    static constexpr int shape[] = {0, 1, 2, 2, 3, 3, 3, 3, 3, 2, 2, 1, 0};
    int i = index < 0 ? -index : index;
    int x = index < 0 ? W - X[i] : X[i];
    int off = x % 32;
    int c = ink(p, phase, 12 + index);
    span(y * W + x - (off ? off : 32), chord(c, off, shape[y - Y[i] + 6]), off ? 32 : 64);
  }
};
static_assert(UpdatePicture::CHUNK_BYTES <= 4092 && UpdatePicture::CHUNK_BYTES % 64 == 0,
              "Each sparse DMA chunk must fit one aligned descriptor");
}  // namespace board
