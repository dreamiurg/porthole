"""Puck-side entry trials for the R2 wheel and integrated v9 wheels (millimetres).

Run "cad run hardware/puck/source/puck_twist_trials.py" to regenerate the ring STLs.
P001/P002/P003 have recessed IDs and one/two/three tactile bumps inside the ring. Align an entry notch
50 degrees (40 for P004) counterclockwise from the desired final orientation, lower the
ring onto the bearings, then turn clockwise to the end. Print flat side down.
"""

import math
from itertools import pairwise
from pathlib import Path
from tempfile import TemporaryDirectory

import build123d as bd
from cad import model
from export_twist import remove_collapsed_facets
from puck_twist import LUGS, ROOT_R, detent, swept
from puck_v1 import BOT_Z, R_IN, cyl, lid_body, polar, sector

TURN = 50.0
MOUTH_RADIUS = 41.0
STOP_ALLOWANCE = 5.6  # center to the leading corner of the rounded 8 mm R2 lug
OUTPUT = Path(__file__).resolve().parents[1] / "archive/lid-trials/P001-P003"
LABEL_FONT = Path(__file__).resolve().parents[3] / "apps/porthole/os/fonts/Andika-Bold.ttf"
EFFORT_TRIAL_FONT = Path(__file__).resolve().parents[3] / "apps/porthole/games/toy-town-life/art/fonts/OpenSans-Bold.ttf"
WIDE_ID, MEDIUM_ID, NARROW_ID = "P001", "P002", "P003"


def cam_cutter(turn, stations, start_y=-32):
    """Air above the lower retaining shelf, extruded through the outer wall.

    The bottom of the seated R2 lug is at 3.40 in lid coordinates. The small
    rise above that height loads the lid against the unchanged wheel bearings.
    A cubic with horizontal endpoint tangents joins each pair of heights.
    """

    def tangent_coordinate(degrees):
        return MOUTH_RADIUS * math.sin(math.radians(degrees - turn / 2))

    first_angle, first_z = stations[0]
    last_angle, last_z = stations[-1]
    with bd.BuildLine() as outline:
        bd.Polyline((start_y, first_z), (tangent_coordinate(first_angle), first_z))
        for (a0, z0), (a1, z1) in pairwise(stations):
            y0, y1 = tangent_coordinate(a0), tangent_coordinate(a1)
            third = (y1 - y0) / 3
            bd.Bezier((y0, z0), (y0 + third, z0), (y1 - third, z1), (y1, z1))
        bd.Polyline((tangent_coordinate(last_angle), last_z), (32, last_z), (32, 11), (start_y, 11), (start_y, first_z))
    face = bd.Plane.YZ * bd.Face(outline.wire())
    return bd.Rot(0, 0, turn / 2) * bd.Pos(28, 0, 0) * bd.extrude(face, amount=22, dir=(1, 0, 0))


def track_roof(start, turn):
    profile = [(34, -1), (44, -1), (44, 8.05), (42.15, 8.05), (40.7, 6.60), (34, 6.60)]
    return swept(profile, start, turn + STOP_ALLOWANCE)


def trial_lid(mouth_width):
    half_mouth = math.degrees(math.asin(mouth_width / (2 * MOUTH_RADIUS)))
    mouth = sector(34, 45, -half_mouth, half_mouth, -2, 10)
    stations = ((4, 2.85), (15, 3.425), (40, 3.465), (47, 3.425))
    track = track_roof(-half_mouth, TURN) & (cam_cutter(TURN, stations) + mouth)
    return lid_with_track(track, TURN)


