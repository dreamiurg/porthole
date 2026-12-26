// Text that comes a piece at a time, gathered into packets: one TCP write per piece would be thousands of tiny ones.
#pragma once
#include <stddef.h>
#include <string.h>
#include <algorithm>

namespace net {
struct Packets {
  void (*send)(const char* data, size_t len) = nullptr;
  char buf[1024];
  size_t n = 0;
  void flush() { if (n) send(buf, n); n = 0; }
  static void put(void* ctx, const char* text) {   // a spool::Put, with the Packets as its context
    Packets& p = *(Packets*)ctx;
    for (size_t len = strlen(text); len;) {
      const size_t take = std::min(len, sizeof p.buf - p.n);
      memcpy(p.buf + p.n, text, take); p.n += take; text += take; len -= take;
      if (p.n == sizeof p.buf) p.flush();
    }
  }
};
}  // namespace net
