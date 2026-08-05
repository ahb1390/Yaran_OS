/* Yaran OS 4.3 – Pac‑Man (larger characters + fixed maze) */
#include "lib/lib.h"
#include "kernel/drivers/vga.h"
#include "kernel/drivers/keyboard.h"

#define KEY_UP    0x48
#define KEY_DOWN  0x50
#define KEY_LEFT  0x4B
#define KEY_RIGHT 0x4D
#define KEY_Q     0x10

#define MW  19
#define MH  20          /* <-- fixed: maze has 20 rows */
#define MX  2
#define MY  2

#define GHOSTS 2
#define POWER_DURATION 500

static const int maze[MH][MW] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,2,2,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,2,1,1,1,2,1,2,1,1,1,2,1,2,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,2,1,2,1,1,1,1,1,2,1,2,1,2,1},
    {1,2,2,2,2,2,1,2,2,2,1,2,2,2,1,2,2,2,1},
    {1,1,1,1,1,2,1,1,1,0,1,0,1,1,1,2,1,1,1},
    {0,0,0,0,1,2,1,0,0,0,0,0,0,0,1,2,1,0,0},
    {0,0,0,0,1,2,1,0,1,1,3,1,1,0,1,2,1,0,0},
    {0,0,0,0,1,2,1,0,1,0,0,0,1,0,1,2,1,0,0},
    {0,0,0,0,1,2,1,0,1,0,0,0,1,0,1,2,1,0,0},
    {0,0,0,0,1,2,1,0,1,1,1,1,1,0,1,2,1,0,0},
    {0,0,0,0,1,2,1,0,0,0,0,0,0,0,1,2,1,0,0},
    {1,1,1,1,1,2,1,0,1,1,1,1,1,0,1,2,1,1,1},
    {1,2,2,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,2,1,1,1,2,1,2,1,1,1,2,1,2,1},
    {1,2,2,2,1,2,2,2,2,2,2,2,2,2,2,2,1,2,1},
    {1,1,1,2,1,2,1,2,1,1,1,1,1,2,1,2,1,2,1},
    {1,2,2,2,2,2,1,2,2,2,1,2,2,2,1,2,2,2,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

static int dots[MH][MW];
static int pac_x, pac_y;
static int pac_dir;
static int pac_next_dir;
static int score, lives;
static int ghost_x[GHOSTS], ghost_y[GHOSTS];
static int ghost_dir[GHOSTS];
static int ghost_mode;
static int ghost_timer;

#define MOVE_DELAY   5000000
#define GHOST_DELAY  3000000

static void draw_cell(int mx, int my, char c) {
    vga_put_at(MX + mx, MY + my, c);
}

/* Draw a two‑character entity to make it look bigger */
static void draw_big(int mx, int my, char left, char right) {
    vga_put_at(MX + mx * 2,     MY + my, left);
    vga_put_at(MX + mx * 2 + 1, MY + my, right);
}

static void init_dots(void) {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++)
            dots[y][x] = (maze[y][x] == 2 || maze[y][x] == 3) ? maze[y][x] : 0;
}

static void draw_maze(void) {
    vga_clear();
    for (int y = 0; y < MH; y++) {
        for (int x = 0; x < MW; x++) {
            if (maze[y][x] == 1)
                draw_big(x, y, '#', '#');          /* wall */
            else if (dots[y][x] == 2)
                draw_big(x, y, '.', '.');          /* dot */
            else if (dots[y][x] == 3)
                draw_big(x, y, 'O', 'O');          /* power pellet */
            else
                draw_big(x, y, ' ', ' ');          /* empty */
        }
    }

    int ux = MX + MW * 2 + 2;
    vga_put_at(ux, 2, 'S'); vga_put_at(ux+1,2,'c');
    vga_put_at(ux+2,2,'o'); vga_put_at(ux+3,2,'r');
    vga_put_at(ux+4,2,'e'); vga_put_at(ux+5,2,':');
    char buf[6];
    itoa(score, buf);
    for (int i = 0; buf[i]; i++) vga_put_at(ux+7+i,2, buf[i]);

    vga_put_at(ux,4,'L'); vga_put_at(ux+1,4,'i');
    vga_put_at(ux+2,4,'v'); vga_put_at(ux+3,4,'e');
    vga_put_at(ux+4,4,'s'); vga_put_at(ux+5,4,':');
    itoa(lives, buf);
    for (int i = 0; buf[i]; i++) vga_put_at(ux+7+i,4, buf[i]);

    vga_put_at(ux,6,'Q'); vga_put_at(ux+1,6,':');
    vga_put_at(ux+2,6,'q'); vga_put_at(ux+3,6,'u');
    vga_put_at(ux+4,6,'i'); vga_put_at(ux+5,6,'t');
}

