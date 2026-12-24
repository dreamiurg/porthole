#!/usr/bin/env python3
"""Self-check for tools/flash_release.py with a fake download and a fake port. Run: python3 tools/test_flash_release.py"""

import io
import json
import sys
import tempfile
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import flash_release as fr  # noqa: E402
import ota_size  # noqa: E402

BETA = f"{fr.RELEASES}/download/porthole-beta/porthole-version.txt"
STABLE = f"{fr.RELEASES}/latest/download/porthole-version.txt"
ZIP = f"{fr.RELEASES}/download/porthole-v0.45.10/porthole-0.45.10-web.zip"
SIZES = {"bootloader.bin": 20112, "partitions.bin": 3072, "boot_app0.bin": 8192, "firmware.bin": 6525168}


def web_zip(parts: list[dict], sizes: dict[str, int] | None = None) -> bytes:
    """A web.zip as the release workflow builds it (platform/factory_image.py)."""
    if sizes is None:
        sizes = SIZES
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w") as zf:
        zf.writestr("parts.json", json.dumps(parts))
        for name in dict.fromkeys(p["path"] for p in parts):
            zf.writestr(name, b"\xe9" * sizes.get(name, 16))
    return out.getvalue()


def refused(fn, *args) -> str:
    try:
        fn(*args)
    except SystemExit as e:
        return str(e.code)
    raise AssertionError(f"{fn.__name__}{args} did not refuse")


GOOD = [{"path": n, "offset": o} for n, o in fr.PARTS.items()]
served = {BETA: b"0.45.10\n", STABLE: b"0.45.0\n", ZIP: web_zip(GOOD)}
asked: list[str] = []


def get(url: str) -> bytes:
    asked.append(url)
    return served[url]


# Version resolution.
assert fr.resolve("beta", get) == "0.45.10" and fr.resolve("stable", get) == "0.45.0"
assert fr.resolve("0.44.3", get) == "0.44.3"
assert "not beta" in refused(fr.resolve, "dev", get) and "not beta" in refused(fr.resolve, "0.45", get)

# The parts check: the real layout passes; a missing part, a moved one, an extra one or one reaching nvs is refused.
with zipfile.ZipFile(io.BytesIO(web_zip(GOOD))) as zf:
    assert fr.check_parts(zf) == [(0x0, "bootloader.bin"), (0x8000, "partitions.bin"), (0xE000, "boot_app0.bin"), (0x10000, "firmware.bin")]
bad = [
    GOOD[1:],
    [*GOOD[:3], {"path": "firmware.bin", "offset": 0x9000}],
    [*GOOD, {"path": "nvs.bin", "offset": 0x9000}],
    [*GOOD, GOOD[0]],
]
for parts in bad:
    with zipfile.ZipFile(io.BytesIO(web_zip(parts))) as zf:
        assert "unexpected parts.json" in refused(fr.check_parts, zf), parts

# Exact boundaries from the installed layout. An extra byte enters the next part, nvs or the other OTA slot.
limits = {"bootloader.bin": 0x8000, "partitions.bin": 0x1000, "boot_app0.bin": 0x2000, "firmware.bin": 0x7F0000}
ota_size.check_size(limits["firmware.bin"])
for bad_size in (0, limits["firmware.bin"] + 1):
    assert "Cannot install" in refused(ota_size.check_size, bad_size)
with zipfile.ZipFile(io.BytesIO(web_zip(GOOD, limits))) as zf:
    assert len(fr.check_parts(zf)) == 4
for name, limit in limits.items():
    for size in (0, limit + 1):
        with zipfile.ZipFile(io.BytesIO(web_zip(GOOD, {name: size}))) as zf:
            assert name in refused(fr.check_parts, zf)

extra = io.BytesIO(web_zip(GOOD, {}))
with zipfile.ZipFile(extra, "a") as zf:
    zf.writestr("empty/", b"")
    assert len(fr.check_parts(zf)) == 4
    zf.writestr("other.bin", b"extra")
with zipfile.ZipFile(extra) as zf:
    assert "unexpected" in refused(fr.check_parts, zf)

# The whole run on a fake port: downloads the beta's web.zip, backs up with the release as the guard, writes 4 parts.
with tempfile.TemporaryDirectory() as tmp:
    fr.CACHE = Path(tmp)
    guarded: list[tuple[str, str | None]] = []
    ran: list[list[str]] = []

    def fake_guard(port: str, release: str | None = None) -> str:
        guarded.append((port, release))
        return "/dev/fake"

    def fake_exec(file: str, cmd: list[str]) -> None:
        ran.append(cmd)

    fr.sf.backup_and_check = fake_guard
    fr.os.execvp = fake_exec
    folder = Path(tmp) / "0.45.10"
    bad_zip = web_zip(GOOD, {"firmware.bin": limits["firmware.bin"] + 1})
    assert "firmware.bin" in refused(fr.main, ["0.45.10", ""], lambda url: bad_zip)
    assert not guarded and not ran and not list(folder.glob("*.bin"))
    fr.main(["beta", ""], get)
    assert asked[-2:] == [BETA, ZIP], asked
    assert guarded == [("", "0.45.10")]
    esptool = ["pio", "pkg", "exec", "-p", "tool-esptoolpy", "--", "esptool.py", "--chip", "esp32s3", "-p", "/dev/fake"]
    assert ran == [
        [*esptool, "-b", "921600", "write_flash"]
        + ["0x0", str(folder / "bootloader.bin"), "0x8000", str(folder / "partitions.bin")]
        + ["0xe000", str(folder / "boot_app0.bin"), "0x10000", str(folder / "firmware.bin")]
    ], ran
    assert "erase" not in " ".join(ran[0]) and "0x9000" not in ran[0]
    assert (folder / "firmware.bin").stat().st_size == SIZES["firmware.bin"]
    # A second run uses the cached zip, and a named port and version pass straight through.
    before = len(asked)
    fr.main(["0.45.10", "/dev/ttyACM0"], get)
    assert len(asked) == before and guarded[-1] == ("/dev/ttyACM0", "0.45.10")
    assert fr.sf.RERUN == "make -C apps/porthole flash-release VER=0.45.10 PORT=/dev/ttyACM0"

    # A board that stops answering after the backup: the guard exits, and nothing is written.
    def silent_guard(port: str, release: str | None = None) -> str:
        sys.exit("the board stopped answering")

    fr.sf.backup_and_check = silent_guard
    writes = len(ran)
    assert "stopped answering" in refused(fr.main, ["beta", ""], get)
    assert len(ran) == writes and fr.sf.RERUN == "make -C apps/porthole flash-release VER=0.45.10"
print("flash_release self-check passed")
