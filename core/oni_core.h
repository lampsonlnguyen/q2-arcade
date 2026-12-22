/* SPDX-License-Identifier: GPL-3.0-or-later
 * Oni Out: an original maze chase for the Q2. On Setsubun
 * night a golden daruma eats the beans scattered in a temple garden while oni
 * hunt it; a box of roasted beans puts them to flight, and a paper ward stops
 * them following. The click wheel turns the daruma's wish, which it takes at the next opening.
 * Stepped at 100 Hz. Portable C, no allocation. */
#ifndef Q2_ONI_CORE_H
#define Q2_ONI_CORE_H
enum { ONI_COLS = 23, ONI_ROWS = 17, ONI_CELL = 15, ONI_UNIT = ONI_CELL * 256, /* one cell in 1/256 px */
       ONI_MAZES = 4, ONI_FOES = 4, ONI_WARDS = 3, ONI_MAX_CHARGES = 3,
       ONI_WARD_MS = 6000, ONI_CHARGE_BEANS = 45, ONI_EXTRA_LIFE = 10000, ONI_MAX_LIVES = 6 };
enum { ONI_UP, ONI_RIGHT, ONI_DOWN, ONI_LEFT };
enum { ONI_WALL, ONI_PATH };                  /* oni_open */
enum { ONI_NONE, ONI_BEAN, ONI_BOX };        /* food */
enum { ONI_TITLE, ONI_READY, ONI_RUN, ONI_CAUGHT, ONI_CLEARED };
enum { FOE_HIDDEN, FOE_OUT };
/* At cell (c, r) and p of ONI_UNIT on the way to its neighbour in dir. */
typedef struct { int c, r, dir, p; } OniMover;
typedef struct { OniMover at; int state, scared, gate_c, gate_r; unsigned wait_ms; } OniFoe;
typedef struct { int c, r; unsigned ms; } OniWard; /* ms 0: none */
typedef struct {
    unsigned char food[ONI_ROWS][ONI_COLS];
    OniMover hero;
    int wish, moving;
    OniFoe foes[ONI_FOES];
    OniWard wards[ONI_WARDS];
    int phase, ended, maze, beans_left, beans_total, charge_beans, start_c, start_r;
    unsigned charges, lives, level, score, next_life, seed, accumulator;
    unsigned phase_ms, box_ms, box_total, mood_ms, chain, clock_ms;
    int hunting;
    unsigned treat_ms, treats;               /* on the start cell */
    int pop_x, pop_y; unsigned pop, pop_ms;      /* points shown where they were won, px */
    int wheel_carry; unsigned wheel_idle_ms;
} Q2Oni;
int oni_open(int maze, int c, int r);
int oni_step_c(int dir);
int oni_step_r(int dir);
void oni_pos(const OniMover *m, int *x, int *y); /* field position in 1/256 px */
int oni_foes(const Q2Oni *g);              /* how many hunt on this level */
unsigned oni_treat_points(const Q2Oni *g);
void oni_init(Q2Oni *g, unsigned seed, int title);
int oni_start(Q2Oni *g);                      /* leave the title */
int oni_wheel(Q2Oni *g, int raw, int percent);/* negative: clockwise */
int oni_turn(Q2Oni *g, int quarter);          /* 1: clockwise */
int oni_steer(Q2Oni *g, int dir);             /* an absolute direction, from touch */
int oni_ward(Q2Oni *g);
void oni_step(Q2Oni *g, unsigned ms);
#endif
