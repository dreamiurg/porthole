#!/usr/bin/env python3
"""Rally together on two to four boards: what each kid is told. Fresh boards for every scenario:

SNAP=/path/to/snap WORK=/tmp/work unshare -n ./messages_repro.py [scenario ...]   (all of them without arguments)

`dbg lastlap` only ends races sooner; natural_race does not use it. Pictures land in WORK/shots, the boards side by
side in the order switched on: P Pim, J Juno, O Oki, B Bo.
"""

import math
import os
import sys

LATE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "late-host", "playtest", "inputs")
sys.path.insert(0, LATE)

import late_host_repro as late  # noqa: E402
from fixes_boards import KIDS, WORK, loopback_up  # noqa: E402

KIDS["B"] = [("Zed", 8), ("Kai", 8), ("Mia", 8), ("Bo", 8)]
RALLY, SIGN, TRACKS = (240, 315), late.SIGN, late.TRACKS
SNOW, NIGHT, CAR = (155, 320), (325, 320), (290, 410)
PAUSE_TRACKS, YES, SOLO_TRACKS = (240, 270), (158, 265), (240, 425)
FLAT, WHEEL = late.FLAT, late.WHEEL


class Kids(late.Room):
    """Boards that never played Rally, and the ways kids get in and out of it."""

    def enter(self, *ks):
        """From the first launcher page, by the arrow and the red car."""
        for k in ks:
            self.tap(k, 288, 405)
        self.t(700)
        self.back_in(*ks)

    def back_in(self, *ks):
        for k in ks:
            self.tap(k, *RALLY)
        self.t(2500)

    def fresh(self, order):
        self.start(order)
        self.enter(*order)

    def join(self, *ks):
        for k in ks:
            self.tap(k, *late.RACE)
            self.t(300)

    def turn_to_start(self, k):
        for _ in range(2):
            for x in (500, -500, 0):
                self.tilt(k, x, int(math.sqrt(1e6 - x * x)))
                self.t(700)

    def solo(self, k, card):
        self.tap(k, *card)
        self.t(1500)
        self.turn_to_start(k)
        self.t(4000)
        self.finish(k)
        self.tap(k, *SOLO_TRACKS)
        self.t(1500)

    def leave_race(self, k):
        """The sign wants a hold in a race; then Tracks, Yes."""
        self.press(k, *SIGN, 1000)
        self.t(700)
        self.tap(k, *PAUSE_TRACKS)
        self.t(700)
        self.tap(k, *YES)

    def finish(self, *ks):
        """Again may lead to a wait of 30 s on the wheel page, so first let the race begin."""
        if not self.drive(ks, 45000, lambda: not any(self.dark(k) for k in ks)):
            sys.exit(f"{ks} never raced")
        super().finish(*ks)

    def watch(self, name, times, ms=1000):
        for i in range(times):
            self.look(f"{name}{i}", ms)


def first_together(b):
    """Two new kids open Rally at the same time."""
    b.fresh("PO")
    b.look("first_1_cards")
    b.join("P", "O")
    b.look("first_2_in", 500)
    b.t(6500)
    b.watch("first_3_race_", 12, 1500)


def first_late(b):
    """Oki opens Rally while new Pim sits on its first page."""
    b.start("PO")
    b.enter("P")
    b.look("firstlate_1_alone", 5000)
    b.enter("O")
    b.look("firstlate_2_both")


def first_beside_cards(b):
    """Pim has raced and sits on the cards; Oki is new."""
    b.start("PO")
    b.solo_race("P")
    b.look("beside_1_before")
    b.enter("O")
    b.look("beside_2_both")


def first_alone(b):
    """One new kid, nobody near."""
    b.start("P")
    b.enter("P")
    b.look("alone_1_page", 3000)
    b.turn_to_start("P")
    b.look("alone_2_race", 5000)
    b.finish("P")
    b.look("alone_3_done")


def first_while_racing(b):
    """Oki is new and opens Rally while Pim races alone; then Pim goes to the cards."""
    b.start("PO")
    b.enter("P")
    b.turn_to_start("P")
    b.enter("O")
    b.look("during_1_racing", 3000)
    b.finish("P")
    b.tap("P", *SOLO_TRACKS)
    b.look("during_2_cards", 3000)


