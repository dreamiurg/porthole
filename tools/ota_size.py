"""Enforce the flash layout already on Porthole boards, including OTA image padding and trailer."""

import sys
from pathlib import Path

# An OTA cannot replace the partition table. Raising a build setting cannot grow a deployed slot.
OTA_SLOT_BYTES = 0x7F0000


def check_size(size: int) -> None:
    if not 0 < size <= OTA_SLOT_BYTES:
        raise SystemExit(f"Cannot install {size:,}-byte firmware in a {OTA_SLOT_BYTES:,}-byte OTA slot.")


if __name__ == "__main__":
    image = Path(sys.argv[1])
    used = image.stat().st_size
    check_size(used)
    print(f"{image.name}: {used:,} bytes, {OTA_SLOT_BYTES - used:,} free in one OTA slot")
