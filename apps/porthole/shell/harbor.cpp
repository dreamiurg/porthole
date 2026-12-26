// The harbor is painted only when something visible changes. The panel's two buffers are the cache.
#include "shell.h"
#include <stdio.h>
#include <string.h>
#include "harbor_font.h"
#include "shell_sprites.h"
#include "uk_fonts.h"
#include "utf8.h"

namespace {
using gfx565::circle;
using gfx565::rect;
using gfx565::roundRect;
using harbor::FONT18;
using ukfont::FONT24;
using ukfont::FONT36;
constexpr uint16_t SEA = rgb888_to_565(0x071a3d), DEEP = rgb888_to_565(0x020a21);
constexpr uint16_t CREAM = rgb888_to_565(0xfff3d7), GOLD = rgb888_to_565(0xffcb46), BRASS = rgb888_to_565(0xd97c22);
constexpr uint32_t SCARF[] = {0xff1838, 0xffbd14, 0x10d6e4, 0xbb50ff};

template<int Bytes, int Colors> struct Picture { uint16_t ink[Colors]; uint8_t px[Bytes]; };
struct Band { uint8_t scale, edge, count; };
struct Block { uint16_t ink[16]; uint8_t px[128]; };
#include "generated/harbor_edges.inc"
constexpr Block SCENES[][BLOCKS] = {
#include "generated/harbor_scene0.inc"
#include "generated/harbor_scene1.inc"
#include "generated/harbor_scene2.inc"
#include "generated/harbor_scene3.inc"
};
constexpr Picture<GAME_BYTES, 96> GAMES[] = {
#include "generated/harbor_games.inc"
};
constexpr Picture<FACE_BYTES, 112> FACES[] = {
#include "generated/harbor_faces.inc"
};
static_assert(sizeof FACES / sizeof *FACES == launcher::FACES, "one portrait per species");

// Build each row in internal RAM and copy contiguous scanlines to PSRAM.
void backdrop(int scene) {
  const Block* block = SCENES[scene];
  uint16_t row[480];
  auto* dst = gfx565::fb;
  for (auto [scale, edge, count] : BANDS) {
    for (int j = 0; j < 16; j++) {
      uint16_t* out = row;
      for (int i = 0; i < count; i++) {
        const auto& tile = block[i];
        for (int k = 0; k < 8; k++) {
          const auto pair = tile.px[j * 8 + k];
          const uint16_t a = tile.ink[pair >> 4], b = tile.ink[pair & 15];
          out[0] = out[1] = a;
          out[scale] = out[scale + 1] = b;
          if (scale == 3) { out[2] = a; out[5] = b; }
          out += scale * 2;
        }
      }
      for (int k = 0; k < scale; k++, dst += 480) memcpy(dst + edge * 16 * scale, row, count * 32 * scale);
    }
    block += count;
  }
}
int cx(ui::Box b) { return (b.x + b.w / 2) * 3; }
int cy(ui::Box b) { return (b.y + b.h / 2) * 3; }
void disc(int x, int y, int r, uint16_t fill, uint16_t rim = CREAM) {
  circle(x, y + 2, r + 2, DEEP);
  circle(x, y, r, rim);
  circle(x, y, r - 3, fill);
}
uint16_t shade(uint32_t hue, int v) {
  return rgb888_to_565(((hue >> 16) * v / 15 << 16) | (((hue >> 8) & 255) * v / 15 << 8) | ((hue & 255) * v / 15));
}
void portrait(int x, int y, int r, uint8_t id, bool lit) {
  const auto& im = FACES[launcher::portrait(id)];
  disc(x, y, r + 4, BRASS, lit ? GOLD : CREAM);
  uint16_t ink[128];
  memcpy(ink, im.ink, sizeof im.ink);
  for (int i = 0; i < 16; i++) ink[112 + i] = shade(SCARF[id / launcher::FACES % launcher::COLORS], i);
  const int step = (56 << 16) / (2 * r);
  for (int j = -r; j < r; j++) {
    int span = canvas::isqrt(r * r - j * j);
    const uint8_t* src = im.px + FACE_X[(j + r) * step >> 16];
    auto* dst = gfx565::fb + (y + j) * 480 + x - span;
    for (int u = (r - span) * step, k = 0; k < 2 * span; k++, u += step) *dst++ = ink[src[(u >> 16) - 28]];
  }
}
void glyph(const gfx::Sprite& s, int x, int y, int scale, uint16_t ink) {
  for (int j = 0; j < s.h; j++)
    for (int i = 0; i < s.w; i++)
      if (s.px[j * s.w + i] != C_T) rect(x + (i - s.w / 2) * scale, y + (j - s.h / 2) * scale, scale, scale, ink);
}
void label(const font::Font& f, const char* s, int x, int y, uint16_t ink = CREAM) {
  font::text(f, s, x - font::textWidth(f, s) / 2, y - f.lineHeight / 2, ink);
}
void panel(gfx565::Rect box, uint16_t fill, uint16_t rim) {
  const int x = box.x, y = box.y, w = box.w, h = box.h;
  roundRect({x - w/2 - 2, y - h/2, w + 4, h + 5}, 17, DEEP);
  roundRect({x - w/2, y - h/2, w, h}, 15, rim);
  roundRect({x - w/2 + 3, y - h/2 + 3, w - 6, h - 6}, 12, fill);
}
void action(const Input& in, ui::Box b, const char* text) {
  const bool down = ui::pressing(in, b);
  int x = cx(b), y = cy(b) + (down ? 3 : 0);
  panel({x, y, b.w * 3, 57}, BRASS, CREAM);
  roundRect({x - b.w * 3 / 2 + 3, y - 25, b.w * 3 - 6, down ? 51 : 46}, 12, GOLD);
  label(FONT24, text, x, y - 2, SEA);
}
void counter(uint8_t n, uint8_t total, int y) {
  char s[16];
  snprintf(s, sizeof s, "%d/%d", n, total);
  roundRect({191, y - 22, 98, 44}, 16, SEA);
  label(FONT36, s, 240, y);
}
void arrow(const Input& in, ui::Box b, bool right, bool gold) {
  const int x = cx(b), y = cy(b) + (ui::pressing(in, b) ? 3 : 0);
  disc(x, y, gold ? 27 : 35, gold ? GOLD : SEA);
  for (int i = -11; i <= 11; i++) circle(x + (right ? 1 : -1) * (6 - (i < 0 ? -i : i)), y + i, 4, gold ? SEA : CREAM);
}
// The start point stays fixed until release. Store only the current point and refresh on a new touch.
uint32_t touch(canvas::Frames<1>& frames, const Input& in) {
  if (in.pressed) frames.reset();
  return in.down ? 0x80000000u | (uint32_t)in.x << 23 | (uint32_t)in.y << 15 : 0;
}
void tag(const char* name, int x, int y, int width) {
  const auto& f = font::textWidth(FONT24, name) <= width ? FONT24 : FONT18;
  char cut[32];
  if (font::textWidth(f, name) > width) {
    int n = utf8::count(name);
    do {
      utf8::copy(cut, sizeof cut - 2, name, --n);
      strcat(cut, "..");
    } while (n && font::textWidth(f, cut) > width);
    name = cut;
  }
  int w = font::textWidth(f, name) + 14;
  roundRect({x - w/2, y - f.lineHeight/2 - 1, w, f.lineHeight + 3}, 10, SEA);
  label(f, name, x, y);
}
void player(const Input& in, ui::Box b, const shell::Record& p) {
  const bool down = ui::pressing(in, b);
  const int x = cx(b), y = b.y * 3 + 49 + (down ? 3 : 0);
  portrait(x, y, 41, p.avatar, down);
  if (p.pin) { disc(x + 29, y + 25, 14, SEA); glyph(SPR_LOCK, x + 28, y + 24, 2, CREAM); }
  tag(p.name, x, y + 58, x < 120 || x > 360 ? 73 : 84);
}
void gearProgress(const Input& in) {
  if (in.heldMs < 500 || !ui::pressing(in, shell::GEAR)) return;
  const int progress = 60 * in.heldMs / shell::SYS_HOLD_MS;
  rect(149, 433, 62, 7, DEEP); rect(269, 433, 62, 7, DEEP);
  rect(210 - progress, 434, progress, 5, GOLD); rect(270, 434, progress, 5, GOLD);
}
void deleteHint(const Input& in, int n, int rows) {
  if (in.down && in.heldMs >= launcher::DELETE_HINT_MS) {
    for (int i = 0; i < n; i++) {
      const auto target = launcher::picker(i, rows);
      if (!ui::pressing(in, target)) continue;
      int x = cx(target);
      rect(x - 31, target.y * 3 + 124, 62, 6, DEEP);
      rect(x - 30, target.y * 3 + 125, 60 * (in.heldMs - launcher::DELETE_HINT_MS) / (launcher::DELETE_HOLD_MS - launcher::DELETE_HINT_MS), 4, GOLD);
    }
  }
}
void batteryTag(const battery::Reading& b, uint8_t pct) {
  char s[8];
  snprintf(s, sizeof s, "%d%%", pct);
  const int w = 42 + font::textWidth(FONT18, s) + (b.charging ? 16 : 0), x = 240 - w / 2;
  roundRect({x - 1, 24, w + 2, 29}, 14, CREAM);
  roundRect({x + 1, 26, w - 2, 25}, 12, SEA);
  rect(x + 8, 32, 22, 13, CREAM); rect(x + 30, 36, 2, 5, CREAM);
  rect(x + 10, 34, 18, 9, SEA);
  rect(x + 10, 34, 18 * pct / 100, 9, pct <= 20 ? BRASS : rgb888_to_565(0x4ee780));
  font::text(FONT18, s, x + 36, 27, CREAM);
  if (b.charging) glyph(SPR_BOLT, x + w - 12, 38, 2, GOLD);
}
}  // namespace