def walks_off(b):
    """Oki leaves by the sign: after Pim is in, in the countdown, on the wheel page."""
    b.fresh("PO")
    b.join("P")
    b.tap("O", *SIGN)
    b.watch("walk_1_before_", 6)
    b.back_in("O")
    b.join("P", "O")
    b.t(1000)
    b.tap("O", *SIGN)
    b.watch("walk_2_countdown_", 6)
    b.back_in("O")
    b.tilt("O", *FLAT)
    b.join("P", "O")
    b.look("walk_3_wheel", 8000)
    b.tap("O", *SIGN)
    b.look("walk_4_left", 1000)


def looks_at_car(b):
    """Pim is in; Oki goes to look at the car and comes back."""
    b.fresh("PO")
    b.join("P")
    b.tap("O", *CAR)
    b.watch("car_1_away_", 6)
    b.tap("O", *SIGN)
    b.look("car_2_back", 2500)


def keeps_it_flat(b):
    """Two boards, Oki's on the table before the race, then picked up."""
    b.fresh("PO")
    b.tilt("O", *FLAT)
    b.join("P", "O")
    b.look("flat_1_told", 9000)
    b.look("flat_2_still", 40000)
    b.tilt("O", *WHEEL)
    b.look("flat_3_go", 3000)


def tracks(b):
    """Pim last played Snow Track, Oki Night Run; who taps Race! first changes, also after leaving Rally."""
    b.fresh("PO")
    b.solo("P", SNOW)
    b.solo("O", NIGHT)
    b.t(2000)
    for n, (one, two) in enumerate(["PO", "PO", "OP", "PO"], 1):
        b.join(one, two)
        b.look(f"track_{n}_cards", 500)
        b.tilt(two, *FLAT)
        b.look(f"track_{n}_page", 8000)
        b.tilt(two, *WHEEL)
        b.look(f"track_{n}_race", 8000)
        b.finish("P", "O")
        for k in "PO":
            b.tap(k, *SIGN)
        b.t(5000)
        b.back_in("P", "O")


def taps_a_track(b):
    """Pim is in and taps the track he wants."""
    b.fresh("PO")
    b.join("P")
    b.tap("P", *NIGHT)
    b.watch("tap_1_night_", 6)
    b.tap("P", *SIGN)
    b.t(2500)
    b.join("P", "O")
    b.look("tap_2_back", 6500)


def leaves_mid_race(b):
    """Pim leaves for the cards, the others finish, race again, and all three meet."""
    b.fresh("PJO")
    b.join("J", "P", "O")
    b.t(13000)
    b.tap("P", *SIGN)
    b.look("mid_1_short_tap", 500)
    b.press("P", *SIGN, 1000)
    b.look("mid_2_paused", 700)
    b.tap("P", *PAUSE_TRACKS)
    b.look("mid_3_sure", 700)
    b.tap("P", *YES)
    b.look("mid_4_cards", 1000)
    b.finish("J")
    b.look("mid_5_one_done", 1000)
    b.finish("O")
    b.look("mid_6_all_done", 1500)
    b.again("J")
    b.look("mid_7_again", 2500)
    b.again("O")
    b.t(6000)
    b.finish("J", "O")
    b.tap("J", *TRACKS)
    b.look("mid_8_juno_tracks", 2500)
    b.tap("O", *TRACKS)
    b.t(2500)
    b.join("O", "P", "J")
    b.look("mid_9_regrouped", 500)


def down_mid_race(b):
    """Pim lays the board down; Oki finishes and wants again."""
    b.fresh("PO")
    b.join("P", "O")
    b.t(13000)
    b.tilt("P", *FLAT)
    b.look("down_1_race", 2500)
    b.t(9000)
    b.finish("O")
    b.look("down_2_results")
    b.again("O")
    b.look("down_3_again", 30000)
    b.tilt("P", *WHEEL)
    b.t(1000)
    b.tap("P", *late.RESUME)
    b.t(4500)
    b.finish("P")
    b.look("down_4_finished")


