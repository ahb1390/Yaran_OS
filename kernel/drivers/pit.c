#include "pit.h"
#include "port.h"
static uint32_t divisor = 1193;
void pit_init(void) {
    outb(0x43, 0x34);
    outb(0x40, divisor & 0xFF);
    outb(0x40, (divisor >> 8) & 0xFF);
}
void sleep_poll(uint32_t ms) {
    for (uint32_t i = 0; i < ms; i++) {
        outb(0x43, 0xE2);
        uint8_t lo = inb(0x40), hi = inb(0x40);
        uint16_t prev = lo | (hi << 8);
        while (1) {
            outb(0x43, 0xE2);
            lo = inb(0x40); hi = inb(0x40);
            uint16_t cur = lo | (hi << 8);
            if (cur > prev) break;
            prev = cur;
        }
    }
}