void Shell::drawPick() {
  const auto b = sys_ ? sys_->battery() : battery::Reading{};
  const int shown = b.present() ? (b.pct + 2) / 5 * 5 : -1;
  const auto sky = clockTint(now_);
  const int n = prof_.count(), rows = n + (prof_.firstFree() >= 0);
  const uint32_t key = touch(harborFrames_, in_) | (sky << 9) | (b.charging << 8) | (shown + 1);
  harborFrames_.render(nullptr, 0, key, [&] {
    backdrop(sky);
    if (b.present()) batteryTag(b, shown);
    for (int i = 0; i < n; i++) player(in_, launcher::picker(i, rows), prof_.rec[prof_.nth(i)]);
    if (rows > n) {
      auto add = launcher::picker(n, rows);
      if (!n) action(in_, add, "+ New player");
      else {
        const int x = cx(add), y = add.y * 3 + 49 + (ui::pressing(in_, add) ? 3 : 0);
        disc(x, y, 40, SEA);
        rect(x - 4, y - 17, 8, 34, CREAM); rect(x - 17, y - 4, 34, 8, CREAM);
      }
    }
    if (sys_) {
      const int y = cy(shell::GEAR) + (ui::pressing(in_, shell::GEAR) ? 3 : 0);
      disc(240, y, 20, SEA, CREAM);
      glyph(SPR_GEAR, 239, y - 1, 2, CREAM);
    }
  });
  // Only the progress indicator moves during a stationary hold.
  if (titleMs_) drawSleepRing(34);
  if (sys_ && !adminPin_ && kidsHere()) gearProgress(in_);
  deleteHint(in_, n, rows);
}

