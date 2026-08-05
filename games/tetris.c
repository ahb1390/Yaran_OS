/* Yaran OS 4.2 – Tetris (Fixed & Complete) */
#include "lib/lib.h"
#include "kernel/drivers/vga.h"
#include "kernel/drivers/keyboard.h"

#define KEY_UP    0x48
#define KEY_DOWN  0x50
#define KEY_LEFT  0x4B
#define KEY_RIGHT 0x4D
#define KEY_Q     0x10

#define BOARD_X     20
#define BOARD_Y     2
#define BOARD_W     10
#define BOARD_H     20

#define PIECES      7
#define PIECE_CELLS 4

/* ---------- Piece definitions ---------- */
static const int piece_def[PIECES][PIECE_CELLS][2] = {
    /* I */ {{0,0},{1,0},{2,0},{3,0}},
    /* O */ {{0,0},{1,0},{0,1},{1,1}},
    /* T */ {{1,0},{0,1},{1,1},{2,1}},
    /* S */ {{1,0},{2,0},{0,1},{1,1}},
    /* Z */ {{0,0},{1,0},{1,1},{2,1}},
    /* J */ {{0,0},{0,1},{1,1},{2,1}},
    /* L */ {{2,0},{0,1},{1,1},{2,1}}
};

/* ---------- Game state ---------- */
static int board[BOARD_H][BOARD_W];         /* 1 = filled */
static int cur_piece;                       /* current piece index */
static int next_piece;                      /* next piece index */
static int cur_shape[PIECE_CELLS][2];       /* current piece cells */
static int cur_x, cur_y;                    /* top-left of bounding box */
static int score;
static int game_over;

/* Drop speed (delay loop count) */
#define DROP_DELAY   8000000    /* ~400ms – reasonable start */

/* ---------- Drawing ---------- */
static void draw_border(void) {
    for (int x = BOARD_X-1; x <= BOARD_X+BOARD_W; x++) {
        vga_put_at(x, BOARD_Y-1, '-');
        vga_put_at(x, BOARD_Y+BOARD_H, '-');
    }
    for (int y = BOARD_Y; y < BOARD_Y+BOARD_H; y++) {
        vga_put_at(BOARD_X-1, y, '|');
        vga_put_at(BOARD_X+BOARD_W, y, '|');
    }
    vga_put_at(BOARD_X-1, BOARD_Y-1, '+');
    vga_put_at(BOARD_X+BOARD_W, BOARD_Y-1, '+');
    vga_put_at(BOARD_X-1, BOARD_Y+BOARD_H, '+');
    vga_put_at(BOARD_X+BOARD_W, BOARD_Y+BOARD_H, '+');
}

static void draw_cell(int bx, int by, char c) {
    if (by < 0) return;
    vga_put_at(BOARD_X + bx, BOARD_Y + by, c);
}

static void redraw(void) {
    vga_clear();
    draw_border();

    /* locked cells */
    for (int y = 0; y < BOARD_H; y++)
        for (int x = 0; x < BOARD_W; x++)
            if (board[y][x]) draw_cell(x, y, '#');

    /* current piece */
    for (int i = 0; i < PIECE_CELLS; i++) {
        int bx = cur_x + cur_shape[i][0];
        int by = cur_y + cur_shape[i][1];
        draw_cell(bx, by, '@');
    }

    /* next piece preview (right side) */
    int px = BOARD_X + BOARD_W + 4;
    int py = BOARD_Y + 10;
    vga_put_at(px, py-1, 'N'); vga_put_at(px+1, py-1, 'e');
    vga_put_at(px+2, py-1, 'x'); vga_put_at(px+3, py-1, 't');
    for (int i = 0; i < PIECE_CELLS; i++) {
        int nx = piece_def[next_piece][i][0];
        int ny = piece_def[next_piece][i][1];
        vga_put_at(px + nx, py + ny, '@');
    }

    /* score */
    char buf[12];
    itoa(score, buf);
    int sx = BOARD_X + BOARD_W + 3;
    vga_put_at(sx, 4, 'S'); vga_put_at(sx+1,4,'c');
    vga_put_at(sx+2,4,'o'); vga_put_at(sx+3,4,'r');
    vga_put_at(sx+4,4,'e'); vga_put_at(sx+5,4,':');
    for (int i = 0; buf[i]; i++) vga_put_at(sx+7+i, 4, buf[i]);
    vga_put_at(sx, 6, 'Q'); vga_put_at(sx+1,6,':');
    vga_put_at(sx+2,6,'q'); vga_put_at(sx+3,6,'u');
    vga_put_at(sx+4,6,'i'); vga_put_at(sx+5,6,'t');
}

