#include "album.h"
#include "crc32.h"
#include "gfx565.h"
#include "ground.h"
#include "packed_image.h"
#include <cstring>
#include <new>

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; highlights and motion draw every frame
#endif

namespace island {
namespace {
constexpr unsigned PIXELS = 480 * 480, SLOTS = unsigned(Card::Count);
static_assert(LAYOUT == 350434119u, "Publish and pin matching Island art before changing the layout");
constexpr unsigned MAX_BLOCK = 96 * 1024;
struct Header { char magic[4]; uint32_t layout, length, crc; };
}  // namespace

void Album::bind(const pt_services* svc) {
  close();
  constexpr size_t needed = offsetof(pt_services, island_cancel) + sizeof(pt_services::island_cancel);
  svc_ = svc && svc->abi == PT_API && svc->size >= needed ? svc : nullptr;
}
PackStatus Album::status() const {
  if (!svc_) return {};
  uint32_t percent;
  auto state = Media(svc_->island_status(&percent));
  return {state, percent};
}
bool Album::readIndex() {
  const int32_t size = svc_->island_size(file_);
  if (size < 0) return false;
  if (size_t(size) < sizeof(Header) + sizeof(Entry) * SLOTS || size > 64 * 1024 * 1024) return damaged();
  Header h;
  if (!svc_->island_read(file_, 0, &h, sizeof h)) return false;
  if (memcmp(h.magic, "ISL2", 4) || h.layout != LAYOUT || h.length != uint32_t(size)) return damaged();
  if (!svc_->island_read(file_, sizeof h, entries_.get(), sizeof(Entry) * SLOTS)) return false;
  if (os::crc32(entries_.get(), sizeof(Entry) * SLOTS) != h.crc) return damaged();
  length_ = h.length;
  return true;
}
void Album::suspend() {
  current_ = nullptr;
  ahead_ = {};
  if (file_) svc_->island_close(file_);
  file_ = nullptr;
  manual_ = false;
}
void Album::close() {
  requested_ = false;
  release();
}
void Album::release() {
  suspend();
  buffer_.reset(); entries_.reset(); image_.reset(); targets_.reset();
  extra_.reset(); animation_.reset();
  count_ = 0;
}
bool Album::decode(const Block& b, uint16_t* dst, int w, int h) {
  if (!dst) return false;
  if (!b.size || b.size > MAX_BLOCK || b.words != unsigned(w * h) ||
      b.offset > length_ || b.size > length_ - b.offset) return damaged();
  if (!svc_->island_read(file_, b.offset, buffer_.get(), b.size)) return false;
  bool oom;
  if (packed565::decode({uint16_t(w), uint16_t(h), buffer_.get(), b.size}, dst, &oom)) return true;
  return oom ? false : damaged();
}
bool Album::motion(const Block& b) {
  count_ = 0;
  animation_.reset();
  if (!b.words) return true;
  if (b.words > PIXELS || b.words % 480) return damaged();
  animation_.reset(new (std::nothrow) uint16_t[b.words]);
  if (!decode(b, animation_.get(), 480, b.words / 480)) return false;
  count_ = animation_[0]; interval_ = animation_[1];
  if (count_ > 172 || !interval_) return damaged();
  unsigned pos = 2;
  for (unsigned i = 0; i < count_; ++i) {
    if (pos >= b.words) return damaged();
    frames_[i] = pos;
    pos += 1 + animation_[pos] * 2;
    if (pos > b.words) return damaged();
  }
  return true;
}
void Album::resetPreviews() { memset(seen_, 0, sizeof seen_); }
uint32_t* Album::previewSlot(Card card, uint32_t id) {
  if (card >= Card::N_tart) return nullptr;
  if (!id || card == Card::Compare || card == Card::Paint) return nullptr;
  for (auto& art : seen_) {
    if (art == id) return nullptr;
    if (!art) return &art;
  }
  return nullptr;
}
// Only data from this open file can be shared. On suspend both descriptor pointers expire.
bool Album::strip(const Block* blocks, uint16_t* dst, const Block* shared, const uint16_t* source, unsigned row) {
  constexpr unsigned words = 480 * 48;
  if (!shared || memcmp(blocks + row, shared + row, sizeof(Block)))
    return decode(blocks[row], dst + row * words, 480, 48);
  if (dst != source) memcpy(dst + row * words, source + row * words, words * 2);
  return true;
}

bool Album::picture(const Block* blocks, Pixels& dst, Layer& ready, const Block* shared) {
  if (!ready.pixels && !dst) dst.reset(new (std::nothrow) uint16_t[PIXELS]);
  auto* pixels = ready.pixels ? ready.pixels.get() : dst.get();
  if (!pixels) return false;
  for (unsigned i = ready.rows; i < 10; i++)
    if (!strip(blocks, pixels, shared, image_.get(), i)) return false;
  if (ready.pixels) dst = std::move(ready.pixels);
  return true;
}

void Album::anticipate(Card card) {
  ahead_ = {};
  if (!current_ || card >= Card::Count) return;
  const Entry& e = entries_[unsigned(card)];
  if (current_ == &e) return;
  ahead_.page = &e;
  ahead_.extra = card == Card::Compare || (card >= Card::N_tart && e.extra[0].words) || (e.extra[0].words && previewSlot(card, os::crc32(e.extra, sizeof e.extra)));
}

void Album::prefetch() {
  const Entry* page = ahead_.page;
  if (!page) return;
  const bool extra = ahead_.base.rows == 10;
  Layer& layer = extra ? ahead_.preview : ahead_.base;
  if (layer.rows == 10 || (extra && !ahead_.extra)) return;
  if (!layer.pixels) layer.pixels.reset(new (std::nothrow) uint16_t[PIXELS]);
  // One strip per idle frame. Speculation never consumes a preview or triggers repair.
  const Block* blocks = extra ? page->extra : page->image;
  const Block* shared = extra ? page->image : current_->image;
  const auto* source = extra ? ahead_.base.pixels.get() : image_.get();
  if (layer.pixels && strip(blocks, layer.pixels.get(), shared, source, layer.rows)) ++layer.rows;
  else if (extra) { layer = {}; ahead_.extra = false; }
  else ahead_ = {};
}

bool Album::layers(Card card, const Entry& e, bool preview) {
  extra_.reset();
  const uint32_t id = preview && e.extra[0].words ? os::crc32(e.extra, sizeof e.extra) : 0;
  auto* slot = previewSlot(card, id);
  if (card == Card::Paint) {
    extra_.reset(new (std::nothrow) uint16_t[276 * 113]);
    if (!decode(e.extra[0], extra_.get(), 276, 113)) return false;
  } else if (card == Card::Compare || slot || (card >= Card::N_tart && e.extra[0].words)) {
    if (!picture(e.extra, extra_, ahead_.preview, e.image)) return false;
  }
  if (!targets(e.targets)) return false;
  if ((!current_ || memcmp(&current_->animation, &e.animation, sizeof(Block))) && !motion(e.animation)) return false;
  if (slot) *slot = id;  // Only a successfully opened page owns this preview.
  return true;
}
bool Album::targets(const Block& block) {
  if (current_ && !memcmp(&current_->targets, &block, sizeof block)) return true;
  if (!decode(block, targets_.get(), 128, 100)) return false;
  memset(area_, 0, sizeof area_);
  hints_ = false;
  const auto* cells = reinterpret_cast<const uint8_t*>(targets_.get());
  for (int i = 0; i < 160 * 160; i++) {
    if ((cells[i] & 127) >= int(Command::Count)) return damaged();
    if (cells[i] & 127) ++area_[cells[i] & 127];
    if (cells[i] & 128) hints_ = true;
  }
  return true;
}
Command Album::primary() const {
  // Prefer the largest forward target. Navigation controls stay available on demand.
  using K = Command;
  K best = K::None;
  for (int i = 1; i < int(K::Count); ++i) {
    const auto k = K(i);
    if (k == K::Menu || k == K::Back || k == K::Home || k == K::Replay ||
        k == K::Erase || k == K::Stripes || k == K::Mountain) continue;
    if (area_[i] > area_[int(best)]) best = k;
  }
  return best;
}
bool Album::readCard(Card card, bool preview) {
  damaged_ = false;
  ground::forget();
  if (!file_) {
    int32_t manual = manual_;
    file_ = svc_->island_open(&manual);
    manual_ = manual;
    if (!file_) {
      damaged_ = status().state == Media::Damaged;  // Blank card or absent fallback.
      return false;
    }
    if (!entries_) entries_.reset(new (std::nothrow) Entry[SLOTS]);
    if (!entries_ || !readIndex()) return false;
  }
  if (!buffer_) buffer_.reset(new (std::nothrow) uint8_t[MAX_BLOCK]);
  if (!targets_) targets_.reset(new (std::nothrow) uint16_t[12800]);
  if (!buffer_ || !targets_) return false;
  const Entry& e = entries_[unsigned(card)];
  if (ahead_.page != &e) ahead_ = {};
  if (!picture(e.image, image_, ahead_.base, current_ ? current_->image : nullptr) || !layers(card, e, preview)) return false;
  current_ = &e;
  ahead_ = {};
  return true;
}
bool Album::load(Card card, bool preview) {
  if (!svc_ || card >= Card::Count) { close(); return false; }
  bool ok = readCard(card, preview);
  if (!ok && damaged_ && file_ && !manual_) {
    suspend();
    manual_ = true;
    ok = readCard(card, preview);
  }
  if (ok) { requested_ = false; return true; }
  release();
  // Only proven damage or a missing file warrants a transfer. A failed automatic reload
  // waits for an explicit retry (close) rather than scheduling another download.
  if (damaged_ && !requested_) {
    requested_ = true;
    svc_->island_repair();
  }
  return false;
}
Command Album::command(int x, int y) const {
  if (!targets_ || unsigned(x) >= 160 || unsigned(y) >= 160) return Command::None;
  return Command(reinterpret_cast<const uint8_t*>(targets_.get())[y * 160 + x] & 127);
}

void Album::animate(uint32_t elapsed) const {
  if (!count_) return;
  const auto* p = animation_.get() + frames_[elapsed / interval_ % count_];
  for (int n = *p++; n; --n, p += 2) {
    unsigned pos = p[0];
    if (pos >= 240 * 240) continue;
    ground::mark(pos % 240 * 2, pos / 240 * 2, 2, 2);
    auto* q = gfx565::fb + (pos / 240 * 480 + pos % 240) * 2;
    q[0] = q[1] = q[480] = q[481] = p[1];
  }
}
static uint16_t lit(uint16_t px, bool pressed) {
  // Deepen the pressed target without putting a rectangle around the painted object.
  if (pressed) return uint16_t(((px & 0xf7de) >> 1) + ((px & 0xe79c) >> 2));
  const unsigned r = ((px >> 11) * 3 + 31) / 4;
  const unsigned g = (((px >> 5) & 63) * 3 + 54) / 4;
  return uint16_t((r << 11) | (g << 5) | ((px & 31) * 3 + 10) / 4);
}
void Album::highlight(Command pressed) const {
  const auto* mask = reinterpret_cast<const uint8_t*>(targets_.get());
  for (int y = 0; y < 160; y++) for (int x = 0; x < 160; x++) {
    const unsigned cell = mask[y * 160 + x];
    if (pressed == Command::None ? !(cell & 128) : (cell & 127) != unsigned(pressed)) continue;
    ground::mark(x * 3, y * 3, 3, 3);
    auto* dst = gfx565::fb + y * 3 * 480 + x * 3;
    for (int r = 0; r < 3; ++r) for (int i = 0; i < 3; ++i) {
      auto& px = dst[r * 480 + i];
      px = lit(px, pressed != Command::None);
    }
  }
}
}  // namespace island
