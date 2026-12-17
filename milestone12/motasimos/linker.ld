/*
 * MotasimOS - Kernel Linker Script
 * ---------------------------------------------------------------------
 * Places the kernel image starting at physical address 0x10000, matching
 * where stage2 loads it from disk and jumps to it. .text.entry (the
 * kernel entry stub) is forced first so execution always begins at the
 * base address regardless of object file order.
 */

ENTRY(_start)

SECTIONS
{
    . = 0x10000;

    .text : ALIGN(16)
    {
        *(.text.entry)
        *(.text)
        *(.text.*)
    }

    .rodata : ALIGN(16)
    {
        *(.rodata)
        *(.rodata.*)
    }

    .data : ALIGN(16)
    {
        *(.data)
        *(.data.*)
    }

    .bss : ALIGN(16)
    {
        __bss_start = .;
        *(COMMON)
        *(.bss)
        *(.bss.*)
        __bss_end = .;
    }

    /DISCARD/ :
    {
        *(.comment)
        *(.eh_frame)
        *(.note.*)
    }
}
