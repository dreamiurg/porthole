#pragma once
#include "island_card.h"
#include "island_parts.h"

namespace island {
inline constexpr assets::Bundle bundle{"island", parts, sizeof parts / sizeof parts[0]};
assets::Reader* openCard(const char* root, bool& manual);
}  // namespace island
