ARCH ?= x86_64
BUILDDIR ?= build/$(ARCH)
BUILD := $(abspath $(BUILDDIR))
ESP := $(BUILD)/esp
INCDIR := src/include
LINKER := src/linker
HOSTCC ?= cc
PYTHON ?= python3
MKFS_FAT ?= mkfs.fat

ifeq ($(ARCH),x86_64)
ARCH_DEFINE := ARCH_X86_64
EFI_NAME := BOOTX64.EFI
PE_MACHINE := 0x8664
ISA := -mno-red-zone -mgeneral-regs-only
FIRMWARE ?= /usr/share/qemu/OVMF.fd
PLATFORM = -M pc -cpu qemu64 -m 1536M -bios $(FIRMWARE)
PORT := vm.c gdt.c idt.c isr.S pic.c
else ifeq ($(ARCH),aarch64)
CROSS_COMPILE ?= aarch64-linux-gnu-
ARCH_DEFINE := ARCH_AARCH64
EFI_NAME := BOOTAA64.EFI
PE_MACHINE := 0xaa64
ISA := -mgeneral-regs-only -mno-outline-atomics
FIRMWARE ?= /usr/share/qemu-efi-aarch64/QEMU_EFI.fd
PLATFORM = -M virt,gic-version=2 -cpu cortex-a72 -m 512M -bios $(FIRMWARE)
PORT := vm.c gic.c vectors.S
DISK := mmio
else ifeq ($(ARCH),riscv64)
CROSS_COMPILE ?= riscv64-linux-gnu-
ARCH_DEFINE := ARCH_RISCV64
EFI_NAME := BOOTRISCV64.EFI
PE_MACHINE := 0x5064
ISA := -march=rv64gc -mabi=lp64d -mcmodel=medany -mno-relax
FIRMWARE ?= /usr/share/qemu-efi-riscv64/RISCV_VIRT_CODE.fd
FIRMWARE_VARS ?= /usr/share/qemu-efi-riscv64/RISCV_VIRT_VARS.fd
PLATFORM = -M virt -m 256M -bios default $(PFLASH)
PORT := vm.c plic.c trap.S trampoline.S
DISK := mmio
else ifeq ($(ARCH),loong64)
CROSS_COMPILE ?= loongarch64-linux-gnu-
ARCH_DEFINE := ARCH_LOONG64
EFI_NAME := BOOTLOONGARCH64.EFI
PE_MACHINE := 0x6264
ISA := -msoft-float
QEMU ?= qemu-system-loongarch64
FIRMWARE ?= /usr/share/qemu-efi-loongarch64/QEMU_EFI.fd
FIRMWARE_VARS ?= /usr/share/qemu-efi-loongarch64/QEMU_VARS.fd
PLATFORM = -M virt -m 512M $(PFLASH)
PORT := vm.c trap.S
else ifeq ($(ARCH),mips64el)
CROSS_COMPILE ?= mips64el-linux-gnuabi64-
ARCH_DEFINE := ARCH_MIPS64EL
EFI_NAME := BOOTMIPS64.EFI
PE_MACHINE := 0x166
ISA := -mabi=64 -march=mips64r2 -msoft-float -mno-mips16 -G0
KERNEL_ISA := -mno-abicalls -mno-check-zero-division
FIRMWARE ?= $(BUILD)/bios_loongson3.bin
PLATFORM = -M loongson3-virt -m 512M -bios $(FIRMWARE)
PORT := tlb.c trap.S
ESP_DEVICE := -device virtio-blk-pci,drive=esp,addr=0x4,disable-modern=on
else ifeq ($(ARCH),sw64)
CROSS_COMPILE ?= sw_64-sunway-linux-gnu-
ARCH_DEFINE := ARCH_SW64
EFI_NAME := BOOTSW64.EFI
PE_MACHINE := 0x0284
ISA := -mcpu=sw6b -Wa,-msw8a -msmall-data -msoft-float
FIRMWARE ?= $(dir $(shell command -v $(firstword $(QEMU))))../share/qemu/c4-uefi-bios-sw
PLATFORM = -M core4 -accel tcg -m 1024M -bios $(FIRMWARE)
PORT := vm.c trap.S
LINK_PAGE_SIZE := 8192
LIBGCC = $(shell $(CC) -print-libgcc-file-name)
ARCH_RUNTIME := $(BUILD)/kernel/arch/sw64/div.S.o
USER_ENTRY := $(BUILD)/user/entry.o
ESP_DEVICE := -device virtio-blk-pci,drive=esp,addr=0x4,disable-modern=on
else
$(error Unsupported ARCH=$(ARCH))
endif

