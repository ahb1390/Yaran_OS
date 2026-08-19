#include "shell.h"
#include "../drivers/vga.h"
#include "../drivers/keyboard.h"
#include "../drivers/power.h"
#include "../vfs/vfs.h"
#include "../../lib/lib.h"

/* ---------- special keys ---------- */
#define KEY_UP    0x48
#define KEY_DOWN  0x50
#define KEY_ENTER 0x1C
#define KEY_BACK  0x0E

/* ---------- command history ---------- */
#define HIST_SIZE 10
static char history[HIST_SIZE][256];
static int  hist_count = 0;
static int  hist_pos   = -1;

static void hist_add(const char *cmd)
{
    if (!cmd || !*cmd) return;
    if (hist_count > 0 && strcmp(history[0], cmd) == 0) return;

    for (int i = HIST_SIZE - 1; i > 0; i--)
        strncpy(history[i], history[i - 1], 255);
    strncpy(history[0], cmd, 255);
    if (hist_count < HIST_SIZE) hist_count++;
}

static const char *hist_up(void)
{
    if (hist_count == 0) return 0;
    if (hist_pos == -1) {
        hist_pos = 0;
    } else if (hist_pos < hist_count - 1) {
        hist_pos++;
    }
    return history[hist_pos];
}

static const char *hist_down(void)
{
    if (hist_pos <= 0) {
        hist_pos = -1;
        return 0;
    }
    hist_pos--;
    return history[hist_pos];
}

/* ---------- colorful prompt ---------- */

static void print_prompt(void)
{
    // ahb@yaran-os:~$ with blue background
    vga_putchar_attr('a', 0x1A);  // green on blue
    vga_putchar_attr('h', 0x1A);
    vga_putchar_attr('b', 0x1A);
    vga_putchar_attr('@', 0x17);  // grey on blue
    vga_putchar_attr('y', 0x1B);  // cyan on blue
    vga_putchar_attr('a', 0x1B);
    vga_putchar_attr('r', 0x1B);
    vga_putchar_attr('a', 0x1B);
    vga_putchar_attr('n', 0x1B);
    vga_putchar_attr('-', 0x1B);
    vga_putchar_attr('o', 0x1B);
    vga_putchar_attr('s', 0x1B);
    vga_putchar_attr(':', 0x17);  // grey on blue
    vga_putchar_attr('~', 0x1E);  // yellow on blue
    vga_putchar_attr('$', 0x1F);  // white on blue
    vga_putchar_attr(' ', 0x1F);
}

/* ---------- clear current line and redraw prompt ---------- */
static void redraw_prompt(void)
{
    vga_putchar('\r');
    for (int i = 0; i < 79; i++) vga_putchar(' ');
    vga_putchar('\r');
    print_prompt();
}

/* ---------- individual command handlers ---------- */
static void cmd_help(void)
{
    vga_print("Dastoorat:\n");
    vga_print("  komak          - in rahnama\n");
    vga_print("  naskheh        - naskheh yaran-os\n");
    vga_print("  pak            - pak kardan safhe\n");
    vga_print("  khorooj        - khorooj az Yaran OS (poweroff)\n");
    vga_print("  rahandazi      - rah andazi mojadad (reboot)\n");
    vga_print("  tarikh         - namayesh tarikh\n");
    vga_print("  list           - namayesh list file-ha\n");
    vga_print("  sakhtan <nam>  - sakht file jadid\n");
    vga_print("  khondan <nam>  - khondan file va namayesh\n");
    vga_print("  pakf <nam>     - hazf file\n");
    vga_print("  virayesh <nam> - virayesh file (sadeh)\n");
    vga_print("  neveshtan <nam> <matn>  - neveshtan matn dar file\n");
    vga_print("  vi <nam>       - virayeshgar vi baraye virayesh file\n");
    vga_print("  snake          - bazie Snake!\n");
    vga_print("  2048           - bazie 2048!\n");
    vga_print("  tetris         - bazie Tetris!\n");
    vga_print("  pacman         - bazie Pac-Man!\n");
    vga_print("  invaders       - bazie Space Invaders!\n");
    vga_print("  minesweeper    - bazie Minesweeper!\n");
}

static void cmd_naskheh(void)
{
    vga_print("\n");
    vga_print("  +--------------------------------------+\n");
    vga_print("  |        Yaran OS v4.3 (LTSC)          |\n");
    vga_print("  +--------------------------------------+\n");
    vga_print("  | Kernel:    YaranOS 32-bit             |\n");
    vga_print("  | Shell:     Yaran Shell v1.2           |\n");
    vga_print("  | Games:     6 (Snake, 2048, Tetris,    |\n");
    vga_print("  |            Pac-Man, Invaders, Mine)    |\n");
    vga_print("  | Author:    amir hossein                |\n");
    vga_print("  | License:   GNU GPL v3                  |\n");
    vga_print("  |                                        |\n");
    vga_print("  +--------------------------------------+\n\n");
}

static void cmd_tarikh(void)
{
    vga_print("Emrooz: 20 Ordibehesht 1405 (Placeholder)\n");
}

static void cmd_list(void)
{
    vfs_list(vga_print);
}

static void cmd_sakhtan(const char *name)
{
    if (!name || !*name) { vga_print("Usage: sakhtan <name>\n"); return; }
    if (vfs_find(name)) vga_print("File vojod darad.\n");
    else if (vfs_create(name)) vga_print("File sakhte shod.\n");
    else vga_print("Fazaye kafi nist.\n");
}

