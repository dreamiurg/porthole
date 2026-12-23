#!/usr/bin/env python3
# mypy: ignore-errors
# ruff: noqa
"""Rounds 2 to 5, played whole on fresh boards each time: SNAP=/path/to/snap WORK=/tmp/work unshare -n ./fixes_repro.py

`dbg lastlap` only ends races sooner. Pictures land in WORK/shots.
"""

import math, os
from fixes_boards import WORK, Boards, loopback_up

os.makedirs(WORK, exist_ok=True)
loopback_up()
b = Boards()
cmd, drive, frame, press, shot, start, stop, t, tap, tilt = b.cmd, b.drive, b.frame, b.press, b.shot, b.start, b.stop, b.t, b.tap, b.tilt

# In start("PJO") the first letter is the board switched on first: findings A, B, E and F follow that board, not the kid.
RACE, AGAIN, TRACKS, SIGN = (240, 122), (155, 335), (335, 335), (240, 35)


def leave(k):
    press(k, 240, 35, 1100)
    t(600)
    tap(k, 240, 270)
    t(900)
    tap(k, 160, 285)
    t(900)


def cards(k):
    f = frame(k)
    return f.getpixel((160, 402)) == f.getpixel((262, 402)) == (49, 60, 90)


def dark(k):
    f = frame(k)
    return sum(f.getpixel((60, 200))) < 90 and sum(f.getpixel((420, 200))) < 90


def setup(*ks):  # one finished solo race a board (dbg lastlap), then out to the launcher and back in: the cards
    for k in ks:
        tap(k, 288, 405)
        t(700)
        tilt(k, 0, 1000)
        tap(k, 240, 315)
        t(4500)
        for _ in range(6):
            for x in (500, -500, 0):
                tilt(k, x, int(math.sqrt(1e6 - x * x)))
                t(700)
            t(4000)
            if not dark(k):
                break
        cmd(k, "dbg lastlap")
        drive([k], 70000, lambda: dark(k))
        t(1500)
        tap(k, 240, 35)
        t(1000)
        if cards(k):
            continue
        tap(k, 240, 315)
        t(1500)


def join(*ks):
    for k in ks:
        tap(k, *RACE)
        t(450)


def results(order):
    for k in order:
        cmd(k, "dbg lastlap")
        drive(order, 1500)
    print("results", drive(order, 70000, lambda: all(dark(k) for k in order)))
    t(1500)


def race(*ks):
    join(*ks)
    t(13000)


def again(*ks):
    for k in ks:
        tap(k, *AGAIN)
        t(500)


# Fixed since round 1: curious taps while "In! Go in 5" do nothing, both still race
start("PO")
setup("P", "O")
t(2000)
join("O", "P")
tap("P", 160, 320)
tap("P", 290, 412)
t(300)
shot("r_both_in")
# C (fixed): Juno, on the last board, sits a race out, then joins as soon as both have finished
start("POJ")
setup(*"POJ")
t(2000)
race("P", "O", "J")
results("JPO")
again("P", "O")
t(3000)
shot("r_tap_again")
t(30500)
shot("r_you_are_next")
results("PO")
shot("r_can_ask")
again("P")
t(1500)
shot("r_pim_wants")
again("J")
t(2500)
shot("r_oki_waited")
again("O")
t(5000)
shot("r_all_three")
# A: the first board dawdles
start("PJO")
setup(*"PJO")
t(2000)
race("J", "P", "O")
results("JPO")
again("J", "O")
t(33500)
shot("r_first_out")
results("JO")
again("J", "O")
t(3000)
shot("r_first_not_next")
# B: the first board is still driving at zero
start("PJO")
setup(*"PJO")
t(2000)
race("J", "P", "O")
for k in "JO":
    cmd(k, "dbg lastlap")
drive("PJO", 70000, lambda: dark("J") and dark("O"))
t(1500)
again("J", "O")
drive("P", 3000)
shot("r_slow_wait")
drive("P", 33500)
shot("r_slow_zero")
# E (fixed in round 4): he finishes, reads the seconds, taps Again and all three race
cmd("P", "dbg lastlap")
drive("P", 70000, lambda: dark("P"))
t(700)
shot("r_slow_done")
tap("P", *AGAIN)
t(100)
shot("r_slow_taps_again")
t(8000)
shot("r_slow_joins")
# F (round 4): he puts the board down mid-race; the ready kids wait with no limit, then leave by the arrow and race
start("PJO")
setup(*"PJO")
t(2000)
race("J", "P", "O")
for k in "JO":
    cmd(k, "dbg lastlap")
drive("PJO", 70000, lambda: dark("J") and dark("O"))
t(1500)
again("J", "O")
tilt("P", 0, 0, -1000)
t(200000)
shot("r_no_limit")
tap("J", *SIGN)
t(1500)
tap("O", *SIGN)
t(2500)
join("J", "O")
t(10000)
shot("r_two_race")
# Two boards: race, Again, Tracks
start("PO")
setup("P", "O")
t(2000)
race("P", "O")
results("OP")
again("O", "P")
t(5000)
shot("r_two_again")
results("PO")
tap("O", *TRACKS)
t(800)
shot("r_two_left")
tap("P", *TRACKS)
t(3000)
shot("r_two_cards")
stop()