namespace {
void swatch(const Input& in, int i, bool chosen) {
  const auto b = launcher::scarf(i);
  const int x = cx(b), y = cy(b) + (ui::pressing(in, b) ? 3 : 0);
  disc(x, y, 30, shade(SCARF[i], 10), chosen ? GOLD : CREAM);
  circle(x, y - 2, 25, shade(SCARF[i], 15));
  if (!chosen) return;
  for (int k = -9; k <= 17; k++) {
    const int j = k < 0 ? -k : k;
    circle(x - 4 + k, y + 10 - j, 5, SEA);
  }
  for (int k = -9; k <= 17; k++) circle(x - 4 + k, y + 9 - (k < 0 ? -k : k), 3, CREAM);
}
void balance(int x, int y, uint32_t stars) {
  char s[16]; snprintf(s, sizeof s, "%lu", (unsigned long)stars);
  int left = x - (font::textWidth(FONT24, s) + 29) / 2;
  constexpr int spans[] = {3, 7, 23, 17, 13};
  for (int i = 0; i < 5; i++) rect(left + 11 - spans[i]/2, y - 11 + i*4, spans[i], 4, GOLD);
  rect(left + 4, y + 9, 5, 3, GOLD); rect(left + 14, y + 9, 5, 3, GOLD);
  font::text(FONT24, s, left + 29, y - FONT24.lineHeight/2, CREAM);
}
void timeRow(int y, const char* title, uint32_t seconds) {
  char s[24];
  unsigned h = seconds / 3600, m = seconds / 60 % 60;
  if (h) snprintf(s, sizeof s, "%uh %02um", h, m);
  else if (seconds && !m) snprintf(s, sizeof s, "%us", (unsigned)seconds);
  else snprintf(s, sizeof s, "%u min", m);
  const auto& f = font::textWidth(FONT24, s) <= 152 ? FONT24 : FONT18;
  font::text(FONT24, title, 91, y - FONT24.lineHeight/2, SEA);
  font::text(f, s, 389 - font::textWidth(f, s), y - f.lineHeight/2, SEA);
}
void sun(const Input& in) {
  const auto b = launcher::LIGHT;
  const int x = cx(b), y = cy(b) + (ui::pressing(in, b) ? 3 : 0);
  disc(x, y, 29, SEA); circle(x, y, 10, GOLD);
  for (int k = -1; k <= 1; k += 2) {
    rect(x - 2, y + k * 18 - 4, 5, 8, GOLD); rect(x + k * 18 - 4, y - 2, 8, 5, GOLD);
    for (int j = -1; j <= 1; j += 2) rect(x + j * 13 - 3, y + k * 13 - 3, 6, 6, GOLD);
  }
}
void gameBadge(const Input& in, ui::Box b, const App& app, uint8_t id) {
  const bool down = ui::pressing(in, b);
  const int x = cx(b) < 80 ? 68 : cx(b) > 400 ? 412 : cx(b);
  constexpr int R = 42;
  const int y = b.y * 3 + R + (down ? 3 : 0);
  disc(x, y, R + 3, SEA, down ? GOLD : CREAM);
  if (id && id <= sizeof GAMES / sizeof *GAMES) {
    const auto& im = GAMES[id - 1];
    for (int j = -R; j < R; j++) {
      const int span = canvas::isqrt(R * R - j * j);
      auto* dst = gfx565::fb + (y + j) * 480 + x;
      const uint8_t* row = im.px + GAME_X[(j + R) / 2];
      for (int i = -span; i < span; i++) dst[i] = im.ink[row[(i + R) / 2 - R / 2]];
    }
  } else {   // An add-on without a round illustration still supplies its original launcher sprite.
    const auto& icon = app.icon();
    for (int j = 0; j < icon.h; j++) for (int i = 0; i < icon.w; i++) {
      uint8_t c = icon.px[j * icon.w + i];
      if (c != C_T) rect(x - icon.w + i * 2, y - icon.h + j * 2, 2, 2, rgb888_to_565(PALETTE_RGB[c]));
    }
  }
  tag(app.name(), x, y + R + 8, 121);
}
}  // namespace

