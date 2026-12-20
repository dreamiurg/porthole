# Kiwi: a tiny language model in the firmware

Porthole carries one small language model, "Kiwi", that writes short, kid-safe lines in a parrot's voice: "Crunch
crunch! Squawk squawk!" after `[eat]`, or the end of a line a kid starts ("I want" -> "a banana! Yay!"). It runs on the
board, from flash, with no network; nothing it reads or writes leaves the device.

This is the engine only. No game uses it yet.

## What is here

| Path | What |
| --- | --- |
| `../os/llm.h`, `../os/llm.cpp` | The model: llama2.c's Llama-2 forward pass (RMSNorm, RoPE, grouped-query attention, SwiGLU) over int8 weights with one scale per row, the BPE tokenizer, a top-p sampler seeded with xorshift64*, and a word allowlist for generation. |
| `../os/lines.h`, `../os/lines.cpp` | What a game calls: `lines::ask` a line, poll `lines::state()`, read `lines::line()` (or `lines::sofar()`, its whole words so far, for a typewriter); `cancel()`, `stop()`. |
| `models/parrot260K.pq8` | Kiwi: 260K parameters (dim 64, 5 layers, 8 heads, 4 KV heads, 512 tokens), int8, 276,256 bytes. |
| `models/tok512.bin` | The 512-token tokenizer it was trained with (llama2.c's TinyStories `tok512`). |
| `corpus/parrot.py`, `parrot.txt` | Kiwi's training lines: 1,762 lines of at most 8 words from templates, each tagged with what just happened (`[eat] Yum yum! Plum!`) and again plain. |
| `embed.py` | `models/` to `generated/kiwi.h` (not committed). The Makefile runs it before a host build, `pio_embed.py` before a firmware build. |

Kiwi was fine-tuned from llama2.c's `stories260K` on `corpus/parrot.txt`, then quantized to int8 (PQ81). The trainer,
the quantizer and the board bench are on the research branch of PR #313.

## How it runs

One token takes about 25 ms on the board, more than a frame, so a line is never written on the frame path:

- Board: a FreeRTOS task on core 0 at idle priority (as the radio's jobs), one per line; the loop on core 1 keeps drawing.
- Host sim and tests: a thread. Browser build: inside `ask()` (no threads there; a line is ~20 ms).

One line at a time. `ask()` refuses while one is being written or winding down. `cancel()` returns at once and the writer
stops at its next token. `stop()` waits for it and frees the model's RAM; the shell calls it when a game closes, the
firmware before a light sleep. The model loads on the first `ask()`.

The same seed, start and word list write the same line on every platform (`host/test_lines.cpp` holds a few). A game
may keep a seed and write its line again later.

## Budgets

| | |
| --- | --- |
| Flash | 282 KB (model 276,256 + tokenizer 6,227), of an 880 KB cap for models; read in place, from flash |
| PSRAM while loaded | ~190 KB: activations and a 128-token KV cache (172 KB), the tokenizer, the generator and the line |
| Static internal RAM | a few dozen bytes; the writer's 6 KB stack only while a line is written |

## Speed and quality (from the research in PR #313)

| | Host | Browser | Board (2026-12-17) |
| --- | --- | --- | --- |
| Tokens a second | ~6,700 | ~5,000 | 42 |
| A line | ~4 ms | ~20 ms | 0.4-0.8 s |

Kiwi writes good English in voice: 0 lines of 20 unusable, but 193 of 200 are lines from its corpus, so its variety is
the corpus's. Under a word list of 100 words or more it stays fine; at 20 words most lines go wrong.

Not measured on the board yet: frame rate while a line is written on core 0 (both cores share PSRAM bandwidth). The
research build stepped the model inside frames and held 28-29 fps; off the frame path the display should keep its ~56.
