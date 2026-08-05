#include "isr.h"
#include "vga.h"
#include "port.h"

void isr_handler(uint8_t int_no) {
    // مدیریت IRQها (int_no = 32..47)
    if (int_no >= 32 && int_no <= 47) {
        // ارسال EOI به PIC اصلی (Master)
        outb(0x20, 0x20);
        // اگر وقفه از PIC ثانویه (Slave) بود، به آن هم EOI بده
        if (int_no >= 40)
            outb(0xA0, 0x20);
    }
}