/* ---------- Collision ---------- */
static int collides(const int shape[PIECE_CELLS][2], int px, int py) {
    for (int i = 0; i < PIECE_CELLS; i++) {
        int x = px + shape[i][0];
        int y = py + shape[i][1];
        if (x < 0 || x >= BOARD_W || y >= BOARD_H) return 1;
        if (y >= 0 && board[y][x]) return 1;
    }
    return 0;
}

/* ---------- Lock piece ---------- */
static void lock_piece(void) {
    for (int i = 0; i < PIECE_CELLS; i++) {
        int x = cur_x + cur_shape[i][0];
        int y = cur_y + cur_shape[i][1];
        if (y >= 0) board[y][x] = 1;
    }
}

/* ---------- Clear lines ---------- */
static void clear_lines(void) {
    int lines = 0;
    for (int y = 0; y < BOARD_H; y++) {
        int full = 1;
        for (int x = 0; x < BOARD_W; x++)
            if (!board[y][x]) { full = 0; break; }
        if (full) {
            lines++;
            for (int yy = y; yy > 0; yy--)
                for (int x = 0; x < BOARD_W; x++)
                    board[yy][x] = board[yy-1][x];
            for (int x = 0; x < BOARD_W; x++)
                board[0][x] = 0;
        }
    }
    score += lines * 100;
}

/* ---------- Spawn ---------- */
static void spawn_piece(void) {
    if (next_piece == -1) {                /* first spawn */
        cur_piece = rand_int(PIECES);
        next_piece = rand_int(PIECES);
    } else {
        cur_piece = next_piece;
        next_piece = rand_int(PIECES);
    }

    for (int i = 0; i < PIECE_CELLS; i++) {
        cur_shape[i][0] = piece_def[cur_piece][i][0];
        cur_shape[i][1] = piece_def[cur_piece][i][1];
    }
    cur_x = 3;
    cur_y = -1;                            /* start above visible area */

    if (collides(cur_shape, cur_x, 0)) {
        game_over = 1;
    }
}

/* ---------- Rotate clockwise ---------- */
static void try_rotate(void) {
    int new_shape[PIECE_CELLS][2];
    for (int i = 0; i < PIECE_CELLS; i++) {
        new_shape[i][0] =  cur_shape[i][1];
        new_shape[i][1] = -cur_shape[i][0];
    }
    /* normalize to non‑negative coords */
    int min_x = 0, min_y = 0;
    for (int i = 0; i < PIECE_CELLS; i++) {
        if (new_shape[i][0] < min_x) min_x = new_shape[i][0];
        if (new_shape[i][1] < min_y) min_y = new_shape[i][1];
    }
    for (int i = 0; i < PIECE_CELLS; i++) {
        new_shape[i][0] -= min_x;
        new_shape[i][1] -= min_y;
    }

    if (!collides(new_shape, cur_x, cur_y)) {
        for (int i = 0; i < PIECE_CELLS; i++) {
            cur_shape[i][0] = new_shape[i][0];
            cur_shape[i][1] = new_shape[i][1];
        }
    }
}

/* ---------- Main game ---------- */
void tetris_game(void) {
    unsigned long long seed;
    __asm__ volatile ("rdtsc" : "=A"(seed));
    srand((unsigned int)(seed & 0xFFFFFFFF));

    /* clear board */
    for (int y = 0; y < BOARD_H; y++)
        for (int x = 0; x < BOARD_W; x++)
            board[y][x] = 0;

    score = 0;
    game_over = 0;
    next_piece = -1;                 /* mark as uninitialised */
    spawn_piece();                   /* first piece */
    redraw();

    while (!game_over) {
        /* ----- Wait and poll input (no nested delay) ----- */
        for (volatile int d = 0; d < DROP_DELAY; d++) {
            unsigned char key = kbd_get_key();   /* non‑blocking */
            if (key == KEY_Q) { game_over = 1; break; }
            if (key == KEY_LEFT) {
                if (!collides(cur_shape, cur_x - 1, cur_y)) { cur_x--; redraw(); }
            } else if (key == KEY_RIGHT) {
                if (!collides(cur_shape, cur_x + 1, cur_y)) { cur_x++; redraw(); }
            } else if (key == KEY_DOWN) {
                if (!collides(cur_shape, cur_x, cur_y + 1)) { cur_y++; redraw(); }
            } else if (key == KEY_UP) {
                try_rotate(); redraw();
            }
        }
        if (game_over) break;

        /* ----- Gravity: move down or lock ----- */
        if (!collides(cur_shape, cur_x, cur_y + 1)) {
            cur_y++;
        } else {
            lock_piece();
            clear_lines();
            spawn_piece();          /* new piece appears */
            if (game_over) break;
        }
        redraw();
    }

    /* ----- Game Over screen ----- */
    vga_clear();
    vga_print("Game Over! Score: ");
    char sc[12]; itoa(score, sc); vga_print(sc);
    vga_print("\nPress any key...");
    kbd_read_scancode();
    vga_clear();
}
