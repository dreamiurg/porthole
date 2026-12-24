// The game queues a transfer. Only the Wi-Fi worker uses the card until it posts a terminal state.
#pragma once
#include <atomic>
#include "island_card.h"

namespace island::download {
inline std::atomic<Media> state{Media::Card};
inline std::atomic<unsigned> percent{0};
inline std::atomic<bool> cancelled{false}, writing{false};
}
namespace net {
bool startIsland();   // false while another radio job owns the worker
}
