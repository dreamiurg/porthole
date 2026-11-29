"""Extract a kids' wheel from its print project into driving position.

blender -b --factory-startup --python-exit-code 1 -P hardware/steering-wheel/source/assemble_p018_blender.py [-- --current]
"""

import sys
from math import radians
from pathlib import Path
from xml.etree import ElementTree as ET
from zipfile import ZipFile

import bpy
from mathutils import Matrix

HERE = Path(__file__).resolve().parent
CORE = "{http://schemas.microsoft.com/3dmanufacturing/core/2015/02}"
PRODUCTION = "{http://schemas.microsoft.com/3dmanufacturing/production/2015/06}"


def color(name, hex_rgb):
    material = bpy.data.materials.new(name)
    channels = [int(hex_rgb[i : i + 2], 16) / 255 for i in (0, 2, 4)]
    material.diffuse_color = [v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in channels] + [1]
    if material.node_tree is None:
        material.use_nodes = True
    shader = material.node_tree.nodes["Principled BSDF"]
    shader.inputs["Base Color"].default_value = material.diffuse_color
    shader.inputs["Roughness"].default_value = 0.55
    return material


def assemble(current=False):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    materials = [color("Deep Midnight PLA", "09182C"), color("Hot Orange PLA", "FF7900")]
    # P018 prints standing on the lower crossbar. In wheel coordinates its flat is at y = -56.5 mm.
    driving_pose = Matrix.Scale(0.001, 4) @ Matrix.Rotation(radians(-90), 4, "X") @ Matrix.Translation((0, 0, -56.5))
    project_path = HERE.parent / "Porthole-Steering-Wheel-H2D.3mf" if current else HERE / "P018-upright-H2D.3mf"
    with ZipFile(project_path) as project:
        assembly = ET.fromstring(project.read("3D/3dmodel.model"))
        settings = ET.fromstring(project.read("Metadata/model_settings.config"))
        kids = assembly.find(f"{CORE}resources/{CORE}object[@id='4']")
        components = list(kids.iter(CORE + "component"))
        drawings = {name: ET.fromstring(project.read(name)) for name in {c.attrib[PRODUCTION + "path"].lstrip("/") for c in components}}
        for component in components:
            part_id = component.attrib["objectid"]
            drawing = drawings[component.attrib[PRODUCTION + "path"].lstrip("/")]
            part = drawing.find(f".//{CORE}object[@id='{part_id}']/{CORE}mesh")
            meta = settings.find(f"./object/part[@id='{part_id}']")
            assert part is not None and meta is not None
            info = {entry.attrib["key"]: entry.attrib["value"] for entry in meta.findall("metadata")}
            name = Path(info["source_file"]).stem
            mesh = bpy.data.meshes.new(name)
            vertices = [tuple(float(v.attrib[key]) for key in ("x", "y", "z")) for v in part.iter(CORE + "vertex")]
            triangles = [tuple(int(f.attrib[key]) for key in ("v1", "v2", "v3")) for f in part.iter(CORE + "triangle")]
            mesh.from_pydata(vertices, [], triangles)
            coords = [float(v) for v in component.attrib["transform"].split()]
            transform = Matrix([coords[i : i + 3] + [0] for i in (0, 3, 6)] + [coords[9:] + [1]]).transposed()
            mesh.transform(driving_pose @ transform)
            for face in mesh.polygons:
                face.use_smooth = True
            mesh.set_sharp_from_angle(angle=radians(38))
            mesh.materials.append(materials[int(info["extruder"]) - 1])
            obj = bpy.data.objects.new(name, mesh)
            bpy.context.collection.objects.link(obj)
    bpy.ops.export_scene.gltf(
        filepath=str(HERE / ("P027-assembled.glb" if current else "P018-assembled.glb")),
        export_format="GLB",
        export_animations=False,
        export_cameras=False,
        export_lights=False,
    )


if __name__ == "__main__":
    assemble("--current" in sys.argv)