def guided_lid(turn, shelf_relief=0.0):
    # Both entrance faces taper 1 mm per mm of insertion. At z=1.5 the
    # opening is 16.4 mm across; the narrowest guide section is 13.8 mm.
    mouth_profile = bd.Plane.YZ * bd.Polygon((-10.7, -1), (10.7, -1), (6.9, 2.8), (6.9, 9), (-6.9, 9), (-6.9, 2.8), align=None)
    mouth = bd.Pos(33, 0, 0) * bd.extrude(mouth_profile, amount=12, dir=(1, 0, 0))
    stations = ((8, 2.55), (14, 3.425 - shelf_relief), (turn - 10, 3.465 - shelf_relief), (turn - 3, 3.425 - shelf_relief))
    # Start the cam inside the entrance so it cannot cut away the back guide.
    start_y = -MOUTH_RADIUS * math.sin(math.radians(turn / 2))
    track = track_roof(-17, turn) & (cam_cutter(turn, stations, start_y) + mouth)
    return lid_with_track(track, turn)


def lid_with_track(track, turn):
    stock = bd.Pos(0, 0, -BOT_Z) * lid_body(magnet=False, vent_pitch=2.4)
    lid = stock
    track = track - cyl(ROOT_R, -2, 12)
    for stop in LUGS:
        entry = stop - turn
        lid -= bd.Rot(0, 0, entry) * track
        lid -= sector(41.55, 44, entry - 1.1, entry + 1.1, 7.80, 9.1)
    # A 0.12 mm slice merges the last two axial shelf heights. The single
    # production R2 bump preserves the final click in XY, eight degrees before lock.
    lid += detent() & stock
    assert lid.is_valid and len(lid.solids()) == 1
    return lid


def marked_ring(lid, turn, bumps, part_id, entry_margin=11, *, font=LABEL_FONT):
    # Keep a continuous bearing ring and the full wall around all three tracks.
    # The centers of the tactile marks sit inside the inner hole, away from the bearings.
    keep = cyl(43, -1, 2.4)
    for stop in LUGS:
        keep += sector(R_IN, 43, stop - turn - entry_margin, stop + 10, 2.3, 10)
    ring = (lid & keep) - cyl(35.5, -2, 11)
    for i in range(bumps):
        ring += cyl(1.35, 0, 2.85, *polar(35.45, 90 + 6 * i))
    # Mark the flat top between tracks. Leave the seating face and all lug paths intact.
    glyph = bd.Text(part_id, font_size=5.6, font_path=str(font), align=(bd.Align.CENTER, bd.Align.CENTER))
    ring -= bd.Pos(38.35, 0.8, 1.80) * bd.Rot(0, 0, 90) * bd.extrude(glyph, amount=0.7)
    assert ring.is_valid and len(ring.solids()) == 1
    ring.label = part_id
    return ring


def trial_ring(mouth_width, bumps, part_id):
    ring = marked_ring(trial_lid(mouth_width), TURN, bumps, part_id)
    ring.label = f"{part_id}, {mouth_width:.1f} mm entry"
    return ring


@model
def trial_a():
    return trial_ring(10.8, 1, WIDE_ID)


@model
def trial_b():
    return trial_ring(10.0, 2, MEDIUM_ID)


@model
def trial_c():
    return trial_ring(9.2, 3, NARROW_ID)


def guided_ring(part_id, turn, shelf_relief=0.0):
    return marked_ring(guided_lid(turn, shelf_relief), turn, 4, part_id, entry_margin=18, font=EFFORT_TRIAL_FONT)


@model
def p004():
    return marked_ring(guided_lid(40), 40, 4, "P004", entry_margin=18)


@model
def p005():
    return guided_ring("P005", 32)


@model
def p006():
    return guided_ring("P006", 40, 0.12)


@model
def p007():
    return guided_ring("P007", 32, 0.12)


def export_trials(directory, trials):
    directory.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=directory) as staging:
        for part_id, trial in trials:
            path = Path(staging) / f"{part_id}.stl"
            trial().export(path, tolerance=0.015)
            remove_collapsed_facets(path)
        for path in Path(staging).glob("*.stl"):
            path.replace(directory / path.name)


if __name__ == "__main__":
    export_trials(OUTPUT, ((WIDE_ID, trial_a), (MEDIUM_ID, trial_b), (NARROW_ID, trial_c)))
    export_trials(OUTPUT.parent / "P004", (("P004", p004),))
    export_trials(OUTPUT.parent / "P005-P007", (("P005", p005), ("P006", p006), ("P007", p007)))
