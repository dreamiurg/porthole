"""Regenerate the hardware page's GLB and three rendered views from the current print kit.

Use the project CAD Python environment (build123d, text-to-cad, Pillow and NumPy)
and Blender 5.3. From any directory, run:

    python <repo>/hardware/puck/source/render_p025.py --blender /path/to/blender

The board and bare pouch illustrate their mechanical envelopes. Screw threads,
drive sockets and knurls illustrate the specified hardware. To change the
display, replace site/images/screen.png. Lighting and poses are in render_p025_blender.py.
"""

import argparse
import json
import struct
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

import build123d as bd
import numpy as np
from PIL import Image
from puck_v1 import GLASS_R, GLASS_TOP, J1, LEVER_YC, STANDOFF_Z, STANDOFFS, USB, USB_Z, box, cyl, radial_box

CASE = Path(__file__).resolve().parents[1]
SITE = CASE.parents[1] / "site"
# Largest closed part coordinate is 45 mm. Signed 16-bit grid gives a <1 μm rounding error.
QUANTIZATION_RANGE_M = 0.064


def export_electronics(directory):
    """Separate board_ref surfaces for material assignment and connector openings."""
    pieces = {
        "pcb": cyl(35.5, -2.1, -0.5) & box(0, -3, 0, 66, 74, 20),
        "spacer": cyl(35.5, -0.5, 1.2) & box(0, -3, 0, 65, 73, 20),
        "glass": cyl(GLASS_R, 1.2, GLASS_TOP),
        "standoffs": bd.Compound([cyl(1.75, STANDOFF_Z, -2.1, x, y) - cyl(0.85, STANDOFF_Z - 0.1, -3.0, x, y) for x, y in STANDOFFS]),
        "ports": bd.Compound([radial_box(33, a, USB_Z, 7.6, 8.94, 3.26) - radial_box(35.17, a, USB_Z, 5, 7.8, 2.1) for a in USB.values()]),
        "j1": box(*J1, -3.7, 7.6, 5.2, 3.4) - box(J1[0], J1[1] + 0.4, -4.9, 5.9, 3.0, 1.9),
        "switch": box(30.95, LEVER_YC, -2.75, 3.1, 9, 2.7),
    }
    pouch = box(0, 1.2, -13.45, 34.5, 56.0, 10.3)
    pieces["pouch"] = bd.fillet(pouch.edges(), 1.0)
    for name, shape in pieces.items():
        bd.export_stl(shape, directory / f"{name}.stl", tolerance=0.015)


def quantize_attribute(kind, values, accessor):
    """Use WebGL's normalized vertex formats; VEC3 rows need 4-byte alignment."""
    if kind == "TEXCOORD_0":
        assert values.min() >= 0 and values.max() <= 1
        accessor.update(componentType=5123, normalized=True)
        return np.rint(values * 65535).astype("<u2")
    if kind == "POSITION":
        assert np.abs(values).max() < QUANTIZATION_RANGE_M
        quantized = np.rint(values * 32767 / QUANTIZATION_RANGE_M).astype("<i2")
        accessor.update(componentType=5122, normalized=True, min=quantized.min(axis=0).tolist(), max=quantized.max(axis=0).tolist())
        assert np.abs(values - quantized.astype(float) * QUANTIZATION_RANGE_M / 32767).max() < 0.00000101
    else:
        assert kind == "NORMAL"
        quantized = np.rint(np.clip(values, -1, 1) * 127).astype("i1")
        accessor.update(componentType=5120, normalized=True)
    padded = np.zeros((len(values), 4), dtype=quantized.dtype)
    padded[:, :3] = quantized
    return padded


def pack_model(source, destination):
    """Pack the static Blender GLB with KHR_mesh_quantization; preserve root node extras and texture."""
    raw = source.read_bytes()
    json_length = struct.unpack_from("<I", raw, 12)[0]
    model = json.loads(raw[20 : 20 + json_length])
    binary = memoryview(raw)[28 + json_length :]
    views = model["bufferViews"]
    blocks = [binary[v.get("byteOffset", 0) : v.get("byteOffset", 0) + v["byteLength"]] for v in views]
    attributes = {index: kind for mesh in model["meshes"] for primitive in mesh["primitives"] for kind, index in primitive["attributes"].items()}
    for index, kind in attributes.items():
        if kind not in {"POSITION", "NORMAL", "TEXCOORD_0"}:
            continue
        accessor = model["accessors"][index]
        view = accessor["bufferView"]
        assert accessor["componentType"] == 5126 and not accessor.get("byteOffset")
        assert not views[view].get("byteStride") or views[view]["byteStride"] == 4 * int(accessor["type"][-1])
        values = np.frombuffer(blocks[view], dtype="<f4").reshape(accessor["count"], int(accessor["type"][-1]))
        packed = quantize_attribute(kind, values, accessor)
        blocks[view] = memoryview(packed).cast("B")
        views[view]["byteStride"] = packed.strides[0]
    for node in model["nodes"]:
        assert "mesh" in node and not ({"scale", "matrix", "children"} & node.keys())
        node["scale"] = [QUANTIZATION_RANGE_M] * 3
    data = bytearray()
    for view, block in zip(views, blocks, strict=True):
        data.extend(bytes(-len(data) % 4))
        view.update(byteOffset=len(data), byteLength=len(block))
        data.extend(block)
    data.extend(bytes(-len(data) % 4))
    model["buffers"][0]["byteLength"] = len(data)
    for extensions in ("extensionsUsed", "extensionsRequired"):
        model.setdefault(extensions, []).append("KHR_mesh_quantization")
    metadata = json.dumps(model, separators=(",", ":")).encode()
    metadata += b" " * (-len(metadata) % 4)
    result = struct.pack("<4sIII4s", b"glTF", 2, 28 + len(metadata) + len(data), len(metadata), b"JSON") + metadata + struct.pack("<I4s", len(data), b"BIN\0") + data
    destination.write_bytes(result)


def build(blender):
    with TemporaryDirectory() as temporary:
        staging = Path(temporary)
        export_electronics(staging)
        subprocess.run(
            [blender, "--background", "--factory-startup", "--python-exit-code", "1", "--python", str(Path(__file__).with_name("render_p025_blender.py")), "--", str(staging)],
            check=True,
        )
        pack_model(staging / "raw.glb", CASE / "source/P026-assembled.glb")
        for name, target in (
            ("hero", SITE / "images/puck-hardware-hero.webp"),
            ("detail", SITE / "images/puck-hardware-detail.webp"),
            ("far-side", CASE / "source/P026-far-side.webp"),
        ):
            with Image.open(staging / f"{name}.png") as image:
                background = Image.new("RGB", image.size, "#f0efed")
                background.paste(image, mask=image.getchannel("A"))
                background.save(target, quality=87, method=6)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--blender", default="blender", help="Blender 5.3 executable (default: blender on PATH)")
    build(parser.parse_args().blender)
