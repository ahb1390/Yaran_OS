#include "vga.h"
#include "port.h"

static int cursor = 0;

static void scroll(void) {
    volatile unsigned char *vga = (volatile unsigned char *)VGA_BASE;
    for (int i = 0; i < SCREEN_WIDTH * (SCREEN_HEIGHT - 1); i++) {
        vga[i * 2] = vga[(i + SCREEN_WIDTH) * 2];
        vga[i * 2 + 1] = vga[(i + SCREEN_WIDTH) * 2 + 1];
    }
    for (int i = 0; i < SCREEN_WIDTH; i++) {
        int offset = (SCREEN_HEIGHT - 1) * SCREEN_WIDTH + i;
        vga[offset * 2] = ' ';
        vga[offset * 2 + 1] = 0x1F;
    }
    cursor -= SCREEN_WIDTH;
}

/* Update hardware cursor to match software position */
void vga_update_cursor(void) {
    unsigned short pos = cursor;
    outb(0x3D4, 0x0F);               // cursor low
    outb(0x3D5, (unsigned char)(pos & 0xFF));
    outb(0x3D4, 0x0E);               // cursor high
    outb(0x3D5, (unsigned char)((pos >> 8) & 0xFF));
}

/* Return current software cursor offset */
int vga_get_cursor(void) {
    return cursor;
}

/* Set software cursor to a specific offset and update hardware */
void vga_set_cursor(int offset) {
    if (offset < 0) offset = 0;
    if (offset >= SCREEN_WIDTH * SCREEN_HEIGHT)
        offset = SCREEN_WIDTH * SCREEN_HEIGHT - 1;
    cursor = offset;
    vga_update_cursor();
}

void vga_init(void) {
    vga_clear();
}

void vga_clear(void) {
    volatile unsigned char *vga = (volatile unsigned char *)VGA_BASE;
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        vga[i * 2] = ' ';
        vga[i * 2 + 1] = 0x1F;
    }
    cursor = 0;
    vga_update_cursor();
}

void vga_putchar(char c) {
    volatile unsigned char *vga = (volatile unsigned char *)VGA_BASE;
    if (c == '\n') {
        cursor = (cursor / SCREEN_WIDTH + 1) * SCREEN_WIDTH;
        if (cursor >= SCREEN_WIDTH * SCREEN_HEIGHT) {
            scroll();
        }
    } else if (c == '\r') {
        cursor = (cursor / SCREEN_WIDTH) * SCREEN_WIDTH;
    } else {
        if (cursor >= SCREEN_WIDTH * SCREEN_HEIGHT) scroll();
        int offset = cursor * 2;
        vga[offset] = c;
        vga[offset + 1] = 0x1F;
        cursor++;
    }
    vga_update_cursor();
}

void vga_print(const char *str) {
    while (*str) vga_putchar(*str++);
}

void vga_put_at(int x, int y, char c) {
    if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) return;
    volatile unsigned char *vga = (volatile unsigned char *)VGA_BASE;
    int offset = (y * SCREEN_WIDTH + x) * 2;
    vga[offset] = c;
    vga[offset + 1] = 0x1F;
    /* vga_put_at intentionally does not move the software cursor */
}

void vga_backspace(void) {
    if (cursor > 0) {
        cursor--;
        volatile unsigned char *vga = (volatile unsigned char *)VGA_BASE;
        vga[cursor * 2] = ' ';
        vga[cursor * 2 + 1] = 0x1F;
    }
    vga_update_cursor();
}

void vga_newline(void) {
    vga_putchar('\n');
}
void vga_putchar_attr(char c, char attr) {
    volatile unsigned char *vga = (volatile unsigned char *)VGA_BASE;
    if (c == '\n') {
        cursor = (cursor / SCREEN_WIDTH + 1) * SCREEN_WIDTH;
        if (cursor >= SCREEN_WIDTH * SCREEN_HEIGHT) {
            scroll();
        }
    } else if (c == '\r') {
        cursor = (cursor / SCREEN_WIDTH) * SCREEN_WIDTH;
    } else {
        if (cursor >= SCREEN_WIDTH * SCREEN_HEIGHT) scroll();
        int offset = cursor * 2;
        vga[offset] = c;
        vga[offset + 1] = attr;  // استفاده از ویژگی داده‌شده به‌جای 0x1F
        cursor++;
    }
    vga_update_cursor();
}
void vga_print_attr(const char *str, char attr) {
    while (*str) {
        vga_putchar_attr(*str, attr);
        str++;
    }
}