QEMU ?= qemu-system-$(ARCH)
LINK_PAGE_SIZE ?= 4096
CC = $(CROSS_COMPILE)gcc
LD = $(CROSS_COMPILE)ld
OBJCOPY = $(CROSS_COMPILE)objcopy
DISK ?= pci
ESP_DEVICE ?= -device virtio-blk-pci,drive=esp,addr=0x4
ifeq ($(DISK),mmio)
FS_DEVICE := -global virtio-mmio.force-legacy=false -device virtio-blk-device,drive=root,bus=virtio-mmio-bus.0
else
FS_DEVICE := -device virtio-blk-pci,drive=root,addr=0x5,disable-modern=on,queue-size=8
endif
ifneq ($(FIRMWARE_VARS),)
VARS := $(BUILD)/vars.fd
PFLASH = -drive if=pflash,unit=0,format=raw,readonly=on,file=$(FIRMWARE) \
         -drive if=pflash,unit=1,format=raw,file=$(VARS)
$(VARS): $(FIRMWARE_VARS)
	@mkdir -p $(@D)
	cp $< $@
endif

.DEFAULT_GOAL := all
K := src/kernel
U := src/user
COMMON_FLAGS := -I$(INCDIR) -I$(K)/arch/$(ARCH) -D$(ARCH_DEFINE) -ffreestanding \
    -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables \
    -fno-common -fno-delete-null-pointer-checks -O2 -Wall -Wextra $(ISA)
KFLAGS := $(COMMON_FLAGS) $(KERNEL_ISA) -fno-pic -fno-pie -g \
    -Wno-unused-parameter -Wno-sign-compare -Wno-main
