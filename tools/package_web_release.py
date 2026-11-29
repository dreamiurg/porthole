"""Publishable browser files for a Porthole version. dist/ already contains the matching factory image."""

import hashlib
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path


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
    (dist / "porthole-web.json").write_text(json.dumps(manifest, indent=2) + "\n")


if __name__ == "__main__":
    source, release, destination = sys.argv[1:]
    package(Path(source), release, Path(destination))
