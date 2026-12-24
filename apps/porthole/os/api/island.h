// Island's art pack, shared by the game and its device service.
#pragma once
#include <stdint.h>

namespace island {
enum class Media : uint8_t { Card, Fetch, Verify, Ready, Wifi, Space, Write, Damaged, Cancelled };
struct PackStatus {
  Media state = Media::Card;
  unsigned percent = 0;
  bool busy() const { return state == Media::Fetch || state == Media::Verify; }
};
}  // namespace island
