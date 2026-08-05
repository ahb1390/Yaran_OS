/* Yaran OS Interactive Shell – ELF kernel, GRUB multiboot */
/* All output uses Latin-alphabet Persian commands */
/* No Persian characters anywhere in source */

/* Multiboot header */
__asm__ (
    ".section .multiboot\n"
    ".align 8\n"
    ".long 0x1BADB002\n"
    ".long 0x00000003\n"
    ".long - (0x1BADB002 + 0x00000003)\n"
    ".text\n"
);

#define VGA_BASE 0xB8000
#define SCREEN_WIDTH 80
#define SCREEN_HEIGHT 25

/* ----- Port I/O ----- */
static inline unsigned char inb(unsigned short port) {
    unsigned char result;
    __asm__ volatile ("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

/* ----- VGA and cursor ----- */
static int cursor = 0;

static void putchar_raw(char c) {
    volatile unsigned char *vga = (volatile unsigned char *)VGA_BASE;
    if (c == '\n') {
        cursor = (cursor / SCREEN_WIDTH + 1) * SCREEN_WIDTH;
        if (cursor >= SCREEN_WIDTH * SCREEN_HEIGHT) cursor = 0;
    } else {
        int offset = cursor * 2;
        vga[offset] = c;
        vga[offset + 1] = 0x1F;
        cursor++;
        if (cursor >= SCREEN_WIDTH * SCREEN_HEIGHT) cursor = 0;
    }
}

static void print(const char *str) {
    while (*str) putchar_raw(*str++);
}

static void clear_screen(void) {
    volatile unsigned char *vga = (volatile unsigned char *)VGA_BASE;
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        vga[i * 2] = ' ';
        vga[i * 2 + 1] = 0x1F;
    }
    cursor = 0;
}

/* String compare */
static int strcmp(const char *a, const char *b) {
    for (int i = 0; ; i++) {
        if (a[i] != b[i]) return 1;
        if (a[i] == '\0') return 0;
    }
}

/* Scan code to ASCII (US keyboard, lowercase only) */
static char scancode_to_ascii(unsigned char code) {
    static const char map[128] = {
        0, 0, '1','2','3','4','5','6','7','8','9','0','-','=', 0,
        0, 'q','w','e','r','t','y','u','i','o','p','[',']', 0,
        0, 'a','s','d','f','g','h','j','k','l',';','\'','`', 0,
        '\\','z','x','c','v','b','n','m',',','.','/', 0, 0, 0, ' ',
    };
    if (code < 128) return map[code];
    return 0;
}

static void handle_backspace(void) {
    if (cursor == 0) return;
    cursor--;
    volatile unsigned char *vga = (volatile unsigned char *)VGA_BASE;
    vga[cursor * 2] = ' ';
    vga[cursor * 2 + 1] = 0x1F;
}

/* Wait for a key press (ignore release codes) */
static unsigned char read_scancode(void) {
    unsigned char code;
    do {
        while ((inb(0x64) & 0x01) == 0);
        code = inb(0x60);
    } while (code & 0x80);
    return code;
}

/* ----- Main kernel ----- */
void main(void) {
    clear_screen();
    print("Yaran OS v1.0 \n");
    print("Dastoore 'komak' ra baraye rahnama vared konid.\n");
    print("________________________________________\n\n");

    char cmd[256];
    int cmd_len = 0;

    print("Yaran-OS> ");

    for (;;) {
        unsigned char sc = read_scancode();

        /* Enter key */
        if (sc == 0x1C) {
            putchar_raw('\n');
            cmd[cmd_len] = '\0';

            if (cmd_len == 0) {
                /* empty command */
            } else if (strcmp(cmd, "komak") == 0) {
                print("Dastoorat: komak, dorood, pak, khorooj\n");
            } else if (strcmp(cmd, "dorood") == 0) {
                print("Dorood bar to, duste man!\n");
            } else if (strcmp(cmd, "pak") == 0) {
                clear_screen();
            } else if (strcmp(cmd, "khorooj") == 0) {
                print("Yaran OS motevaqqef shod.\n");
                __asm__ volatile ("cli; hlt");
                for(;;);
            } else {
                print("Dastoore na shenakhte shod.\n");
            }

            cmd_len = 0;
            print("YaranOS> ");
            continue;
        }

        /* Backspace */
        if (sc == 0x0E) {
            if (cmd_len > 0) {
                cmd_len--;
                handle_backspace();
            }
            continue;
        }

        /* Printable characters */
        char ascii = scancode_to_ascii(sc);
        if (ascii != 0 && cmd_len < (int)sizeof(cmd) - 1) {
            cmd[cmd_len++] = ascii;
            putchar_raw(ascii);
        }
    }
}
