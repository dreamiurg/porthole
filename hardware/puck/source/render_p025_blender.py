"""Build and light the engraved puck assembly. Invoked by render_p025.py with a staging directory."""

import math
import sys
from math import cos, pi, sin, tau
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Quaternion, Vector

# Imported CAD is in board-frame millimetres. The GLB and WebGL offsets use metres.
SOURCE = Path(__file__).resolve().parent
staging = Path(sys.argv[sys.argv.index("--") + 1])
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
parts = []
displacement = {}


def srgb_channel(t):
    c = int(t, 16) / 255
    return c / 12.92 if c < 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def color(hex_rgb):
    return tuple(srgb_channel(hex_rgb[i : i + 2]) for i in (0, 2, 4)) + (1,)


def material_for(name, hex_rgb, metal=0, roughness=0.4):
    material = bpy.data.materials.new(name)
    material.diffuse_color = color(hex_rgb)
    if material.node_tree is None:
        material.use_nodes = True
    b = material.node_tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = material.diffuse_color
    b.inputs["Metallic"].default_value = metal
    b.inputs["Roughness"].default_value = roughness
    return material


blue = material_for("Ocean Blue PLA", "164678", 0.02, 0.34)
orange = material_for("Hot Orange PLA", "FF7900", 0.02, 0.33)
brass = material_for("Brass", "E2AD54", 0.77, 0.28)
steel = material_for("Stainless steel", "BFC7D0", 0.85, 0.26)
dark = material_for("Black-anodized steel", "464B52", 0.67, 0.31)
glass = material_for("Touch glass", "151922", 0.20, 0.17)
spacer = material_for("LCD spacer", "3A3B42", 0.06, 0.31)
pcb = material_for("PCB reference", "254B41", 0.08, 0.41)
j1 = material_for("Connector shroud", "ECE6D7", 0, 0.43)
foil = material_for("LiPo foil", "C6C8C6", 0.76, 0.32)


def translate(v):
    return Matrix.Translation(Vector(v))


def smooth(obj):
    mesh_edit = bmesh.new()
    mesh_edit.from_mesh(obj.data)
    for face in mesh_edit.faces:
        face.smooth = True
    for edge in mesh_edit.edges:
        if edge.is_manifold:
            edge.smooth = edge.calc_face_angle(0) < 0.42
    mesh_edit.to_mesh(obj.data)
    mesh_edit.free()
    obj.data.update()


def register(obj, name, material, role, motion, transform=None, shade=True):
    obj.name = name
    obj.data.name = name
    obj.data.materials.clear()
    obj.data.materials.append(material)
    transform = transform if transform is not None else Matrix.Identity(4)
    obj.data.transform(Matrix.Scale(0.001, 4) @ transform)
    if shade:
        smooth(obj)
    obj["role"] = role
    obj["explode"] = [motion[0] * 0.001, motion[2] * 0.001, -motion[1] * 0.001]
    parts.append(obj)
    displacement[obj.name] = Vector(motion) * 0.001
    return obj


def import_part(name, filename, material, role, motion, transform=None):
    bpy.ops.wm.stl_import(filepath=str(filename.resolve()))
    return register(bpy.context.object, name, material, role, motion, transform)


def new_mesh(name, vertices, faces):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(obj)
    return obj


def revolve_profile(name, profiles, segments=48):
    vertices = []
    for z, radius in profiles:
        for j in range(segments):
            a = tau * j / segments
            point_radius = radius(a) if callable(radius) else radius
            vertices.append((point_radius * cos(a), point_radius * sin(a), z))
    faces = []
    for k in range(len(profiles)):
        k2 = (k + 1) % len(profiles)
        for j in range(segments):
            u = (j + 1) % segments
            faces.append((k * segments + j, k * segments + u, k2 * segments + u, k2 * segments + j))
    obj = new_mesh(name, vertices, faces)
    mesh_edit = bmesh.new()
    mesh_edit.from_mesh(obj.data)
    bmesh.ops.recalc_face_normals(mesh_edit, faces=mesh_edit.faces)
    mesh_edit.to_mesh(obj.data)
    mesh_edit.free()
    return obj


def screw(name, head_diameter, head_height, shank, length, pitch, socket, conehead):
    def hex_radius(a):
        return socket / 2 / cos((a + pi / 6) % (pi / 3) - pi / 6)

    # Socket wall rises from exterior top; keep blind. A continuous radial profile closes the head and shank.
    depth = 0.65 if shank <= 1 else 0.9
    profiles = [
        (depth, 0.05),
        (depth, hex_radius),
        (0, hex_radius),
        (0, head_diameter / 2 - 0.08),
        (0.08, head_diameter / 2),
        (head_height, shank if conehead else head_diameter / 2 - 0.06),
    ]
    if not conehead:
        profiles.append((head_height, shank))
    z = head_height + 0.1
    while z < length - 0.18:

        def thread(a, z=z):
            turn = ((z - head_height) / pitch - a / tau) % 1
            return shank * (0.78 + 0.22 * max(0, 1 - abs(turn - 0.55) / 0.40))

        profiles.append((z, thread))
        z += pitch / 5
    profiles.extend([(length - 0.07, shank * 0.78), (length, shank * 0.67), (length, 0.05)])
    return revolve_profile(name, profiles, 48)


