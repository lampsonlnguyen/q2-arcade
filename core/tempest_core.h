/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef Q2_TEMPEST_CORE_H
#define Q2_TEMPEST_CORE_H
enum { TEMPEST_LANES=12, TEMPEST_ENEMIES=16, TEMPEST_SHOTS=12,
       TEMPEST_RIM=1000, TEMPEST_CX=187, TEMPEST_CY=174 };
typedef struct { int lane,depth,kind,active; unsigned shift_ms,rim_ms; } TempestEnemy;
typedef struct { int lane,depth,active; } TempestShot;
typedef struct {
    TempestEnemy enemies[TEMPEST_ENEMIES];
    TempestShot shots[TEMPEST_SHOTS];
    unsigned seed,score,wave,remaining,lives,spawn_ms,fire_ms,invulnerable_ms,
             intermission_ms,accumulator;
    int lane,wheel_carry,ready,ended,held;
} Q2Tempest;
void tempest_init(Q2Tempest *g,unsigned seed,int ready);
int tempest_move(Q2Tempest *g,int raw,int percent);
int tempest_shift(Q2Tempest *g,int dir);
int tempest_fire(Q2Tempest *g);
void tempest_step(Q2Tempest *g,unsigned ms);
#endif
