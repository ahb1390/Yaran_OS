#include "idt.h"
#include "isr.h"

static idt_entry_t idt[IDT_SIZE];
static idt_ptr_t   idt_ptr;

extern uint32_t isr_stub_table[];   // آدرس استاب‌ها از asm می‌آید

void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags) {
    idt[num].base_low  = base & 0xFFFF;
    idt[num].base_high = (base >> 16) & 0xFFFF;
    idt[num].sel       = sel;
    idt[num].zero      = 0;
    idt[num].flags     = flags;
}

void idt_init(void) {
    idt_ptr.limit = sizeof(idt_entry_t) * IDT_SIZE - 1;
    idt_ptr.base  = (uint32_t)&idt;

    for (int i = 0; i < 48; i++) {
        idt_set_gate(i, isr_stub_table[i], 0x08, 0x8E);
    }

    __asm__ volatile ("lidt (%0)" :: "r"(&idt_ptr));
}
