// One logical read-only stream, with at most one SD file open at a time.
#pragma once
#include <memory>
#include <stdint.h>
#include <stdio.h>

namespace assets {
struct Bundle;
struct Part;

class Reader {
 public:
  Reader() = default;
  ~Reader() { close(); }
  Reader(const Reader&) = delete;
  Reader& operator=(const Reader&) = delete;

  // The bundle's game name and part table must outlive the stream.
  bool open(const char* root, const Bundle& bundle);
  bool open(FILE* file);  // Takes ownership, even on failure.
  void close();
  int32_t size() const { return size_; }  // -1 when closed

  // Offsets given to the callback are relative to the individual file.
  using Read = bool (*)(int fd, uint32_t offset, void* dst, uint32_t bytes);
  bool read(uint32_t offset, void* dst, uint32_t bytes, Read exact);

 private:
  std::unique_ptr<char[]> root_;
  const char* game_ = nullptr;
  const Part* parts_ = nullptr;
  const Part* current_ = nullptr;
  FILE* file_ = nullptr;
  int32_t size_ = -1;

  bool select(const Part& part);
  bool fail(int error);
};
}  // namespace assets
