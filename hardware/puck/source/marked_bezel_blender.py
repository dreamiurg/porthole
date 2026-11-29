"""Build the P026 bezel in its lip-down print pose with a recessed, cylindrical side inscription.

Run blender --background --python hardware/puck/source/marked_bezel_blender.py from the repo root.
"""

import math
import sys
from pathlib import Path

import bmesh
import bpy

SOURCE = Path(__file__).resolve().parent
sys.path.insert(0, str(SOURCE))
from pinstripe_blender import R2, cut, engrave_revision, export, stripe_tool  # noqa: E402

RADIUS = 42.0
HEIGHT = 5.4  # Actual bottom of descender to top of ascender, mm.
CENTER_Z = -2.6  # In the assembly. The radial screw seat ends at -7.6.
DEPTH = 0.55
FONT = SOURCE.parents[2] / "apps/porthole/games/toy-town-life/art/fonts/OpenSans-Bold.ttf"


def lettering():
    bpy.ops.object.text_add()
    text = bpy.context.object
    text.data.font = bpy.data.fonts.load(str(FONT))
    text.data.body = "porthole.games"
    text.data.extrude = 0.12
    text.data.resolution_u = 8
    bpy.ops.object.convert(target="MESH")
    mesh = text.data
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=0.000001)
    bm.to_mesh(mesh)
    bm.free()

    xmin, xmax = min(v.co.x for v in mesh.vertices), max(v.co.x for v in mesh.vertices)
    ymin, ymax = min(v.co.y for v in mesh.vertices), max(v.co.y for v in mesh.vertices)
    scale = HEIGHT / (ymax - ymin)
    # From the opposite player (+Y) screen-up is +Z and their right is -X.
    # Map text X to arc length so the recess has constant depth along the curved wall.
    for vertex in mesh.vertices:
        x, y, z = vertex.co
        angle = math.pi / 2 + (x - (xmin + xmax) / 2) * scale / RADIUS
        radius = RADIUS - DEPTH if z < 0 else RADIUS + 0.2
        vertex.co = (radius * math.cos(angle), radius * math.sin(angle), CENTER_Z + (y - (ymin + ymax) / 2) * scale)
    mesh.update()
    return text


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.stl_import(filepath=str(R2 / "puck_bezel.stl"))
    bezel = bpy.context.object
    tool = stripe_tool()
    cut(bezel, tool, "DIFFERENCE")
    bpy.data.objects.remove(tool, do_unlink=True)
    engrave_revision(bezel, "P026")
    tool = lettering()
    cut(bezel, tool, "DIFFERENCE")
    bpy.data.objects.remove(tool, do_unlink=True)
    export(bezel, SOURCE / "P026-bezel-body.stl")


if __name__ == "__main__":
    build()
