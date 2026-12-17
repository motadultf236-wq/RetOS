/*
 * MotasimOS - App Linker Script
 * ---------------------------------------------------------------------
 * Places app code starting at MOS_APP_LOAD_ADDRESS (0x300000, see
 * kernel/mosapi.h) - the fixed physical address the kernel's loader
 * copies app code to and calls into. .text.entry (AppMain) is forced
 * first, matching the same technique kernel/linker.ld uses for the
 * kernel's own entry point.
 *
 * v1 limitation, stated plainly: apps have no .bss support yet - the
 * loader only copies the file's actual code bytes, so an app must not
 * rely on uninitialized globals starting at zero. Fine for this
 * milestone's simple apps; a real fix needs the same kind of explicit
 * zeroing the kernel itself now does (see kernel/entry.asm).
 */

ENTRY(AppMain)

SECTIONS
{
    . = 0x300000;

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

    /DISCARD/ :
    {
        *(.bss)
        *(.bss.*)
        *(COMMON)
        *(.comment)
        *(.eh_frame)
        *(.note.*)
    }
}
