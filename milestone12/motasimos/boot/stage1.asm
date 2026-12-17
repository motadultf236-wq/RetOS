; ============================================================================
; MotasimOS - Stage 1 Bootloader (Master Boot Record)
; ----------------------------------------------------------------------------
; Loaded by the BIOS at physical address 0x7C00 in 16-bit real mode. Its only
; job is to locate Stage 2 on disk (immediately following this MBR sector)
; and load it using the INT 13h Extended Read service (LBA addressing), then
; transfer control to it. Fully original implementation.
; ============================================================================

BITS 16
ORG 0x7C00

STAGE2_LOAD_SEG   equ 0x0000
STAGE2_LOAD_OFF   equ 0x7E00
STAGE2_LBA_START  equ 1            ; first sector after the MBR
STAGE2_SECTORS    equ 4            ; 2048 bytes reserved for stage2

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    mov [boot_drive], dl          ; BIOS passes the boot drive number in DL

    mov si, msg_stage1
    call bios_print

    mov word  [dap_num_blocks], STAGE2_SECTORS
    mov word  [dap_offset], STAGE2_LOAD_OFF
    mov word  [dap_segment], STAGE2_LOAD_SEG
    mov dword [dap_lba_low], STAGE2_LBA_START
    mov dword [dap_lba_high], 0

    mov si, dap
    mov ah, 0x42                  ; INT 13h Extended Read
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    mov si, msg_ok
    call bios_print

    mov dl, [boot_drive]           ; stage2 will want the boot drive too
    jmp STAGE2_LOAD_SEG:STAGE2_LOAD_OFF

disk_error:
    mov si, msg_disk_err
    call bios_print
    jmp halt_forever

halt_forever:
    cli
    hlt
    jmp halt_forever

; ----------------------------------------------------------------------------
; bios_print: prints the null-terminated string at DS:SI via BIOS teletype
; (INT 10h, AH=0Eh). Clobbers nothing visible to the caller.
; ----------------------------------------------------------------------------
bios_print:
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

msg_stage1:      db "MotasimOS: stage1 loading stage2...", 13, 10, 0
msg_ok:          db "MotasimOS: stage2 loaded, jumping.", 13, 10, 0
msg_disk_err:    db "MotasimOS: stage1 disk read error, halting.", 13, 10, 0

; Disk Address Packet used by INT 13h AH=42h
dap:
dap_size:        db 0x10
                 db 0
dap_num_blocks:  dw 0
dap_offset:      dw 0
dap_segment:     dw 0
dap_lba_low:     dd 0
dap_lba_high:    dd 0

times 510-($-$$) db 0
dw 0xAA55
