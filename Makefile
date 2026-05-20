# ==============================================================================
# NexusOS - Build System
# ==============================================================================
# Cross-compilation Makefile for building a bootable x86 OS image.
#
# Requirements:
#   - i686-elf-gcc (cross-compiler)
#   - nasm (assembler)
#   - grub-mkrescue + xorriso (for ISO creation)
#   - qemu-system-i386 (for testing)
#
# Usage:
#   make          - Build the kernel binary
#   make iso      - Build a bootable ISO image
#   make run      - Run in QEMU
#   make clean    - Clean build artifacts
# ==============================================================================

# Cross-compiler prefix (Ubuntu: gcc-i686-linux-gnu)
CC      = i686-linux-gnu-gcc
AS      = nasm
LD      = i686-linux-gnu-gcc
OBJCOPY = i686-linux-gnu-objcopy

# Flags
CFLAGS  = -std=gnu99 -ffreestanding -O2 -Wall -Wextra -Werror \
          -fno-exceptions -fno-stack-protector -fno-builtin \
          -fno-pie -no-pie -nostdlib -nostdinc -I.
ASFLAGS = -f elf32
LDFLAGS = -T linker.ld -ffreestanding -O2 -nostdlib -no-pie -static \
          -Wl,-z,noexecstack -Wl,--build-id=none -Wl,--no-dynamic-linker -lgcc

# Output
KERNEL  = nexus.bin
ISO     = nexus.iso

# Source files
ASM_SOURCES = boot/boot.asm

C_SOURCES = kernel/kernel.c \
            kernel/gdt.c \
            kernel/idt.c \
            kernel/timer.c \
            kernel/pmm.c \
            kernel/heap.c \
            kernel/string.c \
            drivers/framebuffer.c \
            drivers/keyboard.c \
            drivers/mouse.c \
            gui/font.c \
            gui/font_data.c \
            gui/graphics.c \
            gui/window.c \
            gui/widgets.c \
            gui/desktop.c

# Object files
ASM_OBJECTS = $(ASM_SOURCES:.asm=.o)
C_OBJECTS   = $(C_SOURCES:.c=.o)
OBJECTS     = $(ASM_OBJECTS) $(C_OBJECTS)

# ==============================================================================
# Build Rules
# ==============================================================================

.PHONY: all iso run clean debug

all: $(KERNEL)

# Link the kernel
$(KERNEL): $(OBJECTS)
	@echo "[LINK] $@"
	$(LD) $(LDFLAGS) -o $@ $(OBJECTS)

# Compile assembly files
%.o: %.asm
	@echo "[ASM]  $<"
	$(AS) $(ASFLAGS) $< -o $@

# Compile C files
%.o: %.c
	@echo "[CC]   $<"
	$(CC) $(CFLAGS) -c $< -o $@

# ==============================================================================
# ISO Image
# ==============================================================================

iso: $(KERNEL)
	@echo "[ISO]  Building bootable ISO..."
	@mkdir -p isodir/boot/grub
	@cp $(KERNEL) isodir/boot/$(KERNEL)
	@cp grub.cfg isodir/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) isodir
	@echo "[DONE] $(ISO) created!"

# ==============================================================================
# Run in QEMU
# ==============================================================================

run: iso
	qemu-system-i386 -cdrom $(ISO) \
		-m 256M \
		-vga std \
		-serial stdio \
		-soundhw pcspk

# Run with debug output
debug: iso
	qemu-system-i386 -cdrom $(ISO) \
		-m 256M \
		-vga std \
		-serial stdio \
		-d int,cpu_reset \
		-no-reboot \
		-no-shutdown

# Run kernel directly (without ISO, using multiboot)
run-direct: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL) \
		-m 256M \
		-vga std \
		-serial stdio

# ==============================================================================
# Clean
# ==============================================================================

clean:
	@echo "[CLEAN] Removing build artifacts..."
	@rm -f $(OBJECTS) $(KERNEL) $(ISO)
	@rm -rf isodir
	@echo "[DONE] Clean complete."

# ==============================================================================
# Dependencies (auto-generated headers)
# ==============================================================================

kernel/kernel.o: kernel/kernel.c kernel/types.h kernel/io.h kernel/string.h \
                 kernel/gdt.h kernel/idt.h kernel/timer.h kernel/pmm.h \
                 kernel/heap.h drivers/framebuffer.h drivers/keyboard.h \
                 drivers/mouse.h gui/desktop.h
kernel/gdt.o:    kernel/gdt.c kernel/gdt.h kernel/types.h kernel/string.h
kernel/idt.o:    kernel/idt.c kernel/idt.h kernel/types.h kernel/io.h kernel/string.h
kernel/timer.o:  kernel/timer.c kernel/timer.h kernel/idt.h kernel/io.h
kernel/pmm.o:    kernel/pmm.c kernel/pmm.h kernel/types.h kernel/string.h
kernel/heap.o:   kernel/heap.c kernel/heap.h kernel/types.h kernel/string.h
kernel/string.o: kernel/string.c kernel/string.h kernel/types.h
drivers/framebuffer.o: drivers/framebuffer.c drivers/framebuffer.h kernel/types.h
drivers/keyboard.o: drivers/keyboard.c drivers/keyboard.h kernel/idt.h kernel/io.h
drivers/mouse.o: drivers/mouse.c drivers/mouse.h kernel/idt.h kernel/io.h
gui/font.o:     gui/font.c gui/font.h drivers/framebuffer.h kernel/string.h
gui/font_data.o: gui/font_data.c kernel/types.h
gui/graphics.o: gui/graphics.c gui/graphics.h drivers/framebuffer.h
gui/window.o:   gui/window.c gui/window.h gui/font.h kernel/string.h kernel/heap.h
gui/widgets.o:  gui/widgets.c gui/widgets.h gui/graphics.h gui/font.h kernel/string.h
gui/desktop.o:  gui/desktop.c gui/desktop.h gui/font.h gui/graphics.h gui/widgets.h \
                gui/window.h kernel/string.h kernel/timer.h kernel/pmm.h
