/* SPDX-License-Identifier: GPL-3.0-or-later
 * Portable rules for two native handheld-inspired Q2 Arcade games.
 * The algorithms are adapted from open-source references documented
 * in docs/mini-games.md; no allocation or external runtime. */
#ifndef Q2_MINI_GAMES_H
#define Q2_MINI_GAMES_H
#include <stdint.h>
enum { MINI_BATTLE=0, MINI_MINES=1 };
/* Minesweeper: the three Windows levels. Expert's 30 columns scroll in a
 * window of MINI_MS_VIEW_COLS around the cursor. */
enum { MINI_MS_MAX_COLS=30, MINI_MS_MAX_ROWS=16, MINI_MS_VIEW_COLS=18 };
enum { MS_BEGINNER, MS_INTERMEDIATE, MS_EXPERT, MS_LEVELS };
typedef struct {
    uint8_t board[9][9]; /* battle: 1=hit,3=miss */
    uint8_t ships[6][6]; /* occupied squares, kept hidden until hit or game end */
    uint8_t ship_id[6][6]; /* 1..4 identifies each individual ship */
    uint8_t ship_length[4], ship_hits[4];
    uint8_t mines[MINI_MS_MAX_ROWS][MINI_MS_MAX_COLS]; /* minesweeper: 1=mine */
    uint8_t adj[MINI_MS_MAX_ROWS][MINI_MS_MAX_COLS]; /* minesweeper: adjacent mine count */
    uint8_t revealed[MINI_MS_MAX_ROWS][MINI_MS_MAX_COLS]; /* minesweeper: 1=revealed */
    uint8_t flagged[MINI_MS_MAX_ROWS][MINI_MS_MAX_COLS]; /* minesweeper: 1=flag, 2=question mark */
    uint32_t rng;
    unsigned score, moves, lives, target;
    int kind, cursor, finished, won;
    int outcome; /* 0=running, 1=player win, 2=CPU win, 3=draw/loss */
    int last_result; /* battle: 1 hit, 2 miss, 3 sunk */
    int mine_total, flags_placed, revealed_count, started;
    unsigned elapsed_s; /* minesweeper: the timer, 1 on the first reveal, stops at 999 */
    int cols, rows, level; /* minesweeper: the board in play */
    int boom;  /* minesweeper: the mine that ended the game, or -1 */
    int view;  /* minesweeper: the first column shown, for Expert */
    int ready; /* minesweeper: choosing the level, before play */
} Q2Mini;
void mini_init(Q2Mini *g,int kind,uint32_t seed);
int mini_move(Q2Mini *g,int steps);
int mini_select(Q2Mini *g);
int mini_flag(Q2Mini *g); /* minesweeper: cycle flag, question mark, nothing on the cursor cell */
void mini_mines_level(Q2Mini *g,int level); /* minesweeper: a fresh board at a level */
int mini_move_row(Q2Mini *g,int rows); /* minesweeper: the cursor up or down, wrapping */
int mini_mines_level_info(int level,int *cols,int *rows); /* returns the mine count */
int mini_tick(Q2Mini *g);
#endif
