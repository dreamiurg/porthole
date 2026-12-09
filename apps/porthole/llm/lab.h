// The LLM lab: a hidden debug screen for the LLM POC (llm/README.md). Not in the launcher: serial "K" on the board,
// `llm` in the sim's script and --serve modes (the browser emulator: web_cmd("do llm")).
//
// On the glass: the model's name, its last line, tok/s, time to first token and the frame rate, over a ball that
// bounces by the clock, so a stalled frame shows as a jump. Tap the middle for a new line, the left or right edge for
// the previous or next model, the top to leave. The model writes a few tokens each frame inside a time budget, so the
// screen keeps animating. "K bench" runs the whole measurement and prints it.
#pragma once
#include <stdint.h>
#include "input.h"

namespace lab {
using Print = void (*)(const char*);
void setPrint(Print p);   // where results go (serial on the board, stdout on the host)
bool on();
void cmd(const char* args);   // "" toggles; "bench", "model N", "place flash|ram|float", "budget MS", "gen [PROMPT]"
void input(const Input& in);
void tick();                  // once a frame: runs model steps inside the budget
void draw();                  // into gfx::fb, the indexed surface
}  // namespace lab
