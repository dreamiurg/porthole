#!/usr/bin/env python3
# Persistent driver for snap --serve. Client sends lines over a unix socket.
# Extra verbs: shot NAME (save frame png), play TX TY TZ MS STEP NAME (tilt, tick in
# steps, frame every step, montage).
import os
import socket
import subprocess
import sys
from PIL import Image

D = sys.argv[1]
SNAP = "/home/user/porthole/apps/porthole/build/host/snap"
p = subprocess.Popen([SNAP, "--serve"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, cwd="/home/user/porthole/apps/porthole")
trace = open(os.path.join(D, "trace.txt"), "a")


def raw(cmd):
    trace.write(cmd + "\n")
    trace.flush()
    p.stdin.write((cmd + "\n").encode())
    p.stdin.flush()
    line = p.stdout.readline().decode().strip()
    if cmd == "frame":
        n = int(line.split()[1])
        data = b""
        while len(data) < n:
            data += p.stdout.read(n - len(data))
        # parse P6
        return Image.frombytes("RGB", (480, 480), data[-480 * 480 * 3 :])
    return line


def handle(cmd):
    w = cmd.split()
    if not w:
        return ""
    if w[0] == "shot":
        im = raw("frame")
        im.save(os.path.join(D, w[1] + ".png"))
        return "saved"
    if w[0] == "play":
        tx, ty, tz, ms, step, name = w[1], w[2], w[3], int(w[4]), int(w[5]), w[6]
        raw(f"tilt {tx} {ty} {tz}")
        ims = []
        t = 0
        while t < ms:
            raw(f"tick {step}")
            t += step
            ims.append(raw("frame").resize((200, 200)))
        cols = min(len(ims), 6)
        rows = (len(ims) + cols - 1) // cols
        m = Image.new("RGB", (cols * 200, rows * 200), "white")
        for i, im in enumerate(ims):
            m.paste(im, ((i % cols) * 200, (i // cols) * 200))
        m.save(os.path.join(D, name + ".png"))
        return f"montage {len(ims)}"
    return raw(cmd)


sock = os.path.join(D, "sock")
if os.path.exists(sock):
    os.remove(sock)
s = socket.socket(socket.AF_UNIX)
s.bind(sock)
s.listen(1)
while True:
    c, _ = s.accept()
    data = b""
    while not data.endswith(b"\n\n"):
        chunk = c.recv(65536)
        if not chunk:
            break
        data += chunk
    out = []
    for line in data.decode().splitlines():
        if line.strip():
            out.append(f"> {line}\n{handle(line.strip())}")
    c.sendall("\n".join(out).encode())
    c.close()
