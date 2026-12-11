/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef CRUSH_APP_H
#define CRUSH_APP_H
#include "game.h"
#define CRUSH_SCREEN_W 375
#define CRUSH_SCREEN_H 320
#define CRUSH_CELL 36
#define CRUSH_PITCH 37
#define CRUSH_GRID_X ((CRUSH_SCREEN_W - CRUSH_COLS * CRUSH_PITCH) / 2)
#define CRUSH_GRID_Y 87
typedef uint32_t crush_u32;
typedef struct { CrushGame game; int light,wheel_rem; int drag,drag_x,drag_y;
    int animation,swap_a,swap_b; unsigned animation_ms; crush_u32 accent; } CrushApp;
void crush_init(CrushApp *a,unsigned seed,unsigned best);
int crush_tick(CrushApp *a,unsigned elapsed);
int crush_input(CrushApp *a,const char *message);
void crush_render(const CrushApp *a,crush_u32 *pixels,unsigned stride);
#endif
