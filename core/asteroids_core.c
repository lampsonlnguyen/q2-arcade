/* SPDX-License-Identifier: GPL-3.0-or-later
 * Asteroids rules after Atari's 1979 arcade game, written fresh for the Q2:
 * large rocks split into two medium, medium into two small (20, 50 and
 * 100 points); four shots on screen at most; momentum with a little drag;
 * hyperspace; a saucer that crosses the field firing (the large one at
 * random, the small one aimed, more accurately as the score grows); an
 * extra ship every 10,000 points; each wave adds a rock. */
#include "asteroids_core.h"

enum { STEP = 10, FIX = 256 };
static unsigned rng(Q2Asteroids *g) { g->seed = g->seed * 1664525u + 1013904223u; return g->seed >> 8; }
static int range(Q2Asteroids *g, int lo, int hi) { return lo + (int)(rng(g) % (unsigned)(hi - lo + 1)); }
static unsigned dec(unsigned v, unsigned ms) { return v > ms ? v - ms : 0; }
static void clear(void *p, unsigned n) { unsigned char *c = p; while (n--) *c++ = 0; }

/* Bhaskara I's approximation: within 0.2%, plenty for a game. */
int ast_sin(int a) {
    a &= 1023;
    int negative = a >= 512;
    unsigned p = (unsigned)(a & 511), q = 512 - p, pq = p * q;
    /* 16pq * 65536 / (5 * 512^2 - 4pq), in 32 bits (no 64-bit division here) */
    unsigned v = (16 * pq << 11) / ((5u * 512 * 512 - 4 * pq) >> 5);
    return negative ? -(int)v : (int)v;
}
int ast_cos(int a) { return ast_sin(a + 256); }
int ast_radius(int size) { return size == 3 ? 21 : size == 2 ? 12 : size == 1 ? 6 : 0; }
int ast_points(int size) { return size == 3 ? 20 : size == 2 ? 50 : size == 1 ? 100 : 0; }

