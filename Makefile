# xv6-uefi Multi-Architecture Build System
# Usage: make ARCH=x86_64       (default)
#        make ARCH=aarch64
#        make ARCH=riscv64
#        make ARCH=loong64
#        make ARCH=mips64el

ARCH     ?= x86_64
SRCDIR    = src
BUILDDIR  = build/$(ARCH)
INCDIR    = $(SRCDIR)/include

# ============================================================
# Per-architecture toolchain and flags
# ============================================================

ifeq ($(ARCH),x86_64)
  CROSS_COMPILE ?=
  ARCH_DEFINE    = -DARCH_X86_64
  QEMU           = qemu-system-x86_64
  OVMF          ?= /usr/share/qemu/OVMF.fd
  BOOT_CFLAGS    = -ffreestanding -fno-stack-protector -fpic -fshort-wchar \
                   -mno-red-zone -Wall -Wextra -std=gnu11 -O2
  BOOT_LDFLAGS   = -nostdlib -m i386pep --subsystem 10 -e _start -s --image-base 0
  BOOT_LDSCRIPT  =
  KERN_CFLAGS    = -ffreestanding -fno-stack-protector -mno-red-zone -fno-pic \
                   -Wall -Wextra -std=gnu11 -O2
  KERN_ASFLAGS   = -ffreestanding -fno-pic
  KERN_LDFLAGS   = -nostdlib -z max-page-size=0x1000
  KERN_LDSCRIPT  = $(SRCDIR)/linker/kernel_x86_64.ld
  EFI_BOOT_FILE  = BOOTX64.EFI
  QEMU_FLAGS     = -bios $(OVMF) \
                   -drive format=raw,file=fat:rw:$(BUILDDIR)/esp \
                   -serial stdio -m 128M -net none -vga std

else ifeq ($(ARCH),aarch64)
  CROSS_COMPILE ?= aarch64-linux-gnu-
  ARCH_DEFINE    = -DARCH_AARCH64
  QEMU           = qemu-system-aarch64
  OVMF          ?= /usr/share/qemu-efi-aarch64/QEMU_EFI.fd
  BOOT_CFLAGS    = -ffreestanding -fno-stack-protector -fpic -fshort-wchar \
                   -Wall -Wextra -std=gnu11 -O2
  BOOT_LDFLAGS   = -nostdlib -shared -Bsymbolic
  BOOT_LDSCRIPT  = -T $(SRCDIR)/linker/boot_aarch64.lds
  KERN_CFLAGS    = -ffreestanding -fno-stack-protector -fno-pic \
                   -Wall -Wextra -std=gnu11 -O2
  KERN_ASFLAGS   = -ffreestanding -fno-pic
  KERN_LDFLAGS   = -nostdlib -z max-page-size=0x1000
  KERN_LDSCRIPT  = $(SRCDIR)/linker/kernel_aarch64.ld
  EFI_BOOT_FILE  = BOOTAA64.EFI
  QEMU_FLAGS     = -M virt -cpu cortex-a72 -bios $(OVMF) \
                   -drive format=raw,file=fat:rw:$(BUILDDIR)/esp \
                   -serial stdio -m 256M -net none -device ramfb

else ifeq ($(ARCH),riscv64)
  CROSS_COMPILE ?= riscv64-linux-gnu-
  ARCH_DEFINE    = -DARCH_RISCV64
  QEMU           = qemu-system-riscv64
  OVMF          ?= /usr/share/qemu/opensbi-riscv64-generic-fw_dynamic.bin
  BOOT_CFLAGS    = -ffreestanding -fno-stack-protector -fpic -fshort-wchar \
                   -mcmodel=medany -Wall -Wextra -std=gnu11 -O2
  BOOT_LDFLAGS   = -nostdlib -shared -Bsymbolic
  BOOT_LDSCRIPT  = -T $(SRCDIR)/linker/boot_riscv64.lds
  KERN_CFLAGS    = -ffreestanding -fno-stack-protector -fno-pic \
                   -mcmodel=medany -Wall -Wextra -std=gnu11 -O2
  KERN_ASFLAGS   = -ffreestanding -fno-pic -mcmodel=medany
  KERN_LDFLAGS   = -nostdlib -z max-page-size=0x1000
  KERN_LDSCRIPT  = $(SRCDIR)/linker/kernel_riscv64.ld
  EFI_BOOT_FILE  = BOOTRISCV64.EFI
  QEMU_FLAGS     = -M virt -bios $(OVMF) \
                   -drive format=raw,file=fat:rw:$(BUILDDIR)/esp \
                   -serial stdio -m 256M -net none -device ramfb

