// Lines from Kiwi, the tiny language model built into the firmware (os/llm.h, docs: llm/README.md), written off the
// frame path. One token takes ~25 ms on the board, longer than a frame, so a line (0.4-0.8 s) is written by a task on
// core 0 while the loop on core 1 keeps drawing; the host uses a thread, the browser build writes it inside ask().
//
// One line at a time: ask(), then poll state() each frame until READY (or FAILED), and read line(). A game shows the
// line itself; nothing here draws. The model's run state, the tokenizer and the buffers (~190 KB, PSRAM on the board)
// load on the first ask and stay until stop(), which the shell calls when a game closes and the firmware before a
// light sleep.
#pragma once
#include <stdint.h>

namespace lines {

struct Ask {
  const char* start = "";   // the line's first words ("I want"), or a cue ("[eat]"); copied, at most 95 bytes
  uint64_t seed = 1;        // the same seed, start and words write the same line, on the board and off it
  // An allowlist (os/llm.h, Allow): every word written is one of these, lowercase and sorted, and the line ends with
  // its first sentence. Borrowed until the line is READY, FAILED or cancelled; nullptr / 0 = any word.
  const char* const* words = nullptr;
  int nWords = 0;
  int maxTokens = 32;       // a stop past this many tokens written (a Kiwi line is 10 to 25); cut to fit the model's
                            // 128-token memory with the start. Cut short on a word list, a part-word is dropped
};

enum State : uint8_t { IDLE, WORKING, READY, FAILED };   // FAILED: no memory for the model, or a bad model

// Starts a line. False, and nothing starts, while one is still being written or winding down after cancel(): try
// again next frame.
bool ask(const Ask& a);
State state();
const char* line();   // the line while READY (without the start), "" otherwise; valid until the next ask, cancel or stop
// The line so far, whole words only, while it is written (a typewriter) and once READY: copied into out (cut to n - 1
// bytes, ended), and its length returned; "" while IDLE or FAILED. The bytes already shown never change.
int sofar(char* out, int n);
void cancel();        // forget the line being written; returns at once, the writer stops at its next token
void stop();          // cancel, wait for the writer (at most a token), and free the model's RAM

#ifdef HOST_BUILD
namespace test {
inline void (*onToken)() = nullptr;   // called by the writer after every token: a test holds a line mid-way with it
// Off: ask() writes the line itself, as the browser build does (a line is ~4 ms here), so a sim's script, whose frames
// are not real time, and every test that plays a game see the same frames every run. test_lines turns it on.
inline bool threaded = false;
}
#endif

}  // namespace lines
