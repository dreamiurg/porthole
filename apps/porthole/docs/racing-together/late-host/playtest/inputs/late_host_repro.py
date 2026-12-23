#!/usr/bin/env python3
"""Rally together, the late kid on the board switched on first. Fresh boards for every scenario:

SNAP=/path/to/snap WORK=/tmp/work unshare -n ./late_host_repro.py [scenario ...]   (all of them without arguments)

`dbg lastlap` only ends races sooner. Pictures land in WORK/shots, the boards side by side in the order switched on.
"""

import math
import os
import sys

FIXES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "fixes", "playtest", "inputs")
sys.path.insert(0, FIXES)

from fixes_boards import WORK, Boards, loopback_up  # noqa: E402

RACE, AGAIN, TRACKS, SIGN = (240, 122), (155, 335), (335, 335), (240, 35)
RESUME = (240, 170)
FLAT, WHEEL = (0, 0, -1000), (0, 1000, 0)


class Room(Boards):
    """The boards, with what the kids do on Rally's pages."""

    def cards(self, k):
        f = self.frame(k)
        return f.getpixel((160, 402)) == f.getpixel((262, 402)) == (49, 60, 90)

    def dark(self, k):
        f = self.frame(k)
        return sum(f.getpixel((60, 200))) < 90 and sum(f.getpixel((420, 200))) < 90

    def solo_race(self, k):
        """The set-up: one solo race finished, so Rally opens on the cards."""
        self.tap(k, 288, 405)
        self.t(700)
        self.tilt(k, *WHEEL)
        self.tap(k, 240, 315)
        self.t(4500)
        for _ in range(6):
            for x in (500, -500, 0):
                self.tilt(k, x, int(math.sqrt(1e6 - x * x)))
                self.t(700)
            self.t(4000)
            if not self.dark(k):
                break
        self.finish(k)
        self.tap(k, *SIGN)
        self.t(1000)
        if not self.cards(k):
            self.tap(k, 240, 315)
            self.t(1500)

    def open(self, order):
        self.start(order)
        for k in order:
            self.solo_race(k)
        self.t(2000)

    def race(self, *ks):
        for k in ks:
            self.tap(k, *RACE)
            self.t(450)
        self.t(13000)

    def finish(self, *ks):
        """These kids cross the line, in this order, everyone else still where they are."""
        for k in ks:
            self.cmd(k, "dbg lastlap")
            self.drive(ks, 1500)
        if not self.drive(ks, 70000, lambda: all(self.dark(k) for k in ks)):
            sys.exit(f"{ks} never reached Results")
        self.t(1500)

    def again(self, *ks):
        for k in ks:
            self.tap(k, *AGAIN)
            self.t(500)

    def look(self, name, ms=0):
        self.t(ms)
        self.shot(name)


def dawdle(b, order, late, tag):
    """`late` does nothing past zero, then wants the race after next."""
    rest = [k for k in order if k != late]
    b.open(order)
    b.race(rest[0], late, rest[1])
    b.finish(*rest, late)
    b.again(*rest)
    b.look(f"{tag}_1_waiting", 3000)
    b.look(f"{tag}_2_nearly", 24000)
    b.look(f"{tag}_3_zero", 5000)
    b.look(f"{tag}_4_racing", 8000)
    b.again(late)
    b.look(f"{tag}_5_taps_early")
    b.finish(*rest)
    b.look(f"{tag}_6_finished")
    b.again(late)
    b.look(f"{tag}_7_asks", 2500)
    b.again(*rest)
    b.look(f"{tag}_8_together", 6000)


def dawdle_first(b):
    dawdle(b, "PJO", "P", "first")


def dawdle_last(b):
    dawdle(b, "JOP", "P", "last")


def not_held(b):
    """Pim taps Again, but his board lies on the table past zero; then he picks it up."""
    b.open("PJO")
    b.race("J", "P", "O")
    b.finish("J", "O", "P")
    b.again("J", "O")
    b.t(8000)
    b.tilt("P", *FLAT)
    b.again("P")
    b.look("flat_1_tapped", 2000)
    b.look("flat_2_nearly", 16500)
    b.look("flat_3_zero", 4500)
    b.look("flat_4_racing", 6000)
    b.tilt("P", *WHEEL)
    b.look("flat_5_picks_it_up", 3000)
    b.finish("J", "O")
    b.look("flat_6_finished")
    b.again("J")
    b.look("flat_7_juno_asks", 1500)
    b.again("P")
    b.look("flat_8_pim_too", 2500)
    b.again("O")
    b.look("flat_9_together", 6000)


