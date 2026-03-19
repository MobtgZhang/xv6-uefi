#include "types.h"
#include "defs.h"
#include <stdarg.h>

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

void console_printf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);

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

    va_end(ap);
}
