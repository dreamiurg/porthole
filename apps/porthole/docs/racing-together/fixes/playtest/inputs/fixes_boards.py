# mypy: ignore-errors
# ruff: noqa
"""Two or three frozen sims in one private network namespace, driven only by touch, tilt and time (see fixes_repro.py).

Coordinates are native pixels (480x480). Every step is appended to WORK/log.txt with the shared game time.
"""

import fcntl, math, os, socket, struct, subprocess

SNAP = os.environ.get("SNAP", "/tmp/pt/snap")
WORK = os.environ.get("WORK", "/tmp/pt/work")
# board key -> profiles made on it (the face is the slot, so earlier ones give the last kid another face)
KIDS = {"P": [("Pim", 7)], "O": [("Ada", 9), ("Oki", 9)], "J": [("Ben", 6), ("Lou", 6), ("Juno", 6)]}


class Boards:
    def __init__(self):
        from PIL import Image, ImageDraw

        self.Image = Image
        self.sims, self.now = {}, [0]
        self.log = open(WORK + "/log.txt", "a")
        self.mask = Image.new("L", (480, 480), 0)
        ImageDraw.Draw(self.mask).ellipse((0, 0, 479, 479), fill=255)

    def say(self, line):
        self.log.write(f"[{self.now[0]:>7}] {line}\n")
        self.log.flush()

    def raw(self, k, line):
        p = self.sims[k]
        p.stdin.write((line + "\n").encode())
        p.stdin.flush()
        out = []
        while (r := p.stdout.readline().decode()) and r.strip() != "ok":
            out.append(r.strip())
        return out

    def cmd(self, k, line):
        self.say(f"{k} {line}")
        return self.raw(k, line)

    def t(self, ms):
        for _ in range(0, ms, 33):
            for k in self.sims:
                self.raw(k, "tick 33")
            self.now[0] += 33

    def start(self, keys):
        self.stop()
        self.say(f"start {keys}")
        self.now[0] = 0
        for k in keys:
            d = f"{WORK}/{k}"
            os.makedirs(d + "/build/host", exist_ok=True)
            self.sims[k] = subprocess.Popen([SNAP, "--serve", "--fresh"], cwd=d, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
            for name, age in KIDS[k]:
                self.cmd(k, f"do profile {name} {age}")
        self.t(1000)

    def stop(self):
        for p in self.sims.values():
            p.stdin.close()
            p.wait()
        self.sims.clear()

    def down(self, k, x, y):
        self.cmd(k, f"down {x // 3} {y // 3}")

    def press(self, k, x, y, ms):
        self.down(k, x, y)
        self.t(ms)
        self.cmd(k, "up")
        self.t(66)

    def tap(self, k, x, y):
        self.press(k, x, y, 100)

    def multi(self, k, at, n, gap=130):
        for _ in range(n):
            self.tap(k, *at)
            self.t(gap)

    def drag(self, k, a, b):
        """Finger down at a, 300 ms to b, up."""
        self.down(k, *a)
        for i in range(1, 7):
            self.t(50)
            x, y = (p + (q - p) * i // 6 for p, q in zip(a, b))
            self.cmd(k, f"move {x // 3} {y // 3}")
        self.t(66)
        self.cmd(k, "up")
        self.t(66)

    def tilt(self, k, x, y, z=0):
        self.cmd(k, f"tilt {x} {y} {z}")

    def frame(self, k):
        p = self.sims[k]
        p.stdin.write(b"frame\n")
        p.stdin.flush()
        n = int(p.stdout.readline().split()[1])
        b = b""
        while len(b) < n:
            b += p.stdout.read(n - len(b))
        return self.Image.frombytes("RGB", (480, 480), b)

    def shot(self, name):
        """All boards side by side at native size, the corners the round glass hides in gray."""
        im = self.Image.new("RGB", (490 * len(self.sims) - 10, 480), "white")
        gray = self.Image.new("RGB", (480, 480), (70, 70, 80))
        for i, k in enumerate(self.sims):
            im.paste(self.Image.composite(self.frame(k), gray, self.mask), (490 * i, 0))
        os.makedirs(WORK + "/shots", exist_ok=True)
        im.save(f"{WORK}/shots/{name}.png")
        self.say(f"shot {name}")

    def road(self, k):
        """The middle of the gray road on one row of the board's own frame."""
        im, xs = self.frame(k), []
        for x in range(40, 440, 3):
            r, g, b = im.getpixel((x, 330))
            if abs(r - g) < 45 and abs(g - b) < 45 and 50 < (r + g + b) / 3 < 170:
                xs.append(x)
        return sum(xs) / len(xs) if len(xs) > 8 else None

    def drive(self, keys, ms, until=lambda: False):
        """Steers each board toward the road it shows."""
        for _ in range(0, ms, 198):
            for k in keys:
                c = self.road(k)
                gx = 0 if c is None else max(-600, min(600, int(0.8 * (c - 240) * 6)))
                self.raw(k, f"tilt {gx} {int(math.sqrt(1e6 - gx * gx))} 0")
            self.t(198)
            if until():
                return True


def loopback_up():
    """A fresh network namespace starts with its loopback down; the sims talk over it."""
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        fcntl.ioctl(s, 0x8914, struct.pack("16sh", b"lo", 0x41) + b"\0" * 14)
