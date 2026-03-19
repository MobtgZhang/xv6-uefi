#include "types.h"
#include "defs.h"
#include "arch.h"
#include "kbd.h"
#include "traps.h"

#define KBD_BUF_SIZE 128

static char kbd_buf[KBD_BUF_SIZE];
static volatile int kbd_head = 0;
static volatile int kbd_tail = 0;
static int shift_pressed = 0;
static int ctrl_pressed = 0;
static int capslock = 0;

static const char scancode_normal[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,  'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,  '\\','z','x','c','v','b','n','m',',','.','/',0,
    '*',0,  ' ', 0,
    0,0,0,0,0,0,0,0,0,0,
    0,0,
    0,0,0,'-',0,0,0,'+',0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0
};

static const char scancode_shift[128] = {
    0,  27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0,  'A','S','D','F','G','H','J','K','L',':','"','~',
    0,  '|','Z','X','C','V','B','N','M','<','>','?',0,
    '*',0,  ' ', 0,
    0,0,0,0,0,0,0,0,0,0,
    0,0,
    0,0,0,'-',0,0,0,'+',0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0
};

void kbd_init(void)
{
    pic_unmask(IRQ_KBD);
}

static void kbd_buf_put(char c)
{
    int next = (kbd_head + 1) % KBD_BUF_SIZE;
    if (next != kbd_tail) {
        kbd_buf[kbd_head] = c;
        kbd_head = next;
    }
}

void kbd_intr(void)
{
    uint8 sc = inb(KBD_DATA_PORT);

    if (sc & 0x80) {
        sc &= 0x7F;
        if (sc == 0x2A || sc == 0x36) shift_pressed = 0;
        if (sc == 0x1D) ctrl_pressed = 0;
        return;
    }

    if (sc == 0x2A || sc == 0x36) { shift_pressed = 1; return; }
    if (sc == 0x1D) { ctrl_pressed = 1; return; }
    if (sc == 0x3A) { capslock = !capslock; return; }

    char c;
    if (shift_pressed)
        c = scancode_shift[sc];
    else
        c = scancode_normal[sc];

    if (c == 0) return;

    if (capslock && c >= 'a' && c <= 'z')
        c -= 32;
    else if (capslock && c >= 'A' && c <= 'Z')
        c += 32;

    if (ctrl_pressed && c >= 'a' && c <= 'z')
        c = c - 'a' + 1;

    kbd_buf_put(c);
}

int kbd_getc(void)
{
    if (kbd_tail == kbd_head)
        return -1;
    char c = kbd_buf[kbd_tail];
    kbd_tail = (kbd_tail + 1) % KBD_BUF_SIZE;
    return c;
}
