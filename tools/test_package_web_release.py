#!/usr/bin/env python3
"""Self-check for tools/package_web_release.py. Run: python3 tools/test_package_web_release.py"""

import tempfile
from pathlib import Path

import package_web_release as web

ROOT = Path(__file__).resolve().parents[1]
OS = Path("apps/porthole/os")

pack = web.island(ROOT)
assert pack["release"] == f"island-parts-{pack['sha256'][:16]}", "the release is named after the whole pack"
assert len(pack["sha256"]) == 64 and pack["parts"] and pack["piece"] == 65536, pack

with tempfile.TemporaryDirectory() as tmp:
    fake = Path(tmp) / OS
    fake.mkdir(parents=True)
    for name in ("island_stream.h", "island_parts.h"):
        (fake / name).write_text((ROOT / OS / name).read_text())
    table = fake / "island_parts.h"
    table.write_text(table.read_text().replace(f'"{pack["parts"][1]}", ', f'"{pack["parts"][1]}", 1', 1))
    try:
        web.island(Path(tmp))
    except ValueError as error:
        assert "add up" in str(error)
    else:
        raise AssertionError("a changed part table must not be published")
print("ok")