static void wrap(int *x, int *y) {
    const int w = AST_W * FIX, h = AST_H * FIX;
    if (*x < 0) *x += w; else if (*x >= w) *x -= w;
    if (*y < 0) *y += h; else if (*y >= h) *y -= h;
}
/* Squared distance between two wrapped points, in px. */
static long long dist2(int ax, int ay, int bx, int by) {
    int dx = (ax - bx) / FIX, dy = (ay - by) / FIX;
    if (dx > AST_W / 2) dx -= AST_W; else if (dx < -AST_W / 2) dx += AST_W;
    if (dy > AST_H / 2) dy -= AST_H; else if (dy < -AST_H / 2) dy += AST_H;
    return (long long)dx * dx + (long long)dy * dy;
}
static int touching(int ax, int ay, int ar, int bx, int by, int br) {
    long long r = ar + br;
    return dist2(ax, ay, bx, by) <= r * r;
}
static void burst(Q2Asteroids *g, int x, int y, int count, int speed) {
    for (int i = 0; i < AST_PARTS && count; ++i) {
        if (g->parts[i].life) continue;
        int a = range(g, 0, 1023), v = range(g, speed / 3, speed);
        unsigned life = (unsigned)range(g, 350, 800);
        g->parts[i] = (AstPart){x, y, ast_cos(a) / 256 * v / 256, ast_sin(a) / 256 * v / 256, life, life, 0, 0, 0};
        --count;
    }
}
/* The ship breaks into its own lines, spinning apart. */
static void wreck(Q2Asteroids *g) {
    static const int lens[AST_DEBRIS] = {14, 14, 9, 9, 6, 6};
    int made = 0;
    for (int i = 0; i < AST_PARTS && made < AST_DEBRIS; ++i) {
        if (g->parts[i].life) continue;
        int a = range(g, 0, 1023), v = range(g, 40, 140);
        g->parts[i] = (AstPart){g->x, g->y, g->vx / 3 + ast_cos(a) / 256 * v / 256, g->vy / 3 + ast_sin(a) / 256 * v / 256,
                                1600, 1600, range(g, 0, 1023), range(g, -6, 6), lens[made]};
        ++made;
    }
    burst(g, g->x, g->y, 12, 220);
}
static int add_rock(Q2Asteroids *g, int x, int y, int size, int angle, int speed) {
    for (int i = 0; i < AST_ROCKS; ++i) {
        if (g->rocks[i].size) continue;
        g->rocks[i] = (AstRock){x, y, (int)((long long)ast_cos(angle) * speed >> 16), (int)((long long)ast_sin(angle) * speed >> 16),
                                size, range(g, 0, 1023), range(g, -3, 3), rng(g)};
        return 1;
    }
    return 0;
}
static int rock_speed(Q2Asteroids *g, int size) {
    int wave = g->wave < 12 ? (int)g->wave : 12;
    int base = size == 3 ? range(g, 70, 150) : size == 2 ? range(g, 120, 230) : range(g, 170, 330);
    return base + base * (wave - 1) / 20; /* 1/256 px a step */
}
static void spawn_wave(Q2Asteroids *g) {
    int count = 3 + (int)(g->wave < 7 ? g->wave : 7);
    for (int n = 0; n < count; ++n) {
        int x, y, tries = 0;
        do { /* from the edges, well away from the ship */
            if (rng(g) & 1u) { x = range(g, 0, AST_W - 1); y = (rng(g) & 1u) ? 0 : AST_H - 1; }
            else { x = (rng(g) & 1u) ? 0 : AST_W - 1; y = range(g, 0, AST_H - 1); }
            x *= FIX; y *= FIX;
        } while (++tries < 20 && dist2(x, y, g->x, g->y) < 110 * 110);
        add_rock(g, x, y, 3, range(g, 0, 1023), rock_speed(g, 3));
    }
}
static void centre_ship(Q2Asteroids *g) {
    g->x = AST_W / 2 * FIX; g->y = AST_H / 2 * FIX; g->vx = g->vy = 0; g->angle = 768;
}
void ast_init(Q2Asteroids *g, unsigned seed, int ready) {
    clear(g, sizeof *g);
    g->seed = seed ? seed : 7u;
    g->lives = 3; g->wave = 1; g->next_life = AST_EXTRA_LIFE;
    g->ready = ready;
    centre_ship(g);
    g->alive = 1; g->invulnerable_ms = ready ? 0 : 1500;
    g->ufo_ms = (unsigned)range(g, 16000, 24000);
    spawn_wave(g);
}
int ast_start(Q2Asteroids *g) {
    if (!g->ready) return 0;
    ast_init(g, g->seed, 0);
    return 1;
}
int ast_rotate(Q2Asteroids *g, int raw, int percent) {
    if (g->ended || g->ready || !raw) return 0;
    if (percent < 10 || percent > 200) percent = 50;
    if (raw > 400) raw = 400;
    if (raw < -400) raw = -400;
    /* One wheel turn (200 units) at 50% turns the ship once round. */
    g->wheel_carry += -raw * percent * 1024;
    int turn = g->wheel_carry / (200 * 50);
    g->wheel_carry %= 200 * 50;
    g->angle = (g->angle + turn) & 1023;
    return turn != 0;
}
int ast_turn(Q2Asteroids *g, int dir) {
    if (g->ended || g->ready || !dir) return 0;
    g->angle = (g->angle + (dir > 0 ? 64 : -64)) & 1023;
    return 1;
}
int ast_fire(Q2Asteroids *g) {
    if (g->ready || g->ended || !g->alive || g->hyper_ms || g->fire_ms) return 0;
    for (int i = 0; i < AST_SHOTS; ++i) {
        if (g->shots[i].life) continue;
        int c = ast_cos(g->angle), s = ast_sin(g->angle);
        g->shots[i] = (AstShot){g->x + c / 256 * 9, g->y + s / 256 * 9,
                                g->vx + c / 256 * 4, g->vy + s / 256 * 4, 600};
        wrap(&g->shots[i].x, &g->shots[i].y);
        g->fire_ms = 170;
        ++g->shots_fired;
        return 1;
    }
    return 0;
}
int ast_hyperspace(Q2Asteroids *g) {
    if (g->ready || g->ended || !g->alive || g->hyper_ms || g->hyper_cool_ms) return 0;
    g->hyper_ms = 550; g->hyper_cool_ms = 1500;
    g->vx = g->vy = 0;
    burst(g, g->x, g->y, 8, 120);
    return 1;
}
static void score(Q2Asteroids *g, unsigned points) {
    if (g->score <= 99999999u - points) g->score += points;
    while (g->score >= g->next_life) {
        if (g->lives < AST_MAX_LIVES) ++g->lives;
        g->next_life += AST_EXTRA_LIFE;
    }
}
static void break_rock(Q2Asteroids *g, int i, int by_player) {
    AstRock r = g->rocks[i];
    g->rocks[i].size = 0;
    if (by_player) { score(g, (unsigned)ast_points(r.size)); ++g->hits; }
    burst(g, r.x, r.y, r.size * 4, 160 + 40 * (3 - r.size));
    if (r.size > 1) {
        int heading = range(g, 0, 1023);
        for (int k = 0; k < 2; ++k)
            add_rock(g, r.x, r.y, r.size - 1, heading + k * 512 + range(g, -120, 120), rock_speed(g, r.size - 1));
    }
}
static void lose_ship(Q2Asteroids *g) {
    if (!g->alive || g->invulnerable_ms) return;
    wreck(g);
    g->alive = 0; g->thrust = 0;
    if (g->lives) --g->lives;
    g->respawn_ms = 2200;
}
static void ufo_launch(Q2Asteroids *g) {
    /* The small saucer comes more often as the score climbs. */
    int small_odds = g->score >= 40000 ? 90 : g->score >= 10000 ? 60 : g->wave >= 3 ? 25 : 0;
    g->ufo = 1;
    g->ufo_small = range(g, 1, 100) <= small_odds;
    int from_left = (int)(rng(g) & 1u);
    g->ufo_x = from_left ? 0 : AST_W * FIX - 1;
    g->ufo_y = range(g, 30, AST_H - 30) * FIX;
    g->ufo_vx = (from_left ? 1 : -1) * (g->ufo_small ? 230 : 160);
    g->ufo_vy = 0;
    g->ufo_fire_ms = 900; g->ufo_turn_ms = 1000;
}
static void ufo_fire(Q2Asteroids *g) {
    for (int i = 0; i < AST_UFO_SHOTS; ++i) {
        if (g->ufo_shots[i].life) continue;
        int a = range(g, 0, 1023);
        if (g->ufo_small && g->alive) { /* aimed, with less error as the score grows */
            int dx = (g->x - g->ufo_x) / FIX, dy = (g->y - g->ufo_y) / FIX;
            if (dx > AST_W / 2) dx -= AST_W; else if (dx < -AST_W / 2) dx += AST_W;
            if (dy > AST_H / 2) dy -= AST_H; else if (dy < -AST_H / 2) dy += AST_H;
            int best = 0, err = 1 << 30;
            for (int t = 0; t < 1024; t += 4) { /* the angle whose direction best matches */
                long long cross = (long long)ast_cos(t) * dy - (long long)ast_sin(t) * dx;
                long long dot = (long long)ast_cos(t) * dx + (long long)ast_sin(t) * dy;
                int e = (int)((cross < 0 ? -cross : cross) >> 16);
                if (dot > 0 && e < err) { err = e; best = t; }
            }
            int spread = g->score >= 35000 ? 12 : g->score >= 15000 ? 30 : 60;
            a = best + range(g, -spread, spread);
        }
        g->ufo_shots[i] = (AstShot){g->ufo_x, g->ufo_y, ast_cos(a) / 256 * 3, ast_sin(a) / 256 * 3, 900};
        return;
    }
}
static int clear_centre(const Q2Asteroids *g) {
    for (int i = 0; i < AST_ROCKS; ++i)
        if (g->rocks[i].size && touching(g->rocks[i].x, g->rocks[i].y, ast_radius(g->rocks[i].size),
                                         AST_W / 2 * FIX, AST_H / 2 * FIX, 48)) return 0;
    return !g->ufo;
}
static void step(Q2Asteroids *g) {
    g->time_ms += STEP;
    /* Particles and rocks drift on the title screen too. */
    for (int i = 0; i < AST_PARTS; ++i) {
        AstPart *p = &g->parts[i];
        if (!p->life) continue;
        p->life = dec(p->life, STEP);
        p->x += p->vx; p->y += p->vy; p->angle = (p->angle + p->spin) & 1023;
        wrap(&p->x, &p->y);
    }
    for (int i = 0; i < AST_ROCKS; ++i) {
        AstRock *r = &g->rocks[i];
        if (!r->size) continue;
        r->x += r->vx; r->y += r->vy; r->angle = (r->angle + r->spin) & 1023;
        wrap(&r->x, &r->y);
    }
    if (g->ready || g->ended) return;
    g->fire_ms = dec(g->fire_ms, STEP);
    g->invulnerable_ms = dec(g->invulnerable_ms, STEP);
    g->hyper_cool_ms = dec(g->hyper_cool_ms, STEP);
    /* The ship. */
    if (g->alive) {
        if (g->hyper_ms) {
            g->hyper_ms = dec(g->hyper_ms, STEP);
            if (!g->hyper_ms) {
                g->x = range(g, 20, AST_W - 20) * FIX; g->y = range(g, 20, AST_H - 20) * FIX;
                burst(g, g->x, g->y, 8, 120);
            }
        } else {
            if (g->thrust) {
                g->vx += ast_cos(g->angle) / 256 * 9 / 256;
                g->vy += ast_sin(g->angle) / 256 * 9 / 256;
                g->flame = !g->flame;
            } else g->flame = 0;
            g->vx -= g->vx / 128; g->vy -= g->vy / 128;
            long long speed2 = (long long)g->vx * g->vx + (long long)g->vy * g->vy;
            const long long max = 560;
            if (speed2 > max * max) { /* hold the speed, keep the heading */
                int v = (int)max; /* the speed, by search: no 64-bit division here */
                while ((long long)v * v < speed2) ++v;
                g->vx = g->vx * (int)max / v; g->vy = g->vy * (int)max / v;
            }
            g->x += g->vx; g->y += g->vy;
            wrap(&g->x, &g->y);
            if (g->firing) ast_fire(g);
        }
    } else if (g->lives) {
        /* Back in the centre once it is clear, or after three more seconds
         * regardless (then with longer protection). */
        if (g->respawn_ms) g->respawn_ms = dec(g->respawn_ms, STEP);
        else g->respawn_wait += STEP;
        if (!g->respawn_ms && (clear_centre(g) || g->respawn_wait >= 3000)) {
            centre_ship(g); g->alive = 1;
            g->invulnerable_ms = g->respawn_wait >= 3000 ? 3000 : 2000;
            g->respawn_wait = 0;
        }
    } else {
        g->respawn_ms = dec(g->respawn_ms, STEP);
        if (!g->respawn_ms) { g->ended = 1; g->firing = g->thrust = 0; return; }
    }
    /* Shots. */
    for (int i = 0; i < AST_SHOTS; ++i) {
        AstShot *s = &g->shots[i];
        if (!s->life) continue;
        s->life = dec(s->life, STEP); s->x += s->vx; s->y += s->vy; wrap(&s->x, &s->y);
        for (int j = 0; j < AST_ROCKS && s->life; ++j)
            if (g->rocks[j].size && touching(s->x, s->y, 1, g->rocks[j].x, g->rocks[j].y, ast_radius(g->rocks[j].size))) {
                s->life = 0; break_rock(g, j, 1);
            }
        if (s->life && g->ufo && touching(s->x, s->y, 1, g->ufo_x, g->ufo_y, g->ufo_small ? 6 : 10)) {
            s->life = 0; g->ufo = 0; ++g->hits;
            score(g, g->ufo_small ? 1000u : 200u);
            burst(g, g->ufo_x, g->ufo_y, 14, 260);
            g->ufo_ms = (unsigned)range(g, 12000, 22000);
        }
    }
    /* The saucer. */
    if (g->ufo) {
        g->ufo_x += g->ufo_vx; g->ufo_y += g->ufo_vy;
        if (g->ufo_y < 0) g->ufo_y += AST_H * FIX; else if (g->ufo_y >= AST_H * FIX) g->ufo_y -= AST_H * FIX;
        if (g->ufo_x < 0 || g->ufo_x >= AST_W * FIX) { g->ufo = 0; g->ufo_ms = (unsigned)range(g, 9000, 18000); }
        g->ufo_turn_ms = dec(g->ufo_turn_ms, STEP);
        if (!g->ufo_turn_ms) { g->ufo_vy = (range(g, 0, 2) - 1) * 130; g->ufo_turn_ms = (unsigned)range(g, 700, 1400); }
        g->ufo_fire_ms = dec(g->ufo_fire_ms, STEP);
        if (g->ufo && !g->ufo_fire_ms) { ufo_fire(g); g->ufo_fire_ms = g->ufo_small ? 750 : 1000; }
        for (int j = 0; j < AST_ROCKS && g->ufo; ++j)
            if (g->rocks[j].size && touching(g->ufo_x, g->ufo_y, g->ufo_small ? 6 : 10, g->rocks[j].x, g->rocks[j].y, ast_radius(g->rocks[j].size))) {
                g->ufo = 0; break_rock(g, j, 0); burst(g, g->ufo_x, g->ufo_y, 14, 260);
                g->ufo_ms = (unsigned)range(g, 12000, 22000);
            }
    } else if (g->alive || g->lives) {
        g->ufo_ms = dec(g->ufo_ms, STEP);
        if (!g->ufo_ms) ufo_launch(g);
    }
    for (int i = 0; i < AST_UFO_SHOTS; ++i) {
        AstShot *s = &g->ufo_shots[i];
        if (!s->life) continue;
        s->life = dec(s->life, STEP); s->x += s->vx; s->y += s->vy; wrap(&s->x, &s->y);
        for (int j = 0; j < AST_ROCKS && s->life; ++j)
            if (g->rocks[j].size && touching(s->x, s->y, 1, g->rocks[j].x, g->rocks[j].y, ast_radius(g->rocks[j].size))) {
                s->life = 0; break_rock(g, j, 0);
            }
        if (s->life && g->alive && !g->hyper_ms && !g->invulnerable_ms && touching(s->x, s->y, 1, g->x, g->y, AST_SHIP_R)) {
            s->life = 0; lose_ship(g);
        }
    }
    /* The ship against rocks and the saucer; both break, and you score. */
    if (g->alive && !g->hyper_ms && !g->invulnerable_ms) {
        for (int j = 0; j < AST_ROCKS && g->alive; ++j)
            if (g->rocks[j].size && touching(g->x, g->y, AST_SHIP_R, g->rocks[j].x, g->rocks[j].y, ast_radius(g->rocks[j].size) - 2)) {
                break_rock(g, j, 1); lose_ship(g);
            }
        if (g->alive && g->ufo && touching(g->x, g->y, AST_SHIP_R, g->ufo_x, g->ufo_y, g->ufo_small ? 6 : 10)) {
            g->ufo = 0; score(g, g->ufo_small ? 1000u : 200u); burst(g, g->ufo_x, g->ufo_y, 14, 260);
            g->ufo_ms = (unsigned)range(g, 12000, 22000);
            lose_ship(g);
        }
    }
    /* The next wave, two seconds after the last rock. */
    int rocks = 0;
    for (int i = 0; i < AST_ROCKS; ++i) rocks += g->rocks[i].size != 0;
    if (!rocks) {
        if (!g->wave_ms) g->wave_ms = 2000;
        else if (!(g->wave_ms = dec(g->wave_ms, STEP))) { if (g->wave < 999) ++g->wave; spawn_wave(g); }
    }
}
void ast_step(Q2Asteroids *g, unsigned ms) {
    if (ms > 100) ms = 100;
    g->accumulator += ms;
    while (g->accumulator >= STEP && !g->ended) { g->accumulator -= STEP; step(g); }
}
