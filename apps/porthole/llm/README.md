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

## Results so far (host and browser; board numbers pending)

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
