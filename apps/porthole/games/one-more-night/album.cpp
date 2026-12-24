#include "album.h"
#include "crc32.h"
#include "gfx565.h"
#include "packed_image.h"
#include <cstring>
#include <new>

namespace island {
namespace {
constexpr unsigned PIXELS = 480 * 480, SLOTS = unsigned(Card::Count);
static_assert(LAYOUT == 3256193764u, "Publish and pin matching Island art before changing the layout");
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
  if (!id || card == Card::Compare || card == Card::Paint) return nullptr;
  for (auto& art : seen_) {
    if (art == id) return nullptr;
    if (!art) return &art;
  }
  return nullptr;
}
bool Album::picture(const Block* blocks, uint16_t* dst, const Block* shared) {
  if (!dst) return false;
  for (int i = 0; i < 10; i++) {
    constexpr unsigned words = 480 * 48;
    if (shared && !memcmp(blocks+i, shared+i, sizeof(Block)))
      memcpy(dst + i*words, image_.get() + i*words, words * 2);
    else if (!decode(blocks[i], dst + i*words, 480, 48)) return false;
  }
  return true;
}
bool Album::layers(Card card, const Entry& e, bool preview) {
  extra_.reset();
  const uint32_t id = preview && e.extra[0].words ? os::crc32(e.extra, sizeof e.extra) : 0;
  auto* slot = previewSlot(card, id);
  if (card == Card::Paint) {
    extra_.reset(new (std::nothrow) uint16_t[276 * 113]);
    if (!decode(e.extra[0], extra_.get(), 276, 113)) return false;
  } else if (card == Card::Compare || slot) {
    extra_.reset(new (std::nothrow) uint16_t[PIXELS]);
    if (!picture(e.extra, extra_.get(), e.image)) return false;
  }
  if (!decode(e.targets, targets_.get(), 128, 100)) return false;
  hints_ = false;
  const auto* cells = reinterpret_cast<const uint8_t*>(targets_.get());
  for (int i = 0; i < 160 * 160; i++) {
    if ((cells[i] & 127) >= int(Command::Count)) return damaged();
    if (cells[i] & 128) hints_ = true;
  }
  if (!motion(e.animation)) return false;
  if (slot) *slot = id;  // A failed read must not consume the clean preview in the manual copy.
  return true;
}
bool Album::readCard(Card card, bool preview) {
  damaged_ = false;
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
  if (!image_) image_.reset(new (std::nothrow) uint16_t[PIXELS]);
  if (!buffer_) buffer_.reset(new (std::nothrow) uint8_t[MAX_BLOCK]);
  if (!targets_) targets_.reset(new (std::nothrow) uint16_t[12800]);
  if (!image_ || !buffer_ || !targets_) return false;
  const Entry& e = entries_[unsigned(card)];
  return picture(e.image, image_.get()) && layers(card, e, preview);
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
    auto* q = gfx565::fb + (pos / 240 * 480 + pos % 240) * 2;
    q[0] = q[1] = q[480] = q[481] = p[1];
  }
}
void Album::highlight() const {
  const auto* mask = reinterpret_cast<const uint8_t*>(targets_.get());
  for (int y = 0; y < 480; y++) for (int x = 0; x < 480; x++) {
    if (!(mask[y / 3 * 160 + x / 3] & 128)) continue;
    auto& px = gfx565::fb[y * 480 + x];
    const unsigned r = ((px >> 11) * 3 + 31) / 4;
    const unsigned g = (((px >> 5) & 63) * 3 + 54) / 4;
    px = uint16_t((r << 11) | (g << 5) | ((px & 31) * 3 + 10) / 4);
  }
}
}  // namespace island
