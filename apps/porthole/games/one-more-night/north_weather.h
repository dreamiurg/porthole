#pragma once
#include <stdint.h>

namespace island {
// Supply the elapsed scene time and the first caption row in panel pixels (480 for a clear view).
void northWeather(const char* art, uint32_t ms, int bottom);
}
