"""P015 and P017 kid wheel fronts with the recessed P016 bayonet rear.

blender -b -P hardware/steering-wheel/source/recessed_kid_blender.py
blender -b -P hardware/steering-wheel/source/recessed_kid_blender.py -- v13
The front prints on the wheel split plane. The rear prints cup-open-up, standing
on its exterior base. Its print coordinates are assembly coordinates plus 14.6 mm Z.
"""

import shutil
import sys
from math import atan2, cos, degrees, hypot, radians, sin
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix
from mathutils.bvhtree import BVHTree

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from right_pad_blender import BACK_FLIP, letters, stl, write  # noqa: E402
from split_meshy_blender import boolean, box, cylinder, radial_solid  # noqa: E402
from two_color_kid_blender import finish_partition  # noqa: E402

V11 = HERE.parent / "archive/kids/v11"
KIT = HERE.parent / "archive/kids/v12"
R2 = HERE.parents[1] / "puck/archive/r2/retrofit/wheel-hub-r2.stl"
CX, CY = 0.12, 0.75
DROP = 16.0
DATUM = 5.05 - DROP  # same datum, lugs and angular phase as the P008 fit trial
BASE = -14.60
N = 360


def smooth(low, high, x):
    t = min(1, max(0, (x - low) / (high - low)))
    return t * t * (3 - 2 * t)


def section(name, fn):
    return radial_solid(name, CX, CY, [fn(i * 360 / N) for i in range(N)])


def distance(angle, centre):
    return abs((angle - centre + 180) % 360 - 180)


def width(angle):
    # The stock spokes cross radius 46 only at 16..35, 145..165 and 225..315
    # degrees. Reinforcing the intervening sectors would narrow the windows.
    upper = min(distance(angle, 26), distance(angle, 154))
    spoke = max(1 - smooth(5, 10.0, upper), 1 - smooth(39, 46, distance(angle, 270)))
    lug = min(distance(angle, a) for a in (90, 210, 330))
    root = 1 - smooth(13, 26, lug)
    return 44.17 + max(1.21 * root, 1.86 * spoke), spoke


def front_cut(angle):
    # Subtract the entire old front socket. Two elliptical noses and a rounded
    # lower bridge retain solid, integral ends of the original three spokes.
    upper = min(distance(angle, 26), distance(angle, 154))
    tip = max(0, 1 - (upper / 10.2) ** 2) ** 0.5
    bridge = 1 - smooth(38, 48, distance(angle, 270))
    # (height, radial reach of top spoke tips, radial reach of lower bridge).
    # The smooth-in-profile noses also clear the switch knob through its turn.
    sections = [
        (-2, 5.70, 4.75),
        (0, 5.70, 4.75),
        (0.18, 5.85, 4.90),
        (0.46, 5.96, 5.00),
        (1.00, 6.00, 5.02),
        (1.65, 6.00, 5.02),
        (2.40, 5.95, 4.98),
        (3.12, 5.65, 4.88),
        (3.72, 5.22, 4.75),
        (4.20, 4.91, 4.59),
        (5.30, 4.42, 4.17),
        (6.45, 3.85, 3.66),
        (7.43, 3.13, 3.00),
        (8.23, 2.33, 2.30),
        (8.83, 1.53, 1.52),
        (9.23, 0.68, 0.71),
        (9.42, 0.1, 0.1),
        (9.6, 0, 0),
        (22, 0, 0),
    ]
    return [(50.8 - max(top * tip, bottom * bridge), z) for z, top, bottom in sections]


def shell_section(angle):
    outer, spoke = width(angle)
    # Keep a printable wall behind the upper funnel at the finger windows.
    relief = smooth(44.17, 45.38, outer)
    # Smooth rising cup exterior, attached along the full depth of the factory
    # spokes; no wide projecting flange beside the handles. The first flat disc
    # supports this print with the working R2 surfaces facing upwards.
    return [
        (37.4, BASE),
        (38.8, BASE + 0.14),
        (40.20, BASE + 0.64),
        (41.1, BASE + 1.28),
        (outer - 0.55, -10.40),
        (outer, -8.55),
        (outer + 0.34 * spoke, -6.60),
        (outer + 0.68 * spoke, -3.40),
        (outer, -0.55),
        (outer - 0.044, -0.34),
        (outer - 0.161, -0.16),
        (outer - 0.34, -0.044),
        (outer - 0.55, 0),
        (43.36, 0),
        (43.15, -0.044),
        (42.97, -0.16),
        (42.85, -0.34),
        (42.81, -0.55),
        (42.85, -0.80),
        (42.91 + 0.89 * relief, -2.15),
        (42.92 + 1.13 * relief, -2.32),
        (42.92 + 0.10 * relief, -4.10),
        (42.94, DATUM + 0.81),
        (40.81, DATUM - 1.22),
        (20.10, DATUM - 1.22),
        (19.48, DATUM - 1.14),
        (19.22, DATUM - 1.05),
    ]


