#include "asset_reader.h"
#include "asset_pack.h"
#include <algorithm>
#include <errno.h>
#include <new>
#include <string.h>
#include <sys/stat.h>

namespace assets {
namespace {
int64_t length(FILE* file) {
  struct stat info;
  if (fstat(fileno(file), &info)) return -1;
  if (S_ISREG(info.st_mode)) return info.st_size;
  errno = EINVAL;
  return -1;
}
}  // namespace

void Reader::close() {
  if (file_) fclose(file_);
  file_ = nullptr;
  current_ = parts_ = nullptr;
  game_ = nullptr;
  root_.reset();
  size_ = -1;
}

bool Reader::fail(int error) {
  close();
  errno = error;
  return false;
}

bool Reader::open(FILE* file) {
  int error = errno;  // A failed fopen may be passed straight through.
  close();
  if (!file) return fail(error);
  file_ = file;
  const int64_t bytes = length(file_);
  if (bytes < 0) return fail(errno);
  size_ = bytes > INT32_MAX ? INT32_MAX : int32_t(bytes);
  return true;
}

bool Reader::select(const Part& part) {
  if (current_ == &part) return true;
  if (file_) fclose(file_);
  file_ = openBlob(root_.get(), game_, part.blob.id);
  if (!file_) return fail(errno);
  const int64_t bytes = length(file_);
  if (bytes != part.blob.bytes) return fail(bytes < 0 ? errno : EINVAL);
  current_ = &part;
  return true;
}

bool Reader::open(const char* root, const Bundle& bundle) {
  close();
  if (!root || !bundle.game || !bundle.parts || !bundle.count) return fail(EINVAL);
  const size_t n = strlen(root) + 1;
  root_.reset(new (std::nothrow) char[n]);
  if (!root_) return fail(ENOMEM);
  memcpy(root_.get(), root, n);
  game_ = bundle.game;
  parts_ = bundle.parts;
  // Check every part before exposing the stream. Finish with the first file
  // open for the header read, without keeping a descriptor per chapter.
  uint32_t total = 0;
  for (uint32_t i = bundle.count; i; --i) {
    const Part& part = parts_[i - 1];
    const uint32_t bytes = part.blob.bytes;
    if (!bytes || bytes > INT32_MAX - total || !part.blob.id) return fail(EINVAL);
    if (!select(part)) return false;
    total += bytes;
  }
  size_ = int32_t(total);
  return true;
}

bool Reader::read(uint32_t offset, void* dst, uint32_t bytes, Read exact) {
  if (size_ < 0 || offset > uint32_t(size_) || bytes > uint32_t(size_) - offset) return false;
  if (!bytes) return true;
  if (!dst || !exact) return false;
  if (!parts_) return exact(fileno(file_), offset, dst, bytes);

  // Bounds above and the validated sum guarantee the range fits in the table.
  const Part* part = parts_;
  while (offset >= part->blob.bytes) {
    offset -= part->blob.bytes;
    ++part;
  }
  auto* out = static_cast<uint8_t*>(dst);
  while (bytes) {
    const uint32_t n = std::min(bytes, part->blob.bytes - offset);
    if (!select(*part) || !exact(fileno(file_), offset, out, n)) return false;
    bytes -= n;
    out += n;
    offset = 0;
    ++part;
  }
  return true;
}
}  // namespace assets