else ifeq ($(ARCH),loong64)
  CROSS_COMPILE ?= loongarch64-linux-gnu-
  ARCH_DEFINE    = -DARCH_LOONG64
  QEMU           = qemu-system-loongarch64
  OVMF          ?= /usr/share/qemu/edk2-loongarch64-code.fd
  BOOT_CFLAGS    = -ffreestanding -fno-stack-protector -fpic -fshort-wchar \
                   -Wall -Wextra -std=gnu11 -O2
  BOOT_LDFLAGS   = -nostdlib -shared -Bsymbolic
  BOOT_LDSCRIPT  = -T $(SRCDIR)/linker/boot_loong64.lds
  KERN_CFLAGS    = -ffreestanding -fno-stack-protector -fno-pic \
                   -Wall -Wextra -std=gnu11 -O2
  KERN_ASFLAGS   = -ffreestanding -fno-pic
  KERN_LDFLAGS   = -nostdlib -z max-page-size=0x1000
  KERN_LDSCRIPT  = $(SRCDIR)/linker/kernel_loong64.ld
  EFI_BOOT_FILE  = BOOTLOONGARCH64.EFI
  QEMU_FLAGS     = -M virt -bios $(OVMF) \
                   -drive format=raw,file=fat:rw:$(BUILDDIR)/esp \
                   -serial stdio -m 256M -net none

else ifeq ($(ARCH),mips64el)
  CROSS_COMPILE ?= mips64el-linux-gnu-
  ARCH_DEFINE    = -DARCH_MIPS64EL
  QEMU           = qemu-system-mips64el
  OVMF          ?= /usr/share/qemu/edk2-mips64el-code.fd
  BOOT_CFLAGS    = -ffreestanding -fno-stack-protector -fpic -fshort-wchar \
                   -mabi=64 -Wall -Wextra -std=gnu11 -O2
  BOOT_LDFLAGS   = -nostdlib -shared -Bsymbolic
  BOOT_LDSCRIPT  = -T $(SRCDIR)/linker/boot_mips64el.lds
  KERN_CFLAGS    = -ffreestanding -fno-stack-protector -fno-pic \
                   -mabi=64 -Wall -Wextra -std=gnu11 -O2
  KERN_ASFLAGS   = -ffreestanding -fno-pic -mabi=64
  KERN_LDFLAGS   = -nostdlib -z max-page-size=0x1000
  KERN_LDSCRIPT  = $(SRCDIR)/linker/kernel_mips64el.ld
  EFI_BOOT_FILE  = BOOTMIPS64.EFI
  QEMU_FLAGS     = -M malta -bios $(OVMF) \
                   -drive format=raw,file=fat:rw:$(BUILDDIR)/esp \
                   -serial stdio -m 256M -net none

else
  $(error Unsupported ARCH=$(ARCH). Use: x86_64, aarch64, riscv64, loong64, mips64el)
endif

# ============================================================
# Toolchain
# ============================================================

CC      = $(CROSS_COMPILE)gcc
LD      = $(CROSS_COMPILE)ld
OBJCOPY = $(CROSS_COMPILE)objcopy

INCLUDES = -I $(INCDIR) $(ARCH_DEFINE)

# ============================================================
# Source files
# ============================================================

# Common kernel sources
KERN_COMMON_C = $(SRCDIR)/kernel/main.c \
                $(SRCDIR)/kernel/drivers/console.c \
                $(SRCDIR)/kernel/drivers/font.c \
                $(SRCDIR)/kernel/mm/kalloc.c \
                $(SRCDIR)/kernel/mm/spinlock.c \
                $(SRCDIR)/kernel/lib/string.c \
                $(SRCDIR)/kernel/shell/shell.c

