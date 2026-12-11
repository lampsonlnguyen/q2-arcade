/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef CRUSH_GAME_H
#define CRUSH_GAME_H
#include <stdint.h>
#define CRUSH_COLS 8
#define CRUSH_ROWS 5
#define CRUSH_CELLS (CRUSH_COLS * CRUSH_ROWS)
#define CRUSH_TYPES 6
typedef struct {
    uint8_t cell[CRUSH_ROWS][CRUSH_COLS];
    uint32_t seed, score, best, swaps;
    int cursor, selected, paused, quit, sound;
} CrushGame;
void crush_game_init(CrushGame *g, uint32_t seed, uint32_t best);
void crush_game_shuffle(CrushGame *g);
int crush_game_swap(CrushGame *g, int a, int b);
int crush_game_has_move(const CrushGame *g);
int crush_game_has_matches(const CrushGame *g);
#endif
