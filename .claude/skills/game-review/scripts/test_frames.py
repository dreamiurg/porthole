"""Run the frame packer through its CLI, including the -- separator."""

import hashlib
import json
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory


def run(*args: str | Path, error: str = "") -> None:
    result = subprocess.run([sys.executable, "-W", "error", Path(__file__).with_name("frames.py"), *args], capture_output=True, text=True)
    if error:
        assert result.returncode and error in result.stderr, result
    else:
        assert result.returncode == 0, result


with TemporaryDirectory() as tmp:
    root = Path(tmp)
    out, build = root / "route", root / "sim"
    first, second = root / "zoom.BMP", root / "answer.png"
    build.write_bytes(b"game")
    # Only signatures matter here. The packer never decodes pixels.
    first.write_bytes(b"BM" + bytes(20))
    second.write_bytes(b"\x89PNG\r\n\x1a\n" + bytes(20))
    pack = ("pack", out, "--build", build, "--")
    check = ("check", out, "--build", build)
    run(*pack, error="error:")
    run(*pack, first, build, error="expected a PNG")
    invalid = root / "notes.png"
    invalid.write_bytes(b"notes")
    run(*pack, invalid, error="wrong image header")
    run(*pack, first, second, second)
    run(*pack, second, error="File exists")
    run(*check)

    frames = sorted((out / "frames").iterdir())
    assert [p.name for p in frames] == ["001.bmp", "002.png", "003.png"]
    assert [p.read_bytes() for p in frames] == [first.read_bytes(), second.read_bytes(), second.read_bytes()]
    manifest = out / "manifest.json"
    saved = json.loads(manifest.read_bytes())
    assert tmp not in manifest.read_text(encoding="utf-8")
    assert [f["source"] for f in saved["frames"]] == [first.name, second.name, second.name]
    assert saved["build_sha256"] == hashlib.sha256(build.read_bytes()).hexdigest()

    # A new asset pack can change the entire game without a change in the executable.
    route, art, text = root / "external", root / "art.bin", root / "text.bin"
    art.write_bytes(b"images")
    text.write_bytes(b"dialogue")
    assets = ("--asset", art, "--asset", text)
    run("pack", route, "--build", build, *assets, "--", first)
    verify = ("check", route, "--build", build)
    run(*verify, *assets)
    run(*verify, error="external assets differ")
    run(*verify, "--asset", text, "--asset", art, error="external assets differ")
    art.write_bytes(b"revised")
    run(*verify, *assets, error="external assets differ")

    # Older manifests predate the optional assets list.
    saved.pop("asset_sha256")
    manifest.write_text(json.dumps(saved), encoding="utf-8")
    run(*check)
    build.write_bytes(b"next")
    run(*check, error="build differs")
    build.write_bytes(b"game")
    frames[0].write_bytes(second.read_bytes())
    run(*check, error="frame 1 differs")
    frames[0].write_bytes(first.read_bytes())
    extra = out / "frames" / "spoiler.txt"
    extra.write_text("hint", encoding="utf-8")
    run(*check, error="frame count")
    extra.unlink()
    saved["frames"].reverse()
    manifest.write_text(json.dumps(saved), encoding="utf-8")
    run(*check, error="wrong filename or order")
    frames[-1].unlink()
    run(*check, error="frame count")
print("frames self-check passed")
