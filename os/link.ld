/* Linker script for programs started by MBoot's `go 0x25000000`.
 * `go` jumps to the FIRST byte of the file, so the function marked
 * __attribute__((section(".text.entry"))) is placed first, before anything else. */
ENTRY(entry)

SECTIONS
{
    . = 0x25000000;            /* where fatload puts the file */

    .text : {
        KEEP(*(.text.entry))   /* your entry function: must be first */
        *(.text*)              /* all other code */
    }
    .rodata : { *(.rodata*) }  /* constants, string literals like "hi" */
    .data   : { *(.data*) }    /* globals with a starting value */

    /* Globals WITHOUT a starting value. NOT stored in the .bin file, so this
     * RAM holds leftover garbage until your code zeroes it (later milestone). */
    .bss : {
        __bss_start = .;
        *(.bss*) *(COMMON)
        __bss_end = .;
    }

    /DISCARD/ : { *(.comment) *(.note*) }
}