def insert(name):
    def radius(a):
        return 2.16 + 0.09 * cos(18 * a)

    def knurl_offset(a):
        return 2.16 + 0.09 * cos(18 * a + 0.45)

    return revolve_profile(
        name,
        [
            (0, 1.24),
            (0, 1.99),
            (0.19, radius),
            (0.97, knurl_offset),
            (1.08, 1.98),
            (1.28, 1.98),
            (1.38, knurl_offset),
            (2.18, radius),
            (2.48, 2.0),
            (2.52, 1.95),
            (2.92, 1.95),
            (3, 1.86),
            (3, 1.24),
        ],
        90,
    )


def join(objs, name):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objs:
        parts.remove(obj)
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    offset = displacement[objs[0].name]
    bpy.ops.object.join()
    result = bpy.context.object
    result.name = name
    displacement[name] = offset
    parts.append(result)
    return result


bezel_motion = (0, 0, 112)
board_motion = (0, 0, 48)
plate_motion = (0, 0, 0)
lid_motion = (0, 0, -74)
insert_motion = (0, 0, -22)
battery_motion = (0, 0, -37)
transform = translate((0, 0, 4.6)) @ Matrix.Rotation(pi, 4, "X")
bezel = import_part("P026 bezel", SOURCE / "P026-bezel-body.stl", blue, "bezel", bezel_motion, transform)
stripe = import_part("P014 orange inlay", SOURCE / "P014-bezel-pinstripe.stl", orange, "bezel", bezel_motion, transform)
join([bezel, stripe], "P026 bezel and pinstripe")
plate = import_part("P025 battery fence plate", SOURCE / "P025-plate.stl", blue, "plate", plate_motion)
lid = import_part("P024 twist-lock lid", SOURCE / "P024-lid.stl", orange, "lid", lid_motion, translate((0, 0, -21)))
slider = import_part("Power slider", SOURCE / "puck_slider.stl", blue, "slider", (28, 1, 38), translate((35.5, -7.3, -5.6)))
board_parts = [
    import_part(name, staging / (name + ".stl"), material, "board", board_motion)
    for name, material in [("pcb", pcb), ("spacer", spacer), ("glass", glass), ("standoffs", brass), ("ports", steel), ("j1", j1), ("switch", dark)]
]
segments = 128
vertices = [(0, 0, 3.44)] + [(26.7 * cos(tau * i / segments), 26.7 * sin(tau * i / segments), 3.44) for i in range(segments)]
screen = new_mesh("Active LCD", vertices, [(0, i + 1, (i + 1) % segments + 1) for i in range(segments)])
uv = screen.data.uv_layers.new(name="Display UV")
for loop in screen.data.loops:
    x, y, z = vertices[loop.vertex_index]
    uv.data[loop.index].uv = (0.5 + x / 53.4, 0.5 + y / 53.4)
lcd = material_for("Porthole launcher", "FFFFFF", 0, 0.42)
image = bpy.data.images.load(str((SOURCE.parents[2] / "site/images/screen.png").resolve()))
image.pack()
texture = lcd.node_tree.nodes.new("ShaderNodeTexImage")
texture.image = image
texture.interpolation = "Closest"
uv_node = lcd.node_tree.nodes.new("ShaderNodeUVMap")
uv_node.uv_map = "Display UV"
lcd.node_tree.links.new(uv_node.outputs["UV"], texture.inputs["Vector"])
shader = lcd.node_tree.nodes.get("Principled BSDF")
lcd.node_tree.links.new(texture.outputs["Color"], shader.inputs["Base Color"])
lcd.node_tree.links.new(texture.outputs["Color"], shader.inputs["Emission Color"])
shader.inputs["Emission Strength"].default_value = 0.24
register(screen, "Active LCD", lcd, "board", board_motion, shade=False)
board_parts.append(screen)
board = join(board_parts, "Waveshare ESP32-S3 display reference")
board.data.uv_layers.active = board.data.uv_layers.get("Display UV")
board.data.uv_layers.active.active_render = True
battery = import_part("LP103454 battery envelope", staging / "pouch.stl", foil, "battery", battery_motion)
for i, angle in enumerate((90, 190, 335), 1):
    a = math.radians(angle)
    x, y = 33.7 * cos(a), 33.7 * sin(a)
    register(insert("insert"), "M3 brass insert " + str(i), brass, "insert", insert_motion, translate((x, y, -16)))
    register(screw("screw", 6, 1.5, 1.5, 8, 0.5, 2, True), "M3 lid screw " + str(i), steel, "lid-screw", (0, 0, -100), translate((x, y, -20.5)))
    axis = Vector((-cos(a), -sin(a), 0))
    transform = translate((41.6 * cos(a), 41.6 * sin(a), -9.6)) @ Vector((0, 0, 1)).rotation_difference(axis).to_matrix().to_4x4()
    register(screw("M2 case screw", 3.5, 1.8, 1, 7.8, 0.4, 1.5, False), "M2 bezel screw " + str(i), dark, "bezel-screw", (23 * cos(a), 23 * sin(a), 50), transform)
