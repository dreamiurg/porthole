"""Surprise per word for the three scoring sets (corpus/score_*.txt) under each model, and how well it separates them.

  scores.py LLMCLI TOKENIZER MODEL...      (LLMCLI: tools/llmcli.cpp built for the host)

AUC is the chance a random sentence of the second set scores higher (more surprising) than one of the first:
1.0 separates them cleanly, 0.5 not at all.
"""

import os
import statistics
import subprocess
import sys

LLM = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SETS = ["ordinary", "silly", "scrambled"]


def scores(cli, tok, model, name):
    out = subprocess.run([cli, model, tok, "score", os.path.join(LLM, "corpus", f"score_{name}.txt")],
                         capture_output=True, text=True, check=True).stdout
    return [float(line.split("\t")[0]) for line in out.splitlines() if line]


def auc(a, b):
    return sum((y > x) + 0.5 * (y == x) for x in a for y in b) / (len(a) * len(b))


def main():
    cli, tok = sys.argv[1], sys.argv[2]
    for model in sys.argv[3:]:
        s = {n: scores(cli, tok, model, n) for n in SETS}
        print(f"## {os.path.basename(model)}")
        for n in SETS:
            v = s[n]
            print(f"  {n:9s} mean {statistics.mean(v):5.2f} sd {statistics.stdev(v):4.2f} min {min(v):5.2f} max {max(v):5.2f}")
        print(f"  AUC ordinary<silly {auc(s['ordinary'], s['silly']):.2f}  ordinary<scrambled "
              f"{auc(s['ordinary'], s['scrambled']):.2f}  silly<scrambled {auc(s['silly'], s['scrambled']):.2f}")


if __name__ == "__main__":
    main()
