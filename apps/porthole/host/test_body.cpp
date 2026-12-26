// An HTTP answer's body (firmware/body.h) over a connection that delivers in bursts, goes silent or closes.
#include "host/check.h"
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>
#include <ArduinoJson.h>
#include "firmware/body.h"

namespace {
uint32_t ms = 0, leaves = UINT32_MAX;
struct Burst { uint32_t at; std::string bytes; };
// Like the board's TLS client: read() says -1 when no byte is ready, closed or not.
struct Line {
  std::vector<Burst> bursts;
  uint32_t closes;
  int read(uint8_t* out, size_t len) {
    for (Burst& b : bursts) {
      if (b.at > ms) return -1;
      if (b.bytes.empty()) continue;
      const size_t n = std::min(len, b.bytes.size());
      memcpy(out, b.bytes.data(), n);
      b.bytes.erase(0, n);
      return (int)n;
    }
    return -1;
  }
  bool connected() const { return ms < closes; }   // on the board only a clean TLS close shows here
};
net::Body<Line> body(Line& l) { ms = 0; return {l, [] { return ms; }, [] { ms++; }, [] { return ms >= leaves; }, 8000}; }

void bursts() {   // gaps in the middle of a name, a number and between two items
  Line l{{{0, "{\"ac\":[{\"la"}, {40, "t\":47."}, {3000, "5},"}, {7000, "{\"lat\":1}]}"}}, 7001};
  auto in = body(l);
  JsonDocument doc;
  assert(!deserializeJson(doc, in));
  assert(doc["ac"].size() == 2 && doc["ac"][0]["lat"] == 47.5 && doc["ac"][1]["lat"] == 1);
  assert(in.got == 31 && in.took() == 7000);
}

void cutShort() {
  JsonDocument doc;
  Line closed{{{0, "{\"ac\":["}}, 100};   // the end is known at once, not after the wait
  auto a = body(closed);
  assert(deserializeJson(doc, a) == DeserializationError::IncompleteInput && a.got == 7 && a.took() == 100);
  Line silent{{{0, "{\"ac\":["}, {9000, "]}"}}, 30000};
  auto b = body(silent);
  assert(deserializeJson(doc, b) == DeserializationError::IncompleteInput && b.got == 7 && b.took() == 8000);
  Line drip{{}, 30000};
  for (uint32_t i = 0; i < 20; i++) drip.bursts.push_back({i * 1000, i ? "1," : "["});   // never silent for long, never done
  auto c = body(drip);
  assert(deserializeJson(doc, c) == DeserializationError::IncompleteInput && c.took() == 8000);
  leaves = 300;   // the player left: the radio is wanted elsewhere
  Line left{{{0, "{\"ac\":["}, {2000, "]}"}}, 30000};
  auto d = body(left);
  assert(deserializeJson(doc, d) == DeserializationError::IncompleteInput && d.took() == 300);
  leaves = UINT32_MAX;
}

void counted() {   // readBytes(): all it was asked for, or what there was
  Line l{{{5, "Europe"}, {10, "/Kyiv!"}}, 50};
  auto in = body(l);
  char out[32] = {};
  assert(in.readBytes(out, 11) == 11 && !strcmp(out, "Europe/Kyiv") && in.got == 11);
  assert(in.read() == '!' && in.read() == -1 && in.readBytes(out, 4) == 0 && in.got == 12);
}

void text() {   // the newest version, as the update check reads it
  char out[16];
  Line slow{{{0, "0."}, {2000, "49"}, {5000, ".7"}, {7000, "9"}}, 30000};
  auto a = body(slow);
  assert(net::readText(a, 7, out) && !strcmp(out, "0.49.79") && a.took() == 7000);
  Line silent{{{0, "0.49.7"}}, UINT32_MAX};   // "0.49.7" is a version too: never take a part for the whole
  auto b = body(silent);
  assert(!net::readText(b, 7, out) && b.took() == 8000);
  leaves = 300;   // Back
  auto c = body(silent);
  assert(!net::readText(c, 7, out) && c.took() == 300);
  leaves = UINT32_MAX;
  for (int size : {-1, 0, 16}) {   // no length, empty, too long
    Line l{{{0, "0123456789012345"}}, 50};
    auto d = body(l);
    assert(!net::readText(d, size, out) && !d.got);
  }
}
}  // namespace

int main() {
  bursts();
  cutShort();
  counted();
  text();
  printf("test_body: ok\n");
  return 0;
}
