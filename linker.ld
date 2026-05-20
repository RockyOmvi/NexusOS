/* ============================================================================
 * NexusOS Linker Script
 * ============================================================================
 * Defines the memory layout for the kernel binary.
 * The kernel is loaded at 1MB (0x100000) by GRUB.
 *
 * IMPORTANT: The multiboot header MUST appear within the first 8KB of the
 * ELF file. We explicitly discard Linux-specific sections that
 * i686-linux-gnu-gcc inserts (.interp, .note.*, .gnu.*, etc.)
 * ============================================================================ */

OUTPUT_FORMAT(elf32-i386)
OUTPUT_ARCH(i386)
ENTRY(_start)

SECTIONS
{
    /* Kernel starts at 1MB mark */
    . = 1M;

    /* Multiboot header must come FIRST — within the first 8KB */
    .multiboot ALIGN(4) :
    {
        *(.multiboot)
    }

    /* Text (code) section */
    .text ALIGN(4K) :
    {
        *(.text)
        *(.text.*)
    }

    /* Read-only data */
    .rodata ALIGN(4K) :
    {
        *(.rodata)
        *(.rodata.*)
    }

    /* Read-write initialized data */
    .data ALIGN(4K) :
    {
        *(.data)
        *(.data.*)
    }

    /* Read-write uninitialized data (BSS) */
    .bss ALIGN(4K) :
    {
        *(COMMON)
        *(.bss)
        *(.bss.*)
    }

    /* Record the end of the kernel for memory management */
    _kernel_end = .;

    /* Discard all Linux-specific sections that i686-linux-gnu-gcc adds.
     * These push the multiboot header past the 8KB mark where GRUB looks. */
    /DISCARD/ :
    {
        *(.comment)
        *(.note.*)
        *(.gnu.*)
        *(.eh_frame)
        *(.eh_frame_hdr)
        *(.interp)
        *(.dynamic)
        *(.dynsym)
        *(.dynstr)
        *(.rel.*)
        *(.rela.*)
        *(.hash)
        *(.got)
        *(.got.plt)
        *(.plt)
        *(.plt.got)
    }
}
