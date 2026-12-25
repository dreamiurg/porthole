"""Publishable browser files for a Porthole version. dist/ already contains the matching factory image."""

import hashlib
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path


def island(root: Path) -> dict:
    """The Wrong Island's pictures this build expects. A website joins the parts and serves them in pieces."""
    source = (root / "apps/porthole/os/island_parts.h").read_text()
    piece = re.search(r"PIECE = (\d+);", (root / "apps/porthole/os/island_stream.h").read_text())
    table = re.search(r"assets::Part parts\[\] = \{(.*?)\n\};", source, re.S)
    tag = re.search(r'RELEASE_TAG\[\] = "([^"]+)"', source)
    pack = re.search(r"assets::Blob combined\{PACK_ID, PACK_BYTES, \{([^}]+)\}", source)
    total = re.search(r"PACK_BYTES = (\d+);", source)
    if not (piece and table and tag and pack and total):
        raise ValueError("cannot read the art pack from island_parts.h")
    parts = re.findall(r'^  \{\{"([0-9a-f]{16})", (\d+), \{', table[1], re.M)
    if sum(int(size) for _, size in parts) != int(total[1]):
        raise ValueError("the art pack's parts do not add up")
    digest = bytes(int(byte, 16) for byte in pack[1].replace(" ", "").replace("\n", "").split(",")).hex()
    return {"release": tag[1], "sha256": digest, "parts": [name for name, _ in parts], "piece": int(piece[1])}


def package(root: Path, version: str, dist: Path) -> None:
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version):
        raise ValueError(f"invalid release version {version!r}")
    commit = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    name = f"porthole-{version}"
    factory = dist / f"{name}-factory.bin"
    with factory.open("rb") as stream:
        if stream.read(1) != b"\xe9":
            raise ValueError(f"missing ESP image header in {factory}")
    web = root / "apps/porthole/build/web"
    with (web / "porthole.wasm").open("rb") as stream:
        if stream.read(8) != b"\0asm\x01\0\0\0":
            raise ValueError("missing WebAssembly header")
    files = {"factory.bin": factory}
    for ext in ("js", "wasm"):
        bundled = web / f"porthole.{ext}"
        if not bundled.stat().st_size:
            raise ValueError(f"empty {bundled}")
        output = dist / f"{name}.{ext}"
        shutil.copyfile(bundled, output)
        files[bundled.name] = output
    manifest = {
        "schema": 1,
        "version": version,
        "commit": commit,
        "files": {key: {"name": file.name, "sha256": hashlib.sha256(file.read_bytes()).hexdigest()} for key, file in files.items()},
    }
    if (root / "apps/porthole/os/island_stream.h").exists():  # a backfilled older version cannot fetch pictures
        manifest["island"] = island(root)
    (dist / "porthole-web.json").write_text(json.dumps(manifest, indent=2) + "\n")


if __name__ == "__main__":
    source, release, destination = sys.argv[1:]
    package(Path(source), release, Path(destination))
