; ============================================================================
; MotasimOS - Stage 2 Bootloader
; ----------------------------------------------------------------------------
; Loaded by Stage 1 at 0x0000:0x7E00 in 16-bit real mode. Responsible for:
;   1. Enabling the A20 line (fast A20 gate via port 0x92)
;   2. Loading the kernel image from disk into memory at physical 0x10000
;   3. Building and loading a flat GDT
;   4. Switching the CPU into 32-bit protected mode
;   5. Transferring control to the kernel entry point
; Fully original implementation.
; ============================================================================

BITS 16
ORG 0x7E00

KERNEL_LOAD_SEG   equ 0x1000        ; 0x1000:0x0000 -> physical 0x10000
KERNEL_LOAD_OFF   equ 0x0000
KERNEL_LBA_START  equ 5             ; sectors 0 (stage1) + 1-4 (stage2) used
KERNEL_SECTORS    equ 128           ; 64 KB reserved for the kernel image
KERNEL_PHYS_ADDR  equ 0x10000

stage2_start:
    mov [boot_drive], dl

    mov si, msg_stage2
    call bios_print16

    call enable_a20
    call set_video_mode
    call load_kernel

    cli
    lgdt [gdt_descriptor]

    mov eax, cr0
    or eax, 1
    mov cr0, eax

    jmp CODE_SEG:protected_mode_entry

; ----------------------------------------------------------------------------
; enable_a20: fast A20 gate via the system control port (0x92).
; ----------------------------------------------------------------------------
enable_a20:
    in al, 0x92
    or al, 0x02
    and al, 0xFE
    out 0x92, al
    ret

; ----------------------------------------------------------------------------
; set_video_mode: switches into VGA mode 13h (320x200, 256 colors, linear
; framebuffer at physical 0xA0000) via BIOS INT 10h while still in real
; mode. Must happen before the protected-mode switch since BIOS calls are
; not available afterward.
; ----------------------------------------------------------------------------
set_video_mode:
    mov ax, 0x0013
    int 0x10
    ret

; ----------------------------------------------------------------------------
; load_kernel: reads the kernel image from disk into KERNEL_LOAD_SEG:OFF
; using the same INT 13h Extended Read mechanism as stage1.
; ----------------------------------------------------------------------------
load_kernel:
    mov word  [dap_num_blocks], KERNEL_SECTORS
    mov word  [dap_offset], KERNEL_LOAD_OFF
    mov word  [dap_segment], KERNEL_LOAD_SEG
    mov dword [dap_lba_low], KERNEL_LBA_START
    mov dword [dap_lba_high], 0

    mov si, dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc kernel_load_error
    ret

kernel_load_error:
    mov si, msg_kernel_err
    call bios_print16
    jmp halt_forever

halt_forever:
    cli
    hlt
    jmp halt_forever

; ----------------------------------------------------------------------------
; bios_print16: prints the null-terminated string at DS:SI via BIOS teletype.
; ----------------------------------------------------------------------------
bios_print16:
    pusha
.next_char:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp .next_char
.done:
    popa
    ret

boot_drive:      db 0
msg_stage2:      db "MotasimOS: stage2 running, entering protected mode...", 13, 10, 0
msg_kernel_err:  db "MotasimOS: stage2 kernel load error, halting.", 13, 10, 0

dap:
dap_size:        db 0x10
                 db 0
dap_num_blocks:  dw 0
dap_offset:      dw 0
dap_segment:     dw 0
dap_lba_low:     dd 0
dap_lba_high:    dd 0

; ----------------------------------------------------------------------------
; Flat GDT: null, 32-bit code (base 0, limit 4GB), 32-bit data (base 0, limit
; 4GB). Standard segmentation-bypass setup for a flat memory model.
; ----------------------------------------------------------------------------
align 8
gdt_start:
gdt_null:
    dq 0
gdt_code:
    dw 0xFFFF                  ; limit 0-15
    dw 0x0000                  ; base 0-15
    db 0x00                    ; base 16-23
    db 10011010b               ; access: present, ring0, code, exec/read
    db 11001111b               ; flags: 4KB granularity, 32-bit, limit 16-19
    db 0x00                    ; base 24-31
gdt_data:
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10010010b               ; access: present, ring0, data, read/write
    db 11001111b
    db 0x00
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

BITS 32
protected_mode_entry:
    mov ax, DATA_SEG
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000

    jmp KERNEL_PHYS_ADDR

times 2048-($-$$) db 0
