"""Render the README comparison from the released wheels and R9 puck at one physical scale.

blender -b --factory-startup --python-exit-code 1 -P hardware/steering-wheel/source/render_wheel_sizes_blender.py
"""

import sys
from math import pi, radians
from pathlib import Path

import bpy
import numpy as np
from mathutils import Matrix, Vector

GRIP = Path(__file__).resolve().parents[1]
HARDWARE = GRIP.parent
SITE = HARDWARE.parent / "site"


def linear_rgb(hex_rgb):
    channels = [int(hex_rgb[i : i + 2], 16) / 255 for i in (0, 2, 4)]
    return [c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in channels]


def finish(name, hex_rgb):
    rgba = (*linear_rgb(hex_rgb), 1.0)
    material = bpy.data.materials.new(name)
    material.diffuse_color = rgba
    if material.node_tree is None:
        material.use_nodes = True
    shader = material.node_tree.nodes["Principled BSDF"]
    shader.inputs["Base Color"].default_value = rgba
    shader.inputs["Roughness"].default_value = 0.57
    return material


def grip_paint_distance(vertices, filename):
    """Signed distance to the inner projected edge of a real V13 grip, sampled every 0.2 mm."""
    triangles = np.fromfile(filename, dtype=np.dtype([("normal", "<f4", 3), ("v", "<f4", (3, 3)), ("flags", "<u2")]), offset=84)["v"]
    # The four accent volumes were cut along the valley around each ribbed pad.
    # Their XY outlines follow the same yoke as V9. The rear prints in assembly XY on V13.
    starts = triangles[:, [0, 1, 2], :2].reshape(-1, 2)
    ends = triangles[:, [1, 2, 0], :2].reshape(-1, 2)
    low, high = np.min(starts[:, 1]), np.max(starts[:, 1])
    rows = np.linspace(low + 0.0001, high - 0.0001, int((high - low) / 0.2) + 1)
    border = []
    for y in rows:
        crossing = (starts[:, 1] < y) != (ends[:, 1] < y)
        start, end = starts[crossing], ends[crossing]
        x = start[:, 0] + (end[:, 0] - start[:, 0]) * (y - start[:, 1]) / (end[:, 1] - start[:, 1])
        border.append(np.min(np.abs(x)))
    x, y = vertices[:, 0], vertices[:, 1]
    return np.minimum.reduce((np.abs(x) - np.interp(y, rows, border), y - low, high - y))


def adult_paint(obj, half, material):
    # Interpolate a signed distance at the triangle vertices. A shader cutoff keeps the
    # contour smooth across large triangles instead of coloring whole facets at the boundary.
    vertices = np.zeros(len(obj.data.vertices) * 3, dtype=np.float32)
    obj.data.vertices.foreach_get("co", vertices)
    child_mm = vertices.reshape(-1, 3) * (1000 * 172 / 215)
    distance = np.zeros(len(child_mm), dtype=np.float32)
    part = "P017-front" if half == "front" else "P016-back"
    for side, selected in (("left", child_mm[:, 0] < 0), ("right", child_mm[:, 0] >= 0)):
        grip = GRIP / "archive/kids/v13/components" / f"{part}-{side}-grip.stl"
        distance[selected] = grip_paint_distance(child_mm[selected], grip)
    attribute = obj.data.attributes.new("Grip paint distance", "FLOAT", "POINT")
    attribute.data.foreach_set("value", distance)
    obj.data.materials.append(material)


def midnight_lime():
    shell = finish("Deep Midnight PLA with lime grip paint", "09182C")
    nodes, links = shell.node_tree.nodes, shell.node_tree.links
    distance = nodes.new("ShaderNodeAttribute")
    distance.attribute_name = "Grip paint distance"
    inside = nodes.new("ShaderNodeMath")
    inside.operation = "GREATER_THAN"
    inside.inputs[1].default_value = 0
    links.new(distance.outputs["Fac"], inside.inputs[0])
    mix = nodes.new("ShaderNodeMixRGB")
    mix.inputs[1].default_value = shell.diffuse_color
    mix.inputs[2].default_value = (*linear_rgb("BFFF00"), 1.0)
    links.new(inside.outputs[0], mix.inputs[0])
    links.new(mix.outputs[0], nodes["Principled BSDF"].inputs["Base Color"])
    return shell


