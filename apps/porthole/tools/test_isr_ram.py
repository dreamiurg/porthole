"""isr_ram.py on small listings, in objdump's own format."""

import isr_ram

ROOTS = """
40375000 <panel_feed::onScan(void*)>:
40375000:\t004136        \tentry\ta1, 48
40375003:\tfb1c81        \tl32r\ta8, 40374400 <_iram_text_start> (3fca08c0 <panel_feed::g_refilled>)
40375006:\t0888      \tl32i.n\ta8, a8, 0
40375008:\t0008e0        \tcallx8\ta8
4037500b:\t0014a5        \tcall8\t40375100 <helper(int)>
4037500e:\tf01d      \tretw.n
40375040 <lcd_rgb_panel_eof_handler>:
40375040:\t004136        \tentry\ta1, 32
40375043:\tfb1c81        \tl32r\ta8, 40374404 <_iram_text_start+0x4> (400011f4 <memcpy>)
40375046:\t0008e0        \tcallx8\ta8
40375049:\tf01d      \tretw.n
40375080 <board::nextRows(int)>:
40375080:\t004136        \tentry\ta1, 32
40375083:\tf01d      \tretw.n
40375200 <leaf()>:
40375200:\t004136        \tentry\ta1, 32
40375203:\tf01d      \tretw.n
40376000 <__assert_func>:
40376000:\t004136        \tentry\ta1, 32
40376003:\tf01d      \tretw.n
40375100 <helper(int)>:
40375100:\t004136        \tentry\ta1, 32
"""
TEXT = "l32r\ta10, 40374408 <_iram_text_start+0x8> (3c2f2a90 <text>)"
MEMCPY = "l32r\ta10, 40374404 <_iram_text_start+0x4> (400011f4 <memcpy>)"
IN_FLASH = "l32r\ta10, 40374408 <_iram_text_start+0x8> (42001234 <in_flash()>)"
LEAF = "call8\t40375200 <leaf()>"


def lines(*steps: str, at: int = 0x40375103) -> str:
    """Instructions of three bytes, one after the other."""
    return "".join(f"{at + 3 * i:08x}:\t000000        \t{step}\n" for i, step in enumerate(steps))


def wrong(*steps: str, decoded: str = "", roots: str = ROOTS) -> str:
    """What is wrong when helper() is made of these steps. `decoded`: what objdump says from the middle of it."""
    return "\n".join(isr_ram.check(isr_ram.Firmware(roots + lines(*steps), lambda at: decoded))[0])


def main() -> None:
    assert wrong(LEAF, "retw.n\t") == ""  # as are the ROM and a callback named in INDIRECT, in ROOTS above
    assert wrong(TEXT, "call8\t40376000 <__assert_func>") == ""

    found = wrong(IN_FLASH, "callx8\ta10", "retw.n\t")
    assert "0x42001234" in found
    assert "onScan > helper" in found  # the way there
    assert "from memory" in wrong("l32i.n\ta8, a2, 0", "callx8\ta8", "retw.n\t")
    assert "text" in wrong(TEXT, "l32i.n\ta9, a10, 0", "retw.n\t")
    assert "nextRows" in wrong("retw.n\t", roots=ROOTS.replace("board::nextRows", "board::other"))

    # A function with an assert may still hand a table in flash to another call.
    assert "text" in wrong("beqz\ta2, 4037510c <helper(int)+0xc>", TEXT, LEAF, TEXT, "call8\t40376000 <__assert_func>")
    # After a call, a10 is its result, not the constant it held.
    assert "from memory" in wrong(MEMCPY, LEAF, "callx8\ta10", "retw.n\t")
    # A store or a branch only reads the register.
    assert wrong(MEMCPY, "s32i.n\ta10, a1, 0", "beqz\ta10, 4037510c <helper(int)+0xc>", "callx8\ta10", "retw.n\t") == ""
    # A second call through memory in a function that may have one.
    twice = ROOTS.replace("40375008:", "40375008:\t0008e0        \tcallx8\ta8\n4037500b:").replace("4037500b:\t0014a5", "4037500e:\t0014a5")
    assert "from memory" in wrong("retw.n\t", roots=twice.replace("4037500e:\tf01d", "40375011:\tf01d"))
    # Two ways to one call: what either brought there counts.
    either = ("beqz\ta2, 4037510c <helper(int)+0xc>", MEMCPY, "j\t4037510f <helper(int)+0xf>", IN_FLASH, "callx8\ta10", "retw.n\t")
    assert "0x42001234" in wrong(*either)
    # Padding that objdump took for code hides what follows: it is read again from where the branch goes.
    hidden = lines(IN_FLASH, "callx8\ta10", "retw.n\t", at=0x4037510A)
    assert "0x42001234" in wrong("j\t4037510a <helper(int)+0xa>", "add\ta0, a0, a0", "add\ta0, a0, a0", decoded=hidden)
    print("isr_ram: every way out of internal RAM is found")


if __name__ == "__main__":
    main()
