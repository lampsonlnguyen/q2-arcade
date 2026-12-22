/* SPDX-License-Identifier: GPL-3.0-or-later
 * Oni Out's rules. The mazes are the game's own: made and checked by script to
 * be connected, mirrored and without dead ends, so a chase can always go on. */
#include "oni_core.h"
enum { STEP = 10, READY_MS = 1500, CAUGHT_MS = 1400, CLEARED_MS = 1700, HATCH_MS = 4000,
       REHATCH_MS = 4000, TREAT_MS = 9000, POP_MS = 800, HIT_PX = 9, CORNER = 4 * 256,
       WHEEL_TURN = 24 * 50, WHEEL_IDLE_MS = 220 };
/* # wall, . bean, o box of beans, H an oni's gate, S the daruma's start, - a way round */
static const char mazes[ONI_MAZES][ONI_ROWS][ONI_COLS + 1] = {
    { /* 1: 190 beans */
        "#######################",
        "#H......#.....#......H#",
        "#.#####.#.#.#.#.#####.#",
        "#.......#.....#.......#",
        "#.#.###.#.#.#.#.###.#.#",
        "#o#.#...#.#.#.#...#.#o#",
        "#.#.#.#.#.#.#.#.#.#.#.#",
        "-...#.#.#.#.#.#.#.#...-",
        "#.#.#.#.#.#.#.#.#.#.#.#",
        "#.#.#.#.#.....#.#.#.#.#",
        "#.#.#.#.#.#.#.#.#.#.#.#",
        "#...#.....#S#.....#...#",
        "#.#.###.#.#.#.#.###.#.#",
        "#.....#o.......o#.....#",
        "#.#.#.#.###.###.#.#.#.#",
        "#H....#.........#....H#",
        "#######################",
    },
    { /* 2: 191 beans */
        "#######################",
        "#H...................H#",
        "#.#.###.###.###.###.#.#",
        "#.#...#.........#...#.#",
        "#.#.#.###.#.#.###.#.#.#",
        "#.#.#o....#.#....o#.#.#",
        "#.#.#.#.#.#.#.#.#.#.#.#",
        "#...#.#.#.#.#.#.#.#...#",
        "#.#.#.#.#.#.#.#.#.#.#.#",
        "-.#.#...#..S..#...#.#.-",
        "#.#.###.#.#.#.#.###.#.#",
        "#o......#.....#......o#",
        "#.#.#.#.###.###.#.#.#.#",
        "#...#.#.........#.#...#",
        "#.###.#.#.###.#.#.###.#",
        "#H....#.........#....H#",
        "#######################",
    },
    { /* 3: 191 beans */
        "#######################",
        "#H..#.............#..H#",
        "#.#.#.#.#.#.#.#.#.#.#.#",
        "#...#.#..o...o..#.#...#",
        "#.###.#.#.###.#.#.###.#",
        "-...#.............#...-",
        "#.#.#.#####.#####.#.#.#",
        "#.#.#...#.....#...#.#.#",
        "#.#.#.#.#.#.#.#.#.#.#.#",
        "#.#...#.#.#.#.#.#...#.#",
        "#.#.###.#.#.#.#.###.#.#",
        "#.#.......#S#.......#.#",
        "#.#.#.###.#.#.###.#.#.#",
        "#.#o#.....#.#.....#o#.#",
        "#.#.#.#.#.#.#.#.#.#.#.#",
        "#H....#.........#....H#",
        "#######################",
    },
    { /* 4: 190 beans */
        "#######################",
        "#H....#o.......o#....H#",
        "#.#.#.#.#.###.#.#.#.#.#",
        "#...#.#.#.....#.#.#...#",
        "#.###.#.#.###.#.#.###.#",
        "#.....#.#.....#.#.....#",
        "#.###.#.#.#.#.#.#.###.#",
        "#.......#..S..#.......#",
        "#.#####.#.#.#.#.#####.#",
        "#o..#.....#.#.....#..o#",
        "#.#.#.###.#.#.###.#.#.#",
        "-...#.....#.#.....#...-",
        "#.###.#####.#####.###.#",
        "#...#.............#...#",
        "#.#.#.#.###.###.#.#.#.#",
        "#H....#.........#....H#",
        "#######################",
    },
};
static unsigned rng(Q2Oni *g) { g->seed = g->seed * 1664525u + 1013904223u; return g->seed >> 8; }
static unsigned dec(unsigned v, unsigned by) { return v > by ? v - by : 0; }
static int absi(int v) { return v < 0 ? -v : v; }
int oni_step_c(int dir) { return dir == ONI_RIGHT ? 1 : dir == ONI_LEFT ? -1 : 0; }
int oni_step_r(int dir) { return dir == ONI_DOWN ? 1 : dir == ONI_UP ? -1 : 0; }
static int wrap_c(int c) { return (c + ONI_COLS) % ONI_COLS; }
int oni_open(int maze, int c, int r) {
    if (r < 0 || r >= ONI_ROWS) return ONI_WALL;
    return mazes[maze][r][wrap_c(c)] == '#' ? ONI_WALL : ONI_PATH;
}
static OniWard *ward_at(Q2Oni *g, int c, int r) {
    for (int i = 0; i < ONI_WARDS; ++i)
        if (g->wards[i].ms && g->wards[i].c == c && g->wards[i].r == r) return &g->wards[i];
    return 0;
}
static int way(const Q2Oni *g, const OniMover *m, int dir) {
    return oni_open(g->maze, m->c + oni_step_c(dir), m->r + oni_step_r(dir));
}
void oni_pos(const OniMover *m, int *x, int *y) {
    *x = m->c * ONI_UNIT + ONI_UNIT / 2 + oni_step_c(m->dir) * m->p;
    *y = m->r * ONI_UNIT + ONI_UNIT / 2 + oni_step_r(m->dir) * m->p;
}
int oni_foes(const Q2Oni *g) { return g->level < 3 ? 3 : ONI_FOES; }
unsigned oni_treat_points(const Q2Oni *g) { return g->level < 5 ? g->level * 300u : 1500u; }
/* Reverse where it is: count the way from the other end. */
static void about_turn(OniMover *m) {
    if (m->p) {
        m->c = wrap_c(m->c + oni_step_c(m->dir));
        m->r += oni_step_r(m->dir);
        m->p = ONI_UNIT - m->p;
    }
    m->dir = (m->dir + 2) % 4;
}
static void hide(OniFoe *b, unsigned wait) {
    b->at = (OniMover){b->gate_c, b->gate_r, ONI_UP, 0};
    b->state = FOE_HIDDEN;
    b->scared = 0;
    b->wait_ms = wait;
}
static void place(Q2Oni *g) {
    g->hero = (OniMover){g->start_c, g->start_r, ONI_LEFT, 0};
    if (!way(g, &g->hero, ONI_LEFT)) g->hero.dir = ONI_UP;
    g->wish = g->hero.dir;
    g->moving = 0;
    for (int i = 0; i < ONI_FOES; ++i) hide(&g->foes[i], 200u + (unsigned)i * HATCH_MS);
    for (int i = 0; i < ONI_WARDS; ++i) g->wards[i].ms = 0;
    g->box_ms = g->box_total = g->chain = g->treat_ms = g->pop_ms = 0;
    g->hunting = 0;
    g->mood_ms = 4000;
    g->wheel_carry = 0;
    g->phase = ONI_READY;
    g->phase_ms = READY_MS;
}
static void lay_level(Q2Oni *g) {
    int gate = 0;
    g->maze = (int)((g->level - 1) % ONI_MAZES);
    g->beans_left = 0;
    g->treats = 0;
    for (int r = 0; r < ONI_ROWS; ++r)
        for (int c = 0; c < ONI_COLS; ++c) {
            char at = mazes[g->maze][r][c];
            g->food[r][c] = at == '.' ? ONI_BEAN : at == 'o' ? ONI_BOX : ONI_NONE;
            if (at == '.' || at == 'o') ++g->beans_left;
            if (at == 'S') { g->start_c = c; g->start_r = r; }
            if (at == 'H' && gate < ONI_FOES) { g->foes[gate].gate_c = c; g->foes[gate++].gate_r = r; }
        }
    g->beans_total = g->beans_left;
    place(g);
}
void oni_init(Q2Oni *g, unsigned seed, int title) {
    *g = (Q2Oni){0};
    g->seed = seed ? seed : 1;
    g->lives = 3;
    g->level = 1;
    g->charges = 1;
    g->next_life = ONI_EXTRA_LIFE;
    lay_level(g);
    if (title) g->phase = ONI_TITLE;
}
int oni_start(Q2Oni *g) {
    if (g->phase != ONI_TITLE) return 0;
    g->phase = ONI_READY;
    g->phase_ms = READY_MS;
    return 1;
}
static int steerable(const Q2Oni *g) { return !g->ended && (g->phase == ONI_RUN || g->phase == ONI_READY); }
int oni_steer(Q2Oni *g, int dir) {
    if (!steerable(g) || dir < 0 || dir > 3) return 0;
    if (g->wish == dir) return 0;
    g->wish = dir;
    return 1;
}
int oni_turn(Q2Oni *g, int quarter) { return oni_steer(g, (g->wish + (quarter > 0 ? 1 : 3)) % 4); }
/* About an eighth of a turn of the wheel is a quarter turn of the daruma. What
 * is left of a flick is dropped, so that it cannot turn it twice. */
