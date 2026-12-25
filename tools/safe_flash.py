#!/usr/bin/env python3
"""Guard every USB flash of a Porthole board: back up the saves, refuse a build older than the board, then upload.

Run by `make flash` as: safe_flash.py [--port P] -- <upload command...>; the resolved port is appended as
`--upload-port P`. Before the upload it
  1. copies the board's nvs partition (every profile and save) to local/nvs/<mac>/nvs-<time>.bin in the main checkout
     (gitignored), and the second save store, nvs2 (the coredump partition's upper 32 KB, apps/porthole/os/nvs_stores.h),
     to nvs2-<time>.bin beside it, and stops if it cannot: no backup, no flash;
  2. reads "sys"/"ran" (the release last booted, firmware/main.cpp) and "sys"/"tried" (the last one downloaded over
     the air) from that copy, and stops unless the newer one's tag is in HEAD. A build from a branch cut before it is older firmware than the board's: in 2026-11 one
     ran over 0.43.9 and hid three of four profiles until a newer build went back on. ALLOW_OLDER=1 skips the check.
  3. waits for the board to answer again after the backup's reset, retrying with backoff and finding the port again
     by VID if it came back under a new name; if it stays silent, writes nothing and says to power-cycle it.
tools/flash_release.py runs the same three steps (backup_and_check) against a published release's version instead of HEAD.
Restore a copy with: pio pkg exec -p tool-esptoolpy -- esptool.py -p PORT write_flash 0x9000 <copy>
(an nvs2 copy at 0xFF8000). ALLOW_OLDER=1 onto a build from before nvs2 can lose nvs2: that build's telemetry log
takes the whole coredump partition, reads nvs2 as a broken log and erases it. Its copy is how to put it back.
The copies hold the kids' names and progress: local/ is gitignored, so they stay on this computer and out of git.
"""

import json
import os
import struct
import subprocess
import sys
import time
import zlib
from pathlib import Path

NVS_OFFSET, NVS_SIZE = 0x9000, 0x5000  # apps/porthole/partitions.csv
NVS2_OFFSET, NVS2_SIZE = 0xFF8000, 0x8000  # coredump (0xFF0000, 64 KB) after the log's 32 KB: os/nvs_stores.h
PAGE, ENTRIES = 4096, 126
BOARD_VIDS = ("VID:PID=1A86:", "VID:PID=303A:")  # the CH343 bridge, the ESP32-S3's own USB
# Seconds before each connect attempt after the backup, and the reset each uses: the bridge's reset lines first, then
# the S3's own USB reset (a board on the S3's port can come back from the watchdog reset deaf to the first).
RETRIES = ((1, "default_reset"), (2, "usb_reset"), (4, "default_reset"), (8, "usb_reset"))
RERUN = "make -C apps/porthole flash"  # what to run again after a power cycle; flash_release.py sets its own
# The main checkout's local/, never a worktree's: removing a worktree would delete the copies with it.
_common = subprocess.run(
    ["git", "rev-parse", "--path-format=absolute", "--git-common-dir"], capture_output=True, text=True, cwd=Path(__file__).parent, check=True
).stdout.strip()
BACKUPS = Path(_common).parent / "local" / "nvs"


def esptool_cmd(port: str) -> list[str]:
    return ["pio", "pkg", "exec", "-p", "tool-esptoolpy", "--", "esptool.py", "--chip", "esp32s3", "-p", port]


def power_cycle() -> str:
    return f"If the board does not answer, unplug it and plug it back in, then run the same command again:\n  {RERUN}"


def esptool(port: str, *args: str) -> str:
    r = subprocess.run([*esptool_cmd(port), *args], capture_output=True, text=True)
    if r.returncode:
        sys.exit(f"safe_flash: esptool failed, nothing flashed:\n{r.stdout}{r.stderr}{power_cycle()}")
    return r.stdout


def connects(port: str, before: str) -> bool:
    """Whether the board answers esptool. It stays in its bootloader (no_reset), waiting for the write that follows."""
    cmd = [*esptool_cmd(port), "--before", before, "--after", "no_reset", "chip_id"]
    return not subprocess.run(cmd, capture_output=True).returncode


def board_ports() -> list[str]:
    out = subprocess.run(["pio", "device", "list", "--json-output"], capture_output=True, text=True, check=True)
    return [d["port"] for d in json.loads(out.stdout) if any(v in d["hwid"] for v in BOARD_VIDS)]


def reconnect(port: str, backup: Path) -> str:
    """The port the board answers on after the backup's reset, waiting and retrying; exits with nothing written if
    it stays silent. The reset can bring the USB port back under a new name: then the one board found by VID."""
    for wait, before in RETRIES:
        time.sleep(wait)
        if connects(port, before):
            return port
        print(f"safe_flash: the board did not answer on {port} ({before}); trying again", flush=True)
        ports = board_ports()
        if len(ports) == 1:
            port = ports[0]
    sys.exit(f"safe_flash: the board stopped answering after the backup. Nothing written; the saves are backed up in\n  {backup}\n{power_cycle()}")


def find_port() -> str:
    ports = board_ports()
    if len(ports) != 1:
        sys.exit(f"safe_flash: found {len(ports)} boards {ports}; pass PORT=...")
    return ports[0]


