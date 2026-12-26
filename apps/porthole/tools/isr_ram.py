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
import bisect
import os
import re
import subprocess
import sys
from collections.abc import Callable, Iterable

ROOTS = ("panel_feed::onScan", "lcd_rgb_panel_eof_handler", "board::nextRows")
# How many calls through memory each may have. onScan: the driver's handler. The other two: board::nextRows, and
# on_frame_buf_complete, which board.cpp leaves unset; what it is ever set to goes in ROOTS.
INDIRECT = {"panel_feed::onScan": 1, "lcd_rgb_panel_fill_bounce_buffer": 2, "lcd_rgb_panel_eof_handler": 1}
IN_ROM = (0x40000000, 0x40060000)  # the chip's own code: always there
RANGES = ((0x3C000000, 0x3E000000), (0x42000000, 0x44000000))  # flash and PSRAM, as data and as code

HEAD = re.compile(r"^([0-9a-f]{8}) <((?:(?![-+]0x[0-9a-f]+>:).)+)>:$")  # not "name-0x12d0": constants before a function
STEP = re.compile(r"^([0-9a-f]{8}):\t([0-9a-f]+)\s*\t(\S+)\t?(.*)$")
CONSTANT = re.compile(r"^(a\d+), [0-9a-f]+ <.*?> \(([0-9a-f]+)(?: <(.*)>)?\)$")
TARGET = re.compile(r"\b([0-9a-f]{8}) <(.*)>$")
REGISTER = re.compile(r"\ba\d+\b")
ENDS = ("ret", "ret.n", "retw", "retw.n", "j", "jx", "ill")
NEVER_RETURN = ("__assert_func", "abort")
READS = ("b", "s8i", "s16i", "s32i", "loop", "wsr", "wur", "ss")  # these write no register; the rest write their first

Step = tuple[int, str, str]  # its length in bytes, the instruction, its operands
Held = dict[str, frozenset[int | None]]  # the constants a register may hold here; None: something else. Not listed: only that


def short(name: str) -> str:
    return name.split("(")[0]


