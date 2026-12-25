// Card contents are synthetic. Exercises the same file-relative reads as the SD service.
#include "host/check.h"
#include "asset_pack.h"
#include "asset_reader.h"
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <unistd.h>

namespace {
namespace fs = std::filesystem;
int checks;
char root[] = "/tmp/card-reader-XXXXXX";
constexpr assets::Part parts[] = {
    {{"0000000000000001", 3, {}}},
    {{"0000000000000002", 5, {}}},
    {{"0000000000000003", 2, {}}}};
constexpr assets::Bundle bundle{"demo", parts, 3};
constexpr char contents[] = "abcdefghij";

fs::path path(unsigned i) {
  return fs::path(root) / "porthole" / (std::string("demo-") + parts[i].blob.id + ".bin");
}

bool exact(int fd, uint32_t offset, void* dst, uint32_t bytes) {
  return pread(fd, dst, bytes, offset) == ssize_t(bytes);
}

void stream() {
  assets::Reader reader;
  char bytes[12]{};
  CHECK(!reader.read(0, bytes, 1, exact));
  // Opening must check the middle file too, even when only the header is needed.
  std::ofstream(path(0)) << "abc";
  std::ofstream(path(2)) << "ij";
  CHECK(!reader.open(root, bundle) && errno == ENOENT);
  std::ofstream(path(1)) << "defg";
  CHECK(!reader.open(root, bundle) && errno == EINVAL && reader.size() == -1);
  std::ofstream(path(1)) << "defgh";
  CHECK(reader.open(root, bundle) && reader.size() == 10);
  CHECK(reader.read(1, bytes + 1, 8, exact) && !strcmp(bytes + 1, "bcdefghi") && !bytes[0]);
  CHECK(reader.read(3, bytes, 5, exact) && !memcmp(bytes, "defgh", 5));
  CHECK(reader.read(0, bytes, 10, exact) && !strcmp(bytes, contents));
  CHECK(reader.read(10, nullptr, 0, exact));
  CHECK(!reader.read(10, bytes, 1, exact));
  CHECK(!reader.read(UINT32_MAX, bytes, 2, exact));
  CHECK(!reader.read(1, bytes, UINT32_MAX, exact));
  CHECK(!reader.read(1, nullptr, 1, exact));
  CHECK(!reader.read(1, bytes, 1, nullptr));
  CHECK(!strcmp(bytes, contents));
  reader.close();
  CHECK(reader.size() == -1 && !reader.read(0, bytes, 1, exact));
}

void replacedCard() {
  assets::Reader reader;
  char bytes[10];
  CHECK(reader.open(root, bundle));
  // The active file was truncated. An exact read must fail even after preflight.
  fs::resize_file(path(0), 2);
  CHECK(!reader.read(0, bytes, 3, exact));
  // Recheck a file when switching to it. A card may change between screens.
  fs::resize_file(path(1), 7);
  CHECK(!reader.read(3, bytes, 5, exact) && errno == EINVAL);
  CHECK(!reader.read(0, bytes, 1, exact));
  CHECK(!reader.open(root, {"demo", parts, 0}) && errno == EINVAL);
  constexpr assets::Part overflow[] = {{{"too-big", INT32_MAX, {}}}, parts[2]};
  CHECK(!reader.open(root, {"demo", overflow, 2}) && errno == EINVAL);
}

void singleFile() {
  assets::Reader reader;
  char bytes[5]{};
  CHECK(!reader.open(fopen((fs::path(root) / "missing").c_str(), "rb")) && errno == ENOENT);
  FILE* file = tmpfile();
  CHECK(file && fputs(contents, file) >= 0 && !fflush(file));
  const int fd = fileno(file);
  CHECK(reader.open(file) && reader.size() == 10);
  CHECK(reader.read(6, bytes, 4, exact) && !strcmp(bytes, "ghij"));
  CHECK(!reader.read(8, bytes, 4, exact));
  reader.close();
  CHECK(!exact(fd, 0, bytes, 1) && errno == EBADF);
  CHECK(!reader.open(fopen(root, "rb")) && errno == EINVAL);
}
}  // namespace

int main() {
  CHECK(mkdtemp(root) && fs::create_directory(fs::path(root) / "porthole"));
  stream();
  replacedCard();
  singleFile();
  fs::remove_all(root);
  printf("test_asset_reader: %d checks passed\n", checks);
}