def upper_spoke(angle):
    offset = min(distance(angle, 26), distance(angle, 154))
    return 1 - smooth(14, 21, offset)


# The donor section at R50.8 is beyond the raised shoulder left by the old hub.
STALK = 50.8
ROOT = 43.0


def cylindrical_spoke_cut(angle):
    weight = upper_spoke(angle)
    return [(r + weight * (STALK - r), z) for r, z in front_cut(angle)]


def seam_edges(tree, r, angle):
    """Angular edges of this spoke on the stock glue plane, at one radius."""

    def edge(outside):
        inside = angle
        for _ in range(16):
            a = (inside + outside) / 2
            x = CX + r * cos(radians(a))
            y = CY + r * sin(radians(a))
            hit = tree.ray_cast((x, y, -0.01), (0, 0, 1))[0]
            if hit is not None and abs(hit.z) < 0.001:
                inside = a
            else:
                outside = a
        return (inside + outside) / 2

    return edge(angle - 19), edge(angle + 19)


def section_loop(edges):
    """Follow the single perimeter where the stock spoke was sectioned."""
    first = min(edges, key=lambda e: e.index)
    ordered = list(first.verts)
    unused = set(edges) - {first}
    while unused:
        options = [e for e in ordered[-1].link_edges if e in unused]
        if len(options) != 1:
            raise ValueError("Open or branched stock spoke section")
        edge = options[0]
        unused.remove(edge)
        ordered.append(edge.other_vert(ordered[-1]))
    if ordered[-1] != ordered[0]:
        raise ValueError("Stock spoke section does not close")
    return ordered[:-1]


def extend_section(bm, loop, stock, centre):
    # Each new ring carries the donor's cross-section. Its sides follow the
    # archived glue footprint, while the crown eases down under the switch.
    left, right = seam_edges(stock, STALK, centre)
    outline = [(degrees(atan2(v.co.y - CY, v.co.x - CX)), v.co.z) for v in loop]
    previous = loop
    for i in range(1, 35):
        r = STALK - i * 0.25
        new_left, new_right = seam_edges(stock, max(ROOT + 0.01, r), centre)
        crown = 0.56 + 0.44 * smooth(45.0, STALK, r)
        ring = []
        for a, z in outline:
            theta = radians(new_left + (a - left) * (new_right - new_left) / (right - left))
            ring.append(bm.verts.new((CX + r * cos(theta), CY + r * sin(theta), crown * z)))
        for j in range(len(loop)):
            bm.faces.new((previous[j - 1], previous[j], ring[j], ring[j - 1]))
        previous = ring
    # This temporary end is inside the final cylindrical cut.
    bm.faces.new(previous)


def fair_spokes(body, stock):
    # Remove the two temporary cut faces and loft their native perimeter
    # into the hub. All of the stalk outside the section remains untouched.
    bm = bmesh.new()
    bm.from_mesh(body.data)
    wall = []
    for face in bm.faces:
        if all(abs(hypot(v.co.x - CX, v.co.y - CY) - STALK) < 0.005 for v in face.verts):
            centre = face.calc_center_median()
            if upper_spoke(degrees(atan2(centre.y - CY, centre.x - CX))) > 0.99:
                wall.append(face)
    bmesh.ops.delete(bm, geom=wall, context="FACES")
    bm.edges.index_update()
    ends = [e for e in bm.edges if len(e.link_faces) == 1]
    for centre, right in [(26, True), (154, False)]:
        rim = [e for e in ends if (e.verts[0].co.x > CX) == right]
        extend_section(bm, section_loop(rim), stock, centre)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    bm.to_mesh(body.data)
    bm.free()
    body.data.update()
    # The face meets P016 at R43, rolls over the crown, and clears the slider.
    lip = [
        (ROOT, -2),
        (ROOT, 1.25),
        (43.03, 1.65),
        (43.16, 1.99),
        (43.43, 2.26),
        (43.84, 2.47),
        (44.40, 2.65),
        (45.05, 2.83),
        (45.60, 3.00),
        (45.98, 3.20),
        (46.15, 3.45),
        (46.15, 12),
    ]
    # Only the upper spokes extend inside this radius; P015's lower bridge is retained.
    boolean(body, section("Cylindrical spoke root", lambda a: [(r if upper_spoke(a) else 42, z) for r, z in lip]), "DIFFERENCE")


