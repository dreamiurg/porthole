# Ad hoc watcher: three Tangle sims; kai out of range at a chosen moment for a chosen time; film kai and sam every STEP ms.
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "tools"))  # apps/porthole/tools
import together as T

out, when, secs, film = sys.argv[1], sys.argv[2], float(sys.argv[3]), float(sys.argv[4])
os.makedirs(out, exist_ok=True)
kids = [("sam", ["Sam"]), ("oki", ["Kai", "Oki"]), ("kai", ["Kai"])]
sims = [T.TangleSim(n, p, out) for n, p in kids]
log = open(os.path.join(out, "log.txt"), "w")
t = [0]


def tick(ms):
    T.tick(sims, ms)
    t[0] += ms


def screens():
    r = []
    for s in sims:
        s.do("screen")
        r.append(s.screen)
    return r


def film_for(ms, step=500, tag="f"):
    for i in range(0, int(ms), step):
        tick(step)
        if tag == "h" and os.environ.get("TAPS") and (i // step) % 4 == 0:
            sims[2].do("tap 80 80")
        sc = screens()
        log.write(f"t={t[0]} {tag} {sc}\n")
        for s in sims:
            s.snap(f"{tag}{t[0]:06d}")


tick(1000)
for s in sims:
    s.do(f"tap {T.TOGETHER[0]} {T.TOGETHER[1]}")
    tick(300)
tick(10000)
# wait for the moment
rounds = 0
prev = None
while True:
    tick(200)
    sc = screens()
    if sc[0] == "tangle_over" and prev != "tangle_over":
        rounds += 1
    prev = sc[0]
    if when == "over" and rounds >= 1 and sc[0] == "tangle_over":
        break
    if when == "play" and rounds >= 1 and sc[0] == "tangle_play":
        tick(1500)
        break
    if when == "early" and sc[0] == "tangle_play":
        tick(1500)
        break
    if when == "win" and sc[0] == "tangle_win":
        break
    if t[0] > 400000:
        sys.exit("never")
log.write(f"t={t[0]} cut at {screens()}\n")
sims[2].cmd("apart 1")
film_for(secs * 1000, tag="a")
sims[2].cmd("apart 0")
log.write(f"t={t[0]} heal {screens()}\n")
film_for(film * 1000, tag="h")
for s in sims:
    s.snap("end")
if os.environ.get("AGAIN"):
    for s in sims[1:]:
        s.do(f"tap {T.MAIN[0]} {T.MAIN[1]}")
    tick(800)
    for s in sims:
        s.snap("again_wait")
    sims[0].do(f"tap {T.MAIN[0]} {T.MAIN[1]}")
    tick(1500)
    log.write(f"again {screens()}\n")
    for s in sims:
        s.snap("again_count")
    tick(6000)
    log.write(f"again+6 {screens()}\n")
    for s in sims:
        s.snap("again_play")
log.write(f"end {screens()}\n")
for s in sims:
    s.close()
