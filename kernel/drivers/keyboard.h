#ifndef DRIVERS_KEYBOARD_H
#define DRIVERS_KEYBOARD_H

unsigned char kbd_read_scancode(void);
unsigned char kbd_get_key(void);
int kbd_hit(void);
int kbd_is_special(unsigned char code);
char kbd_scancode_to_ascii(unsigned char code);

#endif