void Shell::drawAvatar() {
  const uint8_t a = draft_.avatar;
  harborFrames_.render(nullptr, 0, touch(harborFrames_, in_) | a, [&] {
    backdrop(3);
    ui::sign565(true, ui::pressingSign(in_));
    counter(launcher::portrait(a) + 1, launcher::FACES, 91);
    portrait(240, 205, 90, a, true);
    arrow(in_, launcher::faceArrow(false), false, false);
    arrow(in_, launcher::faceArrow(true), true, false);
    for (int i = 0; i < launcher::COLORS; i++) swatch(in_, i, a / launcher::FACES % launcher::COLORS == i);
    int x = cx(launcher::ROLL), y = cy(launcher::ROLL) + (ui::pressing(in_, launcher::ROLL) ? 3 : 0);
    disc(x, y, 30, SEA);
    roundRect({x - 17, y - 17, 35, 35}, 6, CREAM);
    for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) if (i*i == j*j) circle(x + 9*i, y + 9*j, 3, SEA);
    action(in_, launcher::SAVE, "Save");
  });
}

void Shell::drawLog() {
  harborFrames_.render(nullptr, 0, touch(harborFrames_, in_) | (os::dayOf(now_) & 0x7fff), [&] {
    backdrop(3);
    ui::sign565(true, ui::pressingSign(in_));
    portrait(133, 124, 48, rec().avatar, true);
    char title[24]; snprintf(title, sizeof title, "%s's Log", rec().name);
    tag(font::textWidth(FONT18, title) > 124 ? rec().name : title, 248, 105, 124);
    roundRect({190, 126, 116, 36}, 12, SEA);
    balance(248, 143, rec().stars);
    sun(in_);
    const auto& log = prof_.log[active_];
    panel({240, 262, 346, 155}, CREAM, BRASS);
    timeRow(216, "Today", log.today(now_));
    timeRow(262, "Last 7 days", log.week(now_));
    timeRow(308, "All time", log.total());
    rect(88, 239, 304, 2, BRASS); rect(88, 285, 304, 2, BRASS);
    action(in_, launcher::CHANGE_AVATAR, "Change avatar");
  });
}

