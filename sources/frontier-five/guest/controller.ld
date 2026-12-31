/* PC-relative guest calls. Only the public rm_guest_exec arena is used. */
OUTPUT_FORMAT(elf32-littlearm)
ENTRY(gu_prepare)
SECTIONS {
    . = 0;
    .text : { *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    .data : { *(.data .data.* .got .got.*) }
    .bss (NOLOAD) : { *(.bss .bss.* COMMON) }
    _end = ALIGN(16);
    /DISCARD/ : { *(.ARM.exidx* .ARM.extab* .comment .note* .eh_frame*) }
}
