#include "album.h"
#include "crc32.h"
#include "gfx565.h"
#include "packed_image.h"
#include <cstring>
#include <new>

namespace island {
namespace {
constexpr unsigned PIXELS = 480 * 480, SLOTS = unsigned(Card::Count);
constexpr unsigned MAX_BLOCK = 96 * 1024;
struct Header { char magic[4]; uint32_t layout, length, crc; };
}  // namespace

bool Album::open() {
  if (file_) return true;
  file_ = openPack();
  if (!file_) return false;
  Header h;
  if (fread(&h, sizeof h, 1, file_) != 1 || memcmp(h.magic, "ISL2", 4) ||
      h.layout != LAYOUT || h.length > 64 * 1024 * 1024) return false;
  if (!entries_) entries_.reset(new (std::nothrow) Entry[SLOTS]);
  if (!entries_ || fread(entries_.get(), sizeof(Entry), SLOTS, file_) != SLOTS ||
      os::crc32(entries_.get(), sizeof(Entry) * SLOTS) != h.crc) return false;
  length_ = h.length;
  return !fseek(file_, 0, SEEK_END) && ftell(file_) == long(length_);
}
void Album::suspend() {
  if (file_) closePack(file_);
  file_ = nullptr;
}
void Album::close() {
  suspend();
  buffer_.reset(); entries_.reset(); image_.reset(); targets_.reset();
  extra_.reset(); animation_.reset();
}
bool Album::decode(const Block& b, uint16_t* dst, int w, int h) {
  if (!dst || !b.size || b.size > MAX_BLOCK || b.words != unsigned(w * h) ||
      b.offset > length_ || b.size > length_ - b.offset) return false;
  if (fseek(file_, long(b.offset), SEEK_SET) || fread(buffer_.get(), 1, b.size, file_) != b.size) return false;
  return packed565::decode({uint16_t(w), uint16_t(h), buffer_.get(), b.size}, dst);
}
bool Album::motion(const Block& b) {
  count_ = 0;
  animation_.reset();
  if (!b.words) return true;
  if (b.words > PIXELS || b.words % 480) return false;
  animation_.reset(new (std::nothrow) uint16_t[b.words]);
  if (!decode(b, animation_.get(), 480, b.words / 480)) return false;
  count_ = animation_[0]; interval_ = animation_[1];
  if (count_ > 172 || !interval_) return false;
  unsigned pos = 2;
  for (unsigned i = 0; i < count_; ++i) {
    if (pos >= b.words) return false;
    frames_[i] = pos;
    pos += 1 + animation_[pos] * 2;
    if (pos > b.words) return false;
  }
  return true;
}
void Album::resetPreviews() { memset(seen_, 0, sizeof seen_); }
bool Album::firstLook(const Entry& e) {
  const auto id = os::crc32(e.extra, sizeof e.extra);
  for (auto& art : seen_) {
    if (art == id) return false;
    if (!art) { art = id; return true; }
  }
  return false;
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
  if (card == Card::Paint) {
    extra_.reset(new (std::nothrow) uint16_t[276 * 113]);
    if (!decode(e.extra[0], extra_.get(), 276, 113)) return false;
  } else if (card == Card::Compare || (preview && e.extra[0].words && firstLook(e))) {
    extra_.reset(new (std::nothrow) uint16_t[PIXELS]);
    if (!picture(e.extra, extra_.get(), e.image)) return false;
  }
  if (!decode(e.targets, targets_.get(), 128, 100)) return false;
  hints_ = false;
  const auto* cells = reinterpret_cast<const uint8_t*>(targets_.get());
  for (int i = 0; i < 160 * 160; i++) {
    if ((cells[i] & 127) >= int(Command::Count)) return false;
    if (cells[i] & 128) hints_ = true;
  }
  return motion(e.animation);
}
bool Album::load(Card card, bool preview) {
  if (card >= Card::Count || !open()) { close(); return false; }
  if (!image_) image_.reset(new (std::nothrow) uint16_t[PIXELS]);
  if (!buffer_) buffer_.reset(new (std::nothrow) uint8_t[MAX_BLOCK]);
  if (!targets_) targets_.reset(new (std::nothrow) uint16_t[12800]);
  const Entry& e = entries_[unsigned(card)];
  if (buffer_ && picture(e.image, image_.get()) && layers(card, e, preview)) return true;
  close();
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
