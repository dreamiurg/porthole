// Drive the same updater as the board, substituting only the download stream.
#include "host/check.h"
#include "asset_pack.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <unistd.h>

namespace {
namespace fs = std::filesystem;
using namespace assets;
int checks;
char root[] = "/tmp/asset-pack-XXXXXX";

Blob blob(const char* id, std::string_view data) {
  Blob b{id, uint32_t(data.size())};
  sha::Sha256 hash;
  hash.add(data.data(), data.size());
  hash.end(b.digest);
  return b;
}

constexpr char base[] = "ABCDEFGHIJKL";
constexpr char scene[] = "IJKLxyEFGHABCDz12BC";
constexpr char damaged[] = "IJKLxyEFGHABCDz12BX";
// Reorder the base, inserting "xy" and "z12". A three-byte first chunk
// straddles both adjacent middle copies. The final copy follows all literals.
constexpr Copy runs[] = {{0, 8, 4}, {6, 4, 4}, {10, 0, 4}, {17, 1, 2}};
constexpr Delta patch{"old", 12, "patch", 5, runs, 4};
const Part parts[] = {{blob("shared", "stars")}, {blob("scene", scene), &patch, 1}};
const Bundle bundle{"orbit", parts, 2};
const Bundle changed{"orbit", parts + 1, 1};

fs::path file(const char* id, const char* ext = ".bin") {
  return fs::path(root) / "porthole" / ("orbit-" + std::string(id) + ext);
}

std::string readBack(const char* id) {
  std::ifstream in(file(id), std::ios::binary);
  CHECK(in.good());
  return {std::istreambuf_iterator<char>(in), {}};
}

struct Run {
  Update update;
  unsigned previous = 0;

  explicit Run(const Bundle& b) : update(root, b) {}

  void progress() {
    const Status s = update.status();
    CHECK(s.percent >= previous && s.percent <= 100);
    CHECK((s.percent == 100) == (s.state == Media::Ready));
    previous = s.percent;
  }

  void poll(uint64_t space = 1000, Stop stop = nullptr) {
    for (int i = 0; update.status().busy() && !update.request().id; ++i) {
      CHECK(i < 100);
      update.poll(space, stop);
      progress();
    }
  }

  void expect(const char* id, size_t bytes) {
    poll();
    const Request r = update.request();
    CHECK(r.id && std::string_view(r.id) == id && r.bytes == bytes);
  }

  void send(const char* id, std::string_view data) {
    expect(id, data.size());
    while (!data.empty()) {
      size_t n = std::min<size_t>(3, data.size());
      Media result = update.write(reinterpret_cast<const uint8_t*>(data.data()), n);
      data.remove_prefix(n);
      CHECK(result == (data.empty() ? Media::Verify : Media::Fetch));
      CHECK(bool(update.request().id) == !data.empty());
      progress();
    }
  }

  void finish(Media result, uint64_t space = 1000, Stop stop = nullptr) {
    poll(space, stop);
    CHECK(!update.request().id && update.status().state == result);
    for (const auto& entry : fs::directory_iterator(fs::path(root) / "porthole"))
      CHECK(entry.path().extension() != ".part");
  }
};

void interruptedCard() {
  {
    Run first(bundle);
    first.send("shared", "stars");
    first.expect("scene", sizeof scene - 1);
    CHECK(first.previous > 0);
    CHECK(readBack("shared") == "stars");
    CHECK(first.update.write(reinterpret_cast<const uint8_t*>(scene), 2) == Media::Fetch);
  }
  CHECK(!fs::exists(file("scene")) && !fs::exists(file("scene", ".part")));
  Run retry(bundle);
  retry.send("scene", scene);
  CHECK(!fs::exists(file("scene")));
  retry.finish(Media::Ready);
  CHECK(readBack("scene") == scene);
  Run cached(bundle);
  cached.finish(Media::Ready, 0);  // No download or staging space for valid parts.
}

void mixedDelta() {
  std::ofstream(file("scene")) << damaged;  // Correct size, wrong digest.
  std::ofstream(file("old")) << base;
  Run run(bundle);
  run.send("patch", "xyz12");
  CHECK(readBack("scene") == damaged);
  run.finish(Media::Ready);
  CHECK(readBack("scene") == scene && readBack("old") == base);
}

void localOnly() {
  constexpr Copy copies[] = {{0, 8, 4}, {4, 0, 4}};
  // Both bases exist. Prefer a fully local install over downloading four bytes.
  constexpr Copy first{0, 0, 4};
  const Delta deltas[] = {{"scene", sizeof scene - 1, "small", 4, &first, 1},
                          {"old", 12, nullptr, 0, copies, 2}};
  const Part part{blob("local", "IJKLABCD"), deltas, 2};
  const Bundle offline{"orbit", &part, 1};
  Run run(offline);
  run.finish(Media::Ready);
  CHECK(readBack("local") == "IJKLABCD");
}

void fallback(const char* source, const char* literals, bool badFull) {
  std::ofstream(file("old")) << source;
  std::ofstream(file("scene")) << "keep";
  Run run(changed);
  if (literals) run.send("patch", literals);
  else {
    run.expect("patch", 5);
    CHECK(run.update.unavailable() == Media::Fetch);
    run.progress();
  }
  run.send("scene", badFull ? damaged : scene);
  CHECK(readBack("scene") == "keep");
  run.finish(badFull ? Media::Damaged : Media::Ready);
  CHECK(readBack("scene") == (badFull ? "keep" : scene));
  CHECK(readBack("old") == source);
}

void failures() {
  std::ofstream(file("scene")) << "keep";
  Run noSpace(changed);
  noSpace.finish(Media::Space, sizeof scene - 2);
  Run cancel(changed);
  cancel.send("patch", "xyz12");
  cancel.finish(Media::Cancelled, 1000, [] { return true; });
  CHECK(fs::remove(file("old")));
  Run missing(changed);
  missing.expect("scene", sizeof scene - 1);
  CHECK(missing.update.unavailable() == Media::Wifi);
  missing.finish(Media::Wifi);
  CHECK(readBack("scene") == "keep");
  CHECK(fs::remove(file("scene")));
  CHECK(fs::create_directory(file("scene")));
  Run blocked(changed);
  blocked.finish(Media::Write);
  CHECK(fs::is_directory(file("scene")));
}
}  // namespace

int main() {
  CHECK(mkdtemp(root));
  interruptedCard();
  mixedDelta();
  localOnly();
  fallback("XBCDEFGHIJKL", "xyz12", false);
  fallback(base, "xyX12", true);
  fallback(base, nullptr, false);
  failures();
  fs::remove_all(root);
  printf("test_asset_pack: %d checks passed\n", checks);
}
