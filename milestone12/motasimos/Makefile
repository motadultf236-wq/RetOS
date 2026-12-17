# ============================================================================
# MotasimOS - Milestone 1 Build
# ----------------------------------------------------------------------------
# Builds the two-stage bootloader and the C kernel, then assembles a raw
# disk image: [stage1 (512B)] [stage2 (2048B)] [kernel (64KB)].
# Requires: nasm, gcc (with -m32 support), ld, objcopy, qemu-system-i386.
# ============================================================================

ASM      := nasm
CC       := gcc
LD       := ld
OBJCOPY  := objcopy

CFLAGS   := -m32 -ffreestanding -fno-pic -fno-stack-protector -Wall -Wextra -O0 -c
LDFLAGS  := -m elf_i386 -T linker.ld -nostdlib

BUILD_DIR := build

STAGE1_SRC := boot/stage1.asm
STAGE2_SRC := boot/stage2.asm

KERNEL_C_SRCS   := kernel/kernel.c kernel/console.c kernel/graphics.c kernel/mouse.c kernel/keyboard.c kernel/font.c kernel/window.c kernel/wm.c kernel/desktop.c kernel/terminal.c kernel/editor.c kernel/explorer.c kernel/ata.c kernel/fs.c kernel/exec.c kernel/pci.c kernel/ne2000.c kernel/net.c kernel/arp.c kernel/icmp.c kernel/mailpkg.c kernel/bsod.c
KERNEL_ASM_SRCS := kernel/entry.asm

KERNEL_C_OBJS   := $(patsubst kernel/%.c,$(BUILD_DIR)/%.o,$(KERNEL_C_SRCS))
KERNEL_ASM_OBJS := $(patsubst kernel/%.asm,$(BUILD_DIR)/%.o,$(KERNEL_ASM_SRCS))

STAGE1_BIN := $(BUILD_DIR)/stage1.bin
STAGE2_BIN := $(BUILD_DIR)/stage2.bin
KERNEL_ELF := $(BUILD_DIR)/kernel.elf
KERNEL_BIN := $(BUILD_DIR)/kernel.bin
DISK_IMG   := $(BUILD_DIR)/disk.img

STAGE2_SECTORS := 4
KERNEL_SECTORS := 128

.PHONY: all clean run apps install-apps

all: $(DISK_IMG) install-apps

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(STAGE1_BIN): $(STAGE1_SRC) | $(BUILD_DIR)
	$(ASM) -f bin $< -o $@

$(STAGE2_BIN): $(STAGE2_SRC) | $(BUILD_DIR)
	$(ASM) -f bin $< -o $@

$(BUILD_DIR)/%.o: kernel/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD_DIR)/%.o: kernel/%.asm | $(BUILD_DIR)
	$(ASM) -f elf32 $< -o $@

$(KERNEL_ELF): $(KERNEL_ASM_OBJS) $(KERNEL_C_OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(KERNEL_ASM_OBJS) $(KERNEL_C_OBJS)

$(KERNEL_BIN): $(KERNEL_ELF)
	$(OBJCOPY) -O binary $< $@

$(DISK_IMG): $(STAGE1_BIN) $(STAGE2_BIN) $(KERNEL_BIN)
	@test $$(stat -c%s $(STAGE1_BIN)) -eq 512 || (echo "ERROR: stage1.bin must be exactly 512 bytes"; exit 1)
	@test $$(stat -c%s $(STAGE2_BIN)) -le $$(($(STAGE2_SECTORS)*512)) || (echo "ERROR: stage2.bin exceeds $(STAGE2_SECTORS) sectors"; exit 1)
	@test $$(stat -c%s $(KERNEL_BIN)) -le $$(($(KERNEL_SECTORS)*512)) || (echo "ERROR: kernel.bin exceeds $(KERNEL_SECTORS) sectors"; exit 1)
	cp $(STAGE2_BIN) $(BUILD_DIR)/stage2_padded.bin
	truncate -s $$(($(STAGE2_SECTORS)*512)) $(BUILD_DIR)/stage2_padded.bin
	cp $(KERNEL_BIN) $(BUILD_DIR)/kernel_padded.bin
	truncate -s $$(($(KERNEL_SECTORS)*512)) $(BUILD_DIR)/kernel_padded.bin
	cat $(STAGE1_BIN) $(BUILD_DIR)/stage2_padded.bin $(BUILD_DIR)/kernel_padded.bin > $(DISK_IMG)
	truncate -s 16M $(DISK_IMG)

# --- Host-side build tools (compiled natively - NOT freestanding, NOT
# part of MotasimOS itself, run only on the development machine) ---
MEXEGEN      := $(BUILD_DIR)/mexegen
MOSFSINSTALL := $(BUILD_DIR)/mosfsinstall

$(MEXEGEN): tools/mexegen.c | $(BUILD_DIR)
	gcc -o $@ tools/mexegen.c

$(MOSFSINSTALL): tools/mosfsinstall.c | $(BUILD_DIR)
	gcc -o $@ tools/mosfsinstall.c

# --- Example app: hello.mexe ---
APP_LDFLAGS := -m elf_i386 -T apps/hello/linker.ld -nostdlib

$(BUILD_DIR)/hello_app.o: apps/hello/main.c kernel/mosapi.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) apps/hello/main.c -o $@

