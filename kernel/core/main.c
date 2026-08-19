#include "../drivers/vga.h"
#include "../drivers/keyboard.h"
#include "../drivers/idt.h"
#include "../drivers/pic.h"
#include "../drivers/pit.h"
#include "../vfs/vfs.h"
#include "../shell/shell.h"
#include "../../lib/lib.h"
#include "../../apps/bash/bash.h"

static void type_text(const char *str, char attr, int delay) {
    while (*str) {
        vga_putchar_attr(*str, attr);
        for (volatile int i = 0; i < delay; i++) { }
        str++;
    }
}

void main(void) {
    vga_init();

    vga_print_attr("\n\n", 0x1F);

    type_text(" __   __ _    ____      _    _   _    ___  ____   \n", 0x1A, 2000);
    type_text(" \\ \\ / // \\  |  _ \\    / \\  | \\ | |  / _ \\/ ___|  \n", 0x1A, 2000);
    type_text("  \\ V // _ \\ | |_) |  / _ \\ |  \\| | | | | \\___ \\  \n", 0x1A, 2000);
    type_text("   | |/ ___ \\|  _ <  / ___ \\| |\\  | | |_| |___) | \n", 0x1A, 2000);
    type_text("   |_/_/   \\_\\_| \\_\\/_/   \\_\\_| \\_|  \\___/|____/  \n", 0x1A, 2000);

    vga_print_attr("\n", 0x1F);

    vga_print_attr("  Yaran OS – Forge your OS, forge your friendship.\n", 0x1B);
    vga_print_attr("\n", 0x1F);

    vga_print_attr("  Kernel  : YaranOS 32-bit v4.3 LTSC \n", 0x1F);
    vga_print_attr("  Shell   : Yaran Shell v1.2 + Bash 1.0\n", 0x1F);
    vga_print_attr("  Author  : amir hossein\n", 0x1F);
    vga_print_attr("  License : GNU GPL v3\n", 0x1F);

    vga_print_attr("\n  ----------------------------------------\n\n", 0x1F);

    idt_init();
    pic_init();
    pit_init();
    vfs_init();

    /* Boot directly into Yaran Shell (default) */
    /* To use Bash, type 'bash' command in Yaran Shell */
    shell_run();
}
