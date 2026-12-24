#pragma once
#include <memory>
#include "island_card.h"
#include "cards.h"

namespace island {
// One panel, its 160x160 touch map, and (where needed) a second layer and sparse animation.
class Album {
 public:
  ~Album() { suspend(); }
  bool load(Card card, bool preview = true);
  void suspend();
  void close();
  Command command(int x, int y) const;
  bool hasHints() const { return hints_; }
  void resetPreviews();
  void highlight() const;
  void animate(uint32_t elapsed) const;
  const uint16_t* base() const { return image_.get(); }
  const uint16_t* extra() const { return extra_.get(); }
 private:
  struct Block { uint32_t offset, size, words; };
  struct Entry { Block image[10], targets, extra[10], animation; };
  std::unique_ptr<Entry[]> entries_;
  std::unique_ptr<uint16_t[]> image_, targets_, extra_, animation_;
  std::unique_ptr<uint8_t[]> buffer_;
  FILE* file_ = nullptr;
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
  bool picture(const Block* blocks, uint16_t* dst, const Block* shared = nullptr);
  bool motion(const Block&);
};
}  // namespace island
