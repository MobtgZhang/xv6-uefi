#include "types.h"
#include "defs.h"
#include <stdarg.h>

#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"

extern const uint8 font8x16[128][16];

#define FONT_W 8
#define FONT_H 16
#define TAB_STOP 8

static uint32 *fb;
static uint32 fb_width, fb_height, fb_pitch;
static int pixel_fmt;
static int cols, rows;
static int cur_col, cur_row;
static uint32 fg_color = 0x00FFFFFF;
static uint32 bg_color = 0x00000000;

static uint32 make_color(uint32 r, uint32 g, uint32 b)
{
    if (pixel_fmt == 1)
        return (b << 16) | (g << 8) | r;
    return (r << 16) | (g << 8) | b;
}

static uint32 convert_color(uint32 rgbx)
{
    uint32 r = (rgbx >> 16) & 0xFF;
    uint32 g = (rgbx >> 8)  & 0xFF;
    uint32 b =  rgbx        & 0xFF;
    return make_color(r, g, b);
}

void console_init(uint32 *framebuffer, uint32 w, uint32 h, uint32 pitch, int fmt)
{
    fb = framebuffer;
    fb_width = w;
    fb_height = h;
    fb_pitch = pitch;
    pixel_fmt = fmt;
    cols = w / FONT_W;
    rows = h / FONT_H;
    cur_col = 0;
    cur_row = 0;
}

void console_clear(void)
{
    if (!fb)
        return;
    uint32 bg = convert_color(bg_color);
    for (uint32 y = 0; y < fb_height; y++)
        for (uint32 x = 0; x < fb_width; x++)
            fb[y * fb_pitch + x] = bg;
    cur_col = 0;
    cur_row = 0;
}

void console_set_color(uint32 fg, uint32 bg)
{
    fg_color = fg;
    bg_color = bg;
}

int console_get_row(void) { return cur_row; }
int console_get_col(void) { return cur_col; }

static void draw_char(int col, int row, char c)
{
    uint32 fg = convert_color(fg_color);
    uint32 bg = convert_color(bg_color);
    uint8 ch = (uint8)c;
    if (ch > 127) ch = '?';
    const uint8 *glyph = font8x16[ch];
    uint32 base_x = col * FONT_W;
    uint32 base_y = row * FONT_H;

    for (int dy = 0; dy < FONT_H; dy++) {
        uint8 bits = glyph[dy];
        for (int dx = 0; dx < FONT_W; dx++) {
            uint32 px = base_x + dx;
            uint32 py = base_y + dy;
            if (px < fb_width && py < fb_height)
                fb[py * fb_pitch + px] = (bits & (0x80 >> dx)) ? fg : bg;
        }
    }
}

static void scroll_up(void)
{
    uint32 line_pixels = FONT_H * fb_pitch;
    memmove(fb, fb + line_pixels, (fb_height - FONT_H) * fb_pitch * sizeof(uint32));

    uint32 bg = convert_color(bg_color);
    uint32 *last_line = fb + (fb_height - FONT_H) * fb_pitch;
    for (uint32 y = 0; y < FONT_H; y++)
        for (uint32 x = 0; x < fb_width; x++)
            last_line[y * fb_pitch + x] = bg;
}

static void newline(void)
{
    cur_col = 0;
    cur_row++;
    if (cur_row >= rows) {
        scroll_up();
        cur_row = rows - 1;
    }
}

void console_putchar(char c)
{
    if (!fb) {
        if (c == '\n')
            uart_putc('\r');
        uart_putc(c);
        return;
    }
    if (c == '\n') {
        newline();
        return;
    }
    if (c == '\r') {
        cur_col = 0;
        return;
    }
    if (c == '\t') {
        int next = (cur_col + TAB_STOP) & ~(TAB_STOP - 1);
        while (cur_col < next && cur_col < cols)
            cur_col++;
        if (cur_col >= cols)
            newline();
        return;
    }
    if (c == '\b') {
        if (cur_col > 0) {
            cur_col--;
            draw_char(cur_col, cur_row, ' ');
        }
        return;
    }

    if (cur_col >= cols)
        newline();

    draw_char(cur_col, cur_row, c);
    cur_col++;
}

void console_puts(const char *s)
{
    while (*s)
        console_putchar(*s++);
}

static void print_int(int64 num, int base, int is_signed)
{
    char buf[32];
    if (is_signed)
        itoa(num, buf, base);
    else
        utoa((uint64)num, buf, base);
    console_puts(buf);
}

static void console_vprintf(const char *fmt, va_list ap)
{

    for (; *fmt; fmt++) {
        if (*fmt != '%') {
            console_putchar(*fmt);
            continue;
        }
        fmt++;
        int is_long = 0;
        if (*fmt == 'l') {
            is_long = 1;
            fmt++;
        }
        if (*fmt == 0)
            break;
        switch (*fmt) {
        case 'd':
            if (is_long)
                print_int(va_arg(ap, int64), 10, 1);
            else
                print_int(va_arg(ap, int), 10, 1);
            break;
        case 'u':
            if (is_long)
                print_int(va_arg(ap, uint64), 10, 0);
            else
                print_int(va_arg(ap, unsigned int), 10, 0);
            break;
        case 'x':
            if (is_long)
                print_int(va_arg(ap, uint64), 16, 0);
            else
                print_int(va_arg(ap, unsigned int), 16, 0);
            break;
        case 'p': {
            uint64 v = (uint64)va_arg(ap, void*);
            console_puts("0x");
            print_int(v, 16, 0);
            break;
        }
        case 's': {
            const char *s = va_arg(ap, const char*);
            console_puts(s ? s : "(null)");
            break;
        }
        case 'c':
            console_putchar((char)va_arg(ap, int));
            break;
        case '%':
            console_putchar('%');
            break;
        default:
            console_putchar('%');
            console_putchar(*fmt);
            break;
        }
    }

}

