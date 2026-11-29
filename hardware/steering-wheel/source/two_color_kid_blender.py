"""Build the P012 and P013 PLA color-separated wheel halves from the P008 kid wheel.

Blender -b -P hardware/steering-wheel/source/two_color_kid_blender.py
Each half's three components share print coordinates and a zero-clearance boundary.
"""

import math
import shutil
import sys
from pathlib import Path

import bmesh
import bpy
import numpy as np
from mathutils.bvhtree import BVHTree

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from right_pad_blender import BORDER, STOCK, centre_x, duplicate, letters, solid, stl, write  # noqa: E402
from split_meshy_blender import boolean, box  # noqa: E402

OUT = HERE.parent / "archive/kids/v11"
COLOR_DEPTH = 1.05


def soften(values, radius, axis=0):
    """A moving Gaussian average; preserve the dimensions at the ends."""
    pad = [(0, 0), (0, 0)]
    pad[axis] = (radius, radius)
    extended = np.pad(values, pad, mode="edge")
    offsets = np.arange(-radius, radius + 1)
    weights = np.exp(-0.5 * (offsets / (radius / 2)) ** 2)
    windows = np.lib.stride_tricks.sliding_window_view(extended, len(weights), axis=axis)
    return windows @ (weights / weights.sum())


def smooth_interface(tree, side, ysign, ys, angles):
    # Sample the ribbed exterior on this particular hemisphere, in the
    # published half's print pose. Back print Y runs opposite assembly Y.
    rays = [(side * math.cos(a), 0, math.sin(a)) for a in angles]
    rows = []
    for y in ys:
        origin = (side * centre_x(y), ysign * y, 0.001)
        row = []
        for ray in rays:
            hit = tree.ray_cast(origin, ray)[0]
            assert hit is not None, (side, y, ray)
            row.append(math.hypot(hit.x - origin[0], hit.z))
        rows.append(row)
    raw = np.array(rows)
    # The broad sweep follows the handle taper. A local lower envelope across
    # one rib pitch puts the interface behind the recessed groove bottoms.
    # Smoothing the envelope removes the individual rib and border impressions.
    trend = soften(raw, 11)
    residual = np.pad(raw - trend, ((8, 8), (0, 0)), mode="edge")
    lows = np.lib.stride_tricks.sliding_window_view(residual, 17, axis=0).min(axis=-1)
    return soften(soften(trend + lows, 6), 2, axis=1) - COLOR_DEPTH


def traced_border(tree, side, ysign):
    # Use the original insert outline as a guide, then locate the groove's valley
    # on this actual half. The mirrored stock ridges are not perfectly symmetric.
    curve = np.asarray(BORDER)
    length = np.r_[0, np.cumsum(np.linalg.norm(np.diff(curve, axis=0), axis=1))]
    u = np.linspace(0, length[-1], math.ceil(length[-1] / 0.8))
    curve = np.column_stack([np.interp(u, length, curve[:, k]) for k in (0, 1)])
    tangent = np.gradient(curve, axis=0)
    tangent /= np.linalg.norm(tangent, axis=1)[:, None]
    normal = np.column_stack([tangent[:, 1], -tangent[:, 0]])
    offsets = np.linspace(-0.70, 1.15, 20)
    shifts = []
    for xy, direction in zip(curve, normal, strict=True):
        heights = []
        for offset in offsets:
            x, y = xy + offset * direction
            hit = tree.ray_cast((x * side, y * ysign, 30), (0, 0, -1))[0]
            heights.append(hit.z if hit is not None and hit.z > 3 else np.nan)
        values = np.array(heights)
        depth = (values[:-4] + values[4:]) / 2 - values[2:-2]
        valid = np.isfinite(depth)
        shift = offsets[2:-2][np.nanargmax(depth)] if valid.any() and np.nanmax(depth) > 0.025 else 0.35
        shifts.append(shift)
    shifts = soften(np.asarray(shifts)[:, None], 3)
    xy = (curve + normal * shifts) * (side, ysign)
    return [*xy, (108 * side, 47 * ysign), (108 * side, -49 * ysign)]


def face_outward(ob):
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    bm.to_mesh(ob.data)
    bm.free()
    return ob


