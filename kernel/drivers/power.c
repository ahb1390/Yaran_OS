#include "power.h"

void shutdown(void)
{
    __asm__ volatile ("outw %0, %1" :: "a"((unsigned short)0x2000), "Nd"((unsigned short)0x604));

    __asm__ volatile ("cli; hlt");
    for (;;);
}

void reboot(void)
{
    __asm__ volatile ("outb %0, %1" :: "a"((unsigned char)0xFE), "Nd"((unsigned short)0x64));

    __asm__ volatile ("int $0");
}
