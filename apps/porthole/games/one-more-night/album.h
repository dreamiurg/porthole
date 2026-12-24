#pragma once
#include <memory>
#include "island.h"
#include "services.h"
#include "cards.h"

namespace island {
// One panel, its 160x160 touch map, and (where needed) a second layer and sparse animation.
class Album {
 public:
  ~Album() { suspend(); }
  void bind(const pt_services* svc);
  PackStatus status() const;
  uint32_t runId() const { return svc_ ? svc_->island_run() : 0; }
  void poll() const { if (svc_) svc_->island_poll(); }
  bool cancel() const { return !svc_ || svc_->island_cancel(); }
  bool load(Card card, bool preview = true);
  Command primary() const;
  void anticipate(Card);
  void prefetch();
  void suspend();
  void close();
  Command command(int x, int y) const;
  bool hasHints() const { return hints_; }
  void resetPreviews();
  void highlight(Command pressed = Command::None) const;
  void animate(uint32_t elapsed) const;
  const uint16_t* base() const { return image_.get(); }
  const uint16_t* extra() const { return extra_.get(); }
 private:
  struct Block { uint32_t offset, size, words; };
  struct Entry { Block image[10], targets, extra[10], animation; };
  std::unique_ptr<Entry[]> entries_;
  using Pixels = std::unique_ptr<uint16_t[]>;
  Pixels image_, targets_, extra_, animation_;
  struct Layer { Pixels pixels; unsigned rows = 0; };
  struct Ahead { const Entry* page = nullptr; Layer base, preview; bool extra = false; };
  Ahead ahead_;
  const Entry* current_ = nullptr;
  uint16_t area_[int(Command::Count)]{};
  std::unique_ptr<uint8_t[]> buffer_;
  const pt_services* svc_ = nullptr;
  void* file_ = nullptr;
  bool hints_ = false;
  bool manual_ = false, damaged_ = false, requested_ = false;
  uint32_t length_ = 0, frames_[172]{};
  uint32_t seen_[32]{};
  unsigned count_ = 0, interval_ = 0;
  void release();
  bool damaged() { damaged_ = true; return false; }
  bool readCard(Card, bool preview);
  bool readIndex();
  bool decode(const Block&, uint16_t*, int w, int h);
  bool layers(Card, const Entry&, bool preview);
  uint32_t* previewSlot(Card, uint32_t id);
  bool strip(const Block* blocks, uint16_t* dst, const Block* shared, const uint16_t* source, unsigned row);
  bool picture(const Block* blocks, Pixels& dst, Layer& ready, const Block* shared);
  bool targets(const Block& block);
  bool motion(const Block&);
};
}  // namespace island
