/* SPDX-License-Identifier: GPL-3.0-or-later
 * Burrow: an original maze chase for the Q2. A mole clears a garden's tunnels
 * of seeds while beetles hunt it; a glowcap mushroom turns the hunt around,
 * and a kicked-up plug of earth blocks the tunnel behind.
 * The click wheel turns the mole's wish, which it takes at the next opening.
 * Stepped at 100 Hz. Portable C, no allocation. */
#ifndef Q2_BURROW_CORE_H
#define Q2_BURROW_CORE_H
enum { BUR_COLS = 23, BUR_ROWS = 17, BUR_CELL = 15, BUR_UNIT = BUR_CELL * 256, /* one cell in 1/256 px */
       BUR_MAZES = 4, BUR_BEETLES = 4, BUR_PLUGS = 3, BUR_MAX_CHARGES = 3,
       BUR_PLUG_MS = 6000, BUR_CHARGE_SEEDS = 45, BUR_EXTRA_LIFE = 10000, BUR_MAX_LIVES = 6 };
enum { BUR_UP, BUR_RIGHT, BUR_DOWN, BUR_LEFT };
enum { BUR_EARTH, BUR_TUNNEL };                  /* bur_open */
enum { BUR_NONE, BUR_SEED, BUR_GLOWCAP };        /* food */
enum { BUR_TITLE, BUR_READY, BUR_RUN, BUR_CAUGHT, BUR_CLEARED };
enum { BEETLE_HIDDEN, BEETLE_OUT };
/* At cell (c, r) and p of BUR_UNIT on the way to its neighbour in dir. */
typedef struct { int c, r, dir, p; } BurMover;
typedef struct { BurMover at; int state, scared, hole_c, hole_r; unsigned wait_ms; } BurBeetle;
typedef struct { int c, r; unsigned ms; } BurPlug; /* ms 0: none */
typedef struct {
    unsigned char food[BUR_ROWS][BUR_COLS];
    BurMover mole;
    int wish, moving;
    BurBeetle beetles[BUR_BEETLES];
    BurPlug plugs[BUR_PLUGS];
    int phase, ended, maze, seeds_left, seeds_total, charge_seeds, start_c, start_r;
    unsigned charges, lives, level, score, next_life, seed, accumulator;
    unsigned phase_ms, glow_ms, glow_total, mood_ms, chain, clock_ms;
    int hunting;
    unsigned truffle_ms, truffles;               /* on the start cell */
    int pop_x, pop_y; unsigned pop, pop_ms;      /* points shown where they were won, px */
    int wheel_carry; unsigned wheel_idle_ms;
} Q2Burrow;
int bur_open(int maze, int c, int r);
int bur_step_c(int dir);
int bur_step_r(int dir);
void bur_pos(const BurMover *m, int *x, int *y); /* field position in 1/256 px */
int bur_beetles(const Q2Burrow *g);              /* how many hunt on this level */
unsigned bur_truffle_points(const Q2Burrow *g);
void bur_init(Q2Burrow *g, unsigned seed, int title);
int bur_start(Q2Burrow *g);                      /* leave the title */
int bur_wheel(Q2Burrow *g, int raw, int percent);/* negative: clockwise */
int bur_turn(Q2Burrow *g, int quarter);          /* 1: clockwise */
int bur_steer(Q2Burrow *g, int dir);             /* an absolute direction, from touch */
int bur_plug(Q2Burrow *g);
void bur_step(Q2Burrow *g, unsigned ms);
#endif
