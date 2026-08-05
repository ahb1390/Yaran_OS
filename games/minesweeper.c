/* Yaran OS 4.3 – Minesweeper (9×9, 10 mines, non‑recursive flood fill) */
#include "lib/lib.h"
#include "kernel/drivers/vga.h"
#include "kernel/drivers/keyboard.h"

#define KEY_UP    0x48
#define KEY_DOWN  0x50
#define KEY_LEFT  0x4B
#define KEY_RIGHT 0x4D
#define KEY_SPACE 0x39
#define KEY_F     0x21
#define KEY_Q     0x10

#define SIZE      9
#define MINES     10
#define CELL_W    2
#define ORIGIN_X  ((80 - SIZE * (CELL_W + 1)) / 2)
#define ORIGIN_Y  ((25 - SIZE) / 2)

/* Queue for flood fill (non‑recursive) */
#define Q_SIZE    (SIZE * SIZE)
static int qx[Q_SIZE], qy[Q_SIZE];
static int q_head, q_tail;

/* Game state */
static int mine[SIZE][SIZE];
static int revealed[SIZE][SIZE];
static int flagged[SIZE][SIZE];
static int cursor_x, cursor_y;
static int game_over, game_won;
static int first_click;

/* ---------- helpers ---------- */
static int count_adjacent(int x, int y) {
    int count = 0;
    for (int dx = -1; dx <= 1; dx++)
        for (int dy = -1; dy <= 1; dy++) {
            int nx = x + dx, ny = y + dy;
            if (nx >= 0 && nx < SIZE && ny >= 0 && ny < SIZE && mine[ny][nx])
                count++;
        }
    return count;
}

/* Non‑recursive flood fill using a queue */
static void flood_fill(int start_x, int start_y) {
    q_head = q_tail = 0;
    qx[q_tail] = start_x; qy[q_tail] = start_y; q_tail++;

    while (q_head != q_tail) {
        int x = qx[q_head], y = qy[q_head]; q_head++;

        if (x < 0 || x >= SIZE || y < 0 || y >= SIZE) continue;
        if (revealed[y][x] || flagged[y][x]) continue;

        revealed[y][x] = 1;

        /* only expand if the cell is empty (0 adjacent mines) */
        if (count_adjacent(x, y) == 0) {
            for (int dx = -1; dx <= 1; dx++)
                for (int dy = -1; dy <= 1; dy++) {
                    int nx = x + dx, ny = y + dy;
                    if (nx >= 0 && nx < SIZE && ny >= 0 && ny < SIZE && !revealed[ny][nx]) {
                        qx[q_tail] = nx; qy[q_tail] = ny; q_tail++;
                    }
                }
        }
    }
}

static void place_mines(int safe_x, int safe_y) {
    int placed = 0;
    while (placed < MINES) {
        int x = rand_int(SIZE);
        int y = rand_int(SIZE);
        if (mine[y][x]) continue;
        if (x == safe_x && y == safe_y) continue;   /* first click safe */
        mine[y][x] = 1;
        placed++;
    }
}