def again_or_tracks(b):
    """One taps Again, the other Tracks, in both orders."""
    b.fresh("PO")
    b.join("P", "O")
    b.t(13000)
    b.finish("P", "O")
    b.again("P")
    b.look("split_1_again", 2000)
    b.tap("O", *TRACKS)
    b.look("split_2_tracks", 1000)
    b.t(3000)
    b.join("P", "O")
    b.t(13000)
    b.finish("P", "O")
    b.tap("O", *TRACKS)
    b.look("split_3_tracks_first", 2000)


def miss_the_start(b, order, tag):
    """Everyone taps Race!, but Juno's board lies flat until the others have gone. Returns the others."""
    rest = [k for k in order if k != "J"]
    b.fresh(order)
    b.tilt("J", *FLAT)
    b.join(*reversed(rest), "J")
    b.look(f"{tag}_1_waiting", 9000)
    b.t(24000)
    b.watch(f"{tag}_2_zero_", 8)
    return rest


def late_first_start(b, order="PJO", tag="late"):
    """She leaves it on the table and never taps; the others race three times, then one goes to Tracks."""
    rest = miss_the_start(b, order, tag)
    for n in (3, 4):
        b.finish(*rest)
        b.look(f"{tag}_{n}_results", 1000)
        b.again(rest[0])
        b.look(f"{tag}_{n}_again", 2000)
        b.again(*rest[1:])
        b.look(f"{tag}_{n}_off", 8000)
        b.t(18000)
        b.watch(f"{tag}_{n}_zero_", 7)
    b.finish(*rest)
    b.tap(rest[0], *TRACKS)
    b.look(f"{tag}_5_one_tracks", 2500)


def late_four(b):
    late_first_start(b, "PJOB", "late4")


def late_juno_first_board(b):
    late_first_start(b, "JPO", "latej")


def late_taps_along(b, order="PJO", tag="along"):
    """She picks it up, taps the gray Again too early, then taps it with the others, twice."""
    rest = miss_the_start(b, order, tag)
    b.tilt("J", *WHEEL)
    b.multi("J", late.AGAIN, 3)
    b.look(f"{tag}_3_too_early", 700)
    b.finish(rest[0])
    b.look(f"{tag}_4_one_done", 1000)
    b.again("J")
    b.look(f"{tag}_5_eager", 1000)
    b.finish(*rest[1:])
    b.look(f"{tag}_6_all_done", 1000)
    b.again("J")
    b.look(f"{tag}_7_juno_first", 2000)
    b.again(*rest)
    b.look(f"{tag}_7_go", 2500)
    b.look(f"{tag}_8_race", 7000)
    b.finish(*order)
    b.look(f"{tag}_9_results", 1000)
    b.again(*order)
    b.look(f"{tag}_a_rematch", 9000)


def late_taps_along_four(b):
    late_taps_along(b, "PJOB", "along4")


def late_taps_along_first_board(b):
    late_taps_along(b, "JPO", "alongj")


def late_they_leave(b, order="PJO", tag="gone"):
    """She waits; the others go to Tracks one by one, her board follows, and all of them race."""
    rest = miss_the_start(b, order, tag)
    b.tilt("J", *WHEEL)
    b.finish(*rest)
    for k in rest:
        b.tap(k, *TRACKS)
        b.watch(f"{tag}_3_{k}_tracks_", 5)
    b.join(*order)
    b.look(f"{tag}_4_race", 9000)


def late_they_leave_four(b):
    late_they_leave(b, "PJOB", "gone4")


def late_taps_as_they_leave(b):
    """Pim has gone to Tracks; Oki follows, and that many ms later Juno taps where Again was."""
    for ms in (0, 100, 200, 300, 450, 600, 900, 1500):
        rest = miss_the_start(b, "PJO", "moment")
        b.tilt("J", *WHEEL)
        b.finish(*rest)
        b.tap("P", *TRACKS)
        b.t(2000)
        b.tap("O", *TRACKS)
        b.t(ms)
        b.tap("J", *late.AGAIN)
        b.look(f"moment_3_{ms:04}_tapped", 300)
        b.look(f"moment_4_{ms:04}_later", 4000)


