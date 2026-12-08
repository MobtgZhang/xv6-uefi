#ifndef _DEFS_H_
#define _DEFS_H_

#include "types.h"

struct BootInfo;
struct spinlock;
struct inode;
int inodebusy(struct inode *);
struct inode *fatcreate(struct inode *, const char *, int);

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
void    clock_tick(void);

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

#include "cpu.h"

// clang-format off
struct buf;
struct context;
struct file;
struct inode;
struct pipe;
struct proc;
struct spinlock;
struct sleeplock;
struct stat;
struct superblock;

// bio.c
void            binit(void);
struct buf*     bread(uint, uint);
void            brelse(struct buf*);
void            bwrite(struct buf*);
void            bpin(struct buf*);
void            bunpin(struct buf*);

// console.c
void            consoleinit(void);
void            consoleintr(int);
void            consputc(int);

// exec.c
int             kexec(char*, char**, char**);

// file.c
struct file*    filealloc(void);
void            fileclose(struct file*);
struct file*    filedup(struct file*);
void            fileinit(void);
int             fileread(struct file*, uint64, int n);
int             filestat(struct file*, uint64 addr);
int             filewrite(struct file*, uint64, int n);

// fs.c
void            fsinit(int);
int             dirlink(struct inode*, char*, uint);
struct inode*   dirlookup(struct inode*, char*, uint*);
struct inode*   ialloc(uint, short);
struct inode*   idup(struct inode*);
void            iinit();
void            ilock(struct inode*);
void            iput(struct inode*);
void            iunlock(struct inode*);
void            iunlockput(struct inode*);
void            iupdate(struct inode*);
int             namecmp(const char*, const char*);
struct inode*   namei(char*);
struct inode*   nameiparent(char*, char*);
int             readi(struct inode*, int, uint64, uint, uint);
void            stati(struct inode*, struct stat*);
int             writei(struct inode*, int, uint64, uint, uint);
void            itrunc(struct inode*);
void            ireclaim(int);

// log.c
void            initlog(int, struct superblock*);
void            log_write(struct buf*);
void            logsync(void);
void            begin_op(void);
void            end_op(void);

// pipe.c
int             pipealloc(struct file**, struct file**);
void            pipeclose(struct pipe*, int);
int             piperead(struct pipe*, uint64, int);
int             pipewrite(struct pipe*, uint64, int);

// printk.c
void            printk(const char*, ...) __attribute__ ((format (printf, 1, 2)));
void            panic(const char*) __attribute__((noreturn));
void            printkinit(void);

// proc.c
int             cpuid(void);
void            kexit(int);
int             kfork(void);
int             growproc(int);
void            proc_mapstacks(pagetable_t);
pagetable_t     proc_pagetable(struct proc *);
void            proc_freepagetable(pagetable_t, uint64);
int             kkill(int);
int             killed(struct proc*);
void            setkilled(struct proc*);
struct cpu*     mycpu(void);
struct proc*    myproc();
void            procinit(void);
void            scheduler(void) __attribute__((noreturn));
void            sched(void);
void            sleep_prepare(void*);
void            sleep(void);
void            userinit(void);
int             kwait(uint64);
void            wakeup(void*);
void            yield(void);
int             either_copyout(int user_dst, uint64 dst, void *src, uint64 len);
int             either_copyin(void *dst, int user_src, uint64 src, uint64 len);
void            procdump(void);

// swtch.S
void            swtch(struct context*, struct context*);

// spinlock.c
int             holding(struct spinlock*);
void            push_off(void);
void            pop_off(void);

// sleeplock.c
void            acquiresleep(struct sleeplock*);
void            releasesleep(struct sleeplock*);
int             holdingsleep(struct sleeplock*);
void            initsleeplock(struct sleeplock*, char*);

char*           safestrcpy(char*, const char*, int);

// syscall.c
void            argint(int, int*);
int             argstr(int, char*, int);
void            argaddr(int, uint64 *);
int             fetchstr(uint64, char*, int);
int             fetchaddr(uint64, uint64*);
void            syscall();

// trap.c
extern uint     ticks;
void            trapinit(void);
void            trapinithart(void);
void            timer_start(void);
extern struct spinlock tickslock;
void            prepare_return(void);
void            arch_user_return(void) __attribute__((noreturn));

// uart.c
void            uartintr(void);

// vm.c
void            kvminit(void);
void            kvminithart(void);
pagetable_t     kvm_identity(void);
void            kvm_map_ram(pagetable_t);
uint64          arch_map_kstack(pagetable_t, int, uint64);
int             arch_map_trapframe(pagetable_t, uint64);
void            arch_unmap_trapframe(pagetable_t);
void            arch_switch_vm(pagetable_t);
void            usertrap_handle(int system_call, int timer, int page_fault, uint64 address);
void            kvmmap(pagetable_t, uint64, uint64, uint64, int);
int             mappages(pagetable_t, uint64, uint64, uint64, int);
pagetable_t     uvmcreate(void);
uint64          uvmalloc(pagetable_t, uint64, uint64, int);
uint64          uvmdealloc(pagetable_t, uint64, uint64);
int             uvmcopy(pagetable_t, pagetable_t, uint64);
void            uvmfree(pagetable_t, uint64);
void            uvmunmap(pagetable_t, uint64, uint64, int);
void            uvmclear(pagetable_t, uint64);
pte_t *         walk(pagetable_t, uint64, int);
uint64          walkaddr(pagetable_t, uint64);
int             copyout(pagetable_t, uint64, uint64, char *, uint64);
int             copyin(pagetable_t, uint64, char *, uint64, uint64);
int             copyinstr(pagetable_t, uint64, char *, uint64, uint64);
int             ismapped(pagetable_t, uint64);
uint64          vmfault(pagetable_t, uint64, uint64, int);

// virtio_disk.c
void            virtio_disk_init(void);
void            virtio_disk_rw(struct buf *, int);
void            virtio_disk_intr(void);

// number of elements in fixed-size array
#define NELEM(x) (sizeof(x) / sizeof((x)[0]))
#endif