def walk_off(b, order, tag):
    """Pim dawdles past zero, leaves by the orange sign while the others race, and comes back before they finish."""
    b.open(order)
    b.race("J", "P", "O")
    b.finish("J", "O", "P")
    b.again("J", "O")
    b.t(36000)
    b.tap("P", *SIGN)
    b.look(f"{tag}_1_left", 1000)
    b.look(f"{tag}_2_later", 5000)
    if not b.cards("P"):
        b.tap("P", 240, 315)
    b.look(f"{tag}_3_back_early", 3000)
    b.finish("J", "O")
    b.look(f"{tag}_4_finished", 1500)
    b.again("J", "O")
    b.look(f"{tag}_5_race_again", 3000)
    b.look(f"{tag}_6_racing", 6000)
    b.finish("J", "O")
    b.tap("J", *TRACKS)
    b.look(f"{tag}_7_juno_tracks", 3000)
    b.tap("O", *TRACKS)
    b.look(f"{tag}_8_all_cards", 3000)
    b.race("P", "J", "O")
    b.look(f"{tag}_9_together")


def walks_off_first(b):
    walk_off(b, "PJO", "off")


def walks_off_last(b):
    walk_off(b, "JOP", "offlast")


def puts_it_down(b):
    """Pim lays his board down mid-race; the others finish and tap Again; he finishes much later."""
    b.open("PJO")
    b.race("J", "P", "O")
    b.tilt("P", *FLAT)
    b.look("down_1_down", 3000)
    b.finish("J", "O")
    b.look("down_2_friends_done")
    b.again("J", "O")
    b.look("down_3_waiting", 3000)
    b.look("down_4_nearly", 24000)
    b.look("down_5_zero", 6000)
    b.look("down_6_racing", 8000)
    b.tilt("P", *WHEEL)
    b.look("down_7_picked_up", 1500)
    b.tap("P", *RESUME)
    b.look("down_8_resumed", 4500)
    b.finish("P")
    b.look("down_9_finished")
    b.again("P")
    b.look("down_a_taps", 500)
    b.finish("J", "O")
    b.look("down_b_all_done")
    b.again("P", "J", "O")
    b.look("down_c_together", 6000)


def stays_down(b):
    """Pim's board stays flat through the friends' whole rematch, and they tap Again once more."""
    b.open("PJO")
    b.race("J", "P", "O")
    b.tilt("P", *FLAT)
    b.t(3000)
    b.finish("J", "O")
    b.again("J", "O")
    b.t(42000)
    b.finish("J", "O")
    b.look("stay_1_done")
    b.again("J", "O")
    b.look("stay_2_waiting", 3000)
    b.tilt("P", *WHEEL)
    b.t(1000)
    b.tap("P", *RESUME)
    b.t(4500)
    b.finish("P")
    b.look("stay_3_in_time")
    b.again("P")
    b.look("stay_4_together", 6000)
    b.finish("J", "P", "O")
    b.look("stay_5_results")


def misses_two(b):
    """Pim misses two starts in a row, then the friends go to Tracks."""
    b.open("PJO")
    b.race("J", "P", "O")
    b.finish("J", "O", "P")
    for _ in range(2):
        b.again("J", "O")
        b.t(42000)
        b.finish("J", "O")
    b.look("two_1_done")
    b.tap("J", *TRACKS)
    b.look("two_2_juno_tracks", 1500)
    b.tap("O", *TRACKS)
    b.look("two_3_both_tracks", 2500)
    b.tap("P", *TRACKS)
    b.look("two_4_cards", 3000)


def three_boards(b):
    """Everybody on time: a race, a rematch, another."""
    b.open("PJO")
    b.race("O", "P", "J")
    b.look("three_1_race")
    b.finish("P", "O", "J")
    b.look("three_2_results")
    b.again("O", "P", "J")
    b.look("three_3_rematch", 6000)
    b.finish("J", "P", "O")
    b.look("three_4_results")
    b.again("P", "J", "O")
    b.look("three_5_third", 6000)


def two_boards(b):
    """A race, Again, then Tracks on one board and on the other."""
    b.open("PO")
    b.race("P", "O")
    b.finish("O", "P")
    b.again("O")
    b.look("pair_1_oki_again", 2500)
    b.again("P")
    b.look("pair_2_rematch", 6000)
    b.finish("P", "O")
    b.tap("O", *TRACKS)
    b.look("pair_3_oki_tracks", 1500)
    b.tap("P", *TRACKS)
    b.look("pair_4_cards", 3000)


PLAYED = [dawdle_first, dawdle_last, not_held, walks_off_first, walks_off_last, puts_it_down]
PLAYED += [stays_down, misses_two, three_boards, two_boards]
SCENARIOS = {f.__name__: f for f in PLAYED}


def main():
    os.makedirs(WORK, exist_ok=True)
    loopback_up()
    b = Room()
    try:
        for name in sys.argv[1:] or SCENARIOS:
            print(name, flush=True)
            SCENARIOS[name](b)
    finally:
        b.stop()


if __name__ == "__main__":
    main()