for i, (x, y) in enumerate([(29.5, 13.6), (-29.5, 13.6), (18, -27.05), (-18, -27.05)], 1):
    register(screw("board screw", 3.8, 0.9, 1, 4, 0.4, 1.3, True), "M2 board screw " + str(i), steel, "board-screw", (0, 0, -12), translate((x, y, -7.6)))


def explode(value):
    for obj in parts:
        obj.location = displacement[obj.name] * value


explode(0)
bpy.ops.object.select_all(action="DESELECT")
for obj in parts:
    obj.select_set(True)
path = staging / "raw.glb"
bpy.ops.export_scene.gltf(
    filepath=str(path.resolve()),
    export_format="GLB",
    use_selection=True,
    export_extras=True,
    export_animations=False,
    export_yup=True,
    export_cameras=False,
    export_lights=False,
)
scene.render.engine = "CYCLES"
scene.cycles.samples = 18
scene.cycles.use_denoising = True
scene.cycles.max_bounces = 6
scene.world = bpy.data.worlds.new("Softbox studio")
if scene.world.node_tree is None:
    scene.world.use_nodes = True
scene.world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.85, 0.9, 1, 1)
scene.world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.27
scene.view_settings.view_transform = "Standard"
scene.view_settings.look = "None"
scene.view_settings.exposure = -0.17
scene.render.image_settings.file_format = "PNG"


def area(name, pos, energy, size, light_color):
    bpy.ops.object.light_add(type="AREA", location=pos)
    light = bpy.context.object
    light.name = name
    light.data.energy = energy * 0.20
    light.data.shape = "DISK"
    light.data.size = size
    light.data.color = light_color
    light.rotation_euler = (-light.location).to_track_quat("-Z", "Y").to_euler()


area("Silk key", (0.08, -0.10, 0.19), 1.75, 0.14, (1, 0.92, 0.81))
area("Strip reflection", (-0.13, 0.07, 0.11), 2.4, 0.11, (0.76, 0.87, 1))
area("Low softbox", (0.10, 0.07, -0.08), 1.65, 0.095, (1, 0.91, 0.74))
area("Camera fill", (-0.04, -0.20, -0.08), 1.35, 0.12, (0.84, 0.92, 1))
scene.render.film_transparent = True
bpy.ops.object.camera_add()
camera = bpy.context.object
camera.data.type = "ORTHO"
camera.data.clip_start = 0.001
camera.data.clip_end = 4
scene.camera = camera


def shoot(label, direction, roll, value, include, size):
    explode(value)
    visible = []
    for obj in parts:
        obj.hide_render = obj["role"] not in include
        if not obj.hide_render:
            visible.append(obj)
    scene.render.resolution_x, scene.render.resolution_y = size
    scene.render.resolution_percentage = 100
    view_direction = Vector(direction).normalized()
    camera.rotation_mode = "QUATERNION"
    rotation = (-view_direction).to_track_quat("-Z", "Y") @ Quaternion((0, 0, 1), math.radians(roll))
    camera.rotation_quaternion = rotation
    bpy.context.view_layer.update()
    # Fit actual visible vertices in the camera plane, independent of their local pivot.
    inverse_rotation = rotation.inverted()
    points = [inverse_rotation @ (obj.matrix_world @ v.co) for obj in visible for v in obj.data.vertices]
    xs = [p.x for p in points]
    ys = [p.y for p in points]
    zs = [p.z for p in points]
    mid = Vector(((min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2, (min(zs) + max(zs)) / 2))
    target = rotation @ mid
    camera.location = target + view_direction * 0.55
    camera.data.ortho_scale = max((max(xs) - min(xs)) * 1.12, (max(ys) - min(ys)) * size[0] / size[1] * 1.12)
    print("FRAME", label, tuple(target), camera.data.ortho_scale, tuple(view_direction), roll, flush=True)
    scene.render.filepath = str((staging / (label + ".png")).resolve())
    bpy.ops.render.render(write_still=True)


shoot("hero", (0.75, -1, 0.71), -60, 0.62, {obj["role"] for obj in parts}, (1500, 940))
shoot("detail", (-0.36, -0.78, -1.50), -28, 0.37, {"plate", "insert"}, (1160, 780))
shoot("far-side", (0, 1, 0.15), 0, 0, {obj["role"] for obj in parts}, (1300, 560))
