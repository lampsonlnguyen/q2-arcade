/* SPDX-License-Identifier: GPL-3.0-or-later
 * Asteroids for the Q2: an original adaptation of Atari's 1979 arcade rules.
 * The click wheel turns the ship; positions are 1/256 px in a wrapping field
 * of AST_W x AST_H, stepped at 100 Hz. Portable C, no allocation. */
#ifndef Q2_ASTEROIDS_CORE_H
#define Q2_ASTEROIDS_CORE_H
#include <stdint.h>
enum { AST_W = 375, AST_H = 290, AST_ROCKS = 40, AST_SHOTS = 4, AST_UFO_SHOTS = 3,
       AST_PARTS = 64, AST_DEBRIS = 6, AST_VERTS = 11, AST_SHIP_R = 6,
       AST_EXTRA_LIFE = 10000, AST_MAX_LIVES = 9 };
typedef struct { int x, y, vx, vy, size, angle, spin; unsigned shape; } AstRock; /* size 0: none */
typedef struct { int x, y, vx, vy; unsigned life; } AstShot;                       /* life 0: none */
typedef struct { int x, y, vx, vy; unsigned life, total; int angle, spin, len; } AstPart; /* len>0: a line of the ship */
typedef struct {
    AstRock rocks[AST_ROCKS];
    AstShot shots[AST_SHOTS], ufo_shots[AST_UFO_SHOTS];
    AstPart parts[AST_PARTS];
    int x, y, vx, vy, angle, alive;   /* the ship; angle 0..1023, 768 points up */
    int thrust, firing, flame;         /* held inputs; flame flickers while thrusting */
    unsigned respawn_ms, respawn_wait, invulnerable_ms, fire_ms, hyper_ms, hyper_cool_ms;
    int ufo, ufo_small, ufo_x, ufo_y, ufo_vx, ufo_vy;
    unsigned ufo_ms, ufo_fire_ms, ufo_turn_ms;
    unsigned score, lives, wave, next_life, seed, accumulator, wave_ms, time_ms, shots_fired, hits;
    int ready, ended, wheel_carry;
} Q2Asteroids;
int ast_sin(int angle);   /* angle in 1024ths of a turn, result in 65536ths */
int ast_cos(int angle);
int ast_radius(int size); /* a rock's collision radius in px */
int ast_points(int size);
void ast_init(Q2Asteroids *g, unsigned seed, int ready);
int ast_start(Q2Asteroids *g);                    /* leave the title screen */
int ast_rotate(Q2Asteroids *g, int raw, int percent); /* wheel travel; negative: clockwise */
int ast_turn(Q2Asteroids *g, int dir);            /* a fixed step for buttons */
int ast_fire(Q2Asteroids *g);
int ast_hyperspace(Q2Asteroids *g);
void ast_step(Q2Asteroids *g, unsigned ms);
#endif
