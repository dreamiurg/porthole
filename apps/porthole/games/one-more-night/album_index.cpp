// ISL2 uses explicit descriptors. ISL3 shares one directory across all pages.
// In both cases the on-card index stays compact and immutable until suspend.
#include "album.h"
#include "crc32.h"
#include <cstring>
#include <new>

namespace island {
namespace {
constexpr unsigned CARDS = unsigned(Card::Count), SLOTS = 22;
struct Header { char magic[4]; uint32_t layout, length, crc; };
struct Legacy { uint32_t offset, size, words; };
struct Prefix { uint32_t first, count; };

template<typename T> T get(const uint8_t* bytes) {
  T value;
  memcpy(&value, bytes, sizeof value);
  return value;
}

struct Directory {
  const uint8_t* index;
  uint32_t count;

  uint32_t end(unsigned id) const {
    return get<uint32_t>(index + (id ? 4 + 4 * id : 0));
  }
  unsigned meta(unsigned id) const {
    return get<uint16_t>(index + 8 + 4 * count + 2 * (id - 1));
  }
  unsigned ref(unsigned page, unsigned slot) const {
    return get<uint16_t>(index + 8 + 6 * count + 2 * (page * SLOTS + slot));
  }

  // Use the otherwise idle compressed buffer to reject conflicting roles.
  // A common stream is never itself a strip or a reference to another stream.
  enum Role : uint8_t { Strip = 1, Common, Taps, Paint, Motion };
  bool check(uint8_t* roles, unsigned id, Role role) const {
    if (!id || id > count || (roles[id] && roles[id] != role)) return false;
    roles[id] = role;
    const unsigned m = meta(id);
    if (role == Motion) return m && m <= 480;
    if (!m || role != Strip) return !m;
    if (m > count || (roles[m] && roles[m] != Common)) return false;
    roles[m] = Common;
    return meta(m) && meta(m) < 1440;
  }
  bool page(uint8_t* roles, unsigned i) const {
    for (unsigned row = 0; row < 10; ++row)
      if (!check(roles, ref(i, row), Strip)) return false;
    if (!check(roles, ref(i, 10), Taps)) return false;
    const bool paint = i == unsigned(Card::Paint);
    const bool extra = ref(i, 11) || i == unsigned(Card::Compare);
    for (unsigned row = 0; row < 10; ++row) {
      const unsigned id = ref(i, 11 + row);
      const bool required = paint ? !row : extra;
      if (required ? !check(roles, id, paint ? Paint : Strip) : id != 0) return false;
    }
    return !ref(i, 21) || check(roles, ref(i, 21), Motion);
  }
};
}  // namespace

bool Album::readIndex() {
  const int32_t size = svc_->island_size(file_);
  if (size < 0) return false;
  if (size_t(size) < sizeof(Header) + sizeof(Prefix) || size > 64 * 1024 * 1024) return damaged();
  Header h;
  if (!fetch(0, &h, sizeof h)) return false;
  if (h.layout != LAYOUT || h.length != uint32_t(size)) return damaged();
  length_ = h.length;
  if (!memcmp(h.magic, "ISL3", 4)) return compactIndex(h.crc);
  constexpr unsigned bytes = sizeof(Legacy) * SLOTS * CARDS;
  if (memcmp(h.magic, "ISL2", 4) || length_ < sizeof h + bytes) return damaged();
  streams_ = 0;
  index_.reset(new (std::nothrow) uint8_t[bytes]);
  if (!index_ || !fetch(sizeof h, index_.get(), bytes)) return false;
  return os::crc32(index_.get(), bytes) == h.crc || damaged();
}

bool Album::compactIndex(uint32_t crc) {
  Prefix p;
  if (!fetch(sizeof(Header), &p, sizeof p)) return false;
  if (!p.count || p.count > UINT16_MAX) return damaged();
  const uint32_t bytes = sizeof p + 6 * p.count + 2 * SLOTS * CARDS;
  if (p.first != sizeof(Header) + bytes || p.first >= length_) return damaged();
  index_.reset(new (std::nothrow) uint8_t[bytes]);
  if (!index_) return false;
  memcpy(index_.get(), &p, sizeof p);
  if (!fetch(sizeof(Header) + sizeof p, index_.get() + sizeof p, bytes - sizeof p)) return false;
  if (os::crc32(index_.get(), bytes) != crc) return damaged();
  const Directory d{index_.get(), p.count};
  if (d.end(p.count) != length_) return damaged();
  for (unsigned id = 1; id <= p.count; ++id)
    if (d.end(id) <= d.end(id - 1) || d.end(id) - d.end(id - 1) > MAX_BLOCK) return damaged();
  memset(buffer_.get(), 0, p.count + 1);
  for (unsigned i = 0; i < CARDS; ++i)
    if (!d.page(buffer_.get(), i)) return damaged();
  streams_ = p.count;
  return true;
}

Album::Block Album::block(Card card, unsigned slot) const {
  if (!streams_) {
    const auto b = get<Legacy>(index_.get() + sizeof(Legacy) * (unsigned(card) * SLOTS + slot));
    return {b.offset, b.size, b.words, 0};
  }
  const Directory d{index_.get(), streams_};
  const unsigned id = d.ref(unsigned(card), slot);
  if (!id) return {};
  unsigned words = 480 * 48;
  if (slot == 21) words = d.meta(id) * 480;
  if (slot == 10) words = 12800;
  if (card == Card::Paint && slot == 11) words = 276 * 113;
  return {d.end(id - 1), d.end(id) - d.end(id - 1), words, slot == 21 ? 0 : d.meta(id)};
}

const Album::Entry& Album::entry(Card card) {
  if (current_ && current_->card == card) return *current_;
  if (ahead_.page && ahead_.page->card == card) return *ahead_.page;
  ahead_ = {};  // A different prediction may occupy the free descriptor.
  Entry& page = pages_[current_ == &pages_[0] ? 1 : 0];
  page.card = card;
  for (unsigned i = 0; i < 10; ++i) {
    page.image[i] = block(card, i);
    page.extra[i] = block(card, 11 + i);
  }
  page.targets = block(card, 10);
  page.animation = block(card, 21);
  return page;
}
namespace {
void scatter(uint16_t* dst, const uint8_t* bits, bool common, const uint16_t* src) {
  for (unsigned i = 0; i < 1440; ++i) {
    if (bool(bits[i / 8] & (1 << (i % 8))) != common) continue;
    memcpy(dst + 16 * i, src, 32);
    src += 16;
  }
}
}  // namespace

// Asks for both halves of a shared strip at once, so that they travel together.
bool Album::here(const Block& b) {
  if (!streamed_ || b.size > MAX_BLOCK) return true;
  const bool own = fetch(b.offset, buffer_.get(), b.size);
  if (!b.common) return own;
  const Directory d{index_.get(), streams_};
  const uint32_t start = d.end(b.common - 1);
  return fetch(start, buffer_.get(), d.end(b.common) - start) && own;
}

bool Album::sharedStrip(Block b, uint16_t* dst, Mask& mask, bool reuse) {
  const Directory d{index_.get(), streams_};
  const unsigned id = b.common, spans = d.meta(id);
  const Block common{d.end(id - 1), d.end(id) - d.end(id - 1), 0, 0};
  // A variant on either side of the common stream costs one seek if both
  // fit below the largest possible decoded tail (48 rows + mask).
  const unsigned bytes = common.size + b.size;
  const bool adjacent = d.end(id) == b.offset || b.offset + b.size == common.offset;
  const bool pair = !reuse && adjacent && bytes <= MAX_BLOCK - 49 * 960;
  const unsigned first = b.offset < common.offset ? b.offset : common.offset;
  if (pair && !fetch(first, buffer_.get(), bytes)) return false;

  // One aligned tail buffer, reused after scattering each half. A compressed
  // stream must end before its decoded bytes start, even on a corrupt card.
  auto unpack = [&](Block stream, unsigned bytes) -> const uint16_t* {
    const unsigned rows = (bytes + 959) / 960;
    const unsigned start = MAX_BLOCK - rows * 960;
    if (stream.size > start) { damaged(); return nullptr; }
    stream.words = rows * 480;
    auto* out = reinterpret_cast<uint16_t*>(buffer_.get() + start);
    const auto* packed = pair ? buffer_.get() + (stream.offset - first) : nullptr;
    return decode(stream, out, 480, rows, packed) ? out : nullptr;
  };
  if (!reuse) {
    const auto* src = unpack(common, sizeof mask.bits + 32 * spans);
    if (!src) return false;
    const auto* bits = reinterpret_cast<const uint8_t*>(src);
    unsigned count = 0;
    for (unsigned i = 0; i < sizeof mask.bits; ++i) count += __builtin_popcount(bits[i]);
    if (count != spans) return damaged();
    memcpy(mask.bits, bits, sizeof mask.bits);
    mask.id = id;
    scatter(dst, mask.bits, true, src + sizeof mask.bits / 2);
  }
  const auto* patch = unpack(b, (1440 - spans) * 32);
  if (!patch) return false;
  scatter(dst, mask.bits, false, patch);
  return true;
}
}  // namespace island
