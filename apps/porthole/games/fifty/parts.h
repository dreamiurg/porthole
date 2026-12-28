// The three parts of the country, too far apart to drag from one to another: the map stops at the edge of the one it shows.
#pragma once
#include <functional>
#include "spin.h"

namespace fifty {
enum class Part : uint8_t { LOWER, ALASKA, HAWAII };   // LOWER: the 48 that touch
constexpr int ALASKA_AT = 0, HAWAII_AT = 1;            // in STATES
Part partOf(const earth::Earth::Geo& at);
earth::Earth::Geo stay(const earth::View& now, const earth::Earth::Geo& to);   // how far a finger or a flick gets: it slows past the shore, then rests
void eachRun(Part part, int size, const std::function<void(int, int, int)>& run);   // the 48 or Alaska as one shape in a square: y, x from and to
}  // namespace fifty
