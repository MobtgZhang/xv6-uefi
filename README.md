# xv6-uefi — 多架构 UEFI 微内核操作系统

一个受 xv6 启发的教学操作系统，通过 UEFI 引导，支持多种 64 位处理器架构。

## 支持的架构

| 架构 | 状态 | QEMU 目标 | EFI 文件 |
|------|------|-----------|----------|
| x86_64 | 完整实现 | `qemu-system-x86_64` | `BOOTX64.EFI` |
| aarch64 | 骨架框架 | `qemu-system-aarch64` | `BOOTAA64.EFI` |
| riscv64 | 骨架框架 | `qemu-system-riscv64` | `BOOTRISCV64.EFI` |
| loong64 | 骨架框架 | `qemu-system-loongarch64` | `BOOTLOONGARCH64.EFI` |
| mips64el | 骨架框架 | `qemu-system-mips64el` | `BOOTMIPS64.EFI` |

## 项目结构

```
├── Makefile                  # 多架构构建系统
├── startup.nsh               # UEFI Shell 自动启动脚本
├── scripts/
│   └── run-qemu.sh           # QEMU 一键运行脚本
├── src/
│   ├── boot/                 # UEFI 引导程序 (每架构独立)
│   │   ├── x86_64/
│   │   ├── aarch64/
│   │   ├── riscv64/
│   │   ├── loong64/
│   │   └── mips64el/
│   ├── include/              # 公共头文件
│   │   ├── arch.h            # 架构抽象层接口
│   │   ├── bootinfo.h        # 启动信息结构
│   │   ├── defs.h            # 全局函数声明
│   │   ├── efi.h             # UEFI 协议定义
│   │   ├── types.h           # 基本类型定义
│   │   └── arch/             # 架构特定头文件
│   │       ├── x86_64.h
│   │       ├── aarch64.h
│   │       ├── riscv64.h
│   │       ├── loong64.h
│   │       └── mips64el.h
│   ├── kernel/
│   │   ├── main.c            # 通用内核入口
│   │   ├── arch/             # 架构特定内核代码
│   │   │   ├── x86_64/       # GDT, IDT, PIC, PIT, PS/2, COM1
│   │   │   ├── aarch64/      # GIC, ARM Timer, PL011
│   │   │   ├── riscv64/      # PLIC, SBI Timer, NS16550
│   │   │   ├── loong64/      # EXTIOI, LoongArch Timer
│   │   │   └── mips64el/     # CP0, Count/Compare Timer
│   │   ├── drivers/          # 通用设备驱动
│   │   │   ├── console.c     # 帧缓冲控制台 (GOP)
│   │   │   └── font.c        # 8x16 VGA 位图字体
│   │   ├── mm/               # 内存管理
│   │   │   ├── kalloc.c      # 物理页分配器
│   │   │   └── spinlock.c    # 自旋锁
│   │   ├── lib/              # 通用库
│   │   │   └── string.c      # 字符串操作
│   │   └── shell/            # 内核 Shell
│   │       └── shell.c
│   └── linker/               # 链接脚本 (每架构)
│       ├── boot_*.lds
│       └── kernel_*.ld
└── build/                    # 构建产物 (自动生成, gitignored)
    └── <ARCH>/
        ├── boot/
        ├── kernel/
        └── esp/              # UEFI ESP 分区
```

## 编译依赖

### x86_64 (本机编译)

```bash
sudo apt install gcc make qemu-system-x86 ovmf
```

### 交叉编译 (其他架构)

```bash
# aarch64
sudo apt install gcc-aarch64-linux-gnu qemu-system-arm qemu-efi-aarch64

# riscv64
sudo apt install gcc-riscv64-linux-gnu qemu-system-riscv64

# loong64
sudo apt install gcc-loongarch64-linux-gnu qemu-system-loongarch64

# mips64el
sudo apt install gcc-mips64el-linux-gnu qemu-system-mips
```

## 构建与运行

```bash
# 编译 (默认 x86_64)
make

# 编译指定架构
make ARCH=aarch64

# 编译并在 QEMU 中运行
make run

# 指定架构运行
make ARCH=x86_64 run

# 无图形模式 (仅串口)
make run-nographic

# 使用便捷脚本
./scripts/run-qemu.sh x86_64

# 清理当前架构构建产物
make clean

# 清理所有架构构建产物
make distclean

# 查看构建信息
make info
```

## Shell 命令

启动后进入内核 Shell，支持以下命令：

| 命令 | 说明 |
|------|------|
| `help` | 显示帮助信息 |
| `clear` | 清屏 |
| `meminfo` | 显示内存信息 |
| `ticks` | 显示定时器计数 |
| `echo ...` | 回显文本 |
| `cpuid` | 显示 CPU 信息 |
| `reboot` | 重启系统 |

## 架构抽象层

项目通过 `arch.h` 定义统一的架构接口：

```c
void arch_init(void);          // 架构特定初始化
void arch_enable_irq(void);    // 启用中断
void arch_disable_irq(void);   // 禁用中断
void arch_halt(void);          // 处理器空闲等待
void arch_reboot(void);        // 重启系统
void arch_cpuinfo(void);       // 显示 CPU 信息
```

每个架构在 `src/kernel/arch/<arch>/arch.c` 中实现这些接口。

## 启动流程

1. UEFI 固件加载 `EFI/BOOT/BOOT*.EFI`
2. UEFI 引导程序初始化 GOP 帧缓冲，加载 `kernel.bin` 到内存
3. 获取内存映射，退出 Boot Services
4. 跳转到内核入口 `_start`，传递 `BootInfo` 结构
5. 内核初始化控制台、架构硬件、内存分配器
6. 启动内核 Shell

## 许可证

MIT License
