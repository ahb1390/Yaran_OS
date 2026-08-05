#ifndef DRIVERS_VGA_H
#define DRIVERS_VGA_H

#include "../../lib/lib.h"

#define VGA_BASE 0xB8000
#define SCREEN_WIDTH 80
#define SCREEN_HEIGHT 25

void vga_init(void);
void vga_clear(void);
void vga_putchar(char c);
void vga_print(const char *str);
void vga_put_at(int x, int y, char c);
void vga_backspace(void);
void vga_newline(void);
void vga_update_cursor(void);
int  vga_get_cursor(void);     
void vga_set_cursor(int offset);
void vga_putchar_attr(char c, char attr);
void vga_print_attr(const char *str, char attr);
#endif
