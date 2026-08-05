/* Yaran OS 2.0 – Virtual File System, Text Editor, Memory Allocator */
/* Multiboot ELF kernel for GRUB – all text transliterated Persian */
/* No Persian Unicode characters anywhere */

/* Multiboot header – must be first in ELF */
__asm__ (
    ".section .multiboot\n"
    ".align 8\n"
    ".long 0x1BADB002\n"
    ".long 0x00000003\n"
    ".long - (0x1BADB002 + 0x00000003)\n"
    ".text\n"
);

/* ----- Constants ----- */
#define VGA_BASE 0xB8000
#define SCREEN_WIDTH 80
#define SCREEN_HEIGHT 25

#define MAX_FILES 16
#define MAX_FILENAME 32
#define MAX_FILE_SIZE 1024

/* ----- Heap for simple allocator (1MB after kernel) ----- */
static char heap[0x10000];  // 64KB heap
static char *heap_ptr = heap;

/* ----- VFS File structure ----- */
typedef struct {
    char name[MAX_FILENAME];
    char data[MAX_FILE_SIZE];
    int size;                // actual used bytes in data
    int used;                // 1 if file exists
} File;

static File files[MAX_FILES];

/* ----- Memory allocator (simple bump allocator) ----- */
void *malloc(unsigned int size) {
    if (heap_ptr + size > heap + sizeof(heap)) return 0;
    void *ptr = heap_ptr;
    heap_ptr += size;
    return ptr;
}

/* ----- Port I/O ----- */
static inline unsigned char inb(unsigned short port) {
    unsigned char result;
    __asm__ volatile ("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

/* ----- VGA Text Mode ----- */
static int cursor = 0;

static void putchar_raw(char c) {
    volatile unsigned char *vga = (volatile unsigned char *)VGA_BASE;
    if (c == '\n') {
        cursor = (cursor / SCREEN_WIDTH + 1) * SCREEN_WIDTH;
        if (cursor >= SCREEN_WIDTH * SCREEN_HEIGHT) cursor = 0;
    } else if (c == '\r') {
        cursor = (cursor / SCREEN_WIDTH) * SCREEN_WIDTH;  // go to start of line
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

static void newline(void) { print("\n"); }

/* ----- String helpers ----- */
static int strlen(const char *s) {
    int i = 0;
    while (s[i]) i++;
    return i;
}

static int strcmp(const char *a, const char *b) {
    for (int i = 0; ; i++) {
        if (a[i] != b[i]) return 1;
        if (a[i] == '\0') return 0;
    }
}

static int strncmp(const char *a, const char *b, int n) {
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i]) return 1;
        if (a[i] == '\0') return 0;
    }
    return 0;
}

static void strcpy(char *dst, const char *src) {
    while (*src) *dst++ = *src++;
    *dst = '\0';
}

static void strncpy(char *dst, const char *src, int n) {
    int i;
    for (i = 0; i < n && src[i]; i++) dst[i] = src[i];
    for (; i < n; i++) dst[i] = '\0';
}

static int isspace(char c) {
    return (c == ' ' || c == '\t');
}

/* Trim leading spaces, return pointer to first non-space */
static const char *skip_spaces(const char *p) {
    while (*p && isspace(*p)) p++;
    return p;
}

/* Find next space or end; returns length of word */
static int word_len(const char *p) {
    int len = 0;
    while (p[len] && !isspace(p[len])) len++;
    return len;
}

/* ----- Keyboard ----- */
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

static unsigned char read_scancode(void) {
    unsigned char code;
    do {
        while ((inb(0x64) & 0x01) == 0);
        code = inb(0x60);
    } while (code & 0x80);
    return code;
}

/* ----- Virtual File System ----- */
static void vfs_init(void) {
    for (int i = 0; i < MAX_FILES; i++) {
        files[i].used = 0;
        files[i].size = 0;
        files[i].name[0] = '\0';
    }
}

static File *vfs_find(const char *name) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].used && strcmp(files[i].name, name) == 0) {
            return &files[i];
        }
    }
    return 0;
}

