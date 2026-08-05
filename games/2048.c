/* Yaran OS 4.2 – Correct 2048 Implementation */
#include "lib/lib.h"
#include "kernel/drivers/vga.h"
#include "kernel/drivers/keyboard.h"

#define SIZE 4
#define CELL_W 5
#define ORIGIN_X 2
#define ORIGIN_Y 1

/* Scancodes */
#define KEY_UP    0x48
#define KEY_DOWN  0x50
#define KEY_LEFT  0x4B
#define KEY_RIGHT 0x4D
#define KEY_Q     0x10
#define KEY_W     0x11
#define KEY_A     0x1E
#define KEY_S     0x1F
#define KEY_D     0x20

/* ---------- Global state (static for safety) ---------- */
static int grid[SIZE][SIZE];

/* ---------- Drawing routines ---------- */
static void draw_cell(int r, int c)
{
    int x = ORIGIN_X + c * (CELL_W + 1) + 1;
    int y = ORIGIN_Y + r * 2 + 1;
    if (grid[r][c]) {
        char buf[6];
        itoa(grid[r][c], buf);
        int len = strlen(buf);
        int start = x + (CELL_W - len) / 2;
        for (int i = 0; i < len; i++)
            vga_put_at(start + i, y, buf[i]);
    } else {
        for (int i = 0; i < CELL_W; i++)
            vga_put_at(x + i, y, ' ');
    }
}

static void draw_grid(void)
{
    vga_clear();

    /* vertical lines */
    for (int c = 0; c <= SIZE; c++) {
        int x = ORIGIN_X + c * (CELL_W + 1);
        for (int y = ORIGIN_Y; y < ORIGIN_Y + SIZE * 2 + (SIZE + 1); y++)
            vga_put_at(x, y, '|');
        for (int r = 0; r <= SIZE; r++)
            vga_put_at(x, ORIGIN_Y + r * 2, '+');
    }

    /* horizontal lines */
    for (int r = 0; r <= SIZE; r++) {
        int y = ORIGIN_Y + r * 2;
        for (int x = ORIGIN_X; x <= ORIGIN_X + SIZE * (CELL_W + 1); x++)
            vga_put_at(x, y, '-');
    }

    /* help text (WASD/Q) */
    int hx = ORIGIN_X + SIZE * (CELL_W + 1) + 2;
    vga_put_at(hx, ORIGIN_Y, 'W'); vga_put_at(hx+1, ORIGIN_Y, 'A');
    vga_put_at(hx+2, ORIGIN_Y, 'S'); vga_put_at(hx+3, ORIGIN_Y, 'D');
    vga_put_at(hx+4, ORIGIN_Y, ' '); vga_put_at(hx+5, ORIGIN_Y, 'Q');
    vga_put_at(hx, ORIGIN_Y+1, 't'); vga_put_at(hx+1, ORIGIN_Y+1, 'o');
    vga_put_at(hx+2, ORIGIN_Y+1, ' '); vga_put_at(hx+3, ORIGIN_Y+1, 'q');
    vga_put_at(hx+4, ORIGIN_Y+1, 'u'); vga_put_at(hx+5, ORIGIN_Y+1, 'i');
    vga_put_at(hx+6, ORIGIN_Y+1, 't');
}

static void display_all(void)
{
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            draw_cell(r, c);
}

/* ---------- Game logic ---------- */
/* Merge a single row to the left. Returns 1 if anything changed. */
static int merge_row_left(int row[SIZE])
{
    int temp[SIZE], idx = 0;
    int changed = 0;

    /* remove zeros */
    for (int i = 0; i < SIZE; i++)
        if (row[i]) temp[idx++] = row[i];
    for (int i = idx; i < SIZE; i++) temp[i] = 0;

    /* merge adjacent equal tiles */
    for (int i = 0; i < SIZE - 1; i++) {
        if (temp[i] && temp[i] == temp[i + 1]) {
            temp[i] *= 2;
            temp[i + 1] = 0;
            i++;  /* skip the merged tile */
        }
    }

    /* compact again after merge */
    int new_r[SIZE], nidx = 0;
    for (int i = 0; i < SIZE; i++)
        if (temp[i]) new_r[nidx++] = temp[i];
    for (int i = nidx; i < SIZE; i++) new_r[i] = 0;

    /* check if row changed */
    for (int i = 0; i < SIZE; i++)
        if (row[i] != new_r[i]) changed = 1;

    for (int i = 0; i < SIZE; i++) row[i] = new_r[i];
    return changed;
}

static void rotate_cw(int g[SIZE][SIZE])
{
    int t[SIZE][SIZE];
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++)
            t[j][SIZE - 1 - i] = g[i][j];
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++)
            g[i][j] = t[i][j];
}

