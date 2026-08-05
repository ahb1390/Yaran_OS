/* Yaran OS 4.3 – Breakout (Improved: bigger font, faster paddle, slower ball) */
#include "lib/lib.h"
#include "kernel/drivers/vga.h"
#include "kernel/drivers/keyboard.h"

#define KEY_LEFT  0x4B
#define KEY_RIGHT 0x4D
#define KEY_Q     0x10

#define WIDTH     80
#define HEIGHT    25
#define PADDLE_Y  (HEIGHT - 3)
#define PADDLE_W  5
#define PADDLE_SPEED 3           /* faster movement */

#define BRICK_ROWS 5
#define BRICK_COLS 8
#define BRICK_W    6              /* each brick + gap = 6 chars */
#define BRICK_X0   ((WIDTH - BRICK_COLS * BRICK_W) / 2)
#define BRICK_Y0   3

#define GAME_DELAY  5000000       /* slower ball */

/* Game state */
static int bricks[BRICK_ROWS][BRICK_COLS];
static int paddle_x;
static int ball_x, ball_y;
static int ball_dx, ball_dy;
static int ball_timer;            /* counts down to 0, then ball moves */
static int score, lives;
static int game_over;

/* ---------- helpers ---------- */
static void draw_screen(void) {
    vga_clear();

    /* top wall */
    for (int x = 0; x < WIDTH; x++) vga_put_at(x, 0, '-');

    /* bricks (double‑width blocks) */
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            if (bricks[r][c]) {
                vga_put_at(BRICK_X0 + c * BRICK_W,     BRICK_Y0 + r, '#');
                vga_put_at(BRICK_X0 + c * BRICK_W + 1, BRICK_Y0 + r, '#');
            }

    /* paddle */
    vga_put_at(paddle_x, PADDLE_Y, '[');
    for (int i = 1; i < PADDLE_W-1; i++)
        vga_put_at(paddle_x + i, PADDLE_Y, '=');
    vga_put_at(paddle_x + PADDLE_W - 1, PADDLE_Y, ']');

    /* ball */
    vga_put_at(ball_x, ball_y, '@');

    /* UI */
    char buf[12];
    itoa(score, buf);
    vga_put_at(2, HEIGHT-1, 'S'); vga_put_at(3,HEIGHT-1,':');
    for (int i = 0; buf[i]; i++) vga_put_at(5+i, HEIGHT-1, buf[i]);

    itoa(lives, buf);
    vga_put_at(14, HEIGHT-1, 'L'); vga_put_at(15,HEIGHT-1,':');
    for (int i = 0; buf[i]; i++) vga_put_at(17+i, HEIGHT-1, buf[i]);

    vga_put_at(70, HEIGHT-1, 'Q'); vga_put_at(71,HEIGHT-1,':');
    vga_put_at(72,HEIGHT-1,'q'); vga_put_at(73,HEIGHT-1,'u');
    vga_put_at(74,HEIGHT-1,'i'); vga_put_at(75,HEIGHT-1,'t');
}

/* ---------- ball movement ---------- */
static void move_ball(void) {
    ball_timer--;
    if (ball_timer > 0) return;
    ball_timer = 4;

    int new_x = ball_x + ball_dx;
    int new_y = ball_y + ball_dy;

    if (new_x <= 1 || new_x >= WIDTH - 2) {
        ball_dx = -ball_dx;
        new_x = ball_x + ball_dx;
    }
    if (new_y <= 1) {
        ball_dy = -ball_dy;
        new_y = ball_y + ball_dy;
    }

    if (new_y == PADDLE_Y && new_x >= paddle_x && new_x < paddle_x + PADDLE_W) {
        ball_dy = -ball_dy;
        new_y = PADDLE_Y - 1;
    }

    if (new_y >= BRICK_Y0 && new_y < BRICK_Y0 + BRICK_ROWS &&
        new_x >= BRICK_X0 && new_x < BRICK_X0 + BRICK_COLS * BRICK_W) {
        int col = (new_x - BRICK_X0) / BRICK_W;
        int row = new_y - BRICK_Y0;
        if (row >= 0 && row < BRICK_ROWS && col >= 0 && col < BRICK_COLS && bricks[row][col]) {
            bricks[row][col] = 0;
            score += 10;
            ball_dy = -ball_dy;
            new_y = ball_y + ball_dy;
        }
    }

    if (new_y >= PADDLE_Y + 1) {
        lives--;
        if (lives <= 0) { game_over = 1; return; }
        ball_x = WIDTH / 2;
        ball_y = PADDLE_Y - 2;
        ball_dx = 1; ball_dy = -1;
        paddle_x = (WIDTH - PADDLE_W) / 2;
        ball_timer = 1;
        return;
    }

    ball_x = new_x;
    ball_y = new_y;

    int remaining = 0;
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            if (bricks[r][c]) remaining++;
    if (remaining == 0) {
        game_over = 1;
        score += 500;
    }
}

/* ---------- main game ---------- */
void breakout_game(void) {
    unsigned long long seed;
    __asm__ volatile ("rdtsc" : "=A"(seed));
    srand((unsigned int)(seed & 0xFFFFFFFF));

    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            bricks[r][c] = 1;

    paddle_x = (WIDTH - PADDLE_W) / 2;
    ball_x = WIDTH / 2;
    ball_y = PADDLE_Y - 2;
    ball_dx = 1; ball_dy = -1;
    ball_timer = 1;
    score = 0; lives = 3; game_over = 0;

    draw_screen();

    while (!game_over) {
        unsigned char key = kbd_get_key();
        if (key == KEY_Q) break;
        if (key == KEY_LEFT  && paddle_x > 1) {
            paddle_x -= PADDLE_SPEED;
            if (paddle_x < 1) paddle_x = 1;
        }
        if (key == KEY_RIGHT && paddle_x < WIDTH - PADDLE_W - 1) {
            paddle_x += PADDLE_SPEED;
            if (paddle_x > WIDTH - PADDLE_W - 1) paddle_x = WIDTH - PADDLE_W - 1;
        }

        move_ball();
        draw_screen();

        for (volatile int d = 0; d < GAME_DELAY; d++);
    }

    vga_clear();
    if (lives <= 0) vga_print("Game Over!\n");
    else            vga_print("You win!\n");
    vga_print("Score: ");
    char sc[12]; itoa(score, sc); vga_print(sc);
    vga_print("\nPress any key...");
    kbd_read_scancode();
    vga_clear();
}