void Shell::drawWheel() {
  harborFrames_.render(nullptr, 0, touch(harborFrames_, in_) | (os::dayOf(now_) & 0x7fff), [&] {
    int on[MAX_APPS]; const int n = games(on);
    const launcher::Pages pg = pages(on, n);
    if (page_ >= pg.total()) page_ = 0;
    const int start = pg.first(page_), m = pg.count(page_);
    backdrop(3);
    ui::sign565(true, ui::pressingSign(in_));
    if (pg.workshop(page_)) tag("Workshop", 240, 105, 121);
    for (int i = 0; i < m; i++) {
      const auto b = launcher::wheel(i, m);
      int k = on[start + i];
      gameBadge(in_, b, *apps_[k], ids_[k]);
      if (tileDot(k)) ui::newDot565(b);
    }
    const bool down = ui::pressing(in_, launcher::PROFILE);
    portrait(240, down ? 219 : 216, 75, rec().avatar, down);
    panel({240, 305, 132, 61}, SEA, CREAM);
    char title[24]; snprintf(title, sizeof title, "%s's Log", rec().name);
    tag(title, 240, 292, 112);
    balance(240, 318, rec().stars);
    counter(page_ + 1, pg.total(), 417);
    bool before = false, after = false;
    for (int i = 0; i < n; i++)
      if (pg.pageOf(i) != page_ && tileDot(on[i])) (pg.pageOf(i) < page_ ? before : after) = true;
    for (int i = 0; i < 2; i++) {
      if (i ? page_ + 1 >= pg.total() : page_ == 0) continue;
      auto b = launcher::pageArrow(i);
      arrow(in_, b, i, true);
      if (i ? after : before) ui::newDot565(b);
    }
  });
}
