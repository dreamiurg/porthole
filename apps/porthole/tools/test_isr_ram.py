"""isr_ram.py on small listings, in objdump's own format."""

import isr_ram

GOOD = """
40375000 <panel_feed::onScan(void*)>:
40375000:\tentry\ta1, 48
40375003:\tl32r\ta8, 40374400 <_iram_text_start> (3fca08c0 <panel_feed::g_refilled>)
40375006:\tl32i.n\ta8, a8, 0
40375008:\tcallx8\ta8
4037500b:\tcall8\t40375100 <helper(int)>
4037500e:\tretw.n

40375040 <lcd_rgb_panel_eof_handler>:
40375040:\tentry\ta1, 32
40375043:\tl32r\ta8, 40374404 <_iram_text_start+0x4> (400011f4 <memcpy>)
40375046:\tcallx8\ta8

40375080 <board::nextRows(int)>:
40375080:\tentry\ta1, 32

40375100 <helper(int)>:
40375100:\tentry\ta1, 32
40375103:\tl32r\ta10, 40374408 <_iram_text_start+0x8> (3c2f2a90 <text>)
40375106:\tcall8\t40376000 <__assert_func>
"""
TO_FLASH = "40375106:\tl32r\ta8, 40374408 <_iram_text_start+0x8> (42001234 <in_flash()>)\n40375109:\tcallx8\ta8\n"
FROM_MEMORY = "40375106:\tl32i.n\ta8, a2, 0\n40375109:\tcallx8\ta8\n"
A_TABLE = "40375106:\tl32r\ta8, 40374408 <_iram_text_start+0x8> (3c2f2a90 <table>)\n"


def wrong(more: str = "", listing: str = GOOD) -> list[str]:
    return isr_ram.check(listing + more)[0]


def main() -> None:
    assert isr_ram.check(GOOD) == ([], 4)  # the ROM, a callback named in INDIRECT and an assert's text are fine
    assert "in_flash" in wrong(TO_FLASH)[0]
    assert "onScan > helper" in wrong(TO_FLASH)[0]  # the way there
    assert "from memory" in wrong(FROM_MEMORY)[0]
    assert "table" in wrong(A_TABLE)[0]
    assert "nextRows" in wrong(listing=GOOD.replace("board::nextRows", "board::other"))[0]
    print("isr_ram: a call, a callback and a table outside internal RAM are found")


if __name__ == "__main__":
    main()
