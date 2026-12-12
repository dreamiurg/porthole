"""Trains (or fine-tunes) a llama2.c-style model on the host, CPU only, and writes it as a llama2.c v0 fp32 .bin.

  train.py --data a.tok [b.tok ...] --out model.bin [--init stories260K.bin] [--dim 128 --layers 5 ...]

.tok files are uint16 token streams (BOS before each story or line), from pretok. The model is a vendored copy of
llama2.c's model.py; the .bin is what llama2.c's run.c (and llm/llm.cpp, after quantize.py) reads.
"""

import argparse
import math
import struct
import time

import numpy as np
import torch

from llama2c_model import ModelArgs, Transformer


def load_bin(path):
    with open(path, "rb") as fh:
        raw = fh.read()
    dim, hidden, layers, heads, kv, vocab, seq = struct.unpack("7i", raw[:28])
    shared = vocab > 0
    vocab = abs(vocab)
    args = ModelArgs(dim=dim, n_layers=layers, n_heads=heads, n_kv_heads=kv, vocab_size=vocab, hidden_dim=hidden, max_seq_len=seq, dropout=0.0)
    m = Transformer(args)
    w = np.frombuffer(raw[28:], dtype=np.float32)
    at = 0

    def take(t):
        nonlocal at
        n = t.numel()
        t.data.copy_(torch.from_numpy(w[at : at + n].copy()).view_as(t))
        at += n

    take(m.tok_embeddings.weight)
    for name in ["attention_norm", "attention.wq", "attention.wk", "attention.wv", "attention.wo", "ffn_norm", "feed_forward.w1", "feed_forward.w2", "feed_forward.w3"]:
        for layer in m.layers:
            take(layer.get_submodule(name).weight)
    take(m.norm.weight)
    head = dim // heads
    at += seq * head // 2 * 2  # freqs_cos, freqs_sin
    if not shared:
        take(m.output.weight)
    return m


def save_bin(m, path):
    p = m.params
    shared = m.tok_embeddings.weight is m.output.weight or torch.equal(m.tok_embeddings.weight, m.output.weight)
    hidden = m.layers[0].feed_forward.w1.weight.shape[0]
    with open(path, "wb") as f:
        f.write(struct.pack("7i", p.dim, hidden, p.n_layers, p.n_heads, p.n_kv_heads or p.n_heads, p.vocab_size if shared else -p.vocab_size, p.max_seq_len))

        def put(t):
            f.write(t.detach().cpu().contiguous().view(-1).to(torch.float32).numpy().tobytes())

        put(m.tok_embeddings.weight)
        for name in ["attention_norm", "attention.wq", "attention.wk", "attention.wv", "attention.wo", "ffn_norm", "feed_forward.w1", "feed_forward.w2", "feed_forward.w3"]:
            for layer in m.layers:
                put(layer.get_submodule(name).weight)
        put(m.norm.weight)
        put(m.freqs_cos[: p.max_seq_len])
        put(m.freqs_sin[: p.max_seq_len])
        if not shared:
            put(m.output.weight)


def parse_args():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", nargs="+", required=True)
    ap.add_argument("--val")
    ap.add_argument("--out", required=True)
    ap.add_argument("--init")
    ap.add_argument("--dim", type=int, default=128)
    ap.add_argument("--layers", type=int, default=5)
    ap.add_argument("--heads", type=int, default=8)
    ap.add_argument("--kv", type=int, default=4)
    ap.add_argument("--hidden", type=int, default=320)
    ap.add_argument("--seq", type=int, default=256)
    ap.add_argument("--batch", type=int, default=64)
    ap.add_argument("--iters", type=int, default=2000)
    ap.add_argument("--lr", type=float, default=2e-3)
    ap.add_argument("--warmup", type=int, default=100)
    ap.add_argument("--wd", type=float, default=0.1)
    ap.add_argument("--seed", type=int, default=1337)
    return ap.parse_args()


def estimate(m, sources, batch):
    """Mean loss over four batches of each source."""
    m.eval()
    losses = []
    with torch.no_grad():
        for src in sources:
            ls = []
            for _ in range(4):
                x, y = batch(src)
                m(x, y)
                ls.append(m.last_loss.item())
            losses.append(sum(ls) / len(ls))
    m.train()
    return losses


def main():
    a = parse_args()
    torch.manual_seed(a.seed)
    data = np.concatenate([np.fromfile(d, dtype=np.uint16) for d in a.data]).astype(np.int64)
    val = np.fromfile(a.val, dtype=np.uint16).astype(np.int64) if a.val else None
    if a.init:
        m = load_bin(a.init)
    else:
        m = Transformer(ModelArgs(dim=a.dim, n_layers=a.layers, n_heads=a.heads, n_kv_heads=a.kv, vocab_size=512, hidden_dim=a.hidden, max_seq_len=a.seq, dropout=0.0))
    seq = min(a.seq, m.params.max_seq_len)
    print(f"params {sum(p.numel() for p in m.parameters()) - m.output.weight.numel():,} tokens {len(data):,} seq {seq}")
    opt = m.configure_optimizers(a.wd, a.lr, (0.9, 0.95), "cpu")
    rng = np.random.default_rng(a.seed)

    def batch(src):
        ix = rng.integers(0, len(src) - seq - 1, a.batch)
        x = torch.from_numpy(np.stack([src[i : i + seq] for i in ix]))
        y = torch.from_numpy(np.stack([src[i + 1 : i + seq + 1] for i in ix]))
        return x, y

    def lr_at(it):
        if it < a.warmup:
            return a.lr * (it + 1) / a.warmup
        r = (it - a.warmup) / max(1, a.iters - a.warmup)
        return a.lr * 0.1 + 0.5 * (1 + math.cos(math.pi * r)) * a.lr * 0.9

    t0 = time.time()
    for it in range(a.iters + 1):
        if it % 100 == 0 or it == a.iters:
            losses = estimate(m, [data] + ([val] if val is not None else []), batch)
            print(f"it {it} loss {' / '.join(f'{v:.3f}' for v in losses)} {time.time() - t0:.0f}s", flush=True)
            save_bin(m, a.out)
        if it == a.iters:
            break
        for g in opt.param_groups:
            g["lr"] = lr_at(it)
        x, y = batch(data)
        m(x, y)
        opt.zero_grad(set_to_none=True)
        m.last_loss.backward()
        torch.nn.utils.clip_grad_norm_(m.parameters(), 1.0)
        opt.step()
    print(f"wrote {a.out}")


if __name__ == "__main__":
    main()
