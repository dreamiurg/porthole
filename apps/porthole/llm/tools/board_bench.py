"""Runs the LLM lab's bench on a plugged-in board and saves what it prints.

  python3 apps/porthole/llm/tools/board_bench.py      (PORT=... if the board is not found)

Sends "K bench" (the lab measures every model with the screen animating, about two minutes), waits for
"bench done", then sends "M" (the firmware's frame metrics), and writes everything to llm-bench-<time>.txt in the
current folder. Watch the glass meanwhile: the orange ball should glide; a jump, a flicker or a torn picture is a
finding.
"""

import os
import sys
import time

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools"))
from devctl import open_port  # noqa: E402  (pyserial: ships with PlatformIO's Python)


def main() -> None:
    p = open_port()
    out = []
    p.write(b"K bench\n")
    deadline = time.time() + 900
    while time.time() < deadline:
        line = p.readline().decode(errors="replace").rstrip()
        if line:
            print(line, flush=True)
            out.append(line)
        if "bench done" in line:
            break
    p.write(b"M\n")
    end = time.time() + 3
    while time.time() < end:
        line = p.readline().decode(errors="replace").rstrip()
        if line:
            print(line, flush=True)
            out.append(line)
    name = time.strftime("llm-bench-%Y%m%d-%H%M%S.txt")
    with open(name, "w") as f:
        f.write("\n".join(out) + "\n")
    print(f"wrote {name}")


if __name__ == "__main__":
    main()
