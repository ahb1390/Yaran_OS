/* Yaran OS 4.2 – Snake Game (Full-redraw every frame, no leftover tail) */
#include "lib/lib.h"
#include "kernel/drivers/vga.h"
#include "kernel/drivers/keyboard.h"

#define WIDTH  80
#define HEIGHT 25
#define LEFT   1
#define RIGHT  (WIDTH - 2)
#define TOP    1
#define BOTTOM (HEIGHT - 2)

#define SNAKE_BORDER '#'
#define SNAKE_HEAD   'O'
#define SNAKE_BODY   'o'
#define SNAKE_FOOD   '*'

#define MAX_LEN  100
#define DELAY    8000000   /* loop delay – same as always */

/* Scancodes */
#define KEY_UP    0x48
#define KEY_DOWN  0x50
#define KEY_LEFT  0x4B
#define KEY_RIGHT 0x4D
#define KEY_Q     0x10

static int snake_x[MAX_LEN], snake_y[MAX_LEN];
static int length, dir_x, dir_y, score, over;
static int food_x, food_y;

/* ---------- helpers ---------- */
static void draw_border(void) {
    for (int x = 0; x < WIDTH; x++) {
        vga_put_at(x, 0, SNAKE_BORDER);
        vga_put_at(x, HEIGHT - 1, SNAKE_BORDER);
    }
    for (int y = 1; y < HEIGHT - 1; y++) {
        vga_put_at(0, y, SNAKE_BORDER);
        vga_put_at(WIDTH - 1, y, SNAKE_BORDER);
    }
}

static void place_food(void) {
    do {
        food_x = LEFT + rand_int(RIGHT - LEFT + 1);
        food_y = TOP  + rand_int(BOTTOM - TOP + 1);
    } while (0);
}

/* Draw the whole snake */
static void draw_snake(void) {
    vga_put_at(snake_x[0], snake_y[0], SNAKE_HEAD);
    for (int i = 1; i < length; i++)
        vga_put_at(snake_x[i], snake_y[i], SNAKE_BODY);
}

/* Redraw everything: clear screen, border, food, snake, score */
static void redraw_all(void) {
    vga_clear();                 /* start fresh */
    draw_border();
    vga_put_at(food_x, food_y, SNAKE_FOOD);
    draw_snake();

    /* score at bottom */
    char buf[12];
    itoa(score, buf);
    for (int i = 0; i < 20; i++) vga_put_at(i, HEIGHT - 1, ' ');
    vga_put_at(2, HEIGHT - 1, 'S');
    vga_put_at(3, HEIGHT - 1, ':');
    for (int j = 0; buf[j]; j++)
        vga_put_at(5 + j, HEIGHT - 1, buf[j]);
}

static void init_game(void) {
    length = 3;
    dir_x = 1; dir_y = 0;
    score = 0; over = 0;

    for (int i = 0; i < length; i++) {
        snake_x[i] = 10 - i;
        snake_y[i] = HEIGHT / 2;
    }

    unsigned long long seed;
    __asm__ volatile ("rdtsc" : "=A"(seed));
    srand((unsigned int)(seed & 0xFFFFFFFF));

    place_food();
    redraw_all();       /* draw initial state */
}

static void handle_input(void) {
    unsigned char key = kbd_get_key();   /* non‑blocking */
    if (key == KEY_Q) { over = 1; return; }
    if (key == KEY_UP    && dir_y == 0) { dir_x = 0; dir_y = -1; }
    if (key == KEY_DOWN  && dir_y == 0) { dir_x = 0; dir_y =  1; }
    if (key == KEY_LEFT  && dir_x == 0) { dir_x = -1; dir_y = 0; }
    if (key == KEY_RIGHT && dir_x == 0) { dir_x =  1; dir_y = 0; }
}

static void move_snake(void) {
    int nx = snake_x[0] + dir_x;
    int ny = snake_y[0] + dir_y;

    /* wall collision */
    if (nx <= LEFT || nx >= RIGHT || ny <= TOP || ny >= BOTTOM) {
        over = 1; return;
    }

    /* self collision */
    for (int i = 0; i < length; i++)
        if (snake_x[i] == nx && snake_y[i] == ny) { over = 1; return; }

    /* ate food? */
    int ate = (nx == food_x && ny == food_y);

    if (ate) {
        score += 10;
        if (length < MAX_LEN) length++;     /* grow first, then shift */
        place_food();
    }

    /* shift body (if not growing, the last element will be overwritten) */
    for (int i = length - 1; i > 0; i--) {
        snake_x[i] = snake_x[i - 1];
        snake_y[i] = snake_y[i - 1];
    }
    snake_x[0] = nx;
    snake_y[0] = ny;
}

/* ---------- main game loop ---------- */
void snake_game(void) {
    vga_print("\n  Snake – Use arrows, Q to quit.\n  Press any key...");
    kbd_read_scancode();   /* wait for start */

    while (1) {
        init_game();
        while (!over) {
            for (volatile int d = 0; d < DELAY; d++);   /* delay */
            handle_input();
            if (over) break;
            move_snake();
            redraw_all();       /* <-- full redraw every frame, no leftover */
        }

        vga_clear();
        vga_print("Game Over! Score: ");
        char sc[12]; itoa(score, sc); vga_print(sc);
        vga_print("\nQ = quit | any other key = play again");

        while (1) {
            unsigned char key = kbd_read_scancode();
            if (key == KEY_Q) {
                vga_clear();
                vga_print("Ba azadi bargashti!\n");
                return;
            } else break;
        }
    }
}
