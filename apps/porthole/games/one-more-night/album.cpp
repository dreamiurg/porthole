#include "album.h"
#include <algorithm>
#include <atomic>
#include "both.h"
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
constexpr unsigned PIXELS = 480 * 480, STRIP = 480 * 48, SLOTS = unsigned(Card::Count);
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
  both::stop();
  buffer_.reset(); entries_.reset();
  page_ = {};
  count_ = 0;
}
bool Album::motion(const Page& page, const Block& b) {
  count_ = 0;
  if (!b.words) return true;
  const uint16_t* moves = page.animation.get();
  count_ = moves[0]; interval_ = moves[1];
  if (count_ > 172 || !interval_) return damaged();
  unsigned pos = 2;
  for (unsigned i = 0; i < count_; ++i) {
    if (pos >= b.words) return damaged();
    frames_[i] = pos;
    pos += 1 + moves[pos] * 2;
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
// Whether the page shows a second layer, and the slot that remembers a preview once it was shown.
bool Album::layered(Card card, const Entry& e, bool preview, uint32_t*& slot, uint32_t& id) {
  id = preview && e.extra[0].words ? os::crc32(e.extra, sizeof e.extra) : 0;
  slot = previewSlot(card, id);
  return card == Card::Paint || card == Card::Compare || slot || (card >= Card::N_tart && e.extra[0].words);
}

// Only data from this open file can be shared. On suspend the descriptors expire.
bool Album::add(Plan& p, Piece piece, const Block* twin) {
  const Block& b = *piece.block;
  if (!piece.dst) return false;
  if (!twin || memcmp(&b, twin, sizeof b)) piece.same = nullptr;
  if (piece.same == piece.dst) return true;
  if (!b.size || b.size > MAX_BLOCK || b.words != unsigned(piece.w * piece.h) ||
      b.offset > length_ || b.size > length_ - b.offset) return damaged();
  p.pieces[p.count++] = piece;
  return true;
}

// What it takes to turn the page on the glass into another one, over its own buffers (onto) or beside them.
bool Album::plan(Plan& p, const Entry& e, Page&& onto) {
  const auto *image = page_.image.get(), *taps = page_.targets.get(), *moves = page_.animation.get();
  p = {};
  p.entry = &e;
  p.page = std::move(onto);
  p.page.extra.reset();
  if (!p.page.image) p.page.image.reset(new (std::nothrow) uint16_t[PIXELS]);
  if (!p.page.targets) p.page.targets.reset(new (std::nothrow) uint16_t[12800]);
  if (!p.page.image) return false;
  for (unsigned i = 0; i < 10; ++i)
    if (!add(p, {e.image + i, p.page.image.get() + i * STRIP, image ? image + i * STRIP : nullptr, 480, 48},
             current_ ? current_->image + i : nullptr)) return false;
  if (!add(p, {&e.targets, p.page.targets.get(), taps, 128, 100}, current_ ? &current_->targets : nullptr)) return false;
  if (!planMotion(p, e.animation, moves)) return false;
  p.own = p.count;
  return true;
}

bool Album::planMotion(Plan& p, const Block& a, const uint16_t* moves) {
  if (a.words > PIXELS || a.words % 480) return damaged();
  const bool same = current_ && !memcmp(&a, &current_->animation, sizeof a);
  if (!a.words) p.page.animation.reset();
  else if (!same || !p.page.animation) p.page.animation.reset(new (std::nothrow) uint16_t[a.words]);
  return !a.words || add(p, {&a, p.page.animation.get(), moves, 480, uint16_t(a.words / 480)}, same ? &a : nullptr);
}

bool Album::planExtra(Plan& p, Card card) {
  const Entry& e = *p.entry;
  if (card == Card::Paint) {
    p.page.extra.reset(new (std::nothrow) uint16_t[276 * 113]);
    return add(p, {e.extra, p.page.extra.get(), nullptr, 276, 113}, nullptr);
  }
  p.page.extra.reset(new (std::nothrow) uint16_t[PIXELS]);
  if (!p.page.extra) return false;
  for (unsigned i = 0; i < 10; ++i)
    if (!add(p, {e.extra + i, p.page.extra.get() + i * STRIP, p.page.image.get() + i * STRIP, 480, 48}, e.image + i)) return false;
  return true;
}

// The card is read here only: the second core has a small stack and just unpacks what has arrived.
struct Album::Work {
  Album* album;
  Plan* plan;
  unsigned from, to;
  std::atomic<unsigned> ready, next;
  enum Fault { NONE, READ, MEMORY, DAMAGE };
  std::atomic<int> fault{NONE};

  void read(unsigned i, uint8_t* into) {
    Piece& p = plan->pieces[i];
    if (p.same || p.packed) return;
    if (album->svc_->island_read(album->file_, p.block->offset, into, p.block->size)) p.packed = into;
    else fault = READ;
  }
  void unpack(unsigned i) {
    const Piece& p = plan->pieces[i];
    bool oom = false;
    if (p.same) memcpy(p.dst, p.same, p.block->words * 2);
    else if (!packed565::decode({p.w, p.h, p.packed, p.block->size}, p.dst, &oom)) fault = oom ? MEMORY : DAMAGE;
  }
  static void run(void* ctx, int part) {
    auto& w = *static_cast<Work*>(ctx);
    uint8_t* into = w.album->buffer_.get();
    // A piece that prefetch() has read already sits in one half. Keep clear of it.
    const uint8_t* held = w.plan->pieces[w.from].packed;
    if (held == into) into += MAX_BLOCK;
    for (unsigned i = w.from; !part && i < w.to && !w.fault; ++i) {
      w.read(i, into);
      if (w.plan->pieces[i].packed == into) into += w.plan->pieces[i].block->size;
      w.ready = i + 1;
    }
    for (unsigned i; (i = w.next++) < w.to;) {
      while (w.ready <= i && !w.fault) {}
      if (w.fault) return;
      w.unpack(i);
    }
  }
  bool good() const {
    if (fault == DAMAGE) album->damaged_ = true;
    return !fault;
  }
};

bool Album::unpack(Plan& p, unsigned to) {
  while (p.done < to) {
    // As many pieces as the buffer holds at once, beside the half that may be taken.
    const bool held = p.pieces[p.done].packed;
    size_t room = held ? MAX_BLOCK : 2 * MAX_BLOCK;
    unsigned end = p.done + held;
    for (; end < to && (p.pieces[end].same || p.pieces[end].block->size <= room); ++end)
      if (!p.pieces[end].same) room -= p.pieces[end].block->size;
    Work work{this, &p, p.done, end, p.done, p.done};
    both::run(svc_, Work::run, &work);
    if (!work.good()) return false;
    p.done = end;
  }
  return true;
}

void Album::anticipate(Card card) {
  ahead_ = {};
  if (!current_ || card >= Card::Count) return;
  const Entry& e = entries_[unsigned(card)];
  uint32_t *slot, id;
  if (current_ == &e) return;
  if (!plan(ahead_, e, {})) ahead_ = {};
  else if (layered(card, e, true, slot, id) && !planExtra(ahead_, card)) { ahead_.count = ahead_.own; ahead_.page.extra.reset(); }
}

// Each idle frame unpacks the piece the last one read, on one core, while the other reads the next.
// Speculation never consumes a preview or triggers repair.
void Album::prefetch() {
  Plan& p = ahead_;
  if (!p.entry || p.done == p.count) return;
  const Piece& piece = p.pieces[p.done];
  Work work{this, &p, p.done, p.done + (piece.same || piece.packed), 0, 0};
  both::run(svc_, [](void* ctx, int part) {
    auto& w = *static_cast<Work*>(ctx);
    if (part) { if (w.to > w.from) w.unpack(w.from); }
    else if (w.to < w.plan->count) w.read(w.to, w.album->buffer_.get() + w.to % 2 * MAX_BLOCK);
  }, &work);
  if (work.good()) { p.done = work.to; return; }
  // Trouble in the extra layer leaves the picture itself worth keeping.
  if ((work.fault == Work::READ ? work.to : work.from) < p.own) { p = {}; return; }
  p.count = p.own;
  p.done = std::min(p.done, p.own);
  p.page.extra.reset();
}

bool Album::targets(const Page& page) {
  memset(area_, 0, sizeof area_);
  hints_ = false;
  const auto* cells = reinterpret_cast<const uint8_t*>(page.targets.get());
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
bool Album::openPack() {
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
  if (!buffer_) buffer_.reset(new (std::nothrow) uint8_t[2 * MAX_BLOCK]);
  return buffer_ != nullptr;
}
// What is worked out from a page's blocks, unless they are the ones already on the glass.
bool Album::settle(const Page& page, const Entry& e) {
  const auto fresh = [&](const Block Entry::*b) { return !current_ || memcmp(&(current_->*b), &(e.*b), sizeof(Block)); };
  return (!fresh(&Entry::targets) || targets(page)) && (!fresh(&Entry::animation) || motion(page, e.animation));
}
bool Album::readCard(Card card, bool preview) {
  damaged_ = false;
  ground::forget();
  if (!openPack()) return false;
  const Entry& e = entries_[unsigned(card)];
  Plan p;
  if (ahead_.entry == &e) p = std::move(ahead_);
  else if (!plan(p, e, std::move(page_))) return false;
  ahead_ = {};
  uint32_t *slot, id;
  if (!layered(card, e, preview, slot, id)) {
    p.count = p.own;
    p.page.extra.reset();
  } else if (p.count == p.own && !planExtra(p, card)) return false;
  // The extra layer may copy strips of the picture, so that one is whole first.
  if (!unpack(p, p.own) || !unpack(p, p.count)) return false;
  if (!settle(p.page, e)) return false;
  if (slot) *slot = id;  // Only a successfully opened page owns this preview.
  page_ = std::move(p.page);
  current_ = &e;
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
  if (!page_.targets || unsigned(x) >= 160 || unsigned(y) >= 160) return Command::None;
  return Command(reinterpret_cast<const uint8_t*>(page_.targets.get())[y * 160 + x] & 127);
}

void Album::animate(uint32_t elapsed) const {
  if (!count_) return;
  const auto* p = page_.animation.get() + frames_[elapsed / interval_ % count_];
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
  const auto* mask = reinterpret_cast<const uint8_t*>(page_.targets.get());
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