# Architecture-specific kernel sources
KERN_ARCH_C = $(wildcard $(SRCDIR)/kernel/arch/$(ARCH)/*.c)
KERN_ARCH_S = $(wildcard $(SRCDIR)/kernel/arch/$(ARCH)/*.S)

# Boot sources
BOOT_C = $(wildcard $(SRCDIR)/boot/$(ARCH)/*.c)
BOOT_S = $(wildcard $(SRCDIR)/boot/$(ARCH)/*.S)

# ============================================================
# Object files (placed in build directory)
# ============================================================

KERN_OBJS = $(patsubst $(SRCDIR)/%.S,$(BUILDDIR)/%.o,$(KERN_ARCH_S)) \
            $(patsubst $(SRCDIR)/%.c,$(BUILDDIR)/%.o,$(KERN_COMMON_C) $(KERN_ARCH_C))

BOOT_OBJS = $(patsubst $(SRCDIR)/%.S,$(BUILDDIR)/%.o,$(BOOT_S)) \
            $(patsubst $(SRCDIR)/%.c,$(BUILDDIR)/%.o,$(BOOT_C))

# ============================================================
# Targets
# ============================================================

.PHONY: all run run-nographic clean distclean info

all: $(BUILDDIR)/esp/EFI/BOOT/$(EFI_BOOT_FILE) $(BUILDDIR)/esp/kernel.bin

# -- Compile rules --

$(BUILDDIR)/boot/%.o: $(SRCDIR)/boot/%.S
	@mkdir -p $(dir $@)
	$(CC) $(INCLUDES) -c -o $@ $<

$(BUILDDIR)/boot/%.o: $(SRCDIR)/boot/%.c
	@mkdir -p $(dir $@)
	$(CC) $(BOOT_CFLAGS) $(INCLUDES) -c -o $@ $<

$(BUILDDIR)/kernel/%.o: $(SRCDIR)/kernel/%.c
	@mkdir -p $(dir $@)
	$(CC) $(KERN_CFLAGS) $(INCLUDES) -c -o $@ $<

$(BUILDDIR)/kernel/%.o: $(SRCDIR)/kernel/%.S
	@mkdir -p $(dir $@)
	$(CC) $(KERN_ASFLAGS) $(INCLUDES) -c -o $@ $<

# -- Bootloader --

ifeq ($(ARCH),x86_64)
$(BUILDDIR)/esp/EFI/BOOT/$(EFI_BOOT_FILE): $(BOOT_OBJS)
	@mkdir -p $(dir $@)
	$(LD) $(BOOT_LDFLAGS) -o $@ $(BOOT_OBJS)
	@$(OBJCOPY) -R .comment -R .note.gnu.build-id $@ 2>/dev/null || true
	@echo "  $(EFI_BOOT_FILE) built -> $@"
else
$(BUILDDIR)/boot/boot.so: $(BOOT_OBJS)
	@mkdir -p $(dir $@)
	$(LD) $(BOOT_LDFLAGS) $(BOOT_LDSCRIPT) -o $@ $(BOOT_OBJS)

$(BUILDDIR)/esp/EFI/BOOT/$(EFI_BOOT_FILE): $(BUILDDIR)/boot/boot.so
	@mkdir -p $(dir $@)
	$(OBJCOPY) -O binary $< $@
	@echo "  $(EFI_BOOT_FILE) built -> $@"
endif

# -- Kernel --

$(BUILDDIR)/kernel/kernel.elf: $(KERN_OBJS) $(KERN_LDSCRIPT)
	@mkdir -p $(dir $@)
	$(LD) $(KERN_LDFLAGS) -T $(KERN_LDSCRIPT) -o $@ $(KERN_OBJS)
	@echo "  kernel.elf built -> $@"

$(BUILDDIR)/esp/kernel.bin: $(BUILDDIR)/kernel/kernel.elf
	@mkdir -p $(BUILDDIR)/esp
	$(OBJCOPY) -O binary $< $@
	@cp startup.nsh $(BUILDDIR)/esp/
	@echo "  kernel.bin built -> $@"

# -- Run --

run: all
	$(QEMU) $(QEMU_FLAGS)

run-nographic: all
	$(QEMU) $(QEMU_FLAGS) -nographic

# -- Clean --

clean:
	rm -rf $(BUILDDIR)

distclean:
	rm -rf build

# -- Info --

info:
	@echo "Architecture:    $(ARCH)"
	@echo "Cross-compile:   $(CROSS_COMPILE)"
	@echo "CC:              $(CC)"
	@echo "LD:              $(LD)"
	@echo "QEMU:            $(QEMU)"
	@echo "OVMF:            $(OVMF)"
	@echo "EFI file:        $(EFI_BOOT_FILE)"
	@echo "Build directory: $(BUILDDIR)"
	@echo ""
	@echo "Kernel objects:  $(KERN_OBJS)"
	@echo "Boot objects:    $(BOOT_OBJS)"
