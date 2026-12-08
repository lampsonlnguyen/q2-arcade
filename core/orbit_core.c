/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "orbit_core.h"
#include "original_games.h"

const char *orbit_name(int mode) {
    static const char *const names[] = {"Orbit", "Hexagon", "Chaos", "Zen"};
    return names[mode >= 0 && mode < ORBIT_MODES ? mode : 0];
}
int orbit_gap(int angle, int gap) {
    int d = (angle - gap + 1536) & 1023;
    d -= 512;
    return d < 0 ? -d : d;
}
int orbit_shape_radius(int mode, int radius, int angle) {
    if (mode != ORBIT_HEXAGON) return radius;
    int offset = (((angle & 1023)*6 + 512) & 1023) - 512;
    return radius * 56756 / original_cos(offset / 6);
}
void orbit_init(Q2Orbit *o, unsigned seed, int mode, int ready) {
    *o = (Q2Orbit){0};
    o->seed = seed;
    o->mode = mode >= 0 && mode < ORBIT_MODES ? mode : ORBIT_CLASSIC;
    o->ready = ready;
    o->angle = 768;
    o->last_gap = o->angle;
    o->spawn_ms = 700;
}
void orbit_move(Q2Orbit *o, int raw, int percent) {
    if (o->ready || o->ended) return;
    if (raw > 1000) raw = 1000;
    if (raw < -1000) raw = -1000;
    if (percent < 10) percent = 10;
    if (percent > 200) percent = 200;
    /* Negative raw travel is clockwise; 200 units/revolution at 50%. */
    o->fraction -= raw * 1024 * percent;
    o->angle = (o->angle + o->fraction / 10000) & 1023;
    o->fraction %= 10000;
}
static void spawn(Q2Orbit *o, int level) {
    if (o->count == ORBIT_CAP) return;
    o->seed = o->seed * 1664525u + 1013904223u;
    int delta = (int)((o->seed >> 16) % 361u) - 180;
    int half = o->mode == ORBIT_ZEN ? 164 :
               o->mode == ORBIT_CHAOS ? 105 - level * 3 : 144 - level * 4;
    o->last_gap = (o->last_gap + delta) & 1023;
    o->rings[o->count++] = (OrbitRing){ORBIT_OUTER * 1000, o->last_gap, half};
}
void orbit_step(Q2Orbit *o, unsigned ms) {
    if (o->ready || o->ended) return;
    if (ms > 100) ms = 100;
    /* Substeps bound collision sampling even on a delayed frame. */
    while (ms && !o->ended) {
        unsigned dt = ms > 10 ? 10 : ms;
        ms -= dt;
        if (o->time_ms < 359999000u) o->time_ms += dt;
        int level = (int)(o->time_ms / 12000u);
        if (level > 12) level = 12;
        int speed = o->mode == ORBIT_ZEN ? 42 :
                    o->mode == ORBIT_CHAOS ? 80 + level*5 : 54 + level*5;
        unsigned interval = o->mode == ORBIT_ZEN ? 1450u :
                            o->mode == ORBIT_CHAOS ? 950u - (unsigned)level*20u :
                            1250u - (unsigned)level*30u;
        for (int i = 0; i < o->count;) {
            OrbitRing *r = &o->rings[i];
            int before = r->radius_mpx;
            r->radius_mpx -= speed * (int)dt;
            if (o->mode != ORBIT_ZEN &&
                before >= (ORBIT_RADIUS-ORBIT_MARGIN)*1000 &&
                r->radius_mpx <= (ORBIT_RADIUS+ORBIT_MARGIN)*1000 &&
                orbit_gap(o->angle,r->gap) + 28 >= r->half) {
                o->ended = 1;
                return;
            }
            if (r->radius_mpx < (ORBIT_RADIUS-ORBIT_MARGIN)*1000) {
                ++o->passed;
                for (int j = i + 1; j < o->count; ++j) o->rings[j-1] = o->rings[j];
                --o->count;
            } else ++i;
        }
        o->spawn_ms += dt;
        if (o->spawn_ms >= interval) {
            o->spawn_ms -= interval;
            spawn(o,level);
        }
    }
}
