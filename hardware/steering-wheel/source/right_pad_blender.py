"""Right soft-grip trial for the assembled P008 kid wheel. Dimensions are millimetres.

Blender -b -P hardware/steering-wheel/source/right_pad_blender.py
Append -- /path/to/preview to also export the bodies in their assembled positions.
"""

import math
import sys
from pathlib import Path

import bmesh
import bpy
import numpy as np
from mathutils import Matrix
from mathutils.bvhtree import BVHTree

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from split_meshy_blender import TRIS, boolean, box, clean, decimate, import_yoke, select_only  # noqa: E402

STOCK = HERE.parent / "archive/kids/v10"
OUT = HERE.parent / "archive/kids/P009-right-pad"
# Digitized from the recessed border of the original front. Rear border follows it.
# x(y) along the inner lip, then continuation around both rounded ends.
BORDER = [
    (99, -44.3),
    (85, -41.0),
    (81, -40.25),
    (78, -39.42),
    (75.4, -38.52),
    (73.4, -37.16),
    (71.3, -35.08),
    (69.8, -32.9),
    (68.8, -30.9),
    (68.25, -28.4),
    (67.87, -24),
    (67.45, -20),
    (66.80, -15),
    (66.01, -10),
    (65.18, -5),
    (64.24, 0),
    (63.18, 5),
    (62.04, 10),
    (60.84, 15),
    (59.48, 20),
    (58.32, 24),
    (57.85, 26.5),
    (57.79, 28.2),
    (58.06, 29.8),
    (58.65, 31.1),
    (59.48, 32.3),
    (60.55, 33.4),
    (62.10, 34.35),
    (65, 35.45),
    (68.5, 36.6),
    (72.4, 37.7),
    (76, 38.55),
    (99, 43),
]
WALL = 2.10
BED_CLEARANCE = 0.22  # radial clearance behind the replaceable skin
EDGE_CLEARANCE = 0.25  # planar clearance per side at the original recessed border
DETENT = 0.65
BACK_FLIP = Matrix.Diagonal((1, -1, -1, 1))


def stl(path):
    bpy.ops.wm.stl_import(filepath=str(path.resolve()))
    return bpy.context.active_object


def duplicate(ob):
    result = ob.copy()
    result.data = ob.data.copy()
    bpy.context.scene.collection.objects.link(result)
    return result