def late_one_leaves(b, order="PJO", tag="pair"):
    """She waits; Pim goes to Tracks, the others tap Again, and she taps it at the last moment."""
    rest = miss_the_start(b, order, tag)
    b.tilt("J", *WHEEL)
    b.finish(*rest)
    b.tap("P", *TRACKS)
    b.t(1500)
    b.again(*rest[1:])
    b.look(f"{tag}_3_asked", 2000)
    b.t(24000)
    b.look(f"{tag}_4_last_moment")
    b.again("J")
    b.look(f"{tag}_5_race", 7000)


def late_one_leaves_four(b):
    late_one_leaves(b, "PJOB", "pair4")


def late_home_from_results(b):
    """She waits; the others finish and leave Rally from Results."""
    rest = miss_the_start(b, "PJO", "homeward")
    b.tilt("J", *WHEEL)
    b.finish(*rest)
    for k in rest:
        b.tap(k, *SIGN)
        b.watch(f"homeward_3_{k}_", 5)


def late_they_go_home(b):
    """She waits; the others leave Rally in the middle of the race."""
    rest = miss_the_start(b, "PJO", "home")
    b.tilt("J", *WHEEL)
    for k in rest:
        b.leave_race(k)
        b.t(1000)
        b.tap(k, *SIGN)
        b.watch(f"home_3_{k}_", 5)
    b.look("home_4_later", 20000)


def late_juno_leaves(b):
    """She does not want to wait: Tracks while they race; the others finish and tap Again."""
    rest = miss_the_start(b, "PJO", "quits")
    b.tilt("J", *WHEEL)
    b.tap("J", *TRACKS)
    b.watch("quits_3_tracks_", 4)
    b.finish(*rest)
    b.look("quits_4_results", 1000)
    b.again(*rest)
    b.look("quits_5_again", 2500)


def four_boards(b):
    """Everyone races; then Again, Again, Tracks and a slow Again."""
    b.fresh("PJOB")
    b.join("B", "P", "O", "J")
    b.look("four_1_in", 500)
    b.look("four_2_race", 13000)
    b.finish("B", "P", "O", "J")
    b.look("four_3_results")
    b.again("B")
    b.tap("J", *TRACKS)
    b.t(500)
    b.again("O")
    b.look("four_4_mixed", 1500)
    b.again("P")
    b.look("four_5_rematch", 7000)
    b.finish("B", "P", "O")
    b.look("four_6_results", 1000)
    for k in "BPO":
        b.tap(k, *TRACKS)
        b.t(300)
    b.look("four_7_cards", 3000)


def natural_race(b):
    """All three laps, no `dbg`; quick taps and a slow off-centre one on Race!, then Pim goes home."""
    b.fresh("PO")
    b.multi("P", (300, 140), 3, 60)
    b.press("O", 185, 102, 900)
    b.look("whole_1_in", 500)
    b.t(6000)
    for n in range(2, 9):
        b.drive("PO", 13000, lambda: all(b.dark(k) for k in "PO"))
        b.look(f"whole_{n}")
    b.drive("PO", 60000, lambda: all(b.dark(k) for k in "PO"))
    b.look("whole_9_results", 2000)
    b.tap("P", *SIGN)
    b.look("whole_a_home", 2000)


PLAYED = [first_together, first_late, first_beside_cards, first_alone, first_while_racing, walks_off, looks_at_car]
PLAYED += [keeps_it_flat, tracks, taps_a_track, leaves_mid_race, down_mid_race, again_or_tracks, late_first_start]
PLAYED += [late_four, late_juno_first_board, late_taps_along, late_taps_along_four, late_taps_along_first_board]
PLAYED += [late_they_leave, late_they_leave_four, late_taps_as_they_leave, late_one_leaves, late_one_leaves_four]
PLAYED += [late_home_from_results, late_they_go_home, late_juno_leaves]
PLAYED += [four_boards, natural_race]
SCENARIOS = {f.__name__: f for f in PLAYED}


def main():
    os.makedirs(WORK, exist_ok=True)
    loopback_up()
    b = Kids()
    try:
        for name in sys.argv[1:] or SCENARIOS:
            print(name, flush=True)
            SCENARIOS[name](b)
    finally:
        b.stop()


if __name__ == "__main__":
    main()