static File *vfs_create(const char *name) {
    // Check duplicate
    if (vfs_find(name)) return 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (!files[i].used) {
            strncpy(files[i].name, name, MAX_FILENAME - 1);
            files[i].used = 1;
            files[i].size = 0;
            files[i].data[0] = '\0';
            return &files[i];
        }
    }
    return 0; // no free slot
}

static int vfs_write(File *f, const char *data, int len) {
    if (len >= MAX_FILE_SIZE) len = MAX_FILE_SIZE - 1;
    for (int i = 0; i < len; i++) f->data[i] = data[i];
    f->data[len] = '\0';
    f->size = len;
    return len;
}

static void vfs_delete(const char *name) {
    File *f = vfs_find(name);
    if (f) {
        f->used = 0;
        f->size = 0;
        f->name[0] = '\0';
    }
}

static void vfs_list(void) {
    print("FILES:\n");
    int found = 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].used) {
            print("  ");
            print(files[i].name);
            print(" (");
            // print size as simple integer
            char sz[10];
            int n = files[i].size;
            int idx = 0;
            if (n == 0) sz[idx++] = '0';
            else {
                char tmp[10];
                int t = 0;
                while (n) { tmp[t++] = '0' + (n % 10); n /= 10; }
                while (t) sz[idx++] = tmp[--t];
            }
            sz[idx] = '\0';
            print(sz);
            print(" B)\n");
            found = 1;
        }
    }
    if (!found) print("  (empty)\n");
}

/* ----- Command Handlers ----- */
static void cmd_help(void) {
    print("Dastoorat:\n");
    print("  komak          - in rahnama\n");
    print("  naskheh        - naskheh yaran-os\n");
    print("  pak            - pak kardan safhe\n");
    print("  khorooj        - khorooj az Yaran OS\n");
    print("  tarikh         - namayesh tarikh\n");
    print("  list           - namayesh list file-ha\n");
    print("  sakhtan <nam>  - sakht file jadid\n");
    print("  khondan <nam>  - khondan file va namayesh\n");
    print("  pakf <nam>     - hazf file\n");
    print("  virayesh <nam> - virayesh file (sadeh)\n");
    print("  neveshtan <nam> <matn>  - neveshtan matn dar file\n");
}

static void cmd_naskheh(void) {
    print("naskheh yaran os shma hast ver-3 \n");
}

static void cmd_tarikh(void) {
    print("Emrooz: 20 Ordibehesht 1405 (Placeholder)\n");
}

static void cmd_list(void) {
    vfs_list();
}

static void cmd_sakhtan(const char *name) {
    if (!name || !*name) {
        print("Usage: sakhtan <name>\n"); return;
    }
    if (vfs_find(name)) {
        print("File vojod darad.\n");
    } else if (vfs_create(name)) {
        print("File sakhte shod.\n");
    } else {
        print("Fazaye kafi nist.\n");
    }
}

static void cmd_neveshtan(const char *name, const char *data) {
    if (!name || !*name) {
        print("Usage: neveshtan <name> <matn>\n"); return;
    }
    File *f = vfs_find(name);
    if (!f) {
        f = vfs_create(name);
        if (!f) {
            print("Nemotavan file ra sakht.\n");
            return;
        }
    }
    int len = data ? strlen(data) : 0;
    vfs_write(f, data, len);
    print("Neveshte shod.\n");
}

static void cmd_khondan(const char *name) {
    if (!name || !*name) {
        print("Usage: khondan <name>\n"); return;
    }
    File *f = vfs_find(name);
    if (!f) {
        print("File peyda nashod.\n");
        return;
    }
    print(f->data);
    print("\n");
}

static void cmd_pakf(const char *name) {
    if (!name || !*name) {
        print("Usage: pakf <name>\n"); return;
    }
    if (!vfs_find(name)) {
        print("File peyda nashod.\n"); return;
    }
    vfs_delete(name);
    print("File hazf shod.\n");
}

