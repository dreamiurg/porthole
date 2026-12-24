#!/usr/bin/env python3
"""Report PlatformIO's firmware budget and estimated named flash contributors."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools"))
from ota_size import OTA_SLOT_BYTES  # noqa: E402

APP_SECTIONS = (".iram0.vectors", ".iram0.text", ".dram0.data", ".flash.text", ".flash.rodata")
RAM_SECTIONS = (".dram0.data", ".dram0.bss")
FLASH_SECTIONS = (".flash.text", ".flash.rodata")
WARN_FREE = 768 * 1024  # app-slot headroom under this gets a CI warning; the platform's floor is 512 KB


def parse_sections(output):
    sections = {}
    for line in output.splitlines():
        if not line.lstrip().startswith(".") or line.rstrip().endswith(":"):
            continue
        fields = line.split()
        if len(fields) != 3 or not all(re.fullmatch(r"\d+", v) for v in fields[1:]):
            raise ValueError(f"Malformed size section: {line.strip()}")
        name, size, address = fields
        if name in sections:
            raise ValueError(f"Duplicate size section: {name}")
        sections[name] = {"size": int(size), "address": int(address)}
    missing = sorted(set(APP_SECTIONS + RAM_SECTIONS) - sections.keys())
    if missing:
        raise ValueError(f"Missing required size sections: {', '.join(missing)}")
    return sections


CODE_SECTIONS = (".iram0.vectors", ".iram0.text", ".flash.text")
MAP_INPUT = re.compile(r"\s+(\S+)?\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)")
MAP_NAME = re.compile(r"\s+(\.\S+)")  # an input section name long enough that its numbers wrap to the next line


def area(path):
    """Which part of the firmware an object file belongs to: a game or add-on by folder, else the system."""
    parts = path.split("/src/", 1)[1].split("/") if "/src/" in path and ".a(" not in path else []
    if len(parts) > 2 and parts[0] in ("games", "addons"):
        return f"{parts[0]}/{parts[1]}"
    if len(parts) > 1 and parts[0] in ("os", "shell", "firmware"):
        return parts[0]
    return "libraries"  # the Arduino core, ESP-IDF and lib_deps


def map_inputs(text):
    """(output section, address, size, input section name, object) of every kept input section in the app image."""
    out = name = None
    for line in text.split("Linker script and memory map", 1)[-1].splitlines():
        if line.startswith("."):
            out = line.split()[0]
        elif wrapped := MAP_NAME.fullmatch(line):
            name = wrapped[1]
        elif (match := MAP_INPUT.fullmatch(line)) and out in APP_SECTIONS:
            yield out, int(match[2], 16), int(match[3], 16), match[1] or name or "", match[4].strip()
            name = None


def parse_map(text):
    """Bytes of the app image per area, as code and data, from the linker map's input sections.

    The linker merges identical strings and constants of every object into the first one's input section, so those
    count as "strings (shared)". A byte two entries claim (merged sections list each contributor at one address)
    counts once.
    """
    areas, end = {}, {}
    for out, address, size, name, path in sorted(map_inputs(text), key=lambda row: (row[0], row[1])):
        if not address:
            continue
        counted = address + size - max(address, end.get(out, 0))
        end[out] = max(end.get(out, 0), address + size)
        if counted <= 0:
            continue
        part = "strings (shared)" if name.startswith((".rodata.str", ".rodata.cst")) else area(path)
        row = areas.setdefault(part, {"code": 0, "data": 0})
        row["code" if out in CODE_SECTIONS else "data"] += counted
    return dict(sorted(areas.items(), key=lambda item: -sum(item[1].values())))


def namespace(name):
    scope = name.split("(", 1)[0]
    return scope.split("::", 1)[0] if "::" in scope else "<global>"


def parse_symbols(output, sections):
    aliases = {}
    ranges = [(sections[n]["address"], sections[n]["size"]) for n in FLASH_SECTIONS]
    for line in output.splitlines():
        if not line.strip():
            continue
        match = re.fullmatch(r"\s*([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+(\w)\s+(.+)", line)
        if not match:
            if re.fullmatch(r"\s*[0-9a-fA-F]+\s+[a-zA-Z?]\s+.+", line):
                continue  # nm prints absolute symbols and unsized labels without a size column.
            raise ValueError(f"Malformed nm symbol: {line.strip()}")
        address, size, kind, name = match.groups()
        address, size = int(address, 16), int(size, 16)
        if not size or not any(start <= address and address + size <= start + length for start, length in ranges):
            continue
        key = address, size
        symbol = {"address": address, "size": size, "type": kind, "name": name, "namespace": namespace(name)}
        if key not in aliases or name < aliases[key]["name"]:
            aliases[key] = symbol
    return sorted(aliases.values(), key=lambda s: (-s["size"], s["address"], s["name"]))


def make_report(elf, limit, sections, symbols):
    if limit <= 0:
        raise ValueError("Flash limit must be positive")
    # OTA transfers the complete image, including alignment, headers and the appended digest.
    used = elf.with_suffix(".bin").stat().st_size
    groups = {}
    for symbol in symbols:
        scope = symbol["namespace"]
        groups[scope] = groups.get(scope, 0) + symbol["size"]
    contributors = [{"namespace": n, "size": size} for n, size in sorted(groups.items(), key=lambda item: (-item[1], item[0]))]
    return {
        "elf": elf.name,
        "elf_sha256": hashlib.sha256(elf.read_bytes()).hexdigest(),
        "flash_used": used,
        "flash_limit": limit,
        "flash_free": limit - used,
        "flash_percent": round(used * 100 / limit, 4),
        "ram_used": sum(sections[n]["size"] for n in RAM_SECTIONS),
        "budget_sections": {n: sections[n] for n in dict.fromkeys(APP_SECTIONS + RAM_SECTIONS)},
        "attribution_note": "Estimates from named symbols in .flash.text/.flash.rodata; exact address/size aliases counted once. "
        "Unnamed data, padding and other budget sections are excluded; partial symbol overlaps may remain.",
        "named_flash_bytes_estimate": sum(s["size"] for s in symbols),
        "largest_namespaces": contributors[:20],
        "largest_symbols": symbols[:20],
    }


def low_headroom(report):
    """A GitHub warning line when the app slot is close to the 512 KB floor, else None (it never fails the build)."""
    free = report["flash_free"]
    if free >= WARN_FREE:
        return None
    return f"::warning title=App slot almost full::{free:,} bytes free in the app slot, under {WARN_FREE:,}; the floor is 524,288"


def find_tool(name, toolchain_bin):
    directories = [Path(toolchain_bin)] if toolchain_bin else []
    core = Path(os.environ["PLATFORMIO_CORE_DIR"]) if os.environ.get("PLATFORMIO_CORE_DIR") else Path.home() / ".platformio"
    directories.append(core / "packages/toolchain-xtensa-esp-elf/bin")
    for directory in directories:
        candidate = directory / f"xtensa-esp-elf-{name}"
        if candidate.is_file() and os.access(candidate, os.X_OK):
            return str(candidate)
    if found := shutil.which(f"xtensa-esp-elf-{name}"):
        return found
    raise ValueError(f"Cannot find xtensa-esp-elf-{name}; set PLATFORMIO_CORE_DIR, PATH, or --toolchain-bin")


def show_report(report):
    print(f"Flash: {report['flash_used']:,} / {report['flash_limit']:,} bytes ({report['flash_percent']:.2f}%); free {report['flash_free']:,} bytes")
    print(f"RAM: {report['ram_used']:,} bytes (.dram0.data + .dram0.bss)")
    print("Contributor estimates (named flash symbols, aliases counted once):")
    for item in report["largest_namespaces"][:8]:
        print(f"  {item['size']:>10,}  {item['namespace']}")
    print("Largest symbols:")
    for item in report["largest_symbols"][:10]:
        print(f"  {item['size']:>10,}  {item['name']}")
    print(report["attribution_note"])
    if areas := report.get("areas"):
        total = sum(row["code"] + row["data"] for row in areas.values())
        print(f"App image by part (linker map; parts add up to {total:,} of {report['flash_used']:,}), bytes: total, code, data")
        for name, row in areas.items():
            print(f"  {row['code'] + row['data']:>10,}  {row['code']:>10,}  {row['data']:>10,}  {name}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", type=Path, default=Path(".pio/build/firmware/firmware.elf"))
    parser.add_argument("--map", type=Path, default=Path(".pio/build/firmware/firmware.map"), help="linker map; split by game when present")
    parser.add_argument("--limit", type=int, default=OTA_SLOT_BYTES)
    parser.add_argument("--toolchain-bin")
    parser.add_argument("--json", nargs="?", const="-", metavar="PATH", help="write JSON to PATH, or stdout when omitted")
    args = parser.parse_args()
    try:
        size = subprocess.check_output([find_tool("size", args.toolchain_bin), "-A", str(args.elf)], text=True)
        sections = parse_sections(size)
        nm = subprocess.check_output([find_tool("nm", args.toolchain_bin), "-S", "-C", "--defined-only", str(args.elf)], text=True)
        report = make_report(args.elf, args.limit, sections, parse_symbols(nm, sections))
        if args.map.is_file():
            report["areas"] = parse_map(args.map.read_text(encoding="utf-8", errors="replace"))
        encoded = json.dumps(report, indent=2, sort_keys=True) + "\n"
        if args.json == "-":
            print(encoded, end="")
        else:
            show_report(report)
            if warning := low_headroom(report):
                print(warning)
            if args.json:
                Path(args.json).write_text(encoded, encoding="utf-8")
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
