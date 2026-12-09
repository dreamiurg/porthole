#!/usr/bin/env python3
# mypy: ignore-errors
# ruff: noqa
"""Four-sim driver for the Rally "together" playtest (emulator only).

Usage:
  driver.py serve                 # start four sims (A..D) and a unix-socket daemon
  driver.py <cmd...>              # send one command line to the daemon, print reply

Daemon commands (every line is logged to log.txt with the time step):
  K <raw line>      send a raw protocol line to sim K (A..D), e.g. "A do tap 80 80"
  tick N            N rounds of `tick 66` on A, B, C, D in turn (radio keeps flowing)
  shot NAME [KEYS]  `do snap` on each sim (default ABCD), saved as PNG NAME_<K>.png
  quit
"""

import os, socket, subprocess, sys
from PIL import Image

S = "/tmp/claude-0/-home-user/52d3f1c5-047e-54f3-8961-188d9a90ecf3/scratchpad"
SNAP = os.environ.get("SNAP", S + "/pt4/snap")
SOCK = S + "/drv.sock"
OUT = "/home/user/porthole/apps/porthole/docs/racing-together/four/playtest"
LOG = OUT + "/inputs/log.txt"


def serve():
    sims = {}
    for k in "ABCD":
        d = f"{S}/run/{k}"
        sims[k] = subprocess.Popen([SNAP, "--serve", "--fresh"], cwd=d, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1)
    t = [0]

    def send(k, line):
        p = sims[k]
        p.stdin.write(line + "\n")
        p.stdin.flush()
        out = []
        while True:
            l = p.stdout.readline()
            if not l:
                out.append("<EOF>")
                break
            l = l.rstrip("\n")
            if l == "ok":
                break
            out.append(l)
        return out

    if os.path.exists(SOCK):
        os.unlink(SOCK)
    srv = socket.socket(socket.AF_UNIX)
    srv.bind(SOCK)
    srv.listen(1)
    log = open(LOG, "a")
    while True:
        c, _ = srv.accept()
        line = c.makefile().readline().strip()
        reply = []
        w = line.split()
        if not w:
            pass
        elif w[0] == "quit":
            for p in sims.values():
                p.kill()
            c.sendall(b"bye\n")
            return
        elif w[0] == "tick":
            for _ in range(int(w[1])):
                for k in "ABCD":
                    r = send(k, "tick 66")
                    reply += [f"{k}: {x}" for x in r]
                t[0] += 66
        elif w[0] == "shot":
            keys = w[2] if len(w) > 2 else "ABCD"
            for k in keys:
                send(k, f"do snap {w[1]}")
                Image.open(f"{S}/run/{k}/build/host/{w[1]}.bmp").save(f"{OUT}/{w[1]}_{k}.png")
            reply.append("saved " + ",".join(f"{w[1]}_{k}.png" for k in keys))
        else:
            reply = send(w[0], " ".join(w[1:]))
        log.write(f"[t={t[0]}ms] {line}\n")
        log.flush()
        c.sendall(("\n".join(reply) + "\nEND\n").encode())
        c.close()


def client(line):
    c = socket.socket(socket.AF_UNIX)
    c.connect(SOCK)
    c.sendall((line + "\n").encode())
    data = b""
    while True:
        b = c.recv(65536)
        if not b:
            break
        data += b
    print(data.decode().rstrip().removesuffix("END").rstrip())


if __name__ == "__main__":
    if sys.argv[1] == "serve":
        serve()
    else:
        client(" ".join(sys.argv[1:]))
