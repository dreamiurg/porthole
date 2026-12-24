# Kiwi: agent brief

Word tiles start a sentence and a pixel parrot finishes it, with a tiny language model that runs on the board. Save
namespace `kiwi`, nothing saved, no sound. What was decided and why: `docs/kiwi/design.md`; the model: `llm/README.md`.

- **The model learns only from our own sentences** (`tools/corpus.py`), each safe and kind enough for a five-year-old.
  Read a new line for what it could become when its words are mixed.
- **New tiles or sentences mean retraining**, then reading a full dump of lines, because no test knows what is unkind.
  Steps: `llm/README.md`.
- **A line is shown only once it is whole and has passed the check.** Never type it out as it is generated.
- **Telemetry never carries the text of a line.**
