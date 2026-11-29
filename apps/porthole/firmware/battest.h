// A grown-up's battery test, started over serial ("Z"): the screen stays lit at the active level, the board never
// sleeps, a busy task loads the second core, and the glass shows the voltage, the gauge's percent and a graph a point
// a minute. For a discharge curve without anyone touching the board for hours. Ends with a reset or the power switch.
// Taps do nothing while it runs. "Z" again prints the minute points as CSV.
#pragma once
#include <stdint.h>
#include "battery.h"

namespace battest {
void start(uint32_t ms);
bool on();
void draw(const battery::Reading& r, uint32_t ms);   // into gfx::fb, the indexed surface
void print();
}  // namespace battest