static void cmd_virayesh(const char *name) {
    if (!name || !*name) {
        print("Usage: virayesh <name>\n"); return;
    }
    File *f = vfs_find(name);
    if (!f) {
        f = vfs_create(name);
        if (!f) {
            print("Nemotavan file ra sakht.\n");
            return;
        }
    }
    print("Virayeshgar: matn jadid ra vared konid, bad Enter (max 50 char).\n");
    print("> ");
    char buf[60];
    int pos = 0;
    buf[0] = '\0';
    // Simple read line loop
    while (1) {
        unsigned char sc = read_scancode();
        if (sc == 0x1C) { // Enter
            putchar_raw('\n');
            buf[pos] = '\0';
            break;
        } else if (sc == 0x0E) { // Backspace
            if (pos > 0) {
                pos--;
                handle_backspace();
            }
        } else {
            char c = scancode_to_ascii(sc);
            if (c && pos < 50) {
                buf[pos++] = c;
                putchar_raw(c);
            }
        }
    }
    vfs_write(f, buf, pos);
    print("File zakhire shod.\n");
}

/* ----- Command parser and dispatcher ----- */
static void run_command(char *cmd_line) {
    // Trim leading spaces
    const char *p = skip_spaces(cmd_line);
    if (!*p) return;

    // Extract first word
    int wlen = word_len(p);
    char command[32];
    if (wlen > 31) wlen = 31;
    for (int i = 0; i < wlen; i++) command[i] = p[i];
    command[wlen] = '\0';

    // Move p past command and spaces
    p += wlen;
    p = skip_spaces(p);

    // Now dispatch
    if (strcmp(command, "komak") == 0) {
        cmd_help();
    } else if (strcmp(command, "naskheh") == 0) {
        cmd_naskheh();
    } else if (strcmp(command, "pak") == 0) {
        clear_screen();
    } else if (strcmp(command, "khorooj") == 0) {
        print("Yaran OS motevaqqef shod.\n");
        __asm__ volatile ("cli; hlt");
        for(;;);
    } else if (strcmp(command, "tarikh") == 0) {
        cmd_tarikh();
    } else if (strcmp(command, "list") == 0) {
        cmd_list();
    } else if (strcmp(command, "sakhtan") == 0) {
        cmd_sakhtan(skip_spaces(p));
    } else if (strcmp(command, "neveshtan") == 0) {
        // Extract filename, then rest is data
        const char *fname = p;
        int fname_len = word_len(fname);
        char name[32];
        if (fname_len > 31) fname_len = 31;
        for (int i = 0; i < fname_len; i++) name[i] = fname[i];
        name[fname_len] = '\0';
        fname += fname_len;
        fname = skip_spaces(fname);
        cmd_neveshtan(name, fname);
    } else if (strcmp(command, "khondan") == 0) {
        cmd_khondan(p);
    } else if (strcmp(command, "pakf") == 0) {
        cmd_pakf(p);
    } else if (strcmp(command, "virayesh") == 0) {
        cmd_virayesh(p);
    } else {
        print("Dastoore na shenakhte shod: ");
        print(command);
        print("\n");
    }
}

/* ----- Kernel Main ----- */
void main(void) {
    // Initialize VFS
    vfs_init();

    clear_screen();
    print("Yaran OS v3.1 LTSC \n");
    print("                              ___  ____  \n");
    print(" _   _  __ _ _ __ __ _ _ __  / _ \\/ ___| \n");
    print("| | | |/ _` | '__/ _` | '_ \\| | | \\___ \\ \n");
    print("| |_| | (_| | | | (_| | | | | |_| |___) |\n");
    print("\\__, |\\__,_|_|  \\__,_|_| |_|\\___/|____/ \n");
    print(" |___/                                   \n");
    char input[256];
    int input_len = 0;
    print("YaranOS> ");

    for (;;) {
        unsigned char sc = read_scancode();

        if (sc == 0x1C) {  // Enter
            putchar_raw('\n');
            input[input_len] = '\0';
            if (input_len > 0) {
                run_command(input);
            }
            input_len = 0;
            print("YaranOS> ");
        } else if (sc == 0x0E) {  // Backspace
            if (input_len > 0) {
                input_len--;
                handle_backspace();
            }
        } else {
            char c = scancode_to_ascii(sc);
            if (c && input_len < sizeof(input) - 1) {
                input[input_len++] = c;
                putchar_raw(c);
            }
        }
    }
}
