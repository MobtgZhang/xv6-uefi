#ifndef _DEFS_H_
#define _DEFS_H_

#include "types.h"

struct BootInfo;
struct spinlock;

/* lib/string.c */
void   *memset(void *dst, int c, size_t n);
void   *memcpy(void *dst, const void *src, size_t n);
void   *memmove(void *dst, const void *src, size_t n);
int     memcmp(const void *v1, const void *v2, size_t n);
size_t  strlen(const char *s);
int     strcmp(const char *s1, const char *s2);
int     strncmp(const char *s1, const char *s2, size_t n);
char   *strcpy(char *dst, const char *src);
char   *strncpy(char *dst, const char *src, size_t n);
char   *strcat(char *dst, const char *src);
char   *strchr(const char *s, int c);
void    itoa(int64 num, char *buf, int base);
void    utoa(uint64 num, char *buf, int base);

/* drivers/console.c */
void    console_init(uint32 *fb, uint32 w, uint32 h, uint32 pitch, int fmt);
void    console_clear(void);
void    console_putchar(char c);
void    console_puts(const char *s);
void    console_printf(const char *fmt, ...);
void    console_set_color(uint32 fg, uint32 bg);
int     console_get_row(void);
int     console_get_col(void);

/* arch-specific: uart (implemented per-architecture) */
void    uart_init(void);
void    uart_putc(char c);
void    uart_puts(const char *s);
int     uart_getc(void);

/* arch-specific: timer (implemented per-architecture) */
void    timer_init(uint32 freq);
uint64  timer_ticks(void);
void    timer_tick(void);

/* arch-specific: keyboard (implemented per-architecture) */
void    kbd_init(void);
int     kbd_getc(void);
void    kbd_intr(void);

/* arch-specific: interrupt controller (implemented per-architecture) */
void    irq_init(void);
void    irq_eoi(uint8 irq);
void    irq_mask(uint8 irq);
void    irq_unmask(uint8 irq);

/* mm/kalloc.c */
void    kalloc_init(struct BootInfo *info);
void   *kalloc(void);
void    kfree(void *pa);
uint64  kmem_free_pages(void);
uint64  kmem_total_pages(void);

/* mm/spinlock.c */
void    initlock(struct spinlock *lk, char *name);
void    acquire(struct spinlock *lk);
void    release(struct spinlock *lk);

/* shell/shell.c */
void    shell_run(void);

#endif