static void cmd_neveshtan(const char *name, const char *data)
{
    if (!name || !*name) { vga_print("Usage: neveshtan <name> <matn>\n"); return; }
    VFile *f = vfs_find(name);
    if (!f) {
        f = vfs_create(name);
        if (!f) { vga_print("Nemotavan file ra sakht.\n"); return; }
    }
    int len = data ? strlen(data) : 0;
    vfs_write(f, data, len);
    vga_print("Neveshte shod.\n");
}

static void cmd_khondan(const char *name)
{
    if (!name || !*name) { vga_print("Usage: khondan <name>\n"); return; }
    VFile *f = vfs_find(name);
    if (!f) { vga_print("File peyda nashod.\n"); return; }
    vga_print(f->data);
    vga_print("\n");
}

static void cmd_pakf(const char *name)
{
    if (!name || !*name) { vga_print("Usage: pakf <name>\n"); return; }
    if (!vfs_find(name)) { vga_print("File peyda nashod.\n"); return; }
    vfs_delete(name);
    vga_print("File hazf shod.\n");
}

static void cmd_virayesh(const char *name)
{
    if (!name || !*name) { vga_print("Usage: virayesh <name>\n"); return; }
    VFile *f = vfs_find(name);
    if (!f) {
        f = vfs_create(name);
        if (!f) { vga_print("Nemotavan file ra sakht.\n"); return; }
    }
    vga_print("Virayeshgar: matn jadid ra vared konid, bad Enter (max 50 char).\n> ");
    char buf[60]; int pos = 0; buf[0] = '\0';
    while (1) {
        unsigned char sc = kbd_read_scancode();
        if (sc == KEY_ENTER) { vga_putchar('\n'); buf[pos] = '\0'; break; }
        else if (sc == KEY_BACK) { if (pos > 0) { pos--; vga_backspace(); } }
        else { char c = kbd_scancode_to_ascii(sc); if (c && pos < 50) { buf[pos++] = c; vga_putchar(c); } }
    }
    vfs_write(f, buf, pos);
    vga_print("File zakhire shod.\n");
}

/* ---------- command parser and dispatcher ---------- */
static void run_command(char *cmd_line)
{
    const char *p = skip_spaces(cmd_line);
    if (!*p) return;

    int wlen = word_len(p);
    char command[32];
    if (wlen > 31) wlen = 31;
    for (int i = 0; i < wlen; i++) command[i] = p[i];
    command[wlen] = '\0';

    p += wlen;
    p = skip_spaces(p);

    if (strcmp(command, "komak") == 0) {
        cmd_help();
    } else if (strcmp(command, "naskheh") == 0) {
        cmd_naskheh();
    } else if (strcmp(command, "pak") == 0) {
        vga_clear();
    } else if (strcmp(command, "khorooj") == 0 || strcmp(command, "shutdown") == 0) {
        vga_print("Yaran OS is shutting down...\n");
        shutdown();
    } else if (strcmp(command, "rahandazi") == 0) {
        vga_print("Yaran OS dar hale rah andazi mojadad...\n");
        reboot();
    } else if (strcmp(command, "tarikh") == 0) {
        cmd_tarikh();
    } else if (strcmp(command, "list") == 0) {
        cmd_list();
    } else if (strcmp(command, "sakhtan") == 0) {
        cmd_sakhtan(skip_spaces(p));
    } else if (strcmp(command, "neveshtan") == 0) {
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
    } else if (strcmp(command, "snake") == 0) {
        extern void snake_game(void);
        snake_game();
    } else if (strcmp(command, "2048") == 0) {
        extern void game_2048(void);
        game_2048();
    } else if (strcmp(command, "tetris") == 0) {
        extern void tetris_game(void);
        tetris_game();
    } else if (strcmp(command, "pacman") == 0) {
        extern void pacman_game(void);
        pacman_game();
    } else if (strcmp(command, "invaders") == 0) {
        extern void invaders_game(void);
        invaders_game();
    } else if (strcmp(command, "minesweeper") == 0) {
        extern void minesweeper_game(void);
        minesweeper_game();
    } else if (strcmp(command, "vi") == 0) {
        cmd_vi(skip_spaces(p));
    } else if (strcmp(command, "bash") == 0) {
        extern void bash_main(void);
        vga_print("Starting Bash Shell...\n\n");
        bash_main();
    } else {
        vga_print("Dastoore na shenakhte shod: ");
        vga_print(command);
        vga_print("\n");
    }
}

/* ---------- main shell loop ---------- */
void shell_run(void)
{
    char input[256];
    int  input_len = 0;

    print_prompt();

    for (;;) {
        unsigned char sc = kbd_read_scancode();

        if (sc == KEY_ENTER) {
            vga_putchar('\n');
            input[input_len] = '\0';
            if (input_len > 0) {
                hist_add(input);
                run_command(input);
            }
            input_len = 0;
            hist_pos = -1;
            print_prompt();
        }
        else if (sc == KEY_BACK) {
            if (input_len > 0) {
                input_len--;
                vga_backspace();
            }
        }
        else if (sc == KEY_UP) {
            const char *hist = hist_up();
            if (hist) {
                redraw_prompt();
                strncpy(input, hist, 255);
                input_len = strlen(input);
                vga_print(input);
            }
        }
        else if (sc == KEY_DOWN) {
            const char *hist = hist_down();
            redraw_prompt();
            if (hist) {
                strncpy(input, hist, 255);
                input_len = strlen(input);
                vga_print(input);
            } else {
                input[0] = '\0';
                input_len = 0;
            }
        }
        else {
            char c = kbd_scancode_to_ascii(sc);
            if (c && input_len < (int)sizeof(input) - 1) {
                input[input_len++] = c;
                vga_putchar(c);
            }
        }
    }
}