static void draw_entities(void) {
    /* Pac‑Man as [] */
    draw_big(pac_x, pac_y, '[', ']');
    /* Ghosts as () */
    char gl = ghost_mode ? '(' : '(';
    char gr = ghost_mode ? ')' : ')';
    for (int i = 0; i < GHOSTS; i++)
        draw_big(ghost_x[i], ghost_y[i], gl, gr);
}

static int is_wall(int x, int y) {
    if (x < 0 || x >= MW || y < 0 || y >= MH) return 1;
    return maze[y][x] == 1;
}

static int move_pacman(void) {
    int new_x = pac_x, new_y = pac_y;
    if (pac_next_dir != -1) {
        pac_dir = pac_next_dir;
        pac_next_dir = -1;
    }
    if (pac_dir == 0) new_x--;
    else if (pac_dir == 1) new_x++;
    else if (pac_dir == 2) new_y--;
    else if (pac_dir == 3) new_y++;

    if (is_wall(new_x, new_y)) return 0;

    pac_x = new_x; pac_y = new_y;
    return 1;
}

static void eat(void) {
    if (dots[pac_y][pac_x] == 2) {
        dots[pac_y][pac_x] = 0;
        score += 10;
    } else if (dots[pac_y][pac_x] == 3) {
        dots[pac_y][pac_x] = 0;
        score += 50;
        ghost_mode = 1;
        ghost_timer = POWER_DURATION;
    }
}

static int all_dots_eaten(void) {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++)
            if (dots[y][x] == 2 || dots[y][x] == 3) return 0;
    return 1;
}

static void move_ghosts(void) {
    for (int g = 0; g < GHOSTS; g++) {
        if (rand_int(4) == 0) {
            ghost_dir[g] = rand_int(4);
        }
        int nx = ghost_x[g], ny = ghost_y[g];
        if (ghost_dir[g] == 0) nx--;
        else if (ghost_dir[g] == 1) nx++;
        else if (ghost_dir[g] == 2) ny--;
        else if (ghost_dir[g] == 3) ny++;

        if (!is_wall(nx, ny)) {
            ghost_x[g] = nx;
            ghost_y[g] = ny;
        } else {
            ghost_dir[g] = (ghost_dir[g] + 2) % 4;
        }
    }
}

static void check_collision(void) {
    for (int g = 0; g < GHOSTS; g++) {
        if (ghost_x[g] == pac_x && ghost_y[g] == pac_y) {
            if (ghost_mode) {
                ghost_x[g] = 9;
                ghost_y[g] = 9;
                score += 200;
            } else {
                lives--;
                if (lives <= 0) return;
                pac_x = 9; pac_y = 15;
                ghost_x[0] = 8; ghost_y[0] = 9;
                ghost_x[1] = 10; ghost_y[1] = 9;
                ghost_dir[0] = 0; ghost_dir[1] = 0;
                pac_dir = 0; pac_next_dir = -1;
            }
        }
    }
}

void pacman_game(void) {
    unsigned long long seed;
    __asm__ volatile ("rdtsc" : "=A"(seed));
    srand((unsigned int)(seed & 0xFFFFFFFF));

    init_dots();
    pac_x = 9;  pac_y = 15;
    pac_dir = 0; pac_next_dir = -1;
    lives = 3;  score = 0;
    ghost_x[0] = 8;  ghost_y[0] = 9;
    ghost_x[1] = 10; ghost_y[1] = 9;
    ghost_dir[0] = 0; ghost_dir[1] = 0;
    ghost_mode = 0; ghost_timer = 0;

    draw_maze();
    draw_entities();

    int frame = 0;
    int quit = 0;
    while (!quit && lives > 0) {
        unsigned char key = kbd_get_key();
        if (key == KEY_Q) break;
        if (key == KEY_LEFT)        pac_next_dir = 0;
        else if (key == KEY_RIGHT)  pac_next_dir = 1;
        else if (key == KEY_UP)     pac_next_dir = 2;
        else if (key == KEY_DOWN)   pac_next_dir = 3;

        if (frame % 1 == 0) {
            move_pacman();
            eat();
            check_collision();
            if (lives <= 0) break;
        }

        if (frame % 3 == 0) {
            move_ghosts();
            check_collision();
            if (lives <= 0) break;
        }

        if (ghost_mode) {
            ghost_timer--;
            if (ghost_timer <= 0) ghost_mode = 0;
        }

        draw_maze();
        draw_entities();
        frame++;

        for (volatile int d = 0; d < MOVE_DELAY; d++);
    }

    vga_clear();
    if (all_dots_eaten()) {
        vga_print("You win! Score: ");
    } else {
        vga_print("Game Over! Score: ");
    }
    char sc[12]; itoa(score, sc); vga_print(sc);
    vga_print("\nPress any key...");
    kbd_read_scancode();
    vga_clear();
}
