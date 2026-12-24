# Kiwi: a tiny language model in the firmware

Porthole carries one small language model, "Kiwi", that writes short, kid-safe lines: the end of a line a kid starts
("The dog likes" -> "to swim at the beach."). It runs on the
board, from flash, with no network; nothing it reads or writes leaves the device.

The Kiwi game (`games/kiwi/`) uses it: the kid's tiles are the start, and its word list masks every line.

## What is here

| Path | What |
| --- | --- |
| `../os/llm.h`, `../os/llm.cpp` | The model: llama2.c's Llama-2 forward pass (RMSNorm, RoPE, grouped-query attention, SwiGLU) over int8 weights with one scale per row, the BPE tokenizer, a top-p sampler seeded with xorshift64*, and a word allowlist for generation. |
| `../os/lines_writer.h`, `../os/lines_writer.cpp` | What a game reaches through `AppEnter::svc`: `lines::ask` a line, poll `lines::state()`, read `lines::line()` (or `lines::sofar()` while it is written, for a typewriter); `cancel()`, `stop()`. |
| `models/kiwi.pq8` | Kiwi: 260K parameters (dim 64, 5 layers, 8 heads, 4 KV heads, 512 tokens), int8, 276,256 bytes. |
| `models/tok512.bin` | The 512-token tokenizer it was trained with (llama2.c's TinyStories `tok512`). |
| `corpus/parrot.py`, `parrot.txt` | An earlier model's training lines (not built in): 1,762 lines of at most 8 words from templates, each tagged with what just happened (`[eat] Yum yum! Plum!`) and again plain. |
| `embed.py` | `models/` to `generated/kiwi.h` (not committed). The Makefile runs it before a host build, `pio_embed.py` before a firmware build. |

Kiwi was fine-tuned from llama2.c's `stories260K` on the Kiwi game's corpus (`games/kiwi/tools/corpus.py`: 24,000 lines
from hand-written templates, no outside text; 1,500 steps, learning rate 1e-3, batch 32, 128 tokens), then quantized to
int8 (PQ81). A change to that corpus is reviewed for kid safety, and the model is trained again from it. The trainer,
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
| PSRAM while loaded | ~100 KB: activations and a 64-token KV cache (88 KB), the tokenizer, the generator and the line |
| Static internal RAM | a few dozen bytes; the writer's 6 KB stack only while a line is written |

## Speed and quality (from the research in PR #313)

| | Host | Browser | Board (2026-12-17) |
| --- | --- | --- | --- |
| Tokens a second | ~6,700 | ~5,000 | 42 |
| A line | ~4 ms | ~20 ms | 0.4-0.8 s |

Under the Kiwi game's word list (about 120 words), every one of its 64 starts over 20 seeds (1,280 lines) writes a usable
line; 1,226 are different, and about a third repeat a corpus line word for word (`host/test_kiwi.cpp` counts them).
At 20 words most lines go wrong.

Not measured on the board yet: frame rate while a line is written on core 0 (both cores share PSRAM bandwidth). The
research build stepped the model inside frames and held 28-29 fps; off the frame path the display should keep its ~56.
