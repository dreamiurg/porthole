"""Fail the firmware build when the interrupt that feeds the panel can reach flash or PSRAM.

It runs while flash is busy (firmware/panel_feed.h), when neither can be read: one helper or constant there, and the board
crashes at its first save. The interrupt exists only on the board, so no test would notice. This walks the linked
firmware from the handler through every call it makes. The compiler loads a far address as a constant, and objdump
prints its value, so a call into flash and a table or a string there look the same: a constant in RANGES.

Not seen: an address the code reads from RAM. A call through one stops the build unless its function is in INDIRECT, and
what it calls is in ROOTS. PlatformIO runs this after linking (platformio.ini); by hand: isr_ram.py OBJDUMP ELF
"""

# ruff: noqa: F821
# mypy: disable-error-code="name-defined"
import os
import re
import subprocess
import sys

ROOTS = ("panel_feed::onScan", "lcd_rgb_panel_eof_handler", "board::nextRows")
# In turn: calls the driver's handler; calls board::nextRows; and has a callback for panels without bounce buffers, unset.
INDIRECT = ("panel_feed::onScan", "lcd_rgb_panel_fill_bounce_buffer", "lcd_rgb_panel_eof_handler")
RANGES = ((0x3C000000, 0x3E000000), (0x42000000, 0x44000000))  # flash and PSRAM, as data and as code

FUNCTION = re.compile(r"^([0-9a-f]{8}) <(.+)>:$")
STEP = re.compile(r"^([0-9a-f]{8}):\t(\S+)\t?(.*)$")
CONSTANT = re.compile(r"^(a\d+), [0-9a-f]+ <.*?> \(([0-9a-f]+)(?: <(.*)>)?\)$")
TARGET = re.compile(r"\b([0-9a-f]{8}) <")


def short(name: str) -> str:
    return name.split("(")[0]


def functions(listing: str) -> dict[int, tuple[str, list[tuple[str, str]]]]:
    """Address: (name, [(instruction, operands)]) of every function in objdump's listing."""
    found: dict[int, tuple[str, list[tuple[str, str]]]] = {}
    steps: list[tuple[str, str]] = []
    for line in listing.splitlines():
        if head := FUNCTION.match(line):
            steps = []
            found[int(head[1], 16)] = (head[2], steps)
        elif step := STEP.match(line):
            steps.append((step[2], step[3]))
    return found


def outside(address: int) -> bool:
    return any(low <= address < high for low, high in RANGES)


def leaves(name: str, steps: list[tuple[str, str]]) -> tuple[list[int], list[str]]:
    """The addresses a function calls or jumps to, and what is wrong with it."""
    calls, wrong = [], []
    asserts = any("<__assert_func>" in args for _, args in steps)
    held: dict[str, int] = {}  # register: the constant last loaded into it
    for op, args in steps:
        target = TARGET.search(args)
        if op == "l32r":
            if not (loaded := CONSTANT.match(args)):
                continue  # a jump table objdump read as code: a real constant sits in the section and shows its value
            held[loaded[1]] = int(loaded[2], 16)
            # An assert's file, line, function and text go in a10 to a13. Nobody reads them unless the board is failing.
            if outside(held[loaded[1]]) and not (asserts and loaded[1] in ("a10", "a11", "a12", "a13")):
                wrong.append(f"{name} uses {loaded[3] or 'a constant'} at 0x{loaded[2]}")
        elif op.startswith("callx") or op == "jx":
            if args in held:
                calls.append(held[args])
            elif short(name) not in INDIRECT:
                wrong.append(f"{name} calls an address from memory: name it in INDIRECT, and what it calls in ROOTS")
        elif target and (op.startswith("call") or op == "j"):
            calls.append(int(target[1], 16))
        else:
            held.pop(args.split(",")[0], None)
    return calls, wrong


def check(listing: str) -> tuple[list[str], int]:
    """What the interrupt reaches outside internal RAM, and how many functions were walked."""
    code = functions(listing)
    wrong = [f"{root} is not in internal RAM, or is gone" for root in ROOTS if root not in {short(n) for n, _ in code.values()}]
    todo = [(at, "") for at, (name, _) in code.items() if short(name) in ROOTS]
    seen: set[int] = set()
    while todo:
        at, path = todo.pop()
        # Not in code: a jump inside a function, or the chip's ROM. No entry: data that objdump read as code.
        if at in seen or at not in code or not code[at][1] or code[at][1][0][0] != "entry":
            continue
        seen.add(at)
        name, steps = code[at]
        calls, bad = leaves(name, steps)
        path += short(name)
        todo += [(call, f"{path} > ") for call in calls]
        wrong += [f"{line}  ({path})" for line in dict.fromkeys(bad)]
    return wrong, len(seen)


def listing(objdump: str, elf: str) -> str:
    cmd = [objdump, "-d", "-C", "--no-show-raw-insn", "-j", ".iram0.text", "-j", ".iram0.vectors", elf]
    return subprocess.run(cmd, capture_output=True, text=True, check=True).stdout


def report(objdump: str, elf: str) -> int:
    wrong, walked = check(listing(objdump, elf))
    print(f"Panel interrupt: {walked} functions, all in internal RAM" if not wrong else "Error: the panel's interrupt leaves internal RAM")
    for line in wrong:
        print(f"  {line}")
    return 1 if wrong else 0


def after_link(source, target, env):
    size, elf = env.subst("$SIZETOOL"), str(target[0])
    failed = report(os.path.join(os.path.dirname(size), os.path.basename(size).replace("size", "objdump")), elf)
    if failed:
        os.remove(elf)  # or the next incremental build skips this check and passes
    return failed


if "Import" in globals():  # PlatformIO's build
    Import("env")
    env.AddPostAction("$BUILD_DIR/${PROGNAME}.elf", after_link)
elif __name__ == "__main__":
    sys.exit(report(*sys.argv[1:3]))
