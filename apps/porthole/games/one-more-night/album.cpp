#include "album.h"
#include "crc32.h"
#include "gfx565.h"
#include "packed_image.h"
#include <algorithm>
#include <cstring>
#include <new>

namespace island {
namespace {
constexpr unsigned PIXELS = 480 * 480;
constexpr uint16_t BLANK = 0x1106;   // a row that is still on its way
static_assert(LAYOUT == 2334072075u, "Publish and pin matching Island art before changing the layout");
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
void Album::suspend() {
  current_ = nullptr;
  for (auto& mask : masks_) mask.id = 0;
  index_.reset();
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
  buffer_.reset(); image_.reset(); targets_.reset();
  extra_.reset(); animation_.reset();
  count_ = 0;
  late_ = false;
  filled_ = 0;
}
bool Album::fetch(uint32_t offset, void* dst, uint32_t bytes) {
  const int32_t got = svc_->island_read(file_, offset, dst, bytes);
  if (got < 0) late_ = streamed_ = true;
  return got == 1;
}
bool Album::here(const Block* blocks, const Block* shared) {
  bool all = true;
  for (unsigned i = 0; i < 10 && streamed_; ++i)
    if (memcmp(blocks + i, shared + i, sizeof(Block))) all &= here(blocks[i]);
  return all;
}
bool Album::decode(const Block& b, uint16_t* dst, int w, int h, const uint8_t* packed) {
  if (!dst) return false;
  if (!b.size || b.size > MAX_BLOCK || b.words != unsigned(w * h) ||
      b.offset > length_ || b.size > length_ - b.offset) return damaged();
  if (!packed) {
    if (!fetch(b.offset, buffer_.get(), b.size)) return false;
    packed = buffer_.get();
  }
  bool oom;
  if (packed565::decode({uint16_t(w), uint16_t(h), packed, b.size}, dst, &oom)) return true;
  return oom ? false : damaged();
}
bool Album::motion(const Block& b) {
  count_ = 0;
  animation_.reset();
  if (!b.words || late_) return true;   // the page itself comes first
  if (b.words > PIXELS || b.words % 480) return damaged();
  animation_.reset(new (std::nothrow) uint16_t[b.words]);
  const auto* cached = ahead_.motion ? buffer_.get() + ahead_.targets : nullptr;
  if (!decode(b, animation_.get(), 480, b.words / 480, cached)) return late_;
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
  const Block& b = blocks[row];
  const bool same = shared && !memcmp(&b, shared + row, sizeof(Block));
  const bool reuse = b.common && shared && b.common == shared[row].common && masks_[row].id == b.common;
  auto* out = dst + row * words;
  if ((same || reuse) && dst != source) memcpy(out, source + row * words, words * 2);
  if (same) return true;
  if (!here(b)) return false;
  return b.common ? sharedStrip(b, out, masks_[row], reuse) : decode(b, out, 480, 48);
}

// A row of the page itself. One that is still on its way stays blank.
bool Album::fillRow(const Block* blocks, uint16_t* pixels, const Block* shared, unsigned i) {
  if (filled_ & (1 << i)) return true;
  if (strip(blocks, pixels, shared, image_.get(), i)) filled_ |= 1 << i;
  else if (late_) std::fill_n(pixels + i * 480 * 48, 480 * 48, BLANK);
  else return false;
  return true;
}
bool Album::picture(const Block* blocks, Pixels& dst, Layer& ready, const Block* shared) {
  if (ready.rows < 10) ahead_.targets = ahead_.motion = 0;  // Any new read reuses the scratch buffer.
  if (!ready.pixels && !dst) dst.reset(new (std::nothrow) uint16_t[PIXELS]);
  auto* pixels = ready.pixels ? ready.pixels.get() : dst.get();
  if (!pixels) return false;
  const bool base = &dst == &image_;
  if (!base && ready.rows < 10 && !here(blocks, shared)) return false;
  for (unsigned i = ready.rows; i < 10; i++)
    if (!(base ? fillRow(blocks, pixels, shared, i) : strip(blocks, pixels, shared, image_.get(), i))) return false;
  if (base) filled_ |= (1 << ready.rows) - 1;
  if (ready.pixels) dst = std::move(ready.pixels);
  return true;
}

bool Album::sameArt(const Entry& e) const {
  return current_ && extra_ && current_->card != Card::Paint &&
         !memcmp(e.extra, current_->extra, sizeof e.extra);
}

bool Album::needsArt(Card card, const Entry& e, bool first) const {
  return card == Card::Compare || first || (card >= Card::N_tart && e.extra[0].words);
}

void Album::anticipate(Card card) {
  ahead_ = {};
  if (!current_ || card >= Card::Count) return;
  const Entry& e = entry(card);
  if (current_ == &e) return;
  ahead_.page = &e;
  if (sameArt(e)) return;
  const bool first = e.extra[0].words && previewSlot(card, os::crc32(e.extra, sizeof e.extra));
  ahead_.extra = needsArt(card, e, first);
}

void Album::prefetch() {
  const Entry* page = ahead_.page;
  if (!page) return;
  const bool extra = ahead_.base.rows == 10;
  Layer& layer = extra ? ahead_.preview : ahead_.base;
  if (layer.rows == 10 || (extra && !ahead_.extra)) return prefetchControls();
  const bool ok = prefetchRows(layer, extra);
  if (late_) { late_ = false; return; }   // only the page being shown can be late
  if (ok) return;
  if (extra) { layer = {}; ahead_.extra = false; ahead_.finished = true; }
  else ahead_ = {};
}

bool Album::prefetchRows(Layer& layer, bool extra) {
  const Entry* page = ahead_.page;
  if (!layer.pixels) layer.pixels.reset(new (std::nothrow) uint16_t[PIXELS]);
  // At most one strip from SD per idle frame. Skip over cheap copies in RAM.
  const Block* blocks = extra ? page->extra : page->image;
  const Block* shared = extra ? page->image : current_->image;
  const auto* source = extra ? ahead_.base.pixels.get() : image_.get();
  for (int i = 0; i < 3 && layer.rows < 10; ++i) {
    const unsigned row = layer.rows;
    if (!layer.pixels || !strip(blocks, layer.pixels.get(), shared, source, row)) return false;
    ++layer.rows;
    if (memcmp(blocks + row, shared + row, sizeof(Block))) break;
  }
  return true;
}

// Once both pictures are complete the compressed input buffer lies idle.
// Keep the next touch map and animation there. Decode and validate on use.
void Album::prefetchControls() {
  if (ahead_.finished) return;
  const auto& page = *ahead_.page;
  const bool taps = !ahead_.targets && memcmp(&page.targets, &current_->targets, sizeof(Block));
  const auto& b = taps ? page.targets : page.animation;
  ahead_.finished = true;
  if (page.card == Card::Paint || !b.size || b.size > MAX_BLOCK - ahead_.targets ||
      b.offset > length_ || b.size > length_ - b.offset) return;
  if (!taps && !memcmp(&b, &current_->animation, sizeof b)) return;
  if (!fetch(b.offset, buffer_.get() + ahead_.targets, b.size)) {
    if (late_) ahead_.finished = late_ = false;
    return;
  }
  if (taps) { ahead_.targets = b.size; ahead_.finished = false; }
  else ahead_.motion = b.size;
}

// The page's second layer: the picture alone, or what a puzzle draws with.
bool Album::extras(Card card, const Entry& e, bool first) {
  if (card == Card::Paint) {
    extra_.reset(new (std::nothrow) uint16_t[276 * 113]);
    return decode(e.extra[0], extra_.get(), 276, 113);
  }
  const bool needs = !late_ && needsArt(card, e, first);   // text and buttons before the picture alone
  if (needs && sameArt(e)) return true;
  extra_.reset();
  if (!needs || picture(e.extra, extra_, ahead_.preview, e.image)) return true;
  extra_.reset();
  return late_ && card != Card::Compare;
}
bool Album::layers(Card card, const Entry& e, bool preview) {
  const uint32_t id = preview && e.extra[0].words ? os::crc32(e.extra, sizeof e.extra) : 0;
  auto* slot = previewSlot(card, id);
  if (!extras(card, e, slot != nullptr)) return false;
  if (!targets(e.targets)) return false;
  if ((!current_ || memcmp(&current_->animation, &e.animation, sizeof(Block))) && !motion(e.animation)) return false;
  if (slot && !late_) *slot = id;  // Only a successfully opened page owns this preview.
  return true;
}
bool Album::targets(const Block& block) {
  if (filled_ & TAPS || (current_ && !memcmp(&current_->targets, &block, sizeof block))) {
    filled_ |= TAPS;
    return true;
  }
  if (!decode(block, targets_.get(), 128, 100, ahead_.targets ? buffer_.get() : nullptr)) return false;
  memset(area_, 0, sizeof area_);
  hints_ = false;
  const auto* cells = reinterpret_cast<const uint8_t*>(targets_.get());
  for (int i = 0; i < 160 * 160; i++) {
    if ((cells[i] & 127) >= int(Command::Count)) return damaged();
    if (cells[i] & 127) ++area_[cells[i] & 127];
    if (cells[i] & 128) hints_ = true;
  }
  filled_ |= TAPS;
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
  if (!file_) {
    int32_t manual = manual_;
    file_ = svc_->island_open(&manual);
    manual_ = manual;
    if (!file_) {
      damaged_ = status().state == Media::Damaged;  // Blank card or absent fallback.
      return false;
    }
    if (!buffer_) buffer_.reset(new (std::nothrow) uint8_t[MAX_BLOCK]);
    if (!buffer_) return false;
  }
  if (!index_ && !readIndex()) { index_.reset(); return false; }
  if (!targets_) targets_.reset(new (std::nothrow) uint16_t[12800]);
  if (!targets_) return false;
  const Entry& e = entry(card);
  if (ahead_.page != &e) ahead_ = {};
  if (!picture(e.image, image_, ahead_.base, current_ ? current_->image : nullptr) || !layers(card, e, preview)) {
    if (late_) { current_ = nullptr; ahead_ = {}; }   // its rows now belong to the late page
    return false;
  }
  current_ = late_ ? nullptr : &e;
  ahead_ = {};
  return true;
}
bool Album::load(Card card, bool preview) {
  if (!svc_ || card >= Card::Count) { close(); return false; }
  if (card != filling_) filled_ = 0;
  filling_ = card;
  late_ = false;
  bool ok = readCard(card, preview);
  if (!ok && damaged_ && file_ && !manual_) {
    suspend();
    manual_ = true;
    late_ = false;
    ok = readCard(card, preview);
  }
  if (late_ && !damaged_) return ok;
  if (ok) { requested_ = false; filled_ = 0; return true; }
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
    auto* dst = gfx565::fb + y * 3 * 480 + x * 3;
    for (int r = 0; r < 3; ++r) for (int i = 0; i < 3; ++i) {
      auto& px = dst[r * 480 + i];
      px = lit(px, pressed != Command::None);
    }
  }
}
}  // namespace island
