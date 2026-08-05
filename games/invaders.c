/* Yaran OS 4.3 – Space Invaders (Bug‑free) */
#include "lib/lib.h"
#include "kernel/drivers/vga.h"
#include "kernel/drivers/keyboard.h"

#define KEY_LEFT  0x4B
#define KEY_RIGHT 0x4D
#define KEY_SPACE 0x39
#define KEY_Q     0x10

#define WIDTH       80
#define HEIGHT      25
#define GROUND_Y    (HEIGHT - 2)

#define INVADER_ROWS 3
#define INVADER_COLS 6
#define MAX_BULLETS  3
#define INVADER_BULLETS 2

/* Game state */
static int inv_x[INVADER_ROWS][INVADER_COLS];      /* alive = 1 */
static int inv_alive;
static int inv_left, inv_right;                    /* bounding columns */
static int inv_top, inv_bottom;                    /* bounding rows */
static int inv_dir;                                /* 1 = right, -1 = left */
static int inv_speed;                              /* delay between moves */

static int player_x;
static int pbullet_x[MAX_BULLETS], pbullet_y[MAX_BULLETS];
static int ebullet_x[INVADER_BULLETS], ebullet_y[INVADER_BULLETS];

static int score, lives;
static int game_over;

/* ---------- helpers ---------- */
static void draw_screen(void) {
    vga_clear();

    /* ground */
    for (int x = 0; x < WIDTH; x++) vga_put_at(x, GROUND_Y, '_');

    /* invaders */
    for (int r = 0; r < INVADER_ROWS; r++)
        for (int c = 0; c < INVADER_COLS; c++)
            if (inv_x[r][c])
                vga_put_at(inv_left + c * 4 + 1, inv_top + r * 2, 'V');

    /* player */
    vga_put_at(player_x, GROUND_Y - 1, '^');

    /* player bullets */
    for (int i = 0; i < MAX_BULLETS; i++)
        if (pbullet_y[i] >= 0)
            vga_put_at(pbullet_x[i], pbullet_y[i], '|');

    /* enemy bullets */
    for (int i = 0; i < INVADER_BULLETS; i++)
        if (ebullet_y[i] >= 0)
            vga_put_at(ebullet_x[i], ebullet_y[i], '!');

    /* UI */
    char buf[12];
    itoa(score, buf);
    vga_put_at(2, HEIGHT-1, 'S'); vga_put_at(3,HEIGHT-1,':');
    for (int i = 0; buf[i]; i++) vga_put_at(5+i, HEIGHT-1, buf[i]);

    itoa(lives, buf);
    vga_put_at(12, HEIGHT-1, 'L'); vga_put_at(13,HEIGHT-1,':');
    for (int i = 0; buf[i]; i++) vga_put_at(15+i, HEIGHT-1, buf[i]);

    vga_put_at(70, HEIGHT-1, 'Q'); vga_put_at(71,HEIGHT-1,':');
    vga_put_at(72,HEIGHT-1,'q'); vga_put_at(73,HEIGHT-1,'u');
    vga_put_at(74,HEIGHT-1,'i'); vga_put_at(75,HEIGHT-1,'t');
}

/* ---------- bullet logic ---------- */
static void add_player_bullet(void) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (pbullet_y[i] < 0) {
            pbullet_x[i] = player_x;
            pbullet_y[i] = GROUND_Y - 2;
            return;
        }
    }
}

static void move_player_bullets(void) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (pbullet_y[i] >= 0) {
            pbullet_y[i]--;
            if (pbullet_y[i] < 0) { pbullet_y[i] = -1; continue; }

            /* check collision with invaders */
            for (int r = 0; r < INVADER_ROWS; r++) {
                for (int c = 0; c < INVADER_COLS; c++) {
                    if (inv_x[r][c]) {
                        int ix = inv_left + c * 4 + 1;
                        int iy = inv_top + r * 2;
                        if (pbullet_x[i] >= ix-1 && pbullet_x[i] <= ix+1 &&
                            pbullet_y[i] == iy) {
                            inv_x[r][c] = 0;
                            inv_alive--;
                            pbullet_y[i] = -1;
                            score += 10;
                        }
                    }
                }
            }
        }
    }
}

