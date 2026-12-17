#!/usr/bin/env python3
"""Self-check for tools/safe_flash.py's NVS reader on a hand-built partition. Run: python3 tools/test_safe_flash.py"""

import os
import struct
import sys
import tempfile
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import safe_flash as sf  # noqa: E402

real_esptool = sf.esptool

WRITTEN, ERASED = 2, 0


def entry(ns: int, typ: int, span: int, key: str, data: bytes) -> bytes:
    head, tail = bytes([ns, typ, span, 0]), key.encode().ljust(16, b"\0") + data.ljust(8, b"\xff")
    return head + struct.pack("<I", zlib.crc32(head + tail, 0xFFFFFFFF)) + tail


def page(seq: int, slots: list[tuple[int, bytes]]) -> bytearray:
    """slots: (state, 32-byte entry or a blob's data run); each run fills consecutive slots."""
    p = bytearray(b"\xff" * sf.PAGE)
    struct.pack_into("<II", p, 0, 0xFFFFFFFE, seq)
    i = 0
    for state, raw in slots:
        for k in range(len(raw) // 32 or 1):
            p[32 + (i + k) // 4] &= ~(3 << ((i + k) % 4 * 2)) | (state << ((i + k) % 4 * 2))
        p[64 + i * 32 : 64 + i * 32 + len(raw)] = raw
        i += max(len(raw) // 32, 1)
    return p


def blob(ns: int, key: str, value: bytes) -> bytes:
    body = value.ljust(32, b"\xff")
    return entry(ns, 0x42, 2, key, struct.pack("<H", len(value))) + body


sys_ns = entry(0, 0x01, 1, "sys", b"\x03")
# An older erased "tried" before the live one; a same-named key in another namespace must not be read.
nvs = page(5, [(WRITTEN, sys_ns), (ERASED, blob(3, "tried", b"0.41.2"))])
nvs += page(6, [(WRITTEN, blob(3, "tried", b"0.43.9")), (WRITTEN, blob(4, "tried", b"9.9.9"))])
# "ran" as an NVS string (type 0x21) whose 40 bytes run over two data slots, and a "tried" whose CRC is wrong.
ran = entry(3, 0x21, 3, "ran", struct.pack("<H", 40)) + b"1.2.3".ljust(40, b"x").ljust(64, b"\xff")
damaged = bytearray(blob(3, "tried", b"9.9.9"))
damaged[4] ^= 1
nvs += page(7, [(WRITTEN, ran), (WRITTEN, bytes(damaged))])
nvs += b"\xff" * (sf.NVS_SIZE - len(nvs))

assert sf.nvs_string(bytes(nvs), "sys", "tried") == "0.43.9", sf.nvs_string(bytes(nvs), "sys", "tried")
assert sf.nvs_string(bytes(nvs), "sys", "ran") == "1.2.3".ljust(40, "x")
assert sf.nvs_string(bytes(nvs), "porthole", "tried") is None
assert sf.nvs_string(b"\xff" * sf.NVS_SIZE, "sys", "tried") is None  # an erased partition: nothing to guard
assert sf.version("0.44.10") == (0, 44, 10) and sf.version("0.44.10") > sf.version("0.44.9")  # not text order
assert sf.version("dev") is None and sf.version(None) is None and sf.version("1.2") is None
print("safe_flash self-check passed")

# The guard against a published release (tools/flash_release.py): the board above has downloaded 0.43.9.


def fake_esptool(port: str, *args: str) -> str:
    reads.append(args[-3:-1])
    Path(args[-1]).write_bytes(bytes(nvs) if args[-3] == hex(sf.NVS_OFFSET) else b"\xff" * int(args[-2], 16))
    return "MAC: aa:bb:cc:dd:ee:ff\n"


reads: list[tuple[str, ...]] = []


with tempfile.TemporaryDirectory() as tmp:
    sf.BACKUPS = Path(tmp)
    sf.esptool = fake_esptool
    sf.RETRIES = tuple((0, before) for _, before in sf.RETRIES)
    sf.board_ports = lambda: ["/dev/fake"]
    sf.connects = lambda port, before: True
    assert sf.backup_and_check("/dev/fake", release="0.43.9") == "/dev/fake"
    assert sf.backup_and_check("/dev/fake", release="0.44.0") == "/dev/fake"
    try:
        sf.backup_and_check("/dev/fake", release="0.43.8")
        raise AssertionError("an older release was not refused")
    except SystemExit as e:
        assert "newer than release 0.43.8" in str(e.code), e.code
    os.environ["ALLOW_OLDER"] = "1"
    assert sf.backup_and_check("/dev/fake", release="0.43.8") == "/dev/fake"
    del os.environ["ALLOW_OLDER"]
    assert len(list((Path(tmp) / "aabbccddeeff").glob("nvs-*.bin"))) >= 1  # every run kept a copy
    assert len(list((Path(tmp) / "aabbccddeeff").glob("nvs2-*.bin"))) >= 1  # and of nvs2
    assert set(reads) == {("0x9000", "0x5000"), ("0xff8000", "0x8000")}, reads  # only the two stores are read
print("safe_flash release guard passed")

# After the backup the board must answer again before anything is written (tools/flash_release.py writes next).


def deaf_for(n: int, ports: list[str]):
    """A board that ignores the first n connects, listed under `ports` (a reset can rename its USB port)."""
    tries: list[tuple[str, str]] = []

    def connects(port: str, before: str) -> bool:
        tries.append((port, before))
        return port in ports and len(tries) > n

    sf.connects, sf.board_ports = connects, lambda: ports
    return tries


with tempfile.TemporaryDirectory() as tmp:
    sf.BACKUPS = Path(tmp)
    tries = deaf_for(2, ["/dev/fake"])
    assert sf.backup_and_check("/dev/fake", release="0.44.0") == "/dev/fake"
    assert tries == [("/dev/fake", "default_reset"), ("/dev/fake", "usb_reset"), ("/dev/fake", "default_reset")], tries
    tries = deaf_for(0, ["/dev/renamed"])  # the port came back under a new name
    assert sf.backup_and_check("/dev/fake", release="0.44.0") == "/dev/renamed"
    assert tries == [("/dev/fake", "default_reset"), ("/dev/renamed", "usb_reset")], tries
    tries = deaf_for(99, ["/dev/fake"])
    try:
        sf.backup_and_check("/dev/fake", release="0.44.0")
        raise AssertionError("a silent board was not refused")
    except SystemExit as e:
        msg = str(e.code)
    assert len(tries) == len(sf.RETRIES) and {b for _, b in tries} == {"default_reset", "usb_reset"}, tries
    assert "Nothing written" in msg and "unplug it and plug it back in" in msg and sf.RERUN in msg, msg
    assert str(max(Path(tmp).glob("*/nvs-*.bin"))) in msg, msg  # says where the backup is (the newest copy)
print("safe_flash reconnect passed")

# A failed backup read says to power-cycle too.
sf.esptool_cmd = lambda port: [sys.executable, "-c", "import sys; sys.exit('Failed to connect')"]
try:
    real_esptool("/dev/fake", "read_flash")
    raise AssertionError("a failed read was not refused")
except SystemExit as e:
    assert "nothing flashed" in str(e.code) and "Failed to connect" in str(e.code) and "unplug it" in str(e.code), e.code
print("safe_flash read hint passed")
