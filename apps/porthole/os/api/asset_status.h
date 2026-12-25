#pragma once
#include <stdint.h>

namespace assets {
enum class Media : uint8_t { Card, Fetch, Verify, Ready, Wifi, Space, Write, Damaged, Cancelled };
struct Status {
  Media state = Media::Card;
  unsigned percent = 0;
  bool busy() const { return state == Media::Fetch || state == Media::Verify; }
};
}  // namespace assets