def mask(tree, side, ysign):
    ys = np.linspace(-47, 46, 137)
    angles = np.radians(np.linspace(0, 145, 74))
    rs = smooth_interface(tree, side, ysign, ys, angles)
    # Carry the first ring beneath z=0 to cut the native flat split without a foil.
    angles = np.r_[math.radians(-5), angles]
    rs = np.pad(rs, ((0, 0), (1, 0)), mode="edge")
    pts = []
    for outer in (False, True):
        for i, y in enumerate(ys):
            for j, theta in enumerate(angles):
                radius = 48 if outer else rs[i, j]
                pts.append((side * (centre_x(y) + radius * math.cos(theta)), ysign * y, radius * math.sin(theta)))
    ny, nt = len(ys), len(angles)

    def idx(side_index, i, j):
        return (side_index * ny + i) * nt + j

    faces = []
    for i in range(ny - 1):
        for j in range(nt - 1):
            for s in (0, 1):
                faces.append((idx(s, i, j), idx(s, i + 1, j), idx(s, i + 1, j + 1), idx(s, i, j + 1)))
        for j in (0, nt - 1):
            faces.append((idx(0, i, j), idx(1, i, j), idx(1, i + 1, j), idx(0, i + 1, j)))
    for i in (0, ny - 1):
        for j in range(nt - 1):
            faces.append((idx(0, i, j), idx(1, i, j), idx(1, i, j + 1), idx(0, i, j + 1)))
    shell = face_outward(solid("Smooth grip color interface", pts, faces))
    polygon = traced_border(tree, side, ysign)
    n = len(polygon)
    verts = [(x, y, z) for z in (-15, 18) for x, y in polygon]
    sides = [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)]
    bounds = face_outward(solid("Traced grip outline", verts, [tuple(range(n)), tuple(range(n, 2 * n)), *sides]))
    boolean(shell, bounds, "INTERSECT")
    return shell


def mark_body(body, code, front):
    # P008 is recessed into the existing flat nonbearing socket floor. Fill
    # its four glyphs to that exact height before writing the revision.
    height = 4.0 if front else 9.008
    if front:
        boolean(body, box(25, 10, 3.45, height), "UNION")
    mark = letters(code, 6.2)
    mark.location.z = height - 0.15  # 0.37 mm engraved
    boolean(body, mark, "DIFFERENCE")


def finish_partition(ob):
    # The two output surfaces coincide. Weld only below single-micron scale;
    # a wider proximity weld can stitch the two sides of the recessed border.
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bmesh.ops.dissolve_degenerate(bm, edges=bm.edges[:], dist=0.0001)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=0.0001)
    # The P008 source includes minute coplanar fragments in the original
    # socket floor and parting plane. They can be collapsed within those planes.
    flat = [e for e in bm.edges if all(abs(v.co.x) < 40 for v in e.verts) and any(all(abs(v.co.z - z) < 0.00001 for v in e.verts) for z in (0, 4))]
    bmesh.ops.dissolve_degenerate(bm, edges=flat, dist=0.002)
    # The traced valley can graze a stock triangle and enclose a microscopic
    # fleck. Each color region is one continuous solid by design.
    for face in bm.faces:
        face.tag = False
    groups = []
    for face in bm.faces:
        if face.tag:
            continue
        pending = [face]
        group = []
        face.tag = True
        while pending:
            f = pending.pop()
            group.append(f)
            for edge in f.edges:
                for neighbour in edge.link_faces:
                    if not neighbour.tag:
                        neighbour.tag = True
                        pending.append(neighbour)
        groups.append(group)
    for group in sorted(groups, key=len, reverse=True)[1:]:
        assert sum(face.calc_area() for face in group) < 0.01, ob.name
        bmesh.ops.delete(bm, geom=group, context="FACES")
    assert all(e.is_manifold and e.is_contiguous for e in bm.edges), ob.name
    bm.to_mesh(ob.data)
    bm.free()


def build_half(code, name, stock):
    body = stl(STOCK / stock)
    mark_body(body, code, name == "front")
    tree = BVHTree.FromObject(body, bpy.context.evaluated_depsgraph_get())
    ysign = 1 if name == "front" else -1
    for side, hand in ((-1, "left"), (1, "right")):
        cutter = mask(tree, side, ysign)
        accent = duplicate(body)
        boolean(accent, duplicate(cutter), "INTERSECT")
        boolean(body, cutter, "DIFFERENCE")
        finish_partition(accent)
        write(accent, OUT / "components" / f"{code}-{name}-{hand}-grip.stl")
    finish_partition(body)
    write(body, OUT / "components" / f"{code}-{name}-body.stl")


if __name__ == "__main__":
    for obj in list(bpy.context.scene.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    build_half("P012", "front", "P008-front.stl")
    build_half("P013", "back", "back.stl")
    shutil.copyfile(STOCK / "pins-4.stl", OUT / "pins-4.stl")