def nvs_entries(nvs: bytes) -> list[tuple]:
    """The live entries of an ESP-IDF NVS (v2) partition image: (page sequence, slot, ns index, type, key, raw entry, following bytes)."""
    entries = []
    for pg in range(len(nvs) // PAGE):
        page = nvs[pg * PAGE : (pg + 1) * PAGE]
        seq = struct.unpack_from("<I", page, 4)[0]
        i = 0
        while i < ENTRIES:
            state = (page[32 + i // 4] >> (i % 4 * 2)) & 3  # 3 empty, 2 written, 0 erased
            e = page[64 + i * 32 : 96 + i * 32]
            sound = zlib.crc32(e[0:4] + e[8:32], 0xFFFFFFFF) == struct.unpack_from("<I", e, 4)[0]
            span = e[2] if sound and 0 < e[2] <= ENTRIES - i else 1
            if state == 2 and sound:
                entries.append((seq, i, e[0], e[1], e[8:24].split(b"\0")[0], e, page[96 + i * 32 :]))
            i += span if state != 3 else 1
    return entries


def nvs_string(nvs: bytes, namespace: str, key: str) -> str | None:
    """A live string or blob value from an NVS partition image, or None."""
    entries = nvs_entries(nvs)
    ns = {e[4]: e[5][24] for e in entries if e[2] == 0 and e[3] == 0x01}.get(namespace.encode())
    best = None
    for seq, i, nsi, typ, k, e, rest in entries:
        if nsi != ns or k != key.encode() or typ not in (0x21, 0x42):  # a string, or a blob's data chunk
            continue
        size = struct.unpack_from("<H", e, 24)[0]
        if best is None or (seq, i) > best[0]:
            best = ((seq, i), rest[:size].decode(errors="replace"))
    return best[1] if best else None


def version(text: str | None) -> tuple[int, ...] | None:
    """(major, minor, patch) of a release like "0.43.9"; None for "dev", a missing key or anything else."""
    parts = (text or "").split(".")
    return tuple(map(int, parts)) if len(parts) == 3 and all(p.isdigit() for p in parts) else None


def has_release(release: str) -> bool:
    tag = f"porthole-v{release}"
    have = ["git", "rev-parse", "-q", "--verify", f"refs/tags/{tag}"]
    if subprocess.run(have, capture_output=True).returncode:
        subprocess.run(["git", "fetch", "-q", "origin", "tag", tag], capture_output=True)
        if subprocess.run(have, capture_output=True).returncode:
            sys.exit(f"safe_flash: cannot check this checkout against {tag} (no such tag here, and git fetch failed). Nothing flashed.")
    return not subprocess.run(["git", "merge-base", "--is-ancestor", tag, "HEAD"], capture_output=True).returncode


def backup_and_check(port: str, release: str | None = None) -> str:
    """Back up the board's nvs and stop if what goes on is older than what the board has run or downloaded: this
    checkout (it must contain that release's tag), or `release`, a published version. Returns the port the board
    answers on, with the board waiting in its bootloader for the write."""
    port = port or find_port()  # make passes "" for none
    BACKUPS.mkdir(parents=True, exist_ok=True)
    read, read2 = BACKUPS / "reading.bin", BACKUPS / "reading2.bin"
    # One read a store (esptool reads one range a call). watchdog_reset after each: the board boots its firmware
    # again, even if the second read or the checks below stop here (an RTS reset can leave it in download mode, a
    # black screen).
    out = esptool(port, "--after", "watchdog_reset", "read_flash", hex(NVS_OFFSET), hex(NVS_SIZE), str(read))
    esptool(port, "--after", "watchdog_reset", "read_flash", hex(NVS2_OFFSET), hex(NVS2_SIZE), str(read2))
    if read.stat().st_size != NVS_SIZE or read2.stat().st_size != NVS2_SIZE:
        sys.exit("safe_flash: short nvs read, nothing flashed")
    mac = next((ln.split()[-1] for ln in out.splitlines() if ln.startswith("MAC:")), "board")
    folder = BACKUPS / mac.replace(":", "")
    folder.mkdir(exist_ok=True)
    stamp = time.strftime("%Y%m%d-%H%M%S")
    copy = read.rename(folder / f"nvs-{stamp}.bin")
    read2.rename(folder / f"nvs2-{stamp}.bin")
    nvs = copy.read_bytes()
    newest = max((v for k in ("ran", "tried") if (v := version(nvs_string(nvs, "sys", k)))), default=None)
    board = ".".join(map(str, newest)) if newest else "no release recorded"
    print(f"safe_flash: saves backed up to {copy}; the board has run or downloaded: {board}", flush=True)
    if newest and os.environ.get("ALLOW_OLDER") != "1":
        older = newest > (version(release) or ()) if release else not has_release(board)
        if older:
            what = f"release {release}" if release else f"this checkout, which does not contain porthole-v{board}"
            sys.exit(
                f"safe_flash: the board has run or downloaded {board}, newer than {what}.\n"
                "Flashing it would put older firmware over the kids' newer saves. Flash a newer release, or rebase on\n"
                "origin/main; ALLOW_OLDER=1 overrides. Nothing flashed."
            )
    return reconnect(port, copy)


def main() -> None:
    args = sys.argv[1:]
    sep = args.index("--")
    port = args[1] if args[0] == "--port" and sep == 2 else ""
    global RERUN
    RERUN += f" PORT={port}" if port else ""
    port = backup_and_check(port)
    upload = args[sep + 1 :]
    os.execvp(upload[0], [*upload, "--upload-port", port])


if __name__ == "__main__":
    main()
