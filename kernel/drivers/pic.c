#include "pic.h"
#include "port.h"

void pic_init(void) {
    outb(PIC1_CMD, 0x11);
    outb(PIC2_CMD, 0x11);

    outb(PIC1_DATA, 0x20);
    outb(PIC2_DATA, 0x28);

    outb(PIC1_DATA, 0x04);  
    outb(PIC2_DATA, 0x02); 

    outb(PIC1_DATA, 0x01);
    outb(PIC2_DATA, 0x01);

    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
}

void pic_flush(void) {
    outb(PIC1_CMD, 0x20);
    outb(PIC2_CMD, 0x20);
}
