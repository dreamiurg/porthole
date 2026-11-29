"""Engrave the socket floors of the production wheels.

uv run --with manifold3d --with matplotlib --with trimesh python hardware/steering-wheel/source/mark_wheels.py

The archived two-plate project supplies layout and print settings. The
unmarked P018 project and V9 STL supply the geometry.
"""

from pathlib import Path
from tempfile import NamedTemporaryFile
from xml.etree import ElementTree as ET
from zipfile import ZipFile

import manifold3d as md
import numpy as np
import trimesh
from matplotlib.font_manager import FontProperties
from matplotlib.textpath import TextPath

SOURCE = Path(__file__).resolve().parent
PROJECT = SOURCE.parent / "Porthole-Steering-Wheel-H2D.3mf"
STOCK_PROJECT = SOURCE.parent / "archive/p018-v9" / PROJECT.name
CONFIG = "Metadata/model_settings.config"
MODEL = "3D/3dmodel.model"
KID = "3D/Objects/object_1.model"
ADULT = "3D/Objects/object_2.model"
DEPTH = 0.60


def solid(vertices, faces):
    shape = md.Manifold(md.Mesh64(np.asarray(vertices, dtype=float), np.asarray(faces, dtype=np.uint64)))
    if shape.status() != md.Error.NoError:
        raise ValueError(f"Wheel geometry is not manifold: {shape.status()}")
    return shape


def read_kid():
    with ZipFile(SOURCE / "P018-upright-H2D.3mf") as project:
        doc = ET.fromstring(project.read(KID)).find(".//{*}object[@id='1']")
        component = ET.fromstring(project.read(MODEL)).find(".//{*}component[@objectid='1']")
    xyz = [[float(p.get(k)) for k in ("x", "y", "z")] for p in doc.findall(".//{*}vertex")]
    faces = [[int(t.get(k)) for k in ("v1", "v2", "v3")] for t in doc.findall(".//{*}triangle")]
    placement = [float(t) for t in component.get("transform").split()]
    assert placement[:9] == [1, 0, 0, 0, 1, 0, 0, 0, 1]
    # Upright print to driving orientation, with the lower crossbar at Y = -56.5.
    return solid(xyz, faces).translate(placement[9:]).rotate((-90, 0, 0)).translate((0, -56.5, 0))


def read_adult():
    stock = trimesh.load_mesh(SOURCE.parent / "archive/adult/v9/front.stl", process=False)
    xyz, inverse = np.unique(stock.vertices, axis=0, return_inverse=True)
    return solid(xyz, inverse[stock.faces])


def text_cut(word, size, cy, floor):
    # Sample Beziers at 16x scale before flattening, for smooth 0.4 mm nozzle outlines.
    prop = FontProperties(family="DejaVu Sans", weight="bold")
    path = TextPath((0, 0), word, size=size * 16, prop=prop)
    outlines = [p / 16 for p in path.to_polygons()]
    profile = md.CrossSection(outlines, md.FillRule.EvenOdd)
    x0, y0, x1, y1 = profile.bounds()
    return profile.extrude(DEPTH + 0.3).translate((-(x0 + x1) / 2, cy - (y0 + y1) / 2, floor - DEPTH))


def mark(body, code, floor):
    if code == "P027":
        # P016 is recessed into the flat inner floor. P018 is on the rear face.
        # Fill only each measured text rectangle, to the adjacent original planes.
        front, rear = [hit.position[2] for hit in body.ray_cast((7, 0, 20), (7, 0, -30))]
        assert abs(front - floor) < 0.00001 and abs(rear + 14.6) < 0.00001
        body += md.Manifold.cube((12, 5, 0.43)).translate((-5.8, -1.5, front - 0.43))
        body += md.Manifold.cube((12, 5, 0.4)).translate((-6, -11.2, rear))
    body -= text_cut("porthole.games", 6.0, 3.4, floor)
    body -= text_cut(code, 4.8, -4.4, floor)
    assert body.status() == md.Error.NoError and sum(piece.volume() > 0 for piece in body.decompose()) == 1
    return body


def mesh_xml(shape):
    mesh = shape.to_mesh64()
    xyz = "".join(f'<vertex x="{x:.10g}" y="{y:.10g}" z="{z:.10g}"/>\n' for x, y, z in mesh.vert_properties[:, :3])
    faces = "".join(f'<triangle v1="{a}" v2="{b}" v3="{c}"/>\n' for a, b, c in mesh.tri_verts)
    return f"<mesh><vertices>\n{xyz}</vertices><triangles>\n{faces}</triangles></mesh>".encode()


def update_body(archive, settings, path, body, code):
    # Both target objects are first in their model files. Leave the kids' grip
    # meshes byte-identical, including Bambu's volume/material assignments.
    src = archive.read(path)
    target = "1" if path == KID else "5"
    meta = settings.find(f"./object/part[@id='{target}']")
    offset = [float(meta.find(f"./metadata[@key='source_offset_{k}']").get("value")) for k in "xyz"]
    body = body.translate([-v for v in offset])
    assert ET.fromstring(src).find(".//{*}object").get("id") == target
    start, end = src.index(b"<mesh>"), src.index(b"</mesh>") + len(b"</mesh>")
    meta.find("./metadata[@key='name']").set("value", f"{code} body" if path == KID else f"{code} front")
    if path == KID:
        meta.find("./metadata[@key='source_file']").set("value", "P027-body.stl")
    meta.find("mesh_stat").set("face_count", str(body.num_tri()))
    return src[:start] + mesh_xml(body) + src[end:]


def build():
    kid = mark(read_kid(), "P027", -12).translate((0, 56.5, 0)).rotate((90, 0, 0))
    adult = mark(read_adult(), "P028", 4)
    mesh = adult.to_mesh64()
    trimesh.Trimesh(mesh.vert_properties[:, :3], mesh.tri_verts, process=False).export(SOURCE / "adult/front.stl")
    with ZipFile(STOCK_PROJECT) as src, NamedTemporaryFile(dir=PROJECT.parent, delete=False) as tmp:
        settings = ET.fromstring(src.read(CONFIG))
        changes = {KID: update_body(src, settings, KID, kid, "P027"), ADULT: update_body(src, settings, ADULT, adult, "P028")}
        for obj in settings.findall("object"):
            count = sum(int(m.get("face_count")) for m in obj.findall("./part/mesh_stat"))
            obj.find("./metadata[@face_count]").set("face_count", str(count))
        changes[CONFIG] = ET.tostring(settings, encoding="utf-8", xml_declaration=True)
        with ZipFile(tmp, "w") as dest:
            for entry in src.infolist():
                dest.writestr(entry, changes[entry.filename] if entry.filename in changes else src.read(entry))
    output = Path(tmp.name)
    output.chmod(PROJECT.stat().st_mode & 0o777)
    output.replace(PROJECT)


if __name__ == "__main__":
    build()