static void draw_screen(void) {
    vga_clear();

    /* draw grid */
    for (int y = 0; y < SIZE; y++) {
        for (int x = 0; x < SIZE; x++) {
            int sx = ORIGIN_X + x * (CELL_W + 1);
            int sy = ORIGIN_Y + y;

            if (revealed[y][x]) {
                if (mine[y][x]) {
                    vga_put_at(sx, sy, '*');
                } else {
                    int cnt = count_adjacent(x, y);
                    char c = cnt ? '0' + cnt : ' ';
                    vga_put_at(sx, sy, c);
                }
                vga_put_at(sx + 1, sy, ' ');  /* clear the second char */
            } else if (flagged[y][x]) {
                vga_put_at(sx, sy, 'F');
                vga_put_at(sx + 1, sy, ' ');
            } else {
                vga_put_at(sx, sy, '#');
                vga_put_at(sx + 1, sy, ' ');
            }
        }
    }

    /* draw cursor */
    int cx = ORIGIN_X + cursor_x * (CELL_W + 1);
    int cy = ORIGIN_Y + cursor_y;
    vga_put_at(cx, cy, '[');
    vga_put_at(cx + 1, cy, ']');

    /* UI */
    int uy = ORIGIN_Y + SIZE + 1;
    vga_put_at(ORIGIN_X, uy, 'Q'); vga_put_at(ORIGIN_X+1, uy, ':');
    vga_put_at(ORIGIN_X+2, uy, 'q'); vga_put_at(ORIGIN_X+3, uy, 'u');
    vga_put_at(ORIGIN_X+4, uy, 'i'); vga_put_at(ORIGIN_X+5, uy, 't');
    vga_put_at(ORIGIN_X+7, uy, 'S'); vga_put_at(ORIGIN_X+8, uy, 'p');
    vga_put_at(ORIGIN_X+9, uy, 'c'); vga_put_at(ORIGIN_X+10, uy, ':');
    vga_put_at(ORIGIN_X+11, uy, 'r'); vga_put_at(ORIGIN_X+12, uy, 'e');
    vga_put_at(ORIGIN_X+13, uy, 'v'); vga_put_at(ORIGIN_X+14, uy, 'e');
    vga_put_at(ORIGIN_X+15, uy, 'a'); vga_put_at(ORIGIN_X+16, uy, 'l');
    vga_put_at(ORIGIN_X+18, uy, 'F'); vga_put_at(ORIGIN_X+19, uy, ':');
    vga_put_at(ORIGIN_X+20, uy, 'f'); vga_put_at(ORIGIN_X+21, uy, 'l');
    vga_put_at(ORIGIN_X+22, uy, 'a'); vga_put_at(ORIGIN_X+23, uy, 'g');
}

static int check_win(void) {
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++)
            if (!revealed[y][x] && !mine[y][x])
                return 0;
    return 1;
}

/* ---------- main game ---------- */
void minesweeper_game(void) {
    unsigned long long seed;
    __asm__ volatile ("rdtsc" : "=A"(seed));
    srand((unsigned int)(seed & 0xFFFFFFFF));

    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) {
            mine[y][x] = 0;
            revealed[y][x] = 0;
            flagged[y][x] = 0;
        }

    cursor_x = SIZE / 2;
    cursor_y = SIZE / 2;
    game_over = 0;
    game_won = 0;
    first_click = 1;

    draw_screen();

    while (!game_over && !game_won) {
        unsigned char key = kbd_read_scancode();

        if (key == KEY_Q) break;
        if (key == KEY_UP    && cursor_y > 0) cursor_y--;
        if (key == KEY_DOWN  && cursor_y < SIZE-1) cursor_y++;
        if (key == KEY_LEFT  && cursor_x > 0) cursor_x--;
        if (key == KEY_RIGHT && cursor_x < SIZE-1) cursor_x++;

        if (key == KEY_SPACE) {
            if (flagged[cursor_y][cursor_x]) continue;

            if (first_click) {
                place_mines(cursor_x, cursor_y);
                first_click = 0;
            }

            if (mine[cursor_y][cursor_x]) {
                for (int y = 0; y < SIZE; y++)
                    for (int x = 0; x < SIZE; x++)
                        if (mine[y][x]) revealed[y][x] = 1;
                game_over = 1;
            } else {
                flood_fill(cursor_x, cursor_y);
                if (check_win()) game_won = 1;
            }
        }

        if (key == KEY_F) {
            if (!revealed[cursor_y][cursor_x])
                flagged[cursor_y][cursor_x] = !flagged[cursor_y][cursor_x];
        }

        draw_screen();
    }

    vga_clear();
    if (game_won)
        vga_print("You win!\n");
    else if (game_over)
        vga_print("Game Over! You hit a mine.\n");
    else
        vga_print("Game quit.\n");

    vga_print("Press any key...");
    kbd_read_scancode();
    vga_clear();
}
