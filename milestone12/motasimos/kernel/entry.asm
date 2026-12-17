; ============================================================================
; MotasimOS - Kernel Entry Stub
; ----------------------------------------------------------------------------
; This is the very first code executed after stage2 jumps to physical address
; 0x10000 in 32-bit protected mode. It has no incoming stack, so it sets one
; up before calling into the C kernel. Placed in .text.entry so the linker
; script can guarantee it lands at the start of the kernel image regardless
; of object file link order.
; ============================================================================

BITS 32

KERNEL_STACK_SIZE equ 0x4000       ; 16 KB kernel stack

section .text.entry
global _start
extern kmain
extern __bss_start
extern __bss_end
extern MosBsod

_start:
    mov esp, kernel_stack_top
    mov ebp, esp

    ; Zero .bss before running any C code
    mov edi, __bss_start
    mov ecx, __bss_end
    sub ecx, edi
    xor eax, eax
    cld
    rep stosb

    call kmain

    ; kmain must never return - if it does, trigger BSOD
    push bsod_msg_return
    call MosBsod
    ; MosBsod is noreturn but hang here as a safety net
.hang:
    cli
    hlt
    jmp .hang

section .rodata
bsod_msg_return: db "KMAIN_RETURNED_UNEXPECTEDLY", 0

section .bss
align 16
kernel_stack_bottom:
    resb KERNEL_STACK_SIZE
kernel_stack_top:
