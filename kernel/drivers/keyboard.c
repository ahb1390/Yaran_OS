#include "keyboard.h"
#include "port.h"

unsigned char kbd_read_scancode(void)
{
    unsigned char code;
    do {
        while ((inb(0x64) & 0x01) == 0);
        code = inb(0x60);
        if (code == 0xE0) {
            while ((inb(0x64) & 0x01) == 0);
            code = inb(0x60);
        }
    } while (code & 0x80);
    return code;
}

unsigned char kbd_get_key(void)
{
    unsigned char last = 0;
    while (kbd_hit()) {
        unsigned char sc = inb(0x60);
        if (!(sc & 0x80))
            last = sc;
    }
    return last;
}

int kbd_hit(void)
{
    return (inb(0x64) & 0x01) != 0;
}

char kbd_scancode_to_ascii(unsigned char code)
{
    static const char map[128] = {
        0, 0, '1','2','3','4','5','6','7','8','9','0','-','=', 0,
        0, 'q','w','e','r','t','y','u','i','o','p','[',']', 0,
        0, 'a','s','d','f','g','h','j','k','l',';','\'','`', 0,
        '\\','z','x','c','v','b','n','m',',','.','/', 0, 0, 0, ' ',
    };
    if (code < 128)
        return map[code];
    return 0;
}

/* No kbd_is_special needed */