void console_printf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    console_vprintf(fmt, ap);
    va_end(ap);
}

#define BACKSPACE 0x100       // erase the last output character
#define C(x)      ((x) - '@') // Control-x

//
// send one character to the uart, but don't use
// interrupts or sleep(). safe to be called from
// interrupts, e.g. by printk and to echo input
// characters.
//
void
consputc(int c)
{
  if (c == BACKSPACE) {
    // if the user typed backspace, overwrite with a space.
    console_putchar('\b');
    console_putchar(' ');
    console_putchar('\b');
  } else {
    console_putchar(c);
  }
}

struct {
  struct spinlock lock;

  // input circular buffer
#define INPUT_BUF_SIZE 128
  char buf[INPUT_BUF_SIZE];
  uint r; // Read index
  uint w; // Write index
  uint e; // Edit index
} cons;

//
// user write() system calls to the console go here.
// uses sleep() and UART interrupts.
//
int
consolewrite(int user_src, uint64 src, int n)
{
  char buf[32]; // move batches from user space to uart.
  int i = 0;

  while (i < n) {
    int nn = sizeof(buf);
    if (nn > n - i)
      nn = n - i;
    if (either_copyin(buf, user_src, src + i, nn) == -1)
      break;
    for (int index = 0; index < nn; index++)
      console_putchar(buf[index]);
    i += nn;
  }

  return i;
}

//
// user read()s from the console go here.
// copy (up to) a whole input line to dst.
// user_dst indicates whether dst is a user
// or kernel address.
//
int
consoleread(int user_dst, uint64 dst, int n)
{
  uint target;
  int c;
  char cbuf;

  target = n;
  acquire(&cons.lock);
  while (n > 0) {
    // wait until interrupt handler has put some
    // input into cons.buffer.
    while (cons.r == cons.w) {
      if (killed(myproc())) {
        release(&cons.lock);
        return -1;
      }
      sleep_prepare(&cons.r);
      release(&cons.lock);
      sleep();
      acquire(&cons.lock);
    }

    c = cons.buf[cons.r++ % INPUT_BUF_SIZE];

    if (c == C('D')) { // end-of-file
      if (n < target) {
        // Save ^D for next time, to make sure
        // caller gets a 0-byte result.
        cons.r--;
      }
      break;
    }

    // copy the input byte to the user-space buffer.
    cbuf = c;
    if (either_copyout(user_dst, dst, &cbuf, 1) == -1)
      break;

    dst++;
    --n;

    if (c == '\n') {
      // a whole line has arrived, return to
      // the user-level read().
      break;
    }
  }
  release(&cons.lock);

  return target - n;
}

//
// the console input interrupt handler.
// uartintr() calls this for each input character.
// do erase/kill processing, append to cons.buf,
// wake up consoleread() if a whole line has arrived.
//
void
consoleintr(int c)
{
  acquire(&cons.lock);

  switch (c) {
  case C('P'): // Print process list.
    procdump();
    break;
  case C('U'): // Kill line.
    while (cons.e != cons.w &&
           cons.buf[(cons.e - 1) % INPUT_BUF_SIZE] != '\n') {
      cons.e--;
      consputc(BACKSPACE);
    }
    break;
  case C('H'): // Backspace
  case '\x7f': // Delete key
    if (cons.e != cons.w) {
      cons.e--;
      consputc(BACKSPACE);
    }
    break;
  default:
    if (c != 0 && cons.e - cons.r < INPUT_BUF_SIZE) {
      c = (c == '\r') ? '\n' : c;

      // echo back to the user.
      consputc(c);

      // store for consumption by consoleread().
      cons.buf[cons.e++ % INPUT_BUF_SIZE] = c;

      if (c == '\n' || c == C('D') || cons.e - cons.r == INPUT_BUF_SIZE) {
        // wake up consoleread() if a whole line (or end-of-file)
        // has arrived.
        cons.w = cons.e;
        wakeup(&cons.r);
      }
    }
    break;
  }

  release(&cons.lock);
}

void
consoleinit(void)
{
  initlock(&cons.lock, "cons");

  uart_init();

  // connect read and write system calls
  // to consoleread and consolewrite.
  devsw[CONSOLE].read = consoleread;
  devsw[CONSOLE].write = consolewrite;
}

static struct spinlock print_lock;

void uartintr(void)
{
    int ch;
    while ((ch = uart_getc()) >= 0)
        consoleintr(ch);
}

void printkinit(void)
{
    initlock(&print_lock, "print");
}

void printk(const char *fmt, ...)
{
    va_list ap;
    acquire(&print_lock);
    va_start(ap, fmt);
    console_vprintf(fmt, ap);
    va_end(ap);
    release(&print_lock);
}

void panic(const char *message)
{
    intr_off();
    console_printf("panic: %s\n", message);
    for (;;)
        ;
}