class Firmware:
    """The linked code in internal RAM. `decode(at)`: objdump's listing from an address on.

    One listing of everything is not enough: the compiler pads between instructions, objdump takes the padding for code,
    and what follows is garbage until it falls into step again. So a step it did not start on is decoded from there.
    """

    def __init__(self, listing: str, decode: Callable[[int], str]):
        self.decode = decode
        self.steps: dict[int, Step] = {}
        self.names: dict[int, str] = {}
        self.names_of: dict[int, str] = {}  # of the constants, for the report
        self.read(listing)
        self.starts = sorted(self.names)

    def read(self, listing: str) -> None:
        for line in listing.splitlines():
            if head := HEAD.match(line):
                self.names.setdefault(int(head[1], 16), head[2])
            elif (step := STEP.match(line)) and not step[3].startswith("."):  # .byte: cut short by the listing's end
                self.steps[int(step[1], 16)] = (len(step[2]) // 2, step[3], step[4])

    def step(self, at: int) -> Step:
        if at not in self.steps:
            names = dict(self.names)
            self.read(self.decode(at))
            self.names = names  # objdump calls the first line of a listing a function
        if at not in self.steps:
            raise SystemExit(f"isr_ram: no code at 0x{at:x}")
        return self.steps[at]

    def end(self, at: int) -> int:
        """Where the function that starts at `at` ends."""
        after = bisect.bisect_right(self.starts, at)
        return self.starts[after] if after < len(self.starts) else 1 << 32


class Walk:
    """One function, along every way through it."""

    def __init__(self, code: Firmware, start: int):
        self.code, self.start, self.end = code, start, code.end(start)
        self.name = code.names[start]
        self.calls: list[int] = []
        self.wrong: list[str] = []
        self.unknown: set[int] = set()  # where it calls an address from memory
        self.held: dict[int, Held] = {start: {}}
        self.todo = [start]
        while self.todo:
            self.visit(self.todo.pop())
        if len(self.unknown) > INDIRECT.get(short(self.name), 0):
            self.wrong.append(f"{self.name} calls an address from memory: name it in INDIRECT, and what it calls in ROOTS")

    def reach(self, at: int, held: Held) -> None:
        if not self.start <= at < self.end:  # a jump into another function
            self.calls.append(at)
            return
        if at not in self.held:
            self.held[at] = held
        else:
            before, unknown = self.held[at], frozenset([None])
            merged = {r: before.get(r, unknown) | held.get(r, unknown) for r in before.keys() | held.keys()}
            if merged == before:
                return
            self.held[at] = merged
        self.todo.append(at)

    def used(self, values: Iterable[int | None]) -> None:
        for value in values:
            if value is not None and any(low <= value < high for low, high in RANGES):
                self.wrong.append(f"{self.name} uses {self.code.names_of.get(value) or 'a constant'} at 0x{value:x}")

    def call(self, at: int, op: str, args: str, held: Held) -> bool:
        """Follows a call. False: it never comes back."""
        target = TARGET.search(args)
        if target:
            self.calls.append(int(target[1], 16))
        else:
            for value in held.get(args, frozenset([None])):
                if value is None:
                    self.unknown.add(at)
                else:
                    self.calls.append(value)
        first = int(op.lstrip("calx")) or 16  # call8: the callee's a0 is our a8; call0 has no registers of its own
        ends = target is not None and short(target[2]) in NEVER_RETURN
        for n in range(first, 16):
            values = held.pop(f"a{n}", frozenset())
            if not ends:  # an assert's file, function and text: nobody reads them unless the board is failing
                self.used(values)
        return not ends

    def load(self, op: str, args: str, held: Held) -> None:
        if not (loaded := CONSTANT.match(args)):
            raise SystemExit(f"isr_ram: cannot read '{op} {args}' in {self.name}")
        value = int(loaded[2], 16)
        self.code.names_of[value] = loaded[3] or ""
        held[loaded[1]] = frozenset([value])

    def compute(self, op: str, args: str, held: Held) -> None:
        """Any other instruction: what it reads, where it may branch to, and the register it writes."""
        registers = REGISTER.findall(args.split("<")[0])
        for register in registers:
            self.used(held.get(register, ()))
        if target := TARGET.search(args):
            self.reach(int(target[1], 16), dict(held))
        if registers and not op.startswith(READS):
            held.pop(registers[0], None)

    def visit(self, at: int) -> None:
        length, op, args = self.code.step(at)
        held = dict(self.held[at])
        goes_on = op not in ENDS
        if op == "l32r":
            self.load(op, args, held)
        elif op.startswith("call"):
            goes_on = self.call(at, op, args, held)
        elif op == "jx":
            self.wrong.append(f"{self.name} jumps to an address from memory")
        else:
            self.compute(op, args, held)
        if goes_on:
            self.reach(at + length, held)


def check(code: Firmware) -> tuple[list[str], int]:
    """What the interrupt reaches outside internal RAM, and how many functions were walked."""
    there = {short(name) for name in code.names.values()}
    wrong = [f"{root} is not in internal RAM, or is gone" for root in ROOTS if root not in there]
    todo = [(at, "") for at, name in code.names.items() if short(name) in ROOTS]
    seen: set[int] = set()
    while todo:
        at, path = todo.pop()
        if at in seen or IN_ROM[0] <= at < IN_ROM[1]:
            continue
        seen.add(at)
        if at not in code.names:
            wrong.append(f"a call to 0x{at:x}, which is no function in internal RAM  ({path.removesuffix(' > ')})")
            continue
        walk = Walk(code, at)
        path += short(walk.name)
        todo += [(call, f"{path} > ") for call in walk.calls]
        wrong += [f"{line}  ({path})" for line in dict.fromkeys(walk.wrong)]
    return wrong, len(seen)


def report(objdump: str, elf: str) -> int:
    def listing(*more: str) -> str:
        cmd = [objdump, "-d", "-C", "-j", ".iram0.text", "-j", ".iram0.vectors", *more, elf]
        return subprocess.run(cmd, capture_output=True, text=True, check=True).stdout

    code = Firmware(listing(), lambda at: listing(f"--start-address={at}", f"--stop-address={at + 48}"))
    wrong, walked = check(code)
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
