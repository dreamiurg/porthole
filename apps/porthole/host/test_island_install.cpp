// The regular suite uses a blank card. Pass the release pack as argv[1] for a full installation.
#include "host/check.h"
#include "island_install.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <unistd.h>

namespace {
namespace fs = std::filesystem;
using namespace island;
using assets::Install;
int checks;
char root[] = "/tmp/island-install-XXXXXX";
fs::path dir, legacy, cache, part;

void checkReader(int first) {
  bool manual = false;
  auto* file = openCard(root, manual);
  char c = 0;
  CHECK(file && file->read(0, &c, 1, [](int fd, uint32_t, void* p, uint32_t n) {
    return read(fd, p, n) == n;
  }) && c == first);
  file->close();
}

Media finish(Install& tx) {
  unsigned previous = 0, percent = 0;
  Media result;
  do {
    result = tx.check(percent);
    assert(percent >= previous && percent <= 100);
    assert((result == Media::Ready) == (percent == 100));
    previous = percent;
  } while (result == Media::Verify);
  return result;
}

void freshCard() {
  Install tx(root, bundle.game, combined);
  bool manual = false;
  CHECK(!openCard(root, manual));
  CHECK(tx.begin(PACK_BYTES - 1) == Media::Space);
  CHECK(!fs::exists(part));
  std::ofstream(legacy) << "manual";
  checkReader('m');
  std::ofstream(part) << "stale";
  CHECK(tx.begin(PACK_BYTES - 5) == Media::Fetch);
  CHECK(fs::file_size(part) == 0);
  uint8_t byte = 1;
  CHECK(tx.write(&byte, 1) == Media::Fetch);
  CHECK(finish(tx) == Media::Damaged);
  CHECK(!fs::exists(part));
  checkReader('m');
  CHECK(tx.begin(PACK_BYTES) == Media::Fetch);
  CHECK(tx.write(&byte, SIZE_MAX) == Media::Damaged);
  CHECK(!fs::exists(part));
  CHECK(tx.begin(PACK_BYTES) == Media::Fetch); // Simulate leaving the game before finish.
}

void refuseUnrelated() {
  CHECK(!fs::exists(part));
  Install tx(root, bundle.game, combined);
  fs::create_symlink(legacy, part);
  CHECK(tx.begin(PACK_BYTES) == Media::Write);
  CHECK(fs::is_symlink(part));
  fs::remove(part);
  checkReader('m');
  std::ofstream(cache) << "broken";
  checkReader('b');
}

void transfer(Install& tx, const char* source) {
  CHECK(tx.begin(PACK_BYTES) == Media::Fetch);
  FILE* in = source ? fopen(source, "rb") : nullptr;
  CHECK(!source || in);
  uint8_t chunk[8192]{};
  for (size_t left = PACK_BYTES; left;) {
    size_t n = left < sizeof chunk ? left : sizeof chunk;
    if (in) assert(fread(chunk, 1, n, in) == n);
    assert(tx.write(chunk, n) == Media::Fetch);
    left -= n;
  }
  if (in) CHECK(fclose(in) == 0);
}

void rejectBadData() {
  Install tx(root, bundle.game, combined);
  transfer(tx, nullptr);
  CHECK(finish(tx) == Media::Damaged);
  CHECK(!fs::exists(part));
  transfer(tx, nullptr);
  unsigned pct = 0;
  // A verification chunk can be smaller than one percent of the pack.
  while (pct == 0) CHECK(tx.check(pct) == Media::Verify);
  CHECK(pct < 50);
  CHECK(tx.check(pct, [] { return true; }) == Media::Cancelled);
  CHECK(!fs::exists(part));
  checkReader('b');
  CHECK(fs::file_size(legacy) == 6);
}

void realPack(const char* source) {
  Install tx(root, bundle.game, combined);
  transfer(tx, source);
  std::fstream(part, std::ios::in | std::ios::out).put('X');  // Damage a flushed block on disk.
  CHECK(finish(tx) == Media::Damaged);
  checkReader('b');
  fs::path previous = cache;
  previous.replace_extension("old");
  std::ofstream(previous) << "interrupted";
  transfer(tx, source);
  CHECK(finish(tx) == Media::Ready);
  CHECK(fs::file_size(previous) == 11);
  CHECK(fs::remove(previous));
  CHECK(fs::file_size(cache) == PACK_BYTES);
  checkReader('I');
  fs::path keep = dir / "keep";
  fs::create_hard_link(cache, keep);
  transfer(tx, source);
  unsigned pct = 0;
  while (pct <= 50) assert(tx.check(pct) == Media::Verify);
  CHECK(tx.check(pct, [] { return true; }) == Media::Cancelled);
  CHECK(!fs::exists(part) && fs::equivalent(cache, keep));
  transfer(tx, source);
  CHECK(finish(tx) == Media::Ready);
  CHECK(fs::equivalent(cache, keep));  // Repeating an install leaves a good file alone.
  fs::remove(keep);
  fs::remove(cache);
  transfer(tx, source);
  CHECK(finish(tx) == Media::Ready);
  checkReader('I');
}

}  // namespace

int main(int argc, char** argv) {
  CHECK(mkdtemp(root));
  dir = fs::path(root) / "porthole";
  legacy = dir / "island.bin";
  cache = dir / (std::string("island-") + PACK_ID + ".bin");
  part = cache;
  part.replace_extension("part");
  freshCard();
  refuseUnrelated();
  rejectBadData();
  if (argc > 1) realPack(argv[1]);
  CHECK(fs::remove(cache));
  checkReader('m');
  CHECK(fs::remove(legacy));
  CHECK(fs::remove(dir));
  CHECK(fs::remove(root));
  printf("test_island_install: %d checks passed\n", checks);
}
