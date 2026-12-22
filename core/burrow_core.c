/* SPDX-License-Identifier: GPL-3.0-or-later
 * Burrow's rules. The mazes are the game's own: made and checked by script to
 * be connected, mirrored and without dead ends, so a chase can always go on. */
#include "burrow_core.h"
enum { STEP = 10, READY_MS = 1500, CAUGHT_MS = 1400, CLEARED_MS = 1700, HATCH_MS = 4000,
       REHATCH_MS = 4000, TRUFFLE_MS = 9000, POP_MS = 800, HIT_PX = 9, CORNER = 4 * 256,
       WHEEL_TURN = 24 * 50, WHEEL_IDLE_MS = 220 };
/* # earth, . seed, o glowcap, H a beetle's hole, S the mole's start, - a way round */
static const char mazes[BUR_MAZES][BUR_ROWS][BUR_COLS + 1] = {
    { /* 1: 190 seeds */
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
    { /* 2: 191 seeds */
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
    { /* 3: 191 seeds */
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
    { /* 4: 190 seeds */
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
static unsigned rng(Q2Burrow *g) { g->seed = g->seed * 1664525u + 1013904223u; return g->seed >> 8; }
static unsigned dec(unsigned v, unsigned by) { return v > by ? v - by : 0; }
static int absi(int v) { return v < 0 ? -v : v; }
int bur_step_c(int dir) { return dir == BUR_RIGHT ? 1 : dir == BUR_LEFT ? -1 : 0; }
int bur_step_r(int dir) { return dir == BUR_DOWN ? 1 : dir == BUR_UP ? -1 : 0; }
static int wrap_c(int c) { return (c + BUR_COLS) % BUR_COLS; }
int bur_open(int maze, int c, int r) {
    if (r < 0 || r >= BUR_ROWS) return BUR_EARTH;
    return mazes[maze][r][wrap_c(c)] == '#' ? BUR_EARTH : BUR_TUNNEL;
}
static BurPlug *plug_at(Q2Burrow *g, int c, int r) {
    for (int i = 0; i < BUR_PLUGS; ++i)
        if (g->plugs[i].ms && g->plugs[i].c == c && g->plugs[i].r == r) return &g->plugs[i];
    return 0;
}
static int way(const Q2Burrow *g, const BurMover *m, int dir) {
    return bur_open(g->maze, m->c + bur_step_c(dir), m->r + bur_step_r(dir));
}
void bur_pos(const BurMover *m, int *x, int *y) {
    *x = m->c * BUR_UNIT + BUR_UNIT / 2 + bur_step_c(m->dir) * m->p;
    *y = m->r * BUR_UNIT + BUR_UNIT / 2 + bur_step_r(m->dir) * m->p;
}
int bur_beetles(const Q2Burrow *g) { return g->level < 3 ? 3 : BUR_BEETLES; }
unsigned bur_truffle_points(const Q2Burrow *g) { return g->level < 5 ? g->level * 300u : 1500u; }
/* Reverse where it is: count the way from the other end. */
static void about_turn(BurMover *m) {
    if (m->p) {
        m->c = wrap_c(m->c + bur_step_c(m->dir));
        m->r += bur_step_r(m->dir);
        m->p = BUR_UNIT - m->p;
    }
    m->dir = (m->dir + 2) % 4;
}
static void hide(BurBeetle *b, unsigned wait) {
    b->at = (BurMover){b->hole_c, b->hole_r, BUR_UP, 0};
    b->state = BEETLE_HIDDEN;
    b->scared = 0;
    b->wait_ms = wait;
}
static void place(Q2Burrow *g) {
    g->mole = (BurMover){g->start_c, g->start_r, BUR_LEFT, 0};
    if (!way(g, &g->mole, BUR_LEFT)) g->mole.dir = BUR_UP;
    g->wish = g->mole.dir;
    g->moving = 0;
    for (int i = 0; i < BUR_BEETLES; ++i) hide(&g->beetles[i], 200u + (unsigned)i * HATCH_MS);
    for (int i = 0; i < BUR_PLUGS; ++i) g->plugs[i].ms = 0;
    g->glow_ms = g->glow_total = g->chain = g->truffle_ms = g->pop_ms = 0;
    g->hunting = 0;
    g->mood_ms = 4000;
    g->wheel_carry = 0;
    g->phase = BUR_READY;
    g->phase_ms = READY_MS;
}
static void dig_level(Q2Burrow *g) {
    int hole = 0;
    g->maze = (int)((g->level - 1) % BUR_MAZES);
    g->seeds_left = 0;
    g->truffles = 0;
    for (int r = 0; r < BUR_ROWS; ++r)
        for (int c = 0; c < BUR_COLS; ++c) {
            char at = mazes[g->maze][r][c];
            g->food[r][c] = at == '.' ? BUR_SEED : at == 'o' ? BUR_GLOWCAP : BUR_NONE;
            if (at == '.' || at == 'o') ++g->seeds_left;
            if (at == 'S') { g->start_c = c; g->start_r = r; }
            if (at == 'H' && hole < BUR_BEETLES) { g->beetles[hole].hole_c = c; g->beetles[hole++].hole_r = r; }
        }
    g->seeds_total = g->seeds_left;
    place(g);
}
void bur_init(Q2Burrow *g, unsigned seed, int title) {
    *g = (Q2Burrow){0};
    g->seed = seed ? seed : 1;
    g->lives = 3;
    g->level = 1;
    g->charges = 1;
    g->next_life = BUR_EXTRA_LIFE;
    dig_level(g);
    if (title) g->phase = BUR_TITLE;
}
int bur_start(Q2Burrow *g) {
    if (g->phase != BUR_TITLE) return 0;
    g->phase = BUR_READY;
    g->phase_ms = READY_MS;
    return 1;
}
static int steerable(const Q2Burrow *g) { return !g->ended && (g->phase == BUR_RUN || g->phase == BUR_READY); }
int bur_steer(Q2Burrow *g, int dir) {
    if (!steerable(g) || dir < 0 || dir > 3) return 0;
    if (g->wish == dir) return 0;
    g->wish = dir;
    return 1;
}
int bur_turn(Q2Burrow *g, int quarter) { return bur_steer(g, (g->wish + (quarter > 0 ? 1 : 3)) % 4); }
/* About an eighth of a turn of the wheel is a quarter turn of the mole. What
 * is left of a flick is dropped, so that it cannot turn the mole twice. */
int bur_wheel(Q2Burrow *g, int raw, int percent) {
    if (!steerable(g)) return 0;
    int travel = -raw * percent;
    if ((travel > 0) != (g->wheel_carry > 0)) g->wheel_carry = 0;
    g->wheel_carry += travel;
    g->wheel_idle_ms = 0;
    if (absi(g->wheel_carry) < WHEEL_TURN) return 0;
    int quarter = g->wheel_carry > 0 ? 1 : -1;
    g->wheel_carry = 0;
    return bur_turn(g, quarter);
}
static void award(Q2Burrow *g, unsigned points) {
    g->score += points;
    if (g->score > 99999999u) g->score = 99999999u;
    if (g->score >= g->next_life) {
        g->next_life += BUR_EXTRA_LIFE;
        if (g->lives < BUR_MAX_LIVES) ++g->lives;
    }
}
static void pop(Q2Burrow *g, const BurMover *m, unsigned points) {
    int x, y;
    bur_pos(m, &x, &y);
    g->pop_x = x / 256; g->pop_y = y / 256;
    g->pop = points; g->pop_ms = POP_MS;
    award(g, points);
}
/* Kick up earth in the cell behind the mole. */
int bur_plug(Q2Burrow *g) {
    if (g->phase != BUR_RUN || !g->charges) return 0;
    BurMover *m = &g->mole;
    int c = m->c, r = m->r, back = (m->dir + 2) % 4;
    if (m->p < BUR_UNIT * 3 / 4) { /* still over its cell: the one before it */
        if (!way(g, m, back)) return 0;
        c = wrap_c(c + bur_step_c(back)); r += bur_step_r(back);
    }
    if (plug_at(g, c, r)) return 0;
    for (int i = 0; i < bur_beetles(g); ++i) {
        const BurBeetle *b = &g->beetles[i];
        if (b->hole_c == c && b->hole_r == r) return 0;
        if (b->state != BEETLE_OUT) continue;
        if (b->at.c == c && b->at.r == r) return 0;
        if (b->at.p && wrap_c(b->at.c + bur_step_c(b->at.dir)) == c && b->at.r + bur_step_r(b->at.dir) == r) return 0;
    }
    for (int i = 0; i < BUR_PLUGS; ++i)
        if (!g->plugs[i].ms) {
            g->plugs[i] = (BurPlug){c, r, BUR_PLUG_MS};
            --g->charges;
            return 1;
        }
    return 0;
}
static void eat(Q2Burrow *g) {
    BurMover *m = &g->mole;
    unsigned char *food = &g->food[m->r][m->c];
    BurPlug *p = plug_at(g, m->c, m->r);
    if (p) p->ms = 0; /* it digs straight through */
    if (g->truffle_ms && m->c == g->start_c && m->r == g->start_r) {
        g->truffle_ms = 0;
        pop(g, m, bur_truffle_points(g));
    }
    if (*food == BUR_NONE) return;
    award(g, *food == BUR_SEED ? 10 : 50);
    if (*food == BUR_GLOWCAP) {
        unsigned cut = (g->level - 1) * 500u;
        g->glow_ms = g->glow_total = cut < 4000u ? 7000u - cut : 3000u;
        g->chain = 0;
        for (int i = 0; i < bur_beetles(g); ++i)
            if (g->beetles[i].state == BEETLE_OUT) { g->beetles[i].scared = 1; about_turn(&g->beetles[i].at); }
    }
    *food = BUR_NONE;
    --g->seeds_left;
    if (g->charges < BUR_MAX_CHARGES && ++g->charge_seeds >= BUR_CHARGE_SEEDS) { ++g->charges; g->charge_seeds = 0; }
    if (g->truffles < 2 && g->seeds_left <= g->seeds_total * (2 - (int)g->truffles) / 3) {
        ++g->truffles;
        g->truffle_ms = TRUFFLE_MS;
    }
    if (!g->seeds_left) { g->phase = BUR_CLEARED; g->phase_ms = CLEARED_MS; }
}
static void move_mole(Q2Burrow *g, int travel) {
    BurMover *m = &g->mole;
    if (g->wish == (m->dir + 2) % 4 && (m->p || way(g, m, g->wish))) about_turn(m);
    /* a turn asked for just past the opening still counts */
    if (m->p && m->p <= CORNER && g->wish != m->dir && way(g, m, g->wish)) { m->p = 0; m->dir = g->wish; }
    g->moving = 1;
    while (travel > 0) {
        if (!m->p) {
            if (way(g, m, g->wish)) m->dir = g->wish;
            if (!way(g, m, m->dir)) { g->moving = 0; return; }
        }
        int left = BUR_UNIT - m->p;
        if (travel < left) { m->p += travel; return; }
        travel -= left;
        m->c = wrap_c(m->c + bur_step_c(m->dir));
        m->r += bur_step_r(m->dir);
        m->p = 0;
        eat(g);
        if (g->phase != BUR_RUN) return;
    }
}
/* Where a beetle is heading: each has its own way to hunt. */
static void aim(Q2Burrow *g, int i, int *c, int *r) {
    const BurBeetle *b = &g->beetles[i];
    const BurMover *m = &g->mole;
    *c = m->c; *r = m->r;
    if (b->scared) return;
    if (!g->hunting) { *c = b->hole_c; *r = b->hole_r; return; }
    if (i == 1) { /* cuts in ahead of the mole */
        *c += 3 * bur_step_c(m->dir); *r += 3 * bur_step_r(m->dir);
    } else if (i == 2) { /* wanders off every so often */
        if (rng(g) % 3 == 0) { *c = (int)(rng(g) % BUR_COLS); *r = (int)(rng(g) % BUR_ROWS); }
    } else if (i == 3) { /* keeps between the mole and its own hole */
        if (absi(m->c - b->at.c) + absi(m->r - b->at.r) > 6) { *c = (m->c + b->hole_c) / 2; *r = (m->r + b->hole_r) / 2; }
    }
}
static int beetle_way(Q2Burrow *g, const BurMover *m, int dir) {
    int c = wrap_c(m->c + bur_step_c(dir)), r = m->r + bur_step_r(dir);
    return bur_open(g->maze, c, r) && !plug_at(g, c, r);
}
static int choose(Q2Burrow *g, int i) {
    const BurBeetle *b = &g->beetles[i];
    int c, r, best = -1, best_d = 0, back = (b->at.dir + 2) % 4;
    aim(g, i, &c, &r);
    for (int dir = 0; dir < 4; ++dir) {
        if (dir == back || !beetle_way(g, &b->at, dir)) continue;
        int dc = wrap_c(b->at.c + bur_step_c(dir)) - c, dr = b->at.r + bur_step_r(dir) - r;
        int d = dc * dc + dr * dr;
        if (b->scared) d = -d;
        if (best < 0 || d < best_d) { best = dir; best_d = d; }
    }
    return best >= 0 ? best : beetle_way(g, &b->at, back) ? back : -1;
}
static void move_beetle(Q2Burrow *g, int i, int travel) {
    BurMover *m = &g->beetles[i].at;
    if (m->p) { /* a plug fell in its way */
        int c = wrap_c(m->c + bur_step_c(m->dir)), r = m->r + bur_step_r(m->dir);
        if (plug_at(g, c, r)) about_turn(m);
    }
    while (travel > 0) {
        if (!m->p) {
            int dir = choose(g, i);
            if (dir < 0) return;
            m->dir = dir;
        }
        int left = BUR_UNIT - m->p;
        if (travel < left) { m->p += travel; return; }
        travel -= left;
        m->c = wrap_c(m->c + bur_step_c(m->dir));
        m->r += bur_step_r(m->dir);
        m->p = 0;
    }
}
static void meet(Q2Burrow *g) {
    int mx, my;
    bur_pos(&g->mole, &mx, &my);
    for (int i = 0; i < bur_beetles(g); ++i) {
        BurBeetle *b = &g->beetles[i];
        int x, y;
        if (b->state != BEETLE_OUT) continue;
        bur_pos(&b->at, &x, &y);
        x = (x - mx) / 256; y = (y - my) / 256;
        if (absi(x) > BUR_COLS * BUR_CELL / 2) x += x < 0 ? BUR_COLS * BUR_CELL : -BUR_COLS * BUR_CELL; /* across the way round */
        if (x * x + y * y >= HIT_PX * HIT_PX) continue;
        if (b->scared) {
            pop(g, &b->at, 150u << (g->chain < 3 ? g->chain : 3));
            ++g->chain;
            hide(b, REHATCH_MS);
        } else {
            g->phase = BUR_CAUGHT;
            g->phase_ms = CAUGHT_MS;
            g->glow_ms = 0;
            return;
        }
    }
}
static void step(Q2Burrow *g) {
    g->clock_ms += STEP;
    g->pop_ms = dec(g->pop_ms, STEP);
    if ((g->wheel_idle_ms += STEP) > WHEEL_IDLE_MS) g->wheel_carry = 0;
    if (g->phase == BUR_TITLE) return;
    if (g->phase != BUR_RUN) {
        if ((g->phase_ms = dec(g->phase_ms, STEP))) return;
        if (g->phase == BUR_READY) g->phase = BUR_RUN;
        else if (g->phase == BUR_CLEARED) { if (g->level < 999) ++g->level; dig_level(g); }
        else if (!--g->lives) g->ended = 1;
        else place(g);
        return;
    }
    if (g->glow_ms && !(g->glow_ms = dec(g->glow_ms, STEP)))
        for (int i = 0; i < BUR_BEETLES; ++i) g->beetles[i].scared = 0;
    g->truffle_ms = dec(g->truffle_ms, STEP);
    for (int i = 0; i < BUR_PLUGS; ++i) g->plugs[i].ms = dec(g->plugs[i].ms, STEP);
    if (!g->glow_ms && !(g->mood_ms = dec(g->mood_ms, STEP))) {
        g->hunting = !g->hunting;
        g->mood_ms = g->hunting ? 10000u + (g->level < 10 ? g->level : 10u) * 2000u : 6000u;
    }
    /* px a second, in 1/256 px a step */
    int up = g->level < 9 ? (int)g->level - 1 : 8;
    move_mole(g, (78 + up * 2) * 256 / 100);
    if (g->phase == BUR_RUN) meet(g);
    for (int i = 0; i < bur_beetles(g) && g->phase == BUR_RUN; ++i) {
        BurBeetle *b = &g->beetles[i];
        if (b->state == BEETLE_HIDDEN) {
            if (!(b->wait_ms = dec(b->wait_ms, STEP))) b->state = BEETLE_OUT;
            continue;
        }
        move_beetle(g, i, (b->scared ? 42 + up : 56 + up * 4) * 256 / 100);
    }
    if (g->phase == BUR_RUN) meet(g);
}
void bur_step(Q2Burrow *g, unsigned ms) {
    if (ms > 100) ms = 100;
    g->accumulator += ms;
    while (g->accumulator >= STEP && !g->ended) { g->accumulator -= STEP; step(g); }
}
