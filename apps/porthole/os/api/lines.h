// A line from Kiwi, the tiny language model built into the firmware, as a game sees it: ask with AppEnter::svc's
// lines_ask, poll lines_state each frame until READY (or FAILED), then read lines_line. How a line is written:
// os/lines_writer.h.
#pragma once
#include <stdint.h>

namespace lines {
enum State : uint8_t { IDLE, WORKING, READY, FAILED };   // FAILED: no memory for the model, or a bad model
}  // namespace lines
