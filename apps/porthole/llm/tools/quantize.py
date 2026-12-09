"""Turns a llama2.c v0 fp32 .bin into llm/llm.cpp's "PQ81" int8 format: one float scale per output row.

  quantize.py in.bin out.pq8

Layout (little-endian): a 64-byte header (magic "PQ81", dim, hidden, layers, heads, kv_heads, vocab, seq, shared),
the fp32 norms (attention L*dim, ffn L*dim, final dim), then each matrix stacked over its layers as fp32 scales (one
per row) followed by int8 rows: embedding, wq, wk, wv, wo, w1, w2, w3, and the classifier if not shared. A row is
round(w / s) with s = max|w| / 127.
"""

import struct
import sys

import numpy as np


def read_v0(path):
    with open(path, "rb") as fh:
        raw = fh.read()
    dim, hidden, layers, heads, kv, vocab, seq = struct.unpack("7i", raw[:28])
    shared = vocab > 0
    vocab = abs(vocab)
    w = np.frombuffer(raw[28:], dtype=np.float32)
    kvdim = dim * kv // heads
    shapes = [
        ("emb", 1, vocab, dim),
        ("att_norm", 1, layers, dim),
        ("wq", layers, dim, dim),
        ("wk", layers, kvdim, dim),
        ("wv", layers, kvdim, dim),
        ("wo", layers, dim, dim),
        ("ffn_norm", 1, layers, dim),
        ("w1", layers, hidden, dim),
        ("w2", layers, dim, hidden),
        ("w3", layers, hidden, dim),
        ("norm", 1, 1, dim),
        ("freq", 1, seq, dim // heads),
    ]
    if not shared:
        shapes.append(("cls", 1, vocab, dim))
    t, at = {}, 0
    for name, a, b, c in shapes:
        n = a * b * c
        t[name] = w[at : at + n].reshape(a * b, c)
        at += n
    assert at == len(w), f"{path}: {len(w) - at} floats left over"
    return (dim, hidden, layers, heads, kv, vocab, seq, int(shared)), t


def q8(m):
    s = np.abs(m).max(axis=1) / 127.0
    s[s == 0] = 1.0
    q = np.clip(np.round(m / s[:, None]), -127, 127).astype(np.int8)
    return s.astype(np.float32), q


def write_pq8(head, t, path):
    with open(path, "wb") as f:
        f.write(b"PQ81" + struct.pack("8i", *head))
        f.write(b"\0" * (64 - f.tell()))
        for name in ["att_norm", "ffn_norm", "norm"]:
            f.write(t[name].astype(np.float32).tobytes())
        err = 0.0
        for name in ["emb", "wq", "wk", "wv", "wo", "w1", "w2", "w3"] + ([] if head[7] else ["cls"]):
            s, q = q8(t[name])
            err = max(err, float(np.abs(q * s[:, None] - t[name]).max()))
            f.write(s.tobytes())
            b = q.tobytes()
            f.write(b + b"\0" * (-len(b) % 4))
    return err


if __name__ == "__main__":
    head, t = read_v0(sys.argv[1])
    e = write_pq8(head, t, sys.argv[2])
    print(f"{sys.argv[2]}: dim {head[0]} hidden {head[1]} layers {head[2]} vocab {head[5]}, max error {e:.4f}")