BFLAGS := $(COMMON_FLAGS) -fPIC -fshort-wchar -fvisibility=hidden
PORT_SRCS := $(addprefix arch/$(ARCH)/, entry.S swtch.S trap.c arch.c timer.c uart.c $(PORT))
COMMON_SRCS := main.c drivers/console.c drivers/font.c drivers/virtio_$(DISK).c \
    $(patsubst $(K)/%,%,$(wildcard $(addprefix $(K)/,lib/*.c mm/*.c fs/*.c proc/*.c)))
KOBJS := $(addprefix $(BUILD)/kernel/,$(addsuffix .o,$(PORT_SRCS) $(COMMON_SRCS))) $(ARCH_RUNTIME)
BOBJS := $(addprefix $(BUILD)/boot/,$(addsuffix .o,$(ARCH)/crt0.S $(ARCH)/main.c elf_loader.c)) $(ARCH_RUNTIME)
ULIB := $(USER_ENTRY) $(addprefix $(BUILD)/user/,ulib.o usys.o printf.o umalloc.o) $(ARCH_RUNTIME)
BIN_PROGRAMS := cat clear echo env grep kill ln ls mkdir rm rmdir sh sync touch wc
POWER_PROGRAMS := reboot halt shutdown
TEST_PROGRAMS := dorphan forktest forphan grind logstress stressfs usertests zombie
PROGRAMS := $(BIN_PROGRAMS) $(TEST_PROGRAMS) init power
UPROGS := $(addprefix $(BUILD)/user/_,$(PROGRAMS))
IMAGE := $(ESP)/EFI/BOOT/$(EFI_NAME)

.PHONY: all efi run run-nographic firmware check check-full check-recovery check-fat32 check-power clean info
all: $(IMAGE) $(ESP)/kernel.elf $(ESP)/startup.nsh $(BUILD)/fs.img
efi: $(IMAGE) $(ESP)/startup.nsh

$(BUILD)/kernel/%.c.o: $(K)/%.c
	@mkdir -p $(@D)
	$(CC) $(KFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/kernel/%.S.o: $(K)/%.S
	@mkdir -p $(@D)
	$(CC) $(KFLAGS) -MMD -MP -c -o $@ $<

$(ESP)/kernel.elf: $(KOBJS) $(LINKER)/kernel_$(ARCH).ld
	@mkdir -p $(@D)
	$(LD) -z max-page-size=$(LINK_PAGE_SIZE) -T $(filter %.ld,$^) -o $(BUILD)/kernel/kernel.elf $(KOBJS) $(LIBGCC)
	$(OBJCOPY) --strip-all $(BUILD)/kernel/kernel.elf $@

$(BUILD)/boot/%.c.o: src/boot/%.c
	@mkdir -p $(@D)
	$(CC) $(BFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/boot/%.S.o: src/boot/%.S
	@mkdir -p $(@D)
	$(CC) $(BFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/boot/boot.elf: $(BOBJS) $(LINKER)/boot_$(ARCH).lds
	$(LD) -shared -Bsymbolic --no-undefined -T $(filter %.lds,$^) -o $@ $(BOBJS) $(LIBGCC)

$(IMAGE): $(BUILD)/boot/boot.elf scripts/efi-pe.py
	@mkdir -p $(@D)
	$(OBJCOPY) -O binary -j .boot $< $(BUILD)/boot/boot.bin
	$(PYTHON) scripts/efi-pe.py $(PE_MACHINE) $(BUILD)/boot/boot.bin $@

$(ESP)/startup.nsh: Makefile
	@mkdir -p $(@D)
	printf '\\EFI\\BOOT\\%s\r\n' $(EFI_NAME) > $@

$(BUILD)/user/usys.S: $(U)/usys.pl
	@mkdir -p $(@D)
	perl $< $(ARCH) > $@

$(BUILD)/user/usys.o: $(BUILD)/user/usys.S
	$(CC) $(KFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/user/entry.o: $(K)/arch/$(ARCH)/userentry.S
	@mkdir -p $(@D)
	$(CC) $(KFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/user/%.o: $(U)/%.c
	@mkdir -p $(@D)
	$(CC) $(KFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/user/_%: $(BUILD)/user/%.o $(ULIB) $(LINKER)/user_$(ARCH).ld
	$(LD) -z max-page-size=$(LINK_PAGE_SIZE) -T $(filter %.ld,$^) -o $@ $(filter %.o,$^) $(LIBGCC)
	$(OBJCOPY) --strip-debug $@

$(BUILD)/mkfs: scripts/mkfs.c $(INCDIR)/fs.h $(INCDIR)/param.h $(INCDIR)/fat32.h
	@mkdir -p $(@D)
	$(HOSTCC) -iquote $(INCDIR) -o $@ $<

$(BUILD)/fs.img: Makefile $(BUILD)/mkfs README.md $(UPROGS)
	$(BUILD)/mkfs $@.tmp --fat32 /bin /sbin /dev /etc /root /tmp /tests /fat \
	    /etc/README=README.md /sbin/init=$(BUILD)/user/_init \
	    $(foreach prog,$(BIN_PROGRAMS),/bin/$(prog)=$(BUILD)/user/_$(prog)) \
	    $(foreach prog,$(POWER_PROGRAMS),/bin/$(prog)=$(BUILD)/user/_power) \
	    $(foreach prog,$(TEST_PROGRAMS),/tests/$(prog)=$(BUILD)/user/_$(prog))
	$(MKFS_FAT) -F 32 -S 512 -s 1 -n XV6FAT --invariant \
	    --offset=$$(($(shell sed -n 's/^#define FAT32_START //p' $(INCDIR)/fat32.h) * 2)) $@.tmp
	mv $@.tmp $@

firmware:
ifeq ($(ARCH),mips64el)
	@mkdir -p "$(dir $(FIRMWARE))"
	curl -fsSL --connect-timeout 15 --max-time 60 --retry 2 https://raw.githubusercontent.com/loongson-community/firmware-nonfree/10b1d147c08812843b2053fa214a7b73b44a8c3a/uefi/loongson3-virt/bios_loongson3.bin -o "$(FIRMWARE).tmp"
	printf '%s  %s\n' cda2abb0ea3a2467e27a31c95bbfc2fcbd684a49d843e69769b131b4d1bc4500 "$(FIRMWARE).tmp" | sha256sum -c -
	mv "$(FIRMWARE).tmp" "$(FIRMWARE)"
else
	test -r "$(FIRMWARE)" $(if $(FIRMWARE_VARS),&& test -r "$(FIRMWARE_VARS)")
endif

QEMU_ARGS = $(PLATFORM) -smp 1 -display none -net none \
    -drive if=none,id=esp,format=raw,file=fat:rw:$(ESP) $(ESP_DEVICE) \
    -drive if=none,id=root,format=raw,file=$(BUILD)/fs.img$(ROOT_OPTIONS) $(FS_DEVICE)

run run-nographic: all $(VARS)
	@test -r "$(FIRMWARE)" || { echo 'Run make ARCH=$(ARCH) firmware or set FIRMWARE'; exit 1; }
	$(QEMU) $(QEMU_ARGS) -serial mon:stdio

check check-full: ROOT_OPTIONS = ,snapshot=on
check check-full check-recovery check-fat32 check-power: all $(VARS)
	@test -r "$(FIRMWARE)" || { echo 'Run make ARCH=$(ARCH) firmware or set FIRMWARE'; exit 1; }
	$(PYTHON) scripts/check-qemu.py $(if $(filter check-full,$@),--full) $(if $(filter check-recovery,$@),--recovery-image $(BUILD)/fs.img) $(if $(filter check-fat32,$@),--fat32-image $(BUILD)/fs.img) $(if $(filter check-power,$@),--power-image $(BUILD)/fs.img) $(QEMU) $(QEMU_ARGS) -serial stdio -monitor none

clean:
	rm -rf -- "$(BUILD)"

info:
	@echo "$(ARCH): $(CC), $(QEMU), $(FIRMWARE)"

.PRECIOUS: $(BUILD)/user/%.o
-include $(KOBJS:.o=.d) $(BOBJS:.o=.d) $(wildcard $(BUILD)/user/*.d)
