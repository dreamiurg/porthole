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
