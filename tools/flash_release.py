#!/usr/bin/env python3
"""Put a published Porthole release on a board over USB and keep every save. Run by `make flash-release`.

    flash_release.py [VER] [PORT]    VER: beta (default), stable, or x.y.z; PORT found on its own if empty

A dev build never updates itself; this returns a board to the release channel after bench work. It downloads
porthole-<ver>-web.zip, checks the four expected parts against the installed flash layout,
then backs up nvs and nvs2 and refuses a release older than the board
(safe_flash.py; ALLOW_OLDER=1 overrides), then writes each part at its offset with esptool write_flash. Nothing is
erased. A release from before nvs2 (the second save store, in the coredump partition's upper half) put on with
ALLOW_OLDER=1 erases nvs2 at its first boot: its telemetry log takes the whole partition. Restore nvs2's copy after
going back to a newer release (safe_flash.py says how).
"""

import json
import os
import subprocess
import sys
import zipfile
from collections.abc import Callable
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import safe_flash as sf  # noqa: E402
from ota_size import OTA_SLOT_BYTES  # noqa: E402

RELEASES = "https://github.com/dreamiurg/porthole/releases"
CHANNELS = {"beta": "download/porthole-beta", "stable": "latest/download"}
PARTS = {"bootloader.bin": 0x0, "partitions.bin": 0x8000, "boot_app0.bin": 0xE000, "firmware.bin": 0x10000}
CAPACITY = {
    "bootloader.bin": PARTS["partitions.bin"] - PARTS["bootloader.bin"],
    "partitions.bin": sf.NVS_OFFSET - PARTS["partitions.bin"],
    "boot_app0.bin": PARTS["firmware.bin"] - PARTS["boot_app0.bin"],
    "firmware.bin": OTA_SLOT_BYTES,
}
CACHE = sf.BACKUPS.parent / "releases"  # local/, gitignored


def fetch(url: str) -> bytes:
    r = subprocess.run(["curl", "-fsSL", "--proto", "=https", "--max-time", "300", url], capture_output=True)
    if r.returncode:
        sys.exit(f"flash_release: download failed: {url}\n{r.stderr.decode()}Nothing flashed.")
    return r.stdout


def resolve(ver: str, get: Callable[[str], bytes]) -> str:
    """x.y.z for a channel name or a version; exits on anything else."""
    if ver in CHANNELS:
        ver = get(f"{RELEASES}/{CHANNELS[ver]}/porthole-version.txt").decode().strip()
    if not sf.version(ver):
        sys.exit(f"flash_release: {ver!r} is not beta, stable or a version like 0.45.10. Nothing flashed.")
    return ver


def check_parts(zf: zipfile.ZipFile) -> list[tuple[int, str]]:
    """Check the manifest and uncompressed flash ranges before extracting any part."""
    files = sorted(info.filename for info in zf.infolist() if not info.is_dir())
    if files != sorted([*PARTS, "parts.json"]):
        sys.exit("flash_release: unexpected parts.json or archive members. Nothing flashed.")
    listed = json.loads(zf.read("parts.json"))
    found = {p["path"]: p["offset"] for p in listed}
    if len(listed) != len(PARTS) or found != PARTS:
        sys.exit(f"flash_release: unexpected parts.json {listed}; expected {PARTS}. Nothing flashed.")
    for name, limit in CAPACITY.items():
        size = zf.getinfo(name).file_size
        if not 0 < size <= limit:
            sys.exit(f"flash_release: {name} has {size:,} bytes, expected 1 to {limit:,}. Nothing flashed.")
    return sorted((offset, name) for name, offset in PARTS.items())


def download(ver: str, get: Callable[[str], bytes]) -> tuple[Path, list[tuple[int, str]]]:
    folder = CACHE / ver
    archive = folder / f"porthole-{ver}-web.zip"
    source = archive
    if not archive.exists():
        folder.mkdir(parents=True, exist_ok=True)
        source = archive.with_suffix(".part")
        source.write_bytes(get(f"{RELEASES}/download/porthole-v{ver}/{archive.name}"))
    with zipfile.ZipFile(source) as zf:
        parts = check_parts(zf)
        for _, name in parts:
            zf.extract(name, folder)  # only the four fixed names: nothing lands outside folder
    if source != archive:
        source.rename(archive)  # a failed validation or extraction must not poison retries
    return folder, parts


def write_cmd(port: str, folder: Path, parts: list[tuple[int, str]]) -> list[str]:
    cmd = [*sf.esptool_cmd(port), "-b", "921600", "write_flash"]  # upload_speed in apps/porthole/platformio.ini
    for offset, name in parts:
        cmd += [hex(offset), str(folder / name)]
    return cmd


def main(argv: list[str], get: Callable[[str], bytes] = fetch) -> None:
    ver, port = (*argv, "", "")[:2]
    ver = resolve(ver or "beta", get)
    folder, parts = download(ver, get)
    sf.RERUN = f"make -C apps/porthole flash-release VER={ver}" + (f" PORT={port}" if port else "")
    print(f"flash_release: porthole {ver}, parts checked: {', '.join(f'{n}@{o:#x}' for o, n in parts)}", flush=True)
    port = sf.backup_and_check(port, release=ver)
    cmd = write_cmd(port, folder, parts)
    os.execvp(cmd[0], cmd)


if __name__ == "__main__":
    main(sys.argv[1:])
