# LLM POC: a tiny language model inside the firmware

Research only, on a branch that is never merged. Question: can a model of 1 MB or less, embedded in the firmware
(no microSD), write short game lines on the board without hurting the display, and how good are the lines?

Nothing here is built into the shipping firmware or the shipping sim: only `make LLM=1 ...` and the PlatformIO env
`llm` compile `llm/`. Nothing leaves the device: the model runs on the board and reads only its own prompt.

## What is here

| Path | What |
| --- | --- |
| `llm.h`, `llm.cpp` | The model: llama2.c's Llama-2 forward pass (RMSNorm, RoPE, grouped-query attention, SwiGLU), fp32 or int8 weights with one scale per row, the BPE tokenizer, a top-p sampler seeded with xorshift, a word allowlist for generation, and `surprise()` (mean negative log-likelihood per word) for scoring. Greedy output matches llama2.c's `run.c` token for token. |
| `lab.h`, `lab.cpp` | The hidden debug screen: serial `K` on the board, `llm` in the sim (`do llm` in `--serve` and the browser). |
| `tools/train.py` | Trains or fine-tunes a model on the host (CPU, PyTorch) with llama2.c's `model.py` (vendored, MIT). |
| `tools/quantize.py` | llama2.c fp32 `.bin` to the int8 `PQ81` format the lab embeds. |
| `tools/embed.py` | `models/models.txt` and the corpora to `generated/lab_data.h` (gitignored). |
| `tools/llmcli.cpp` | Host command line: generate, score, time. |
| `tools/scores.py` | The scoring experiment: three sentence sets under each model. |
| `corpus/pup.py`, `pup.txt` | 2,400 one-line "pup thoughts" tagged with what happened (`[eat] Yum!`): hand-written lines plus templates over small word lists, kid-safe. |
| `corpus/score_*.txt` | Ordinary, silly-but-well-formed and scrambled sentences, 40 each, from one small vocabulary (`tools/scoresets.py`). |
| `models/` | `tok512.bin` (llama2.c's 512-token TinyStories tokenizer) and the int8 models the lab carries. |

## Running it

- Host: `g++ -std=c++2b -O2 -o llmcli llm/tools/llmcli.cpp llm/llm.cpp`, then
  `./llmcli llm/models/stories260K.pq8 llm/models/tok512.bin gen 'The dog said, "' 1 20 0.8 1`.
- Sim: `make LLM=1 snap`, then a script with `llm` (open the lab), `tap 80 80` (a line), `llm bench` and enough `wait`.
- Browser: `make LLM=1 web`, then `web_cmd("do llm bench")` while the page ticks; results go to the console.
- Board: `make firmware-llm` / `make flash-llm` (keeps the saves), or the `LLM POC images` workflow's artifact. Open
  a serial monitor at 115200 and send `K` (the lab), `K bench` (everything below, about a minute), `M` (the
  firmware's frame metrics). Leave with a tap on the top of the glass, or reset.

Lab commands after `K`: `bench`, `model N`, `place flash|ram|float` (weights read in place, copied to PSRAM, or
dequantized to fp32 in PSRAM), `budget MS` (model time per frame, default 8), `allow 0|20|100|300`, `gen [PROMPT]`.

## Host and browser results

Lines of 20 per model. "Unusable" = wrong English, off voice, or not about the scene.

| Model | Size (PQ81) | Host tok/s | Browser tok/s | Line (host / browser, frame-stepped) | Unusable /20 |
| --- | --- | --- | --- | --- | --- |
| stories260K (dialogue prompts) | 276 KB | ~6,500 | ~5,000 | 6 / 28 ms | 10 |
| stories800K (trained here, val loss 1.28; dim 128, 4 layers) | 829 KB | ~2,400 | ~1,900 | 15 / 51 ms | 6 |
| stories1M (trained here, val loss 1.25; 5 layers; host and browser only) | 1,019 KB | ~2,000 | ~1,500 | 18 / 61 ms | 6 |
| parrot260K "Kiwi" (in voice) | 276 KB | ~6,700 | ~5,000 | 4 / 21 ms | 0 (193/200 copied from the corpus) |
| pup260K (host only) | 276 KB | ~6,700 | — | — | 1 (190/200 copied) |

Kiwi under a word mask (unusable /20): 20 words 18, 100 words 0, all 162 corpus words 0.
"You start, Kiwi ends" (a 2–3 word start): no mask 1, 100 words 3, all words 1.
Pup under a mask: 20 words 17, 100 words 8, 300 words 1.

Same seed, same line: yes on every job, host x86 and browser wasm give identical text.
Browser holds 60 fps through every job (worst frame ~22 ms vs 19 ms idle).

Surprise scoring (mean NLL per word, 40 ordinary / 40 silly / 40 scrambled sentences; AUC):

| Scorer | ordinary < silly | ordinary < scrambled | silly < scrambled | 7-word score, host / browser |
| --- | --- | --- | --- | --- |
| stories260K | 0.73 | 1.00 | 0.98 | 2.3 / 2.7 ms |
| stories800K | 0.73 | 1.00 | 0.99 | 6.6 / 9.6 ms |
| stories1M | 0.77 | 1.00 | 0.99 | 7.7 / 10.3 ms |
| parrot260K | 0.62 | 0.78 | 0.75 | 2.2 ms |
| pup260K | 0.66 | 0.95 | 0.91 | — |

Scrambled vs well-formed separates cleanly with a general model; silly vs ordinary does not.
Fine-tuning on a small voice corpus ruins the model as a scorer: score with stories260K/1M.

Board image (260K + 0.8M + Kiwi): 7,920,854 of 8,323,072 bytes per OTA slot; static RAM 85,944 of 98,304 (260K + 1M + Kiwi was 8,110,970 of 8,323,072 bytes per OTA slot, and all four do not fit).
The 1M is not on the board: its per-token cost there is about the 0.8M's × 1.25 (same width, 5 layers instead of 4).
PSRAM state at 160 tokens: 214 KB for 260K, 340 KB for 0.8M, ~422 KB for 1M (computed).

Flash budget for a shipped model: 880 KB. stories800K (829 KB) and every 260K model fit; stories1M does not.
The 0.8M scores like the 260K on silly vs ordinary (0.73) and writes about as well as the 1M (6 unusable of 20, one rater).

## Board results (2026-12-17, bench image 260K + 0.8M + Kiwi, display animating)

| Model | tok/s | Line | fps while writing (56.6 idle) | 7-word score |
| --- | --- | --- | --- | --- |
| stories260K, weights in flash | 40 | ~1.5 s | 28 | 357 ms |
| stories260K, weights in PSRAM | 47 | — | — | — |
| stories260K, fp32 in PSRAM | 23 | — | — | — |
| stories800K | 15 | ~3 s | 12 (worst frame 129 ms) | 980 ms |
| parrot260K (Kiwi) | 42 | 0.4–0.8 s | 29 | — |

About 150x slower than the host. One token of a 260K model takes ~25 ms, longer than the 8 ms frame budget,
so every frame that steps the model runs long: the budget can only round to whole tokens. Scoring runs a whole
sentence in one call and holds the frame for ~650 ms (1.5 fps). Same seed, same line on the board too.
Static RAM 89,720 of 98,304; flash 8,116,050 of 8,323,072 (97.5 %) with all three models.
Battery cost was not measured (the gauge reads voltage only).

## Verdict for Kiwi

- Kiwi 260K is viable: a line of up to eight words in 0.4–0.8 s, well inside the ~2 s asked, in 276 KB.
- Not on the frame path. Run generation and scoring as a low-priority task on core 0 (as the update check and
  Radar's feed do) and hand the finished line to the game; the display should then keep its ~56 fps. Not yet
  measured: the two cores share PSRAM bandwidth, so the board has to confirm it.
- Scoring is affordable off the frame: ~0.36 s a sentence with stories260K. With the frame path it is not.
- Flash: Kiwi 260K plus stories260K as scorer is 552 KB, inside the 880 KB budget.
- stories800K is out: 15 tok/s, 3 s a line and 1 s a score, for no better scoring than the 260K.
- Speed headroom not tried: weights copied to PSRAM (+17 %, costs 276 KB PSRAM) and the S3's SIMD int8 dot product.
