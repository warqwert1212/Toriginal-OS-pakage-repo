/* trp_app.ld — linker script for trpc-built TRP payloads.*/

ENTRY(_start)

SECTIONS
{
    . = 0x500000;

    .text : {
        *(.text._start)   
        *(.text*)
    }

    .rodata : {
        *(.rodata*)
    }

    .data : {
        *(.data*)
    }

    .bss : {
        *(COMMON)
        *(.bss*)
    }

    /DISCARD/ : {
        *(.eh_frame)
        *(.comment)
        *(.note*)
    }
}
