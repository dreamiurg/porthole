"""Grip v7 hold test: Meshy's yoke as modelled, cut in half through its thickness, to print and glue.

Headless:
  Blender -b --factory-startup --python-expr "p='hardware/steering-wheel/source/split_meshy_blender.py'; exec(open(p).read(), {'__file__': p})"
Input:  source/meshy_yoke_v3.glb (Meshy "Kids Game Yoke Grip CAD Ready", task 2a61e941)
Output: archive/adult/v7 and archive/kids/v8 each hold a front, back, cover and set of four pins.
        -- --bayonet builds archive/kids/v9; -- --bayonet-adult builds source/adult.
        -- --bayonet-kid-p008 builds the rounded finger-clearance trial in archive/kids/v10.

The mesh is scaled to each variant's width and otherwise left alone, cut at half its depth so each half prints as a dome
without support. Square printed pins go into blind square holes at the ends of both handles to line the
halves up for gluing; a square pin prints lying on a side, so its faces come out flat and true.

The puck sticks on magnetically: it carries its own MagSafe magnet ring and Qi coil, like an iPhone, and the
grip holds an aftermarket steel MagSafe ring (RING_OD x RING_ID x RING_T, not a magnet, so it has no polarity).
The ring lies in a round recess in the centre disc's flat face, under a printed cover that sits flush with
the face.
"""

import math
import os
import shutil
import sys

import bmesh
import bpy
from mathutils import Matrix
from mathutils.bvhtree import BVHTree

HERE = os.path.dirname(os.path.abspath(__file__))
# name, overall width, puck pocket depth: v7 matches v5/v6 (adult hands); v8 is v7 at 80% for kids, its centre
# sunk POCKET deep over the puck's whole footprint (wider than the scaled hub) so the puck sits lower
VARIANTS = (("v7-adult", 215.0, 0.0), ("v8-kid", 172.0, 3.0))
PUCK_D, PUCK_FIT = 84.0, 0.3  # puck case v1.3 outer diameter; radial clearance in the pocket
TRIS = 200_000  # whole grip before the cut, so each STL stays under 12 MB
PIN_HOLE = 4.0  # square hole side; printed holes come out ~0.1 mm small
PIN_SIDE = 3.8  # square pin side: snug in the printed hole
PIN_DEPTH = 5.0  # hole depth in each half; the pin is 0.6 mm shorter than both holes so the halves close
PIN_WALL = 1.5  # material kept past the hole end and around it
RING_OD, RING_ID, RING_T = 56.0, 46.0, 0.5  # steel MagSafe ring sticker as sold (56 x 46 x 0.5 mm)
RING_FIT = 0.2  # clearance between the recess wall and the ring or the cover
COVER = 0.8  # cover over the ring: 4 layers, thin enough to keep the puck's pull
SC = bpy.context.scene


def select_only(ob):
    for o in bpy.context.selected_objects:
        o.select_set(False)
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)


def import_yoke(path, width):
    bpy.ops.import_scene.gltf(filepath=path)
    meshes = [o for o in SC.objects if o.type == "MESH"]
    select_only(meshes[0])
    for o in meshes:
        o.select_set(True)
    if len(meshes) > 1:
        bpy.ops.object.join()
    m = bpy.context.active_object
    m.parent = None
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    m.data.transform(Matrix.Rotation(math.radians(-90), 4, "X"))  # glTF Y-up -> face of the wheel +Z
    vs = [v.co for v in m.data.vertices]
    lo = [min(c[i] for c in vs) for i in range(3)]
    hi = [max(c[i] for c in vs) for i in range(3)]
    m.data.transform(Matrix.Scale(width / (hi[0] - lo[0]), 4) @ Matrix.Translation([-(a + b) / 2 for a, b in zip(lo, hi, strict=True)]))
    m.data.update()
    return m


