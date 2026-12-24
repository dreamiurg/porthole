// A game's per-frame trace on the serial line, for tuning on a board with the player (Tangle's "TT" lines,
// tools/tangle_trace.py). Off by default and never in telemetry: serial V on the board (firmware/main.cpp) and a game's
// `dbg trace` in the sim toggle it. The firmware sends the lines to both USB ports; the sim to stderr, so a --serve
// session's stdout stays the protocol. Header-only.
#pragma once
#include <stdio.h>

namespace trace {
inline bool& on() { static bool b = false; return b; }
using Sink = void (*)(const char* line);
inline Sink& sink() { static Sink s = nullptr; return s; }
inline void line(const char* s) {
  if (sink()) sink()(s);
  else fprintf(stderr, "%s\n", s);
}
}  // namespace trace