def front(code="P015"):
    body = stl(V11 / "components/P012-front-body.stl")
    if code == "P017":
        stock = BVHTree.FromObject(body, bpy.context.evaluated_depsgraph_get())
        boolean(body, section("Clean stalk sections", cylindrical_spoke_cut), "DIFFERENCE")
        fair_spokes(body, stock)
    else:
        boolean(body, section("Rounded spoke ends", front_cut), "DIFFERENCE")
    # Engraving the narrow glyphs directly avoids a floating label-panel roof.
    text = letters(code, 3.85)
    text.data.transform(Matrix.Translation((0, -51.6, 0.12)) @ BACK_FLIP)
    boolean(body, text, "DIFFERENCE")
    return body


def rear():
    body = stl(V11 / "components/P013-back-body.stl")
    body.data.transform(BACK_FLIP)
    # The archived rear has a few micrometres of rounding on the intended flat
    # joint plane. Make that plane exact before fusing the new rim to it.
    for v in body.data.vertices:
        if abs(v.co.z) < 0.0001:
            v.co.z = 0
    body.data.update()
    # Remove all material of the old rear central cap, including its ID.
    boolean(body, cylinder(43.0, -22, 2, CX, CY, vertices=N), "DIFFERENCE")
    socket = stl(R2)
    socket.data.transform(Matrix.Translation((CX, CY, DATUM)))
    # Remove the conversion kit's glue flange/pilot; copy its actual lock bore,
    # all three catches, ramps, indices, and the three raised bearing pads.
    boolean(socket, box(120, 120, -35, DATUM - 1.27, CX, CY), "DIFFERENCE")
    boolean(socket, section("Side wall backing", lambda a: [(width(a)[0], -23), (width(a)[0], 1)]), "INTERSECT")
    cup = section("Rear structural cup", shell_section)
    boolean(cup, socket, "UNION")
    boolean(body, cup, "UNION")
    mark = letters("P016", 5.5)
    mark.location = (CX, CY, DATUM - 1.05 - 0.15)
    boolean(body, mark, "DIFFERENCE")
    return body


def build():
    for ob in list(bpy.context.scene.objects):
        bpy.data.objects.remove(ob, do_unlink=True)
    out = KIT / "components"
    for code, name, old, make in [("P015", "front", "P012", front), ("P016", "back", "P013", rear)]:
        body = make()
        # A rotated back STL is now in assembled coordinates. Move the outside
        # of the floor to the bed, with lugs and floor pads above it.
        if name == "back":
            body.data.transform(Matrix.Translation((0, 0, -BASE)))
        finish_partition(body)
        write(body, out / f"{code}-{name}-body.stl")
        for side in ("left", "right"):
            old_file = V11 / "components" / f"{old}-{name}-{side}-grip.stl"
            target = out / f"{code}-{name}-{side}-grip.stl"
            if name == "front":
                shutil.copyfile(old_file, target)
            else:
                panel = stl(old_file)
                panel.data.transform(Matrix.Translation((0, 0, -BASE)) @ BACK_FLIP)
                write(panel, target)
    shutil.copyfile(V11 / "pins-4.stl", KIT / "pins-4.stl")


def build_v13():
    kit = HERE.parent / "archive/kids/v13"
    out = kit / "components"
    body = front("P017")
    finish_partition(body)
    write(body, out / "P017-front-body.stl")
    for path in sorted((KIT / "components").glob("*.stl")):
        if path.name != "P015-front-body.stl":
            shutil.copyfile(path, out / path.name.replace("P015", "P017"))
    shutil.copyfile(KIT / "pins-4.stl", kit / "pins-4.stl")


if __name__ == "__main__":
    if "v13" in sys.argv:
        build_v13()
    else:
        build()