def wheel_parts(adult):
    if not adult:
        bpy.ops.import_scene.gltf(filepath=str(GRIP / "source/P027-assembled.glb"))
        return list(bpy.context.selected_objects)
    objects = []
    material = midnight_lime()
    for half in ("front", "back"):
        bpy.ops.wm.stl_import(filepath=str(GRIP / f"source/adult/{half}.stl"))
        obj = bpy.context.object
        # The V9 rear prints mating face on the bed; reflect Y and Z for assembly.
        turn = Matrix.Rotation(pi, 4, "X") if half == "back" else Matrix.Identity(4)
        obj.data.transform(Matrix.Scale(0.001, 4) @ turn)
        adult_paint(obj, half, material)
        for face in obj.data.polygons:
            face.use_smooth = True
        obj.data.set_sharp_from_angle(angle=radians(38))
        objects.append(obj)
    return objects


def mount_puck(adult):
    bpy.ops.import_scene.gltf(filepath=str(HARDWARE / "puck/source/P026-assembled.glb"))
    parts = bpy.context.selected_objects
    # Positions use the board-centred case frame. Its lid underside lies 21 mm behind that datum.
    location = Vector((0, 1, 25.85) if adult else (0.12, 0.75, 9.85)) * 0.001
    for obj in parts:
        obj.location += location
    screen = bpy.data.materials["Porthole launcher"].node_tree
    image_node = next(node for node in screen.nodes if node.type == "TEX_IMAGE")
    image_node.image = bpy.data.images.load(str(SITE / "images/rally-display.png"))
    shader = screen.nodes["Principled BSDF"]
    base_color = shader.inputs["Base Color"]
    for link in list(base_color.links):
        screen.links.remove(link)
    base_color.default_value = (0.002, 0.002, 0.002, 1)
    shader.inputs["Specular IOR Level"].default_value = 0.06
    shader.inputs["Emission Strength"].default_value = 1.12


def softbox(name, position, energy, size, color):
    bpy.ops.object.light_add(type="AREA", location=position)
    lamp = bpy.context.object
    lamp.name = name
    lamp.data.shape = "DISK"
    lamp.data.size = size
    lamp.data.energy = energy
    lamp.data.color = color
    lamp.rotation_euler = (-lamp.location).to_track_quat("-Z", "Y").to_euler()


def render(adult):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    wheel = wheel_parts(adult)
    bpy.context.view_layer.update()
    corners = [obj.matrix_world @ Vector(point) for obj in wheel for point in obj.bound_box]
    width = (max(p.x for p in corners) - min(p.x for p in corners)) * 1000
    assert abs(width - (215 if adult else 172)) < 0.05, width
    floor_z = min(point.z for point in corners)
    mount_puck(adult)
    bpy.ops.mesh.primitive_plane_add(size=4, location=(0, 0, floor_z - 0.0001))
    bpy.context.object.data.materials.append(finish("Warm studio grey", "D2D0CA"))
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 32
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 6
    scene.world = bpy.data.worlds.new("Softbox studio")
    if scene.world.node_tree is None:
        scene.world.use_nodes = True
    sky = scene.world.node_tree.nodes["Background"]
    sky.inputs["Color"].default_value = (0.82, 0.88, 1, 1)
    sky.inputs["Strength"].default_value = 0.35
    softbox("Top left window", (-0.15, 0.12, 0.25), 1.12, 0.17, (1, 0.96, 0.90))
    softbox("Right fill", (0.16, -0.07, 0.12), 0.49, 0.14, (0.83, 0.92, 1))
    softbox("Near fill", (-0.07, -0.18, 0.08), 0.27, 0.14, (1, 0.99, 0.97))
    softbox("Far rim", (0.10, 0.17, 0.08), 0.33, 0.11, (1, 0.93, 0.82))

    # Same view and projection for both wheels. World +Y is upright on the display.
    direction = Vector((0.18, -0.73, 1.65)).normalized()
    right = Vector((0, 1, 0)).cross(direction).normalized()
    up = direction.cross(right).normalized()
    target = Vector((0, 0.001, 0.002))
    bpy.ops.object.camera_add(location=target + direction * 0.55)
    camera = bpy.context.object
    camera.rotation_euler = Matrix((right, up, direction)).transposed().to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 0.237
    camera.data.clip_start = 0.001
    scene.camera = camera
    scene.view_settings.view_transform = "Khronos PBR Neutral"
    scene.view_settings.exposure = -0.4
    scene.render.resolution_x, scene.render.resolution_y = 1200, 920
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "WEBP"
    scene.render.image_settings.quality = 88
    filename = "wheel-adult-p028-mounted.webp" if adult else "wheel-kid-p027-mounted.webp"
    scene.render.filepath = str(SITE / "images" / filename)
    bpy.ops.render.render(write_still=True)
    print(f"{filename}: wheel width {width:.2f} mm")


if __name__ == "__main__":
    if "--adult-only" not in sys.argv:
        render(False)
    if "--kid-only" not in sys.argv:
        render(True)