static void add_enemy_bullet(void) {
    if (inv_alive == 0) return;
    for (int i = 0; i < INVADER_BULLETS; i++) {
        if (ebullet_y[i] < 0) {
            /* pick a random alive invader */
            int tries = 0;
            while (tries < 20) {
                int r = rand_int(INVADER_ROWS);
                int c = rand_int(INVADER_COLS);
                if (inv_x[r][c]) {
                    ebullet_x[i] = inv_left + c * 4 + 1;
                    ebullet_y[i] = inv_top + r * 2 + 1;
                    return;
                }
                tries++;
            }
            return;
        }
    }
}

static void move_enemy_bullets(void) {
    for (int i = 0; i < INVADER_BULLETS; i++) {
        if (ebullet_y[i] >= 0) {
            ebullet_y[i]++;
            if (ebullet_y[i] >= GROUND_Y) { ebullet_y[i] = -1; continue; }

            /* check collision with player */
            if (ebullet_y[i] == GROUND_Y - 1 &&
                ebullet_x[i] >= player_x-1 && ebullet_x[i] <= player_x+1) {
                lives--;
                ebullet_y[i] = -1;
                if (lives <= 0) game_over = 1;
            }
        }
    }
}

/* ---------- invader movement ---------- */
static void move_invaders(void) {
    /* check if any invader hits border */
    int hit = 0;
    for (int r = 0; r < INVADER_ROWS; r++)
        for (int c = 0; c < INVADER_COLS; c++)
            if (inv_x[r][c]) {
                if ((inv_dir == 1 && inv_right + 1 >= WIDTH-2) ||
                    (inv_dir == -1 && inv_left - 1 <= 1)) {
                    hit = 1;
                }
            }

    if (hit) {
        /* move down */
        inv_top += 1;
        inv_bottom += 1;
        inv_dir *= -1;
        /* check ground collision */
        if (inv_bottom >= GROUND_Y - 2) {
            game_over = 1;
            lives = 0;
        }
    } else {
        inv_left  += inv_dir;
        inv_right += inv_dir;
    }

    /* check if all invaders are dead */
    if (inv_alive == 0) {
        game_over = 1;
        score += 1000;
    }
}

/* ---------- main game ---------- */
void invaders_game(void) {
    unsigned long long seed;
    __asm__ volatile ("rdtsc" : "=A"(seed));
    srand((unsigned int)(seed & 0xFFFFFFFF));

    /* init invaders */
    inv_left = 2; inv_right = inv_left + INVADER_COLS * 4 - 1;
    inv_top = 2;  inv_bottom = inv_top + (INVADER_ROWS - 1) * 2;
    inv_dir = 1;
    inv_speed = 12000000;   /* slow initially */
    inv_alive = INVADER_ROWS * INVADER_COLS;
    for (int r = 0; r < INVADER_ROWS; r++)
        for (int c = 0; c < INVADER_COLS; c++)
            inv_x[r][c] = 1;

    /* init player */
    player_x = WIDTH / 2;
    for (int i = 0; i < MAX_BULLETS; i++) pbullet_y[i] = -1;
    for (int i = 0; i < INVADER_BULLETS; i++) ebullet_y[i] = -1;

    score = 0; lives = 3; game_over = 0;
    draw_screen();

    int frame = 0;
    while (!game_over) {
        unsigned char key = kbd_get_key();
        if (key == KEY_Q) break;
        if (key == KEY_LEFT  && player_x > 1)  player_x--;
        if (key == KEY_RIGHT && player_x < WIDTH-2) player_x++;
        if (key == KEY_SPACE) add_player_bullet();

        move_player_bullets();

        if (frame % 10 == 0) {  /* enemy logic every 10 frames */
            move_invaders();
            if (game_over) break;
            if (rand_int(5) == 0) add_enemy_bullet();
        }
        move_enemy_bullets();

        draw_screen();
        frame++;

        for (volatile int d = 0; d < inv_speed/10; d++);
    }

    vga_clear();
    if (inv_alive == 0) vga_print("You win!\n");
    else                vga_print("Game Over!\n");
    vga_print("Score: ");
    char sc[12]; itoa(score, sc); vga_print(sc);
    vga_print("\nPress any key...");
    kbd_read_scancode();
    vga_clear();
}
