/* Yaran OS - Minimal ELF kernel for GRUB */
/* ALL text LATIN alphabet - no Persian chars */

/* Multiboot header - must be in first 8KB of ELF */
__asm__ (
    ".section .multiboot\n"
    ".align 8\n"
    ".long 0x1BADB002\n"       /* magic */
    ".long 0x00000003\n"       /* flags: align + memory info */
    ".long - (0x1BADB002 + 0x00000003)\n"  /* checksum */
    ".text\n"
);

#define VGA_ADDR 0xB8000

void main(void) {
    volatile unsigned char *vga = (volatile unsigned char *)VGA_ADDR;

    /* Clear screen with blue background & white foreground */
    for (int i = 0; i < 80 * 25 * 2; i += 2) {
        vga[i] = ' ';
        vga[i + 1] = 0x1F;   /* 0x1F = white on blue */
    }

    /* Print minimal message */
    const char *msg = "Yaran OS booted successfully!";
    for (int j = 0; msg[j] != '\0'; j++) {
        vga[j * 2] = msg[j];
        vga[j * 2 + 1] = 0x1F;
    }

    /* Halt forever */
    while (1) {
        __asm__ ("hlt");
    }
}