def decimate(ob, tris):
    ratio = tris / sum(len(p.vertices) - 2 for p in ob.data.polygons)
    if ratio < 1.0:
        select_only(ob)
        d = ob.modifiers.new("dec", "DECIMATE")
        d.ratio = ratio
        bpy.ops.object.modifier_apply(modifier="dec")
        clean(ob)


def clean(ob):
    """Decimation and booleans leave a few zero-length edges that break the manifold."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.dissolve_degenerate(bm, dist=1e-3, edges=bm.edges[:])
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-3)
    bm.to_mesh(ob.data)
    bm.free()


def thickness(tree, x, y):
    """Material above and below the cut (z = 0) at x, y and on a ring around the hole, by vertical rays."""
    up, down = [], []
    for a in range(0, 360, 45):
        r = PIN_HOLE / math.sqrt(2) + PIN_WALL
        dx, dy = r * math.cos(math.radians(a)), r * math.sin(math.radians(a))
        for px, py in ((x, y), (x + dx, y + dy)):
            hu, hd = tree.ray_cast((px, py, 0), (0, 0, 1))[0], tree.ray_cast((px, py, 0), (0, 0, -1))[0]
            if not (hu and hd):
                return 0.0
            up.append(hu.z)
            down.append(-hd.z)
    return min(up + down)


def pin_spots(m):
    """Top and bottom end of each handle where both halves have room for the hole."""
    tree = BVHTree.FromObject(m, bpy.context.evaluated_depsgraph_get())
    need = PIN_DEPTH + PIN_WALL
    ok = [(x, y) for x in range(-110, 111, 2) for y in range(-80, 81, 2) if abs(x) > 60 and thickness(tree, x, y) >= need]
    spots = []
    for side in (-1, 1):
        mine = [p for p in ok if p[0] * side > 0]
        assert mine, f"no room for a pin in the {'left' if side < 0 else 'right'} handle"
        spots += [max(mine, key=lambda p: p[1]), min(mine, key=lambda p: p[1])]
    return spots


def boolean(ob, tool, operation):
    select_only(ob)
    mod = ob.modifiers.new("b", "BOOLEAN")
    mod.operation, mod.object, mod.solver = operation, tool, "MANIFOLD"
    bpy.ops.object.modifier_apply(modifier="b")
    bpy.data.objects.remove(tool, do_unlink=True)


def subtract(ob, tool):
    boolean(ob, tool, "DIFFERENCE")


def cylinder(r, z0, z1, x=0.0, y=0.0, vertices=256):
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=z1 - z0, vertices=vertices, location=(x, y, (z0 + z1) / 2))
    return bpy.context.active_object


def box(sx, sy, z0, z1, x=0.0, y=0.0):
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, y, (z0 + z1) / 2), scale=(sx, sy, z1 - z0))
    ob = bpy.context.active_object
    bpy.ops.object.transform_apply(scale=True)
    return ob


def ring_seat(m):
    """Centre of the flat centre disc and the height of its face."""
    tree = BVHTree.FromObject(m, bpy.context.evaluated_depsgraph_get())

    def face(x, y):
        hit = tree.ray_cast((x, y, 100), (0, 0, -1))[0]
        return hit.z if hit else -100

    top = face(0, 0)

    def edge(dx, dy):
        r = 0.0
        while face(r * dx, r * dy) > top - 0.3:
            r += 0.25
        return r

    cx, cy = (edge(1, 0) - edge(-1, 0)) / 2, (edge(0, 1) - edge(0, -1)) / 2
    r_out = RING_OD / 2 + RING_FIT
    assert min(edge(1, 0), edge(-1, 0), edge(0, 1), edge(0, -1)) > r_out + 3, "the centre disc is too small for the ring"
    heights = [face(cx + r * math.cos(math.radians(a)), cy + r * math.sin(math.radians(a))) for r in (RING_ID / 2, r_out) for a in range(0, 360, 15)]
    assert max(heights) - min(heights) < 0.3, f"the disc face under the ring is not flat: {min(heights):.2f}..{max(heights):.2f}"
    face = min(heights)
    assert face - RING_T - COVER > 3, "the front half is too thin for the ring recess"
    return round(cx, 2), round(cy, 2), round(face, 2)


def half(m, name, keep_top, pins, seat, pocket):
    h = m.copy()
    h.data = m.data.copy()
    h.name = name
    SC.collection.objects.link(h)
    # a boolean, not bisect + hole fill: filling the cut's loops one by one also skins over the windows
    subtract(h, cylinder(400, -200, 0) if keep_top else cylinder(400, 0, 200))
    for x, y in pins:
        subtract(h, box(PIN_HOLE, PIN_HOLE, -PIN_DEPTH, PIN_DEPTH, x, y))
    if keep_top:
        cx, cy, face = seat
        floor = face - pocket
        if pocket:
            subtract(h, cylinder(PUCK_D / 2 + PUCK_FIT, floor, face + 20, cx, cy))
        subtract(h, cylinder(RING_OD / 2 + RING_FIT, floor - RING_T - COVER, floor + 5, cx, cy))
    clean(h)
    if not keep_top:
        h.data.transform(Matrix.Rotation(math.pi, 4, "X"))  # back half: cut face down, round back up
    h.data.transform(Matrix.Translation((0, 0, -min(v.co.z for v in h.data.vertices))))
    return h


def films(ob):
    """Grid points where a vertical ray crosses the surface an odd number of times: a skin with nothing behind it."""
    tree = BVHTree.FromObject(ob, bpy.context.evaluated_depsgraph_get())
    lo, hi = [min(v.co[i] for v in ob.data.vertices) for i in range(2)], [max(v.co[i] for v in ob.data.vertices) for i in range(2)]
    odd = 0
    for x in range(int(lo[0]), int(hi[0]) + 1, 2):
        for y in range(int(lo[1]), int(hi[1]) + 1, 2):
            z, hits = 1000.0, 0
            while (hit := tree.ray_cast((x + 0.37, y + 0.53, z), (0, 0, -1))[0]) is not None:
                hits, z = hits + 1, hit.z - 1e-3
            odd += hits % 2
    return odd


def report(ob):
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bad = sum(1 for e in bm.edges if not e.is_manifold)
    bodies, seen = 0, set()
    for f in bm.faces:
        if f.index in seen:
            continue
        bodies += 1
        stack = [f]
        while stack:
            g = stack.pop()
            if g.index in seen:
                continue
            seen.add(g.index)
            stack += [n for e in g.edges for n in e.link_faces if n.index not in seen]
    overhang = sum(f.calc_area() for f in bm.faces if f.normal.z < -math.cos(math.radians(45)) and f.calc_center_median().z > 0.2)
    vol = bm.calc_volume() / 1000
    bm.free()
    assert bad == 0 and bodies == 1, f"{ob.name}: {bad} non-manifold edges, {bodies} bodies"
    assert (odd := films(ob)) == 0, f"{ob.name}: {odd} spots with a zero-thickness skin"
    return {"cm3": round(vol, 1), "size_mm": [round(d, 1) for d in ob.dimensions], "overhang_mm2": round(overhang)}


def export_pins(folder):
    """Lay four copies of the alignment pin flat with clearance between them."""
    pin = box(2 * PIN_DEPTH - 0.6, PIN_SIDE, 0, PIN_SIDE)
    select_only(pin)
    if os.path.basename(folder) == "v7":
        bpy.ops.wm.stl_export(filepath=os.path.join(HERE, "alignment-pin.stl"), export_selected_objects=True)
    for i in range(1, 4):
        other = pin.copy()
        other.location.y += i * 8
        SC.collection.objects.link(other)
        other.select_set(True)
    bpy.ops.wm.stl_export(filepath=os.path.join(folder, "pins-4.stl"), export_selected_objects=True)


def kit_folder(tag):
    if tag == "v9-adult":
        return os.path.join(HERE, "adult")
    version, size = tag.split("-")
    return os.path.join(HERE, "../archive", "kids" if size == "kid" else "adult", version)


def build(tag, width, pocket):
    for o in list(SC.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    yoke = import_yoke(os.path.join(HERE, "meshy_yoke_v3.glb"), width)
    decimate(yoke, TRIS)
    pins = pin_spots(yoke)
    seat = ring_seat(yoke)  # ring, recess and cover keep their size at every scale
    assert seat[2] - pocket - RING_T - COVER > 3, f"{tag}: the pocket leaves too little under the ring"
    result = {"size_mm": [round(d, 1) for d in yoke.dimensions], "pins": pins, "ring_centre_and_face": seat}
    parts = {name: half(yoke, name, top, pins, seat, pocket) for name, top in (("front", True), ("back", False))}
    parts["cover"] = cylinder(RING_OD / 2, 0, COVER)
    folder = kit_folder(tag)
    os.makedirs(folder, exist_ok=True)
    for name, ob in parts.items():
        result[name] = report(ob)
        select_only(ob)
        bpy.ops.wm.stl_export(filepath=os.path.join(folder, name + ".stl"), export_selected_objects=True)
    export_pins(folder)
    print("RESULT", tag, result)


def socket_foot(cx, cy, datum, segments=256):
    """Solid floor and flared root under the R2 socket. First layer on the split plane."""
    floor = datum - 1.05
    profile = [(46.7, 0), (48.6, 1.9)]
    # Ease into the R2 hoop, ending just inside its outer surface.
    for i in range(25):
        t = i / 24
        profile.append((48.6 - 3.4 * t * t * (3 - 2 * t), 1.95 + 7.1 * t))
    profile += [(44.7, 9.05), (42.1, floor - 0.10), (19.5, floor - 0.10), (19.4, floor), (18.9, floor)]
    return radial_solid("Socket footing", cx, cy, [profile] * segments)


def radial_solid(name, cx, cy, sections):
    """Loft radial profiles at equally spaced angles. Profile runs from bottom to top."""
    segments, bands = len(sections), len(sections[0])
    points = []
    for band in range(bands):
        for i, section in enumerate(sections):
            r, z = section[band]
            theta = math.tau * i / segments
            points.append((cx + r * math.cos(theta), cy + r * math.sin(theta), z))
    faces = [tuple(reversed(range(segments)))]
    for band in range(bands - 1):
        lo, hi = segments * band, segments * (band + 1)
        for i in range(segments):
            j = (i + 1) % segments
            faces.append((lo + i, lo + j, hi + j, hi + i))
    faces.append(tuple(range(len(points) - segments, len(points))))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(points, [], faces)
    mesh.update()
    foot = bpy.data.objects.new(name, mesh)
    SC.collection.objects.link(foot)
    return foot


def smooth_ramp(start, end, value):
    t = min(1, max(0, (value - start) / (end - start)))
    return t * t * (3 - 2 * t)


def finger_section(angle, datum):
    """Envelope around the R2 hub. Keep the full lug roots and their index notches."""
    delta = min(abs((angle - lug + 180) % 360 - 180) for lug in (90, 210, 330))
    side = min(angle, abs(angle - 180), 360 - angle)
    relief = (1 - smooth_ramp(50, 70, side)) * smooth_ramp(13, 26, delta)
    outer = 45.37 - 1.17 * relief
    top = datum + 8.66 - 3.76 * relief
    # Flat on the bed, a 0.55 mm round into a 45-degree underside, then a
    # tangent 4 mm blend into the upright wall; no projecting flange edge.
    fillet = 0.55
    base = outer - 5.5 - fillet * (math.sqrt(2) - 1)
    profile = [(base + fillet * math.sin(math.radians(a)), fillet * (1 - math.cos(math.radians(a)))) for a in range(0, 46, 5)]
    for i in range(17):
        t = i / 16
        profile.append((outer - 2 * (1 - t) ** 2, 3.5 + 4 * t))
    # Rounded crown: blend its outer and bore-side edges without adding any
    # material inside the original lead-in. The untouched lug core is below.
    inner = 44.00 - 1.35 * relief
    radius = 0.65
    for a in range(0, 91, 10):
        phi = math.radians(a)
        profile.append((outer - radius + radius * math.cos(phi), top - radius + radius * math.sin(phi)))
    for a in range(90, 181, 10):
        phi = math.radians(a)
        profile.append((inner + radius + radius * math.cos(phi), top - radius + radius * math.sin(phi)))
    profile.append((38, top - radius))
    return profile


def engrave_id(front, datum):
    """Deboss the nonbearing center floor so the ID is visible with the puck removed."""
    bpy.ops.object.text_add(location=(0, 0, datum - 1.05 - 0.18))
    text = bpy.context.object
    text.data.body = "P008"
    text.data.size = 7.5
    text.data.align_x = "CENTER"
    text.data.align_y = "CENTER"
    text.data.extrude = 0.20  # depth 0.38 mm; top 0.02 mm above the floor
    bpy.ops.object.convert(target="MESH")
    letters = bpy.context.object
    clean(letters)  # Blender text caps and sidewalls initially have duplicate vertices.
    subtract(front, letters)


def build_bayonet(base_kit, kit, cx, cy, finger_clearance=False):
    """Build a wheel front around the R2 socket at the stock badge center.

    The original back mates at z=0 and the puck seats at z=4.85 in every variant.
    """
    for ob in list(SC.objects):
        bpy.data.objects.remove(ob, do_unlink=True)
    datum = 5.05
    bpy.ops.wm.stl_import(filepath=os.path.join(kit_folder(base_kit), "front.stl"))
    front = bpy.context.active_object
    bpy.ops.wm.stl_import(filepath=os.path.join(HERE, "../../puck/archive/r2/retrofit/wheel-hub-r2.stl"))
    socket = bpy.context.active_object
    socket.location = (cx, cy, datum)
    # Remove the old badge seat and any spoke material in the new insertion envelope.
    if finger_clearance:
        # Follow the R2 cavity with 0.30 mm clearance. A straight R45.15 cut
        # trenches the original spokes where they meet the slimmer exterior.
        cavity = [(40.8, datum - 1.55), (40.8, datum - 1.05), (42.95, datum + 0.85), (42.95, datum + 7.05), (44.30, datum + 8.65), (44.30, 30)]
        subtract(front, radial_solid("Puck clearance", cx, cy, [cavity] * 256))
    else:
        subtract(front, cylinder(45.15, datum - 1.55, 30, cx, cy))
    # Crop off the glue flange and pilot before fusing the working surfaces.
    subtract(socket, box(100, 100, -20, datum - 1.45, cx, cy))
    foot = socket_foot(cx, cy, datum)
    boolean(foot, socket, "UNION")
    if finger_clearance:
        sections = [finger_section(i / 2, datum) for i in range(720)]
        boolean(foot, radial_solid("Rounded finger clearance", cx, cy, sections), "INTERSECT")
    boolean(front, foot, "UNION")
    if finger_clearance:
        engrave_id(front, datum)
    output = kit_folder(kit)
    os.makedirs(output, exist_ok=True)
    print("RESULT", kit, report(front))
    select_only(front)
    bpy.ops.wm.stl_export(filepath=os.path.join(output, "P008-front.stl" if finger_clearance else "front.stl"), export_selected_objects=True)
    for part in ("back.stl", "pins-4.stl"):
        shutil.copyfile(os.path.join(kit_folder(base_kit), part), os.path.join(output, part))


if __name__ in {"__main__", "builtins"}:  # Blender -P and the documented --python-expr entry point
    if "--bayonet-kid-p008" in sys.argv:
        build_bayonet("v8-kid", "v10-kid", 0.12, 0.75, finger_clearance=True)
    elif "--bayonet" in sys.argv:
        build_bayonet("v8-kid", "v9-kid", 0.12, 0.75)
    elif "--bayonet-adult" in sys.argv:
        build_bayonet("v7-adult", "v9-adult", 0.0, 1.0)
    else:
        for variant in VARIANTS:
            build(*variant)
