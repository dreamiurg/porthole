/* One flat file in RAM that esptool-js 0.7.1's flasher leaves alone. The flasher has its code at 0x3FC88000..0x3FC89F00
   (0x40378000 on the instruction bus) and its data from 0x3FCA0000. The same RAM is on both buses, 0x6F0000 apart. */
DRAM = 0x3FC8C000; LIMIT = 0x3FCA0000; IBUS = 0x6F0000;
BSS = DRAM + 0x1800;
SECTIONS {
  .data DRAM : { KEEP(*(.header)) *(.rodata .rodata.* .data .data.*) . = ALIGN(4); }
  .bss BSS (NOLOAD) : { *(.bss .bss.* COMMON) }
  .text (ADDR(.data) + SIZEOF(.data) + IBUS) : AT(ADDR(.data) + SIZEOF(.data)) { *(.literal .literal.* .text .text.*) . = ALIGN(4); }
  ASSERT(LOADADDR(.text) + SIZEOF(.text) <= BSS, "the program runs into its own picture: move BSS up")
  ASSERT(ADDR(.bss) + SIZEOF(.bss) <= LIMIT, "the picture runs into the flasher's memory")
  /DISCARD/ : { *(.xtensa.info .xt.* .comment .eh_frame*) }
}
