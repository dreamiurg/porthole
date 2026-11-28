"""P025 middle-plate trial with a partial upper battery fence, paired with the P024 lid.

Run with text-to-cad 0.11.18: cad run hardware/case/puck_plate_p025.py
"""

from pathlib import Path
from tempfile import TemporaryDirectory

import build123d as bd
from cad import model
from export_twist import remove_collapsed_facets
from puck_plate_p023 import insert_plate
from puck_v1 import CELL, CELL_Y0, PLATE_BOT

OUTPUT = Path(__file__).resolve().parent / "stl/twist-lock/r9-battery-fence/P025-plate.stl"
WALL = 1.2  # Same wall width and pocket outline as the lower fence.
HEIGHT = 2.0
EDGE_RADIUS = 0.25


def rail(x, y, length, angle=0):
    footprint = bd.SlotOverall(width=length, height=WALL, rotation=angle)
    solid = bd.extrude(footprint, amount=HEIGHT + 0.1)
    # Soften the free edges that a pouch can touch while keeping the walls vertical.
    solid = bd.fillet(solid.edges().group_by(bd.Axis.Z)[0], EDGE_RADIUS)
    return bd.Pos(x, y, PLATE_BOT - HEIGHT) * solid


def battery_fence_plate():
    plate = insert_plate(part_id="P025")
    side = (CELL[0] + WALL) / 2
    end = (CELL[1] + WALL) / 2
    # Leave the center of both long sides open for the lead and finger access.
    for x in (-side, side):
        for y in (-16.5, 20.0):
            plate += rail(x, y, 10.0, 90)
    # The upper end stop sits to the left of the center M3 boss. The lower
    # stop fits between the board's two countersunk mounting holes.
    plate += rail(-9.5, CELL_Y0 + end, 9.0)
    plate += rail(0, CELL_Y0 - end, 19.0)
    assert plate.is_valid and len(plate.solids()) == 1
    plate.label = "P025 partial battery fence plate"
    return plate


@model
def p025():
    return battery_fence_plate()


if __name__ == "__main__":
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=OUTPUT.parent) as staging:
        stl = Path(staging) / OUTPUT.name
        bd.export_stl(battery_fence_plate(), stl, tolerance=0.015)
        remove_collapsed_facets(stl)
        stl.replace(OUTPUT)
