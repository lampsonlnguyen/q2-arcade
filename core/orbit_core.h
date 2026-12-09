/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef Q2_ORBIT_CORE_H
#define Q2_ORBIT_CORE_H
enum { ORBIT_CLASSIC, ORBIT_HEXAGON, ORBIT_CHAOS, ORBIT_ZEN, ORBIT_MODES };
enum { ORBIT_CAP = 8, ORBIT_RADIUS = 38, ORBIT_OUTER = 116, ORBIT_MARGIN = 8 };
enum { ORBIT_SWEEP, ORBIT_ZIGZAG, ORBIT_TWIN, ORBIT_SPIRAL, ORBIT_BURST, ORBIT_PATTERNS };
typedef struct { int radius_mpx, gap, half, spin, drift, twin; } OrbitRing;
typedef struct {
    OrbitRing rings[ORBIT_CAP];
    unsigned seed, time_ms, spawn_ms;
    int mode, ready, ended, angle, fraction, count, last_gap, passed;
    unsigned wave, next_ms, flash_ms, combo, best_combo;
    int pattern, run, step, sign;
} Q2Orbit;
void orbit_init(Q2Orbit *o, unsigned seed, int mode, int ready);
void orbit_move(Q2Orbit *o, int raw, int percent);
void orbit_step(Q2Orbit *o, unsigned ms);
int orbit_gap(int angle, int gap);
int orbit_open(const OrbitRing *r, int angle, int margin);
int orbit_level(const Q2Orbit *o);
const char *orbit_pattern_name(int pattern);
int orbit_shape_radius(int mode, int radius, int angle);
const char *orbit_name(int mode);
#endif