def prepare(ob, seam=False):
    """Resolve thin triangles at boolean-cut outlines before STL triangulation."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    if seam:
        # Collapse tiny intersections of the cutter with the flat joint.
        for v in bm.verts:
            if abs(v.co.z) < 0.002:
                v.co.z = 0
        edge_fragments = [e for e in bm.edges if all(v.co.z == 0 for v in e.verts)]
        bmesh.ops.dissolve_degenerate(bm, edges=edge_fragments, dist=0.006)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bmesh.ops.dissolve_degenerate(bm, dist=0.001, edges=bm.edges[:])
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=0.001)
    bm.to_mesh(ob.data)
    bm.free()


def write(ob, path):
    path.parent.mkdir(parents=True, exist_ok=True)
    select_only(ob)
    bpy.ops.wm.stl_export(filepath=str(path.resolve()), export_selected_objects=True)


def solid(name, points, faces):
    data = bpy.data.meshes.new(name)
    data.from_pydata(points, [], faces)
    data.update()
    obj = bpy.data.objects.new(name, data)
    bpy.context.scene.collection.objects.link(obj)
    return obj


def border_strip(extra):
    # Offset each sampled tangent in the xy plane to leave a consistent edge gap.
    edge = np.asarray(BORDER)
    tangents = np.gradient(edge, axis=0)
    tangents /= np.linalg.norm(tangents, axis=1)[:, None]
    edge = edge + extra * np.stack([-tangents[:, 1], tangents[:, 0]], axis=1)
    polygon = [*edge, (108, 47), (108, -49)]
    n = len(polygon)
    points = [(x, y, z) for z in (-24, 24) for x, y in polygon]
    faces = [tuple(range(n)), tuple(reversed(range(n, 2 * n)))]
    faces.extend(((i + 1) % n, i, n + i, n + (i + 1) % n) for i in range(n))
    return solid("Original panel border", points, faces)


def centre_x(y):
    # X centre of the right grip; over this part of the grip its sweep is a parabola.
    return 71.9 - 0.168 * y - 0.0033 * y * y


def core_radii(front, rear, original, stations, angles):
    trees = [BVHTree.FromObject(ob, bpy.context.evaluated_depsgraph_get()) for ob in (front, rear)]
    radii = []
    for y in stations:
        row = []
        for angle in angles:
            theta = math.radians(angle)
            sign = 1 if angle >= 0 else -1
            ray = (math.cos(theta), 0, math.sin(theta))
            point = trees[0 if sign > 0 else 1].ray_cast((centre_x(y), y, sign * 0.002), ray)[0]
            assert point is not None, (angle, y)
            row.append(math.hypot(point.x - centre_x(y), point.z))
        radii.append(row)
    # Suppress the narrow rib valleys on the inner tooling surface. The outside
    # still comes directly from the stock STL, including each original rib.
    raw = np.asarray(radii)
    pad = np.pad(raw, ((2, 2), (0, 0)), mode="edge")
    valley = np.minimum.reduce([pad[i : i + len(stations)] for i in range(5)])
    inner = 0.65 * valley + 0.35 * raw - WALL
    # A radial thickness alone misses the steep ends of the recessed rib cuts.
    # Offset inward until the true 3D distance to the untouched skin is sufficient.
    stock = BVHTree.FromObject(original, bpy.context.evaluated_depsgraph_get())
    for i, y in enumerate(stations):
        for j, angle in enumerate(angles):
            theta = math.radians(angle)
            c, s = math.cos(theta), math.sin(theta)
            radius = inner[i, j]
            for _ in range(8):
                point = (centre_x(y) + radius * c, y, radius * s)
                shortfall = 1.85 - stock.find_nearest(point)[3]
                if shortfall < 0.005:
                    break
                radius -= shortfall + 0.02
            inner[i, j] = radius
    return inner


def bead(y, angle):
    # Two 13 mm runs on each lip. Rounded lead-in permits lateral snap assembly.
    angle_distance = abs(abs(angle) - 107) / 8
    end_distance = max(0.0, min(abs(y + 14), abs(y - 11)) - 4.5) / 2.2
    return DETENT * max(0.0, 1 - angle_distance**2) ** 2 * max(0.0, 1 - end_distance**2) ** 2


def shell_mask(stations, angles, radii, extra):
    # Closed horseshoe cutter, opening toward the hub. Intersecting this
    # with original material copies the exact rib faces at full resolution.
    pts, faces = [], []
    ny, nt = len(stations), len(angles)
    for outer in (False, True):
        for i, y in enumerate(stations):
            for j, a in enumerate(angles):
                theta = math.radians(a)
                r = 48.0 if outer else radii[i, j] - extra - bead(y, a)
                pts.append((centre_x(y) + r * math.cos(theta), y, r * math.sin(theta)))

    def idx(surface, i, j):
        return (surface * ny + i) * nt + j

    def quad(s, i, j):
        return (idx(s, i, j), idx(s, i + 1, j), idx(s, i + 1, j + 1), idx(s, i, j + 1))

    for i in range(ny - 1):
        for j in range(nt - 1):
            faces.extend((quad(1, i, j), tuple(reversed(quad(0, i, j)))))
        for j in (0, nt - 1):
            q = (idx(0, i, j), idx(0, i + 1, j), idx(1, i + 1, j), idx(1, i, j))
            faces.append(q if j == nt - 1 else tuple(reversed(q)))
    for j in range(nt - 1):
        for i in (0, ny - 1):
            q = (idx(0, i, j), idx(1, i, j), idx(1, i, j + 1), idx(0, i, j + 1))
            faces.append(q if i == ny - 1 else tuple(reversed(q)))
    ob = solid("Grip shell with lip detents", pts, faces)
    # End and side closures share the same winding as the nested smooth surfaces.
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    bm.to_mesh(ob.data)
    bm.free()
    # Split down the bottom of the original decorative groove; cutting its crest
    # would leave a narrow sharp sliver of the old border on the soft wing.
    border_offset = (EDGE_CLEARANCE if extra else 0) - 0.53
    boolean(ob, border_strip(border_offset), "INTERSECT")
    return ob


def letters(code, size):
    bpy.ops.object.text_add()
    ob = bpy.context.object
    ob.data.body = code
    ob.data.align_x = ob.data.align_y = "CENTER"
    ob.data.size = size
    ob.data.extrude = 0.22
    bpy.ops.object.convert(target="MESH")
    ob = bpy.context.object
    clean(ob)
    return ob


def mark_skin(pad):
    # The broad valley between two stock ribs has an interior surface at
    # z=7.1..7.4. The glyphs share a flat floor and read from the open side.
    text = letters("P009", 3.6)
    for v in text.data.vertices:
        x, y, z = v.co
        v.co = (71.6 - x, -3.25 + y, 7.76 - 3.5 * (z + 0.22))
    text.data.update()
    boolean(pad, text, "DIFFERENCE")


def mark_coupon(ob, code, rear):
    # Recess the ID into the flat transverse cut face, away from the seat.
    text = letters(code, 3.7)
    for v in text.data.vertices:
        x, y, z = v.co
        v.co = (68 + x, -55.5 + 0.13 - z, (-4.5 if rear else 4.5) + y)
    text.data.update()
    boolean(ob, text, "DIFFERENCE")


def build(preview):
    for obj in list(bpy.context.scene.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    # Use the unsplit stock shell to avoid putting an equatorial seam in the TPU.
    pad = import_yoke(str(HERE / "meshy_yoke_v3.glb"), 172.0)
    decimate(pad, TRIS)
    front, rear = stl(STOCK / "P008-front.stl"), stl(STOCK / "back.stl")
    rear.data.transform(BACK_FLIP)
    for ob in (front, rear):
        for v in ob.data.vertices:
            if abs(v.co.z) < 0.0001:
                v.co.z = 0
        ob.data.update()
    stations = np.linspace(-47, 46, 187)
    angles = np.linspace(-143, 143, 144)
    radii = core_radii(front, rear, pad, stations, angles)
    mask = shell_mask(stations, angles, radii, 0.0)
    pocket = shell_mask(stations, angles, radii, BED_CLEARANCE)
    boolean(pad, mask, "INTERSECT")
    mark_skin(pad)
    prepare(pad)
    for ob in (front, rear):
        boolean(ob, duplicate(pocket), "DIFFERENCE")
        prepare(ob, seam=True)
    if preview:
        for ob, name in ((front, "wheel-front"), (rear, "wheel-back"), (pad, "pad")):
            write(ob, preview / f"{name}.stl")
    for ob, name, rear_side in ((front, "P010", False), (rear, "P011", True)):
        boolean(ob, box(52, 109, -18, 18, 77, -1.0), "INTERSECT")
        mark_coupon(ob, name, rear_side)
        prepare(ob, seam=True)
        if preview:
            write(ob, preview / ("back.stl" if rear_side else "front.stl"))
        if rear_side:
            ob.data.transform(BACK_FLIP)
        write(ob, OUT / f"{name}-{'rear' if rear_side else 'front'}-seat-PLA.stl")
    # Two of the existing loose locating pins for the right handle.
    pin = stl(HERE / "alignment-pin.stl")
    other = duplicate(pin)
    other.location.y = 8.0
    select_only(pin)
    other.select_set(True)
    bpy.ops.wm.stl_export(filepath=str(OUT / "pins-2-PLA.stl"), export_selected_objects=True)
    # Mouth upwards with the decorative crown down. No TPU bridge across the cavity.
    pad.data.transform(Matrix.Rotation(math.radians(90), 4, "Y") @ Matrix.Rotation(math.radians(-9.5), 4, "Z"))
    bottom = min(v.co.z for v in pad.data.vertices)
    pad.data.transform(Matrix.Translation((0, 0, -bottom)))
    write(pad, OUT / "P009-right-wrap-TPU.stl")
    print("PAD BED TRANSFORM: Rz(-9.5), Ry(90), then Z offset", -bottom, flush=True)


if __name__ == "__main__":
    build(Path(sys.argv[sys.argv.index("--") + 1]) if "--" in sys.argv else None)