int oni_wheel(Q2Oni *g, int raw, int percent) {
    if (!steerable(g)) return 0;
    int travel = -raw * percent;
    if ((travel > 0) != (g->wheel_carry > 0)) g->wheel_carry = 0;
    g->wheel_carry += travel;
    g->wheel_idle_ms = 0;
    if (absi(g->wheel_carry) < WHEEL_TURN) return 0;
    int quarter = g->wheel_carry > 0 ? 1 : -1;
    g->wheel_carry = 0;
    return oni_turn(g, quarter);
}
static void award(Q2Oni *g, unsigned points) {
    g->score += points;
    if (g->score > 99999999u) g->score = 99999999u;
    if (g->score >= g->next_life) {
        g->next_life += ONI_EXTRA_LIFE;
        if (g->lives < ONI_MAX_LIVES) ++g->lives;
    }
}
static void pop(Q2Oni *g, const OniMover *m, unsigned points) {
    int x, y;
    oni_pos(m, &x, &y);
    g->pop_x = x / 256; g->pop_y = y / 256;
    g->pop = points; g->pop_ms = POP_MS;
    award(g, points);
}
/* Leave a paper ward in the cell behind the daruma. */
int oni_ward(Q2Oni *g) {
    if (g->phase != ONI_RUN || !g->charges) return 0;
    OniMover *m = &g->hero;
    int c = m->c, r = m->r, back = (m->dir + 2) % 4;
    if (m->p < ONI_UNIT * 3 / 4) { /* still over its cell: the one before it */
        if (!way(g, m, back)) return 0;
        c = wrap_c(c + oni_step_c(back)); r += oni_step_r(back);
    }
    if (ward_at(g, c, r)) return 0;
    for (int i = 0; i < oni_foes(g); ++i) {
        const OniFoe *b = &g->foes[i];
        if (b->gate_c == c && b->gate_r == r) return 0;
        if (b->state != FOE_OUT) continue;
        if (b->at.c == c && b->at.r == r) return 0;
        if (b->at.p && wrap_c(b->at.c + oni_step_c(b->at.dir)) == c && b->at.r + oni_step_r(b->at.dir) == r) return 0;
    }
    for (int i = 0; i < ONI_WARDS; ++i)
        if (!g->wards[i].ms) {
            g->wards[i] = (OniWard){c, r, ONI_WARD_MS};
            --g->charges;
            return 1;
        }
    return 0;
}
static void eat(Q2Oni *g) {
    OniMover *m = &g->hero;
    unsigned char *food = &g->food[m->r][m->c];
    OniWard *p = ward_at(g, m->c, m->r);
    if (p) p->ms = 0; /* it tears straight through */
    if (g->treat_ms && m->c == g->start_c && m->r == g->start_r) {
        g->treat_ms = 0;
        pop(g, m, oni_treat_points(g));
    }
    if (*food == ONI_NONE) return;
    award(g, *food == ONI_BEAN ? 10 : 50);
    if (*food == ONI_BOX) {
        unsigned cut = (g->level - 1) * 500u;
        g->box_ms = g->box_total = cut < 4000u ? 7000u - cut : 3000u;
        g->chain = 0;
        for (int i = 0; i < oni_foes(g); ++i)
            if (g->foes[i].state == FOE_OUT) { g->foes[i].scared = 1; about_turn(&g->foes[i].at); }
    }
    *food = ONI_NONE;
    --g->beans_left;
    if (g->charges < ONI_MAX_CHARGES && ++g->charge_beans >= ONI_CHARGE_BEANS) { ++g->charges; g->charge_beans = 0; }
    if (g->treats < 2 && g->beans_left <= g->beans_total * (2 - (int)g->treats) / 3) {
        ++g->treats;
        g->treat_ms = TREAT_MS;
    }
    if (!g->beans_left) { g->phase = ONI_CLEARED; g->phase_ms = CLEARED_MS; }
}
static void move_hero(Q2Oni *g, int travel) {
    OniMover *m = &g->hero;
    if (g->wish == (m->dir + 2) % 4 && (m->p || way(g, m, g->wish))) about_turn(m);
    /* a turn asked for just past the opening still counts */
    if (m->p && m->p <= CORNER && g->wish != m->dir && way(g, m, g->wish)) { m->p = 0; m->dir = g->wish; }
    g->moving = 1;
    while (travel > 0) {
        if (!m->p) {
            if (way(g, m, g->wish)) m->dir = g->wish;
            if (!way(g, m, m->dir)) { g->moving = 0; return; }
        }
        int left = ONI_UNIT - m->p;
        if (travel < left) { m->p += travel; return; }
        travel -= left;
        m->c = wrap_c(m->c + oni_step_c(m->dir));
        m->r += oni_step_r(m->dir);
        m->p = 0;
        eat(g);
        if (g->phase != ONI_RUN) return;
    }
}
/* Where an oni is heading: each has its own way to hunt. */
static void aim(Q2Oni *g, int i, int *c, int *r) {
    const OniFoe *b = &g->foes[i];
    const OniMover *m = &g->hero;
    *c = m->c; *r = m->r;
    if (b->scared) return;
    if (!g->hunting) { *c = b->gate_c; *r = b->gate_r; return; }
    if (i == 1) { /* cuts in ahead of the daruma */
        *c += 3 * oni_step_c(m->dir); *r += 3 * oni_step_r(m->dir);
    } else if (i == 2) { /* wanders off every so often */
        if (rng(g) % 3 == 0) { *c = (int)(rng(g) % ONI_COLS); *r = (int)(rng(g) % ONI_ROWS); }
    } else if (i == 3) { /* keeps between the daruma and its own gate */
        if (absi(m->c - b->at.c) + absi(m->r - b->at.r) > 6) { *c = (m->c + b->gate_c) / 2; *r = (m->r + b->gate_r) / 2; }
    }
}
static int foe_way(Q2Oni *g, const OniMover *m, int dir) {
    int c = wrap_c(m->c + oni_step_c(dir)), r = m->r + oni_step_r(dir);
    return oni_open(g->maze, c, r) && !ward_at(g, c, r);
}
static int choose(Q2Oni *g, int i) {
    const OniFoe *b = &g->foes[i];
    int c, r, best = -1, best_d = 0, back = (b->at.dir + 2) % 4;
    aim(g, i, &c, &r);
    for (int dir = 0; dir < 4; ++dir) {
        if (dir == back || !foe_way(g, &b->at, dir)) continue;
        int dc = wrap_c(b->at.c + oni_step_c(dir)) - c, dr = b->at.r + oni_step_r(dir) - r;
        int d = dc * dc + dr * dr;
        if (b->scared) d = -d;
        if (best < 0 || d < best_d) { best = dir; best_d = d; }
    }
    return best >= 0 ? best : foe_way(g, &b->at, back) ? back : -1;
}
static void move_foe(Q2Oni *g, int i, int travel) {
    OniMover *m = &g->foes[i].at;
    if (m->p) { /* a ward was laid in its way */
        int c = wrap_c(m->c + oni_step_c(m->dir)), r = m->r + oni_step_r(m->dir);
        if (ward_at(g, c, r)) about_turn(m);
    }
    while (travel > 0) {
        if (!m->p) {
            int dir = choose(g, i);
            if (dir < 0) return;
            m->dir = dir;
        }
        int left = ONI_UNIT - m->p;
        if (travel < left) { m->p += travel; return; }
        travel -= left;
        m->c = wrap_c(m->c + oni_step_c(m->dir));
        m->r += oni_step_r(m->dir);
        m->p = 0;
    }
}
static void meet(Q2Oni *g) {
    int mx, my;
    oni_pos(&g->hero, &mx, &my);
    for (int i = 0; i < oni_foes(g); ++i) {
        OniFoe *b = &g->foes[i];
        int x, y;
        if (b->state != FOE_OUT) continue;
        oni_pos(&b->at, &x, &y);
        x = (x - mx) / 256; y = (y - my) / 256;
        if (absi(x) > ONI_COLS * ONI_CELL / 2) x += x < 0 ? ONI_COLS * ONI_CELL : -ONI_COLS * ONI_CELL; /* across the way round */
        if (x * x + y * y >= HIT_PX * HIT_PX) continue;
        if (b->scared) {
            pop(g, &b->at, 150u << (g->chain < 3 ? g->chain : 3));
            ++g->chain;
            hide(b, REHATCH_MS);
        } else {
            g->phase = ONI_CAUGHT;
            g->phase_ms = CAUGHT_MS;
            g->box_ms = 0;
            return;
        }
    }
}
static void step(Q2Oni *g) {
    g->clock_ms += STEP;
    g->pop_ms = dec(g->pop_ms, STEP);
    if ((g->wheel_idle_ms += STEP) > WHEEL_IDLE_MS) g->wheel_carry = 0;
    if (g->phase == ONI_TITLE) return;
    if (g->phase != ONI_RUN) {
        if ((g->phase_ms = dec(g->phase_ms, STEP))) return;
        if (g->phase == ONI_READY) g->phase = ONI_RUN;
        else if (g->phase == ONI_CLEARED) { if (g->level < 999) ++g->level; lay_level(g); }
        else if (!--g->lives) g->ended = 1;
        else place(g);
        return;
    }
    if (g->box_ms && !(g->box_ms = dec(g->box_ms, STEP)))
        for (int i = 0; i < ONI_FOES; ++i) g->foes[i].scared = 0;
    g->treat_ms = dec(g->treat_ms, STEP);
    for (int i = 0; i < ONI_WARDS; ++i) g->wards[i].ms = dec(g->wards[i].ms, STEP);
    if (!g->box_ms && !(g->mood_ms = dec(g->mood_ms, STEP))) {
        g->hunting = !g->hunting;
        g->mood_ms = g->hunting ? 10000u + (g->level < 10 ? g->level : 10u) * 2000u : 6000u;
    }
    /* px a second, in 1/256 px a step */
    int up = g->level < 9 ? (int)g->level - 1 : 8;
    move_hero(g, (78 + up * 2) * 256 / 100);
    if (g->phase == ONI_RUN) meet(g);
    for (int i = 0; i < oni_foes(g) && g->phase == ONI_RUN; ++i) {
        OniFoe *b = &g->foes[i];
        if (b->state == FOE_HIDDEN) {
            if (!(b->wait_ms = dec(b->wait_ms, STEP))) b->state = FOE_OUT;
            continue;
        }
        move_foe(g, i, (b->scared ? 42 + up : 56 + up * 4) * 256 / 100);
    }
    if (g->phase == ONI_RUN) meet(g);
}
void oni_step(Q2Oni *g, unsigned ms) {
    if (ms > 100) ms = 100;
    g->accumulator += ms;
    while (g->accumulator >= STEP && !g->ended) { g->accumulator -= STEP; step(g); }
}
