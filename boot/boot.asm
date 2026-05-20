; ============================================================================
; NexusOS Bootloader - Multiboot Entry Point
; ============================================================================
; This is the entry point for the kernel. GRUB loads us here in 32-bit
; protected mode with the Multiboot information structure.
; ============================================================================

; Multiboot header constants
MBALIGN     equ 1 << 0                  ; Align loaded modules on page boundaries
MEMINFO     equ 1 << 1                  ; Provide memory map
VIDMODE     equ 1 << 2                  ; Video mode info
FLAGS       equ MBALIGN | MEMINFO | VIDMODE
MAGIC       equ 0x1BADB002             ; Multiboot magic number
CHECKSUM    equ -(MAGIC + FLAGS)        ; Checksum (magic + flags + checksum = 0)

; ============================================================================
; Multiboot Header
; ============================================================================
section .multiboot
align 4
    dd MAGIC
    dd FLAGS
    dd CHECKSUM
    ; Additional fields for video mode
    dd 0                                ; header_addr (unused)
    dd 0                                ; load_addr (unused)
    dd 0                                ; load_end_addr (unused)
    dd 0                                ; bss_end_addr (unused)
    dd 0                                ; entry_addr (unused)
    dd 0                                ; mode_type (0 = linear graphics)
    dd 1024                             ; width
    dd 768                              ; height
    dd 32                               ; depth (32 bits per pixel)

; ============================================================================
; Stack
; ============================================================================
section .bss
align 16
stack_bottom:
    resb 32768                          ; 32 KB kernel stack
stack_top:

; ============================================================================
; Kernel Entry Point
; ============================================================================
section .text
global _start
extern kernel_main

_start:
    ; Set up the stack
    mov esp, stack_top

    ; Push multiboot info pointer (ebx) and magic number (eax)
    push ebx                            ; Multiboot info structure pointer
    push eax                            ; Multiboot magic number

    ; Call the C kernel entry point
    call kernel_main

    ; If kernel_main returns, halt the CPU
    cli
.hang:
    hlt
    jmp .hang

; ============================================================================
; GDT Flush - Load the new GDT
; ============================================================================
global gdt_flush
gdt_flush:
    mov eax, [esp + 4]                  ; Get GDT pointer from argument
    lgdt [eax]                          ; Load the GDT

    ; Update segment registers
    mov ax, 0x10                        ; Kernel data segment (index 2, RPL 0)
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; Far jump to update CS to kernel code segment
    jmp 0x08:.flush                     ; Kernel code segment (index 1, RPL 0)
.flush:
    ret

; ============================================================================
; IDT Flush - Load the IDT
; ============================================================================
global idt_flush
idt_flush:
    mov eax, [esp + 4]                  ; Get IDT pointer from argument
    lidt [eax]                          ; Load the IDT
    ret

; ============================================================================
; ISR Stubs - Interrupt Service Routines (exceptions 0-31)
; ============================================================================
%macro ISR_NOERRCODE 1
global isr%1
isr%1:
    cli
    push dword 0                        ; Dummy error code
    push dword %1                       ; Interrupt number
    jmp isr_common_stub
%endmacro

%macro ISR_ERRCODE 1
global isr%1
isr%1:
    cli
    push dword %1                       ; Interrupt number (error code already pushed by CPU)
    jmp isr_common_stub
%endmacro

; CPU exceptions (ISR 0-31)
ISR_NOERRCODE 0                         ; Division by zero
ISR_NOERRCODE 1                         ; Debug
ISR_NOERRCODE 2                         ; Non-maskable interrupt
ISR_NOERRCODE 3                         ; Breakpoint
ISR_NOERRCODE 4                         ; Overflow
ISR_NOERRCODE 5                         ; Bound range exceeded
ISR_NOERRCODE 6                         ; Invalid opcode
ISR_NOERRCODE 7                         ; Device not available
ISR_ERRCODE   8                         ; Double fault
ISR_NOERRCODE 9                         ; Coprocessor segment overrun
ISR_ERRCODE   10                        ; Invalid TSS
ISR_ERRCODE   11                        ; Segment not present
ISR_ERRCODE   12                        ; Stack-segment fault
ISR_ERRCODE   13                        ; General protection fault
ISR_ERRCODE   14                        ; Page fault
ISR_NOERRCODE 15                        ; Reserved
ISR_NOERRCODE 16                        ; x87 FPU error
ISR_ERRCODE   17                        ; Alignment check
ISR_NOERRCODE 18                        ; Machine check
ISR_NOERRCODE 19                        ; SIMD floating-point
ISR_NOERRCODE 20                        ; Virtualization
ISR_NOERRCODE 21
ISR_NOERRCODE 22
ISR_NOERRCODE 23
ISR_NOERRCODE 24
ISR_NOERRCODE 25
ISR_NOERRCODE 26
ISR_NOERRCODE 27
ISR_NOERRCODE 28
ISR_NOERRCODE 29
ISR_NOERRCODE 30
ISR_NOERRCODE 31

; ============================================================================
; IRQ Stubs - Hardware Interrupts (IRQ 0-15, mapped to ISR 32-47)
; ============================================================================
%macro IRQ 2
global irq%1
irq%1:
    cli
    push dword 0                        ; Dummy error code
    push dword %2                       ; Interrupt number
    jmp irq_common_stub
%endmacro

IRQ 0, 32                              ; Timer
IRQ 1, 33                              ; Keyboard
IRQ 2, 34                              ; Cascade
IRQ 3, 35                              ; COM2
IRQ 4, 36                              ; COM1
IRQ 5, 37                              ; LPT2
IRQ 6, 38                              ; Floppy
IRQ 7, 39                              ; LPT1 / Spurious
IRQ 8, 40                              ; CMOS RTC
IRQ 9, 41                              ; Free
IRQ 10, 42                             ; Free
IRQ 11, 43                             ; Free
IRQ 12, 44                             ; PS/2 Mouse
IRQ 13, 45                             ; FPU
IRQ 14, 46                             ; Primary ATA
IRQ 15, 47                             ; Secondary ATA

; ============================================================================
; Common ISR Stub - saves state and calls C handler
; ============================================================================
extern isr_handler
isr_common_stub:
    ; Save all general purpose registers
    pusha

    ; Save data segment
    mov ax, ds
    push eax

    ; Load kernel data segment
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Call C handler
    push esp                            ; Push pointer to registers_t struct
    call isr_handler
    add esp, 4

    ; Restore data segment
    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Restore registers
    popa
    add esp, 8                          ; Remove error code and ISR number
    sti
    iret

; ============================================================================
; Common IRQ Stub - saves state and calls C handler
; ============================================================================
extern irq_handler
irq_common_stub:
    ; Save all general purpose registers
    pusha

    ; Save data segment
    mov ax, ds
    push eax

    ; Load kernel data segment
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Call C handler
    push esp
    call irq_handler
    add esp, 4

    ; Restore data segment
    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Restore registers
    popa
    add esp, 8
    sti
    iret
