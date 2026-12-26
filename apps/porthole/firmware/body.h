// An HTTP answer's body, waited for, as ArduinoJson and readBytes() take it. Arduino-ESP32 3.2.1's own readBytes() gives
// up on a TLS connection as soon as no byte is ready (NetworkClientSecure::read() says -1, which it takes for an error),
// so an answer read faster than it arrives was cut short, whatever the timeout.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace net {
template <class Client>
struct Body {
  Client& client;
  uint32_t (*now)();     // milliseconds
  void (*pause)();       // between two looks at a connection with nothing ready
  bool (*stopped)();     // the job should end: no more waiting; nullptr: never
  uint32_t limit;        // ms from the start; after it no more waiting, so a server that drips bytes cannot hold the radio
  uint32_t began = now();
  size_t got = 0;        // bytes so far

  size_t readBytes(char* out, size_t len) {
    size_t n = 0;
    while (n < len) {
      const int r = client.read((uint8_t*)out + n, len - n);
      if (r > 0) n += (size_t)r;
      else if (!client.connected() || took() >= limit || (stopped && stopped())) break;
      else pause();
    }
    got += n;
    return n;
  }
  int read() { char c; return readBytes(&c, 1) ? (unsigned char)c : -1; }
  uint32_t took() const { return now() - began; }
};
}  // namespace net
