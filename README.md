# 🖥️ NexusOS

A custom GUI-based operating system built entirely from scratch.

![Architecture: x86](https://img.shields.io/badge/Architecture-x86-blue)
![Language: C/ASM](https://img.shields.io/badge/Language-C%20%2F%20Assembly-orange)
![License: MIT](https://img.shields.io/badge/License-MIT-green)

## Features

### Kernel
- **Multiboot-compliant bootloader** — GRUB compatible
- **Global Descriptor Table (GDT)** — Flat memory model segmentation
- **Interrupt Descriptor Table (IDT)** — CPU exceptions & hardware IRQs
- **PIC remapping** — 8259 Programmable Interrupt Controller
- **PIT Timer** — 100 Hz tick with sleep/uptime support
- **Physical Memory Manager** — Bitmap-based page frame allocator
- **Kernel Heap** — First-fit allocator with coalescing (kmalloc/kfree)
- **Serial debug output** — COM1 logging

### Drivers
- **VESA Framebuffer** — 1024x768 @ 32bpp with double buffering
- **PS/2 Keyboard** — Full US layout with modifiers (Shift, Ctrl, Alt, CapsLock)
- **PS/2 Mouse** — Interrupt-driven with absolute positioning

### GUI
- **2D Graphics Engine** — Lines, circles, rectangles, rounded rects, gradients
- **Bitmap Font Renderer** — 8x16 VGA-style font for all printable ASCII
- **Window Manager** — Draggable windows, z-ordering, minimize, close
- **Widget Toolkit** — Buttons, labels, progress bars, text boxes
- **Desktop Environment** — Wallpaper, taskbar, system tray, desktop icons
- **Mouse Cursor** — Hardware-accelerated arrow cursor with shadow

### Built-in Applications
- **About NexusOS** — System info window with logo
- **System Monitor** — CPU, memory usage, kernel info
- **Terminal** — Basic terminal emulator

## Building

### Prerequisites

1. **i686-elf Cross-Compiler Toolchain**
   ```bash
   # On Ubuntu/Debian:
   sudo apt install build-essential bison flex libgmp-dev libmpc-dev libmpfr-dev texinfo

   # Build the cross-compiler (see https://wiki.osdev.org/GCC_Cross-Compiler)
   # Or install pre-built: sudo apt install gcc-i686-linux-gnu
   ```

2. **NASM Assembler**
   ```bash
   sudo apt install nasm
   ```

3. **GRUB & xorriso** (for ISO creation)
   ```bash
   sudo apt install grub-pc-bin grub-common xorriso mtools
   ```

4. **QEMU** (for testing)
   ```bash
   sudo apt install qemu-system-x86
   ```

### Build & Run

```bash
# Build the kernel binary
make

# Create bootable ISO
make iso

# Run in QEMU
make run

# Run with debug output
make debug

# Clean build artifacts
make clean
```

## Project Structure

```
nexus-os/
├── boot/
│   └── boot.asm          # Multiboot entry, GDT/IDT flush, ISR/IRQ stubs
├── kernel/
│   ├── kernel.c          # Main entry point
│   ├── gdt.c/h           # Global Descriptor Table
│   ├── idt.c/h           # Interrupt Descriptor Table
│   ├── timer.c/h         # PIT timer driver
│   ├── pmm.c/h           # Physical Memory Manager
│   ├── heap.c/h          # Kernel heap allocator
│   ├── string.c/h        # String utilities
│   ├── types.h           # Type definitions
│   └── io.h              # I/O port access
├── drivers/
│   ├── framebuffer.c/h   # VESA framebuffer driver
│   ├── keyboard.c/h      # PS/2 keyboard driver
│   └── mouse.c/h         # PS/2 mouse driver
├── gui/
│   ├── font.c/h          # Font renderer
│   ├── font_data.c       # 8x16 bitmap font data
│   ├── graphics.c/h      # 2D graphics primitives
│   ├── window.c/h        # Window manager
│   ├── widgets.c/h       # Widget toolkit
│   └── desktop.c/h       # Desktop environment
├── linker.ld             # Kernel linker script
├── grub.cfg              # GRUB configuration
├── Makefile              # Build system
└── README.md             # This file
```

## Architecture

```
┌─────────────────────────────────────────────────────────────────┐
│                      Desktop Environment                        │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────────┐   │
│  │  About   │  │ Sys Mon  │  │ Terminal │  │  Taskbar     │   │
│  └──────────┘  └──────────┘  └──────────┘  └──────────────┘   │
├─────────────────────────────────────────────────────────────────┤
│                       Window Manager                            │
│             (Z-order, dragging, events)                         │
├───────────────┬───────────────┬─────────────────────────────────┤
│  Widget       │  Graphics     │  Font Renderer                  │
│  Toolkit      │  Primitives   │  (8x16 bitmap)                  │
├───────────────┴───────────────┴─────────────────────────────────┤
│                     Framebuffer Driver                           │
│              (VESA VBE, 1024x768, 32bpp)                       │
├───────────┬──────────┬──────────┬───────────────────────────────┤
│ Keyboard  │  Mouse   │  Timer   │  Serial (COM1)               │
│  (PS/2)   │  (PS/2)  │  (PIT)   │  Debug Output                │
├───────────┴──────────┴──────────┴───────────────────────────────┤
│                    Interrupt System                              │
│           IDT → ISR/IRQ → PIC → Handler dispatch                │
├─────────────────────────────────────────────────────────────────┤
│                   Memory Management                             │
│        PMM (bitmap) → Heap (first-fit linked list)             │
├─────────────────────────────────────────────────────────────────┤
│                      GDT (flat model)                           │
├─────────────────────────────────────────────────────────────────┤
│                   Multiboot Bootloader                          │
│                   (GRUB → boot.asm)                             │
└─────────────────────────────────────────────────────────────────┘
```

## License

MIT License - See [LICENSE](LICENSE) for details.
