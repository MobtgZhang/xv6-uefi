/*
 * Built-in kernel shell for xv6-uefi.
 * Runs in kernel mode as a simple command interpreter.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"
#include "memlayout.h"
#include "bootinfo.h"

#define INPUT_BUF_SIZE 256

static char input_buf[INPUT_BUF_SIZE];
static int input_len;

static void prompt(void)
{
    console_set_color(0x0000FF00, 0x00000000);
    console_puts("xv6");
    console_set_color(0x00FFFFFF, 0x00000000);
    console_puts("$ ");
}

static int readline(void)
{
    input_len = 0;
    while (input_len < INPUT_BUF_SIZE - 1) {
        int c = kbd_getc();
        if (c < 0) {
            arch_halt();
            continue;
        }

        if (c == '\n' || c == '\r') {
            console_putchar('\n');
            input_buf[input_len] = 0;
            return 1;
        }

        if (c == '\b' || c == 127) {
            if (input_len > 0) {
                input_len--;
                console_putchar('\b');
            }
            continue;
        }

        if (c == 3) {
            console_puts("^C\n");
            input_len = 0;
            return 0;
        }

        if (c >= 32 && c < 127) {
            input_buf[input_len++] = (char)c;
            console_putchar((char)c);
        }
    }
    input_buf[input_len] = 0;
    return 1;
}

static int starts_with(const char *s, const char *prefix)
{
    while (*prefix) {
        if (*s++ != *prefix++)
            return 0;
    }
    return 1;
}

static void cmd_help(void)
{
    console_puts("Available commands:\n");
    console_puts("  help     - Show this help message\n");
    console_puts("  clear    - Clear screen\n");
    console_puts("  meminfo  - Show memory information\n");
    console_puts("  ticks    - Show timer ticks\n");
    console_puts("  echo ... - Echo text\n");
    console_puts("  reboot   - Reboot the system\n");
    console_puts("  cpuid    - Show CPU information\n");
}

static void cmd_meminfo(void)
{
    console_printf("Free pages:  %d (%d KB)\n",
        (int)kmem_free_pages(), (int)(kmem_free_pages() * 4));
    console_printf("Total pages: %d (%d KB)\n",
        (int)kmem_total_pages(), (int)(kmem_total_pages() * 4));
    console_printf("Used pages:  %d (%d KB)\n",
        (int)(kmem_total_pages() - kmem_free_pages()),
        (int)((kmem_total_pages() - kmem_free_pages()) * 4));
}

static void cmd_echo(const char *args)
{
    while (*args == ' ') args++;
    console_puts(args);
    console_putchar('\n');
}

static void cmd_reboot(void)
{
    console_puts("Rebooting...\n");
    arch_reboot();
}

static void exec_cmd(void)
{
    const char *cmd = input_buf;
    while (*cmd == ' ') cmd++;

    if (*cmd == 0)
        return;

    if (strcmp(cmd, "help") == 0)
        cmd_help();
    else if (strcmp(cmd, "clear") == 0)
        console_clear();
    else if (strcmp(cmd, "meminfo") == 0)
        cmd_meminfo();
    else if (strcmp(cmd, "ticks") == 0)
        console_printf("Timer ticks: %lu\n", (unsigned long)timer_ticks());
    else if (strcmp(cmd, "cpuid") == 0)
        arch_cpuinfo();
    else if (starts_with(cmd, "echo ") || strcmp(cmd, "echo") == 0)
        cmd_echo(cmd + 4);
    else if (strcmp(cmd, "reboot") == 0)
        cmd_reboot();
    else
        console_printf("Unknown command: %s\n", cmd);
}

void shell_run(void)
{
    console_puts("Welcome to xv6-uefi!\n");
    console_puts("Type 'help' for available commands.\n\n");

    while (1) {
        prompt();
        if (readline())
            exec_cmd();
    }
}
