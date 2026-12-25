// Trusted build-time descriptors. Remote files contain only bytes, never paths or patch instructions.
#pragma once
#include "api/asset_status.h"
#include "sha256.h"
#include <memory>
#include <stdio.h>

namespace assets {
struct Blob { const char* id; uint32_t bytes; uint8_t digest[32]; };
struct Copy { uint32_t dest, source, bytes; };
struct Delta {
  const char* base;
  uint32_t baseBytes;
  const char* id;
  uint32_t bytes;
  const Copy* copies;
  uint32_t count;
};
struct Part { Blob blob; const Delta* deltas; uint32_t count; };
struct Bundle { const char* game; const Part* parts; uint32_t count; };

FILE* openBlob(const char* root, const char* game, const char* id);
using Stop = bool (*)();

// One writer owns the mounted card. Publish only after a full read-back and hash.
class Install {
 public:
  Install(const char* root, const char* game, const Blob& blob);
  ~Install();
  Install(const Install&) = delete;
  Install& operator=(const Install&) = delete;

  Media existing(Stop stop);
  Media begin(uint64_t freeBytes);
  Media write(const uint8_t* data, size_t len);
  Media check(unsigned& percent, Stop cancelled = nullptr);
  uint32_t written() const { return written_; }
  uint32_t checked() const { return checked_; }
  Media copy(const Delta& delta, Stop stop);
  Media literals(const Delta& delta, const uint8_t* data, size_t len);

 private:
  const char* game_;
  const Blob& blob_;
  char dir_[256]{}, part_[256]{}, dest_[256]{};
  FILE* out_ = nullptr;
  uint32_t written_ = 0;
  bool staged_ = false;

  FILE* in_ = nullptr;
  FILE* base_ = nullptr;
  uint8_t* buf_ = nullptr;
  sha::Sha256 hash_;
  uint32_t checked_ = 0, cacheBytes_ = 0;
  bool cache_ = false;
  uint32_t run_ = 0, offset_ = 0;

  Media openBase(const char* id);
  Media startCheck();
  Media readBlocks(Stop stop);
  Media discard(Media result);
  Media publish(Stop stop);
};

// Poll between bounded SD operations. A non-null request names a literal stream
// for the transport to feed via write(). The same driver runs on device and host.
struct Request { const char* id; uint32_t bytes; };
class Update {
 public:
  Update(const char* root, const Bundle& bundle);
  Status poll(uint64_t freeBytes, Stop stop = nullptr);
  bool needsSpaceCheck() const { return !install_; }
  Request request() const { return request_; }
  Media write(const uint8_t* data, size_t len);
  Media unavailable();  // A missing delta may fall back to the full part.
  Status status() const { return status_; }

 private:
  const char* root_;
  const Bundle& bundle_;
  std::unique_ptr<Install> install_;
  const Delta* delta_ = nullptr;
  Request request_{};
  Status status_{Media::Fetch, 0};
  uint32_t index_ = 0, received_ = 0;
  uint64_t done_ = 0, total_ = 0;
  bool full_ = false, checkingCache_ = true;

  Media start(uint64_t freeBytes, Stop stop);
  Media advance(Media result);
  void progress(uint32_t bytes, unsigned verified);
};
}  // namespace assets
