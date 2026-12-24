// One writer owns the mounted card for the lifetime of an Install.
#pragma once
#include "island_card.h"
#include "sha256.h"

namespace island {
constexpr uint32_t PACK_BYTES = 11001943;
constexpr char PACK_ID[] = "f40a9bbc6a3d5694";

FILE* cachedPack(const char* root, bool* manual = nullptr);

class Install {
 public:
  explicit Install(const char* root);
  ~Install();
  Install(const Install&) = delete;
  Install& operator=(const Install&) = delete;

  Media begin(uint64_t freeBytes);
  Media write(const uint8_t* data, size_t len);
  // Call until the result is no longer Verify. Progress covers both files on repair.
  Media check(unsigned& percent, bool (*cancelled)() = nullptr);

 private:
  char dir_[256]{}, part_[256]{};
  FILE* out_ = nullptr;
  uint32_t written_ = 0;
  bool staged_ = false;

  FILE* in_ = nullptr;
  uint8_t* buf_ = nullptr;
  sha::Sha256 hash_;
  uint32_t checked_ = 0, cacheBytes_ = 0;
  bool cache_ = false;

  Media startCheck();
  Media readBlocks(bool (*cancelled)());
  Media discard(Media result);
  Media publish(bool (*cancelled)());
};
}  // namespace island