/* Move in a direction (0=left,1=right,2=up,3=down). Returns 1 if grid changed. */
static int move_grid(int dir)
{
    int changed = 0;
    if (dir == 0) {
        for (int r = 0; r < SIZE; r++)
            changed |= merge_row_left(grid[r]);
    } else if (dir == 1) {
        /* reverse, merge left, reverse back */
        for (int r = 0; r < SIZE; r++) {
            for (int i = 0; i < SIZE / 2; i++) {
                int tmp = grid[r][i];
                grid[r][i] = grid[r][SIZE - 1 - i];
                grid[r][SIZE - 1 - i] = tmp;
            }
            changed |= merge_row_left(grid[r]);
            for (int i = 0; i < SIZE / 2; i++) {
                int tmp = grid[r][i];
                grid[r][i] = grid[r][SIZE - 1 - i];
                grid[r][SIZE - 1 - i] = tmp;
            }
        }
    } else if (dir == 2) {
        /* up = rotate 3 times, left, rotate 1 back */
        rotate_cw(grid); rotate_cw(grid); rotate_cw(grid);
        for (int r = 0; r < SIZE; r++)
            changed |= merge_row_left(grid[r]);
        rotate_cw(grid);
    } else if (dir == 3) {
        /* down = rotate 1, left, rotate 3 back */
        rotate_cw(grid);
        for (int r = 0; r < SIZE; r++)
            changed |= merge_row_left(grid[r]);
        rotate_cw(grid); rotate_cw(grid); rotate_cw(grid);
    }
    return changed;
}

/* Add a new tile (2 or 4) in a random empty cell */
static void add_random_tile(void)
{
    int empty[SIZE * SIZE][2];
    int cnt = 0;
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            if (grid[r][c] == 0) {
                empty[cnt][0] = r;
                empty[cnt][1] = c;
                cnt++;
            }
    if (cnt == 0) return;
    int idx = rand_int(cnt);
    grid[ empty[idx][0] ][ empty[idx][1] ] = (rand_int(10) < 9) ? 2 : 4;
}

/* Check if any moves are possible */
static int can_move(void)
{
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++) {
            if (grid[r][c] == 0) return 1;
            if (c < SIZE - 1 && grid[r][c] == grid[r][c + 1]) return 1;
            if (r < SIZE - 1 && grid[r][c] == grid[r + 1][c]) return 1;
        }
    return 0;
}

/* Check for win */
static int reached_2048(void)
{
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            if (grid[r][c] >= 2048) return 1;
    return 0;
}

/* ---------- Main game entry ---------- */
void game_2048(void)
{
    unsigned long long seed;
    __asm__ volatile ("rdtsc" : "=A"(seed));
    srand((unsigned int)(seed & 0xFFFFFFFF));

    /* start with two tiles */
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            grid[r][c] = 0;
    add_random_tile();
    add_random_tile();

    draw_grid();
    display_all();

    int quit = 0;
    while (!quit) {
        unsigned char key = kbd_read_scancode();  /* wait for key */
        int dir = -1;

        if (key == KEY_LEFT  || key == KEY_A) dir = 0;
        else if (key == KEY_RIGHT || key == KEY_D) dir = 1;
        else if (key == KEY_UP    || key == KEY_W) dir = 2;
        else if (key == KEY_DOWN  || key == KEY_S) dir = 3;
        else if (key == KEY_Q) quit = 1;

        if (dir != -1) {
            int changed = move_grid(dir);
            if (changed) {
                add_random_tile();    /* only after a valid move */
                display_all();

                if (reached_2048()) {
                    int hx = ORIGIN_X + SIZE * (CELL_W + 1) + 2;
                    vga_put_at(hx, ORIGIN_Y + 3, 'Y');
                    vga_put_at(hx+1, ORIGIN_Y+3, 'o');
                    vga_put_at(hx+2, ORIGIN_Y+3, 'u');
                    vga_put_at(hx+3, ORIGIN_Y+3, ' ');
                    vga_put_at(hx+4, ORIGIN_Y+3, 'w');
                    vga_put_at(hx+5, ORIGIN_Y+3, 'i');
                    vga_put_at(hx+6, ORIGIN_Y+3, 'n');
                    vga_put_at(hx+7, ORIGIN_Y+3, '!');
                    kbd_read_scancode();
                    quit = 1;
                } else if (!can_move()) {
                    int hx = ORIGIN_X + SIZE * (CELL_W + 1) + 2;
                    vga_put_at(hx, ORIGIN_Y + 3, 'G');
                    vga_put_at(hx+1, ORIGIN_Y+3, 'a');
                    vga_put_at(hx+2, ORIGIN_Y+3, 'm');
                    vga_put_at(hx+3, ORIGIN_Y+3, 'e');
                    vga_put_at(hx+4, ORIGIN_Y+3, ' ');
                    vga_put_at(hx+5, ORIGIN_Y+3, 'O');
                    vga_put_at(hx+6, ORIGIN_Y+3, 'v');
                    vga_put_at(hx+7, ORIGIN_Y+3, 'e');
                    vga_put_at(hx+8, ORIGIN_Y+3, 'r');
                    kbd_read_scancode();
                    quit = 1;
                }
            }
        }
    }

    vga_clear();
}