$(BUILD_DIR)/hello.elf: $(BUILD_DIR)/hello_app.o apps/hello/linker.ld
	$(LD) $(APP_LDFLAGS) -o $@ $(BUILD_DIR)/hello_app.o

$(BUILD_DIR)/hello.bin: $(BUILD_DIR)/hello.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/hello.mexe: $(BUILD_DIR)/hello.bin $(MEXEGEN)
	$(MEXEGEN) $(BUILD_DIR)/hello.bin $@ 0

MPKGBUILD    := $(BUILD_DIR)/mpkgbuild

$(MPKGBUILD): tools/mpkgbuild.c | $(BUILD_DIR)
	gcc -o $@ tools/mpkgbuild.c

$(BUILD_DIR)/sysinfo_app.o: apps/sysinfo/main.c kernel/mosapi.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) apps/sysinfo/main.c -o $@

$(BUILD_DIR)/sysinfo.elf: $(BUILD_DIR)/sysinfo_app.o apps/sysinfo/linker.ld
	$(LD) -m elf_i386 -T apps/sysinfo/linker.ld -nostdlib -o $@ $(BUILD_DIR)/sysinfo_app.o

$(BUILD_DIR)/sysinfo.bin: $(BUILD_DIR)/sysinfo.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/sysinfo.mexe: $(BUILD_DIR)/sysinfo.bin $(MEXEGEN)
	$(MEXEGEN) $(BUILD_DIR)/sysinfo.bin $@ 0

$(BUILD_DIR)/guess_app.o: apps/guess/main.c kernel/mosapi.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) apps/guess/main.c -o $@

$(BUILD_DIR)/guess.elf: $(BUILD_DIR)/guess_app.o apps/guess/linker.ld
	$(LD) -m elf_i386 -T apps/guess/linker.ld -nostdlib -o $@ $(BUILD_DIR)/guess_app.o

$(BUILD_DIR)/guess.bin: $(BUILD_DIR)/guess.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/guess.mexe: $(BUILD_DIR)/guess.bin $(MEXEGEN)
	$(MEXEGEN) $(BUILD_DIR)/guess.bin $@ 0

$(BUILD_DIR)/react_app.o: apps/react/main.c kernel/mosapi.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) apps/react/main.c -o $@

$(BUILD_DIR)/react.elf: $(BUILD_DIR)/react_app.o apps/react/linker.ld
	$(LD) -m elf_i386 -T apps/react/linker.ld -nostdlib -o $@ $(BUILD_DIR)/react_app.o

$(BUILD_DIR)/react.bin: $(BUILD_DIR)/react.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/react.mexe: $(BUILD_DIR)/react.bin $(MEXEGEN)
	$(MEXEGEN) $(BUILD_DIR)/react.bin $@ 0

$(BUILD_DIR)/example.mpkg: packages/example.manifest $(BUILD_DIR)/hello.mexe $(BUILD_DIR)/sysinfo.mexe $(MPKGBUILD)
	$(MPKGBUILD) packages/example.manifest $@

apps: $(BUILD_DIR)/hello.mexe $(BUILD_DIR)/sysinfo.mexe $(BUILD_DIR)/guess.mexe $(BUILD_DIR)/react.mexe $(BUILD_DIR)/example.mpkg

install-apps: $(DISK_IMG) $(BUILD_DIR)/hello.mexe $(BUILD_DIR)/sysinfo.mexe $(BUILD_DIR)/guess.mexe $(BUILD_DIR)/react.mexe $(BUILD_DIR)/example.mpkg $(MOSFSINSTALL)
	$(MOSFSINSTALL) $(DISK_IMG) hello $(BUILD_DIR)/hello.mexe
	$(MOSFSINSTALL) $(DISK_IMG) sysinfo $(BUILD_DIR)/sysinfo.mexe
	$(MOSFSINSTALL) $(DISK_IMG) guess $(BUILD_DIR)/guess.mexe
	$(MOSFSINSTALL) $(DISK_IMG) react $(BUILD_DIR)/react.mexe
	$(MOSFSINSTALL) $(DISK_IMG) example.mpkg $(BUILD_DIR)/example.mpkg

run: $(DISK_IMG)
	qemu-system-i386 -drive format=raw,file=$(DISK_IMG)

clean:
	rm -rf $(BUILD_DIR)
