/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef Q2_ARCADE_APP_H
#define Q2_ARCADE_APP_H
#include <stdint.h>
#include "arcade_core.h"
#include "breakout_core.h"
#include "mini_games.h"
#include "game_framework.h"
#include "theme.h"
#include "original_games.h"
#include "pool_core.h"
#include "orbit_core.h"
#include "tempest_core.h"
#include "asteroids_core.h"
#include "burrow_core.h"
#include "diamond/diamond.h"
#include "../games/diamond-crush/src/app.h"
#include "../games/mahjong/src/screen.h"
enum { SCREEN_W = 375, SCREEN_H = 320 };
/* Q2 Pod's pop-up: a title, then rows of POP_ROW */
enum { POP_W = 281, POP_X = (SCREEN_W - POP_W) / 2, POP_ROW = 32 };
enum { ARCADE_MENU, ARCADE_SUDOKU, ARCADE_BRICKS, ARCADE_SOLITAIRE, ARCADE_SNAKE, ARCADE_PONG, ARCADE_BLOCKS, ARCADE_BREAKOUT,
       ARCADE_ASTEROIDS, ARCADE_MINES, ARCADE_POOL, ARCADE_ORBIT, ARCADE_DIAMOND, ARCADE_CRUSH, ARCADE_TEMPEST, ARCADE_MAHJONG, ARCADE_BURROW, ARCADE_GAME_COUNT };
enum { VIEW_SELECT, VIEW_PLAY, VIEW_PAUSE, VIEW_OVER };
typedef uint32_t u32;
typedef struct {
    OriginalGame original;
    struct solitaire solitaire;
    int solitaire_dirty, solitaire_confirm;
    Q2GameRunner runner;
    Q2Pong pong;
    Q2Blocks blocks;
    Q2Breakout breakout;
    Q2Mini mini;
    Q2Pool pool;
    Q2Orbit orbit;
    Q2Tempest tempest;
    unsigned best_tempest;
    Q2Asteroids asteroids;
    unsigned best_asteroids;
    Q2Burrow burrow;
    unsigned best_burrow;
    struct diamond diamond;
    CrushApp crush;
    struct mj_app mahjong;
    int mahjong_dirty;
    const char *popup_env;
    unsigned best_orbit[ORBIT_MODES];
    unsigned best_mines[MS_LEVELS]; /* fastest clear in seconds, 0 for none */
    int mines_level, mines_record; /* the level last chosen; the last win set a best */
    ArcadeTheme theme;
    int wheel_pixel_remainder;
    unsigned best_blocks, best_breakout, seed, accumulator;
    int game, view, selection, option, wheel_remainder, dirty, quit, native_menu;
    int music;                    /* Music in Games: the side buttons are the music's */
    int touch_x, touch_y, dragged; /* the touch's start; dragged: 1 moved, 2 landed */
    unsigned now, touch_at;       /* now: set by the platform before app_input */
} ArcadeApp;
/* Minesweeper's Windows-style window: the header with its counters and face
 * button, and the board's cells (x, y: the first shown cell's corner). */
typedef struct { int cell, x, y, w, h, vis, head_x, head_y, head_w, head_h, face_x, face_y; } MinesLayout;
enum { MS_FACE = 26 };
/* The level chooser shown before play: its box, title and rows. */
enum { MS_CHOOSER_X = 52, MS_CHOOSER_Y = 92, MS_CHOOSER_HEAD = 30, MS_CHOOSER_ROW = 40 };
MinesLayout app_mines_layout(const ArcadeApp *app);
/* Asteroids: the field's top edge on screen, and the Warp button in its
 * bottom-right corner for touch. */
enum { AST_TOP = 30, AST_WARP_X = 268, AST_WARP_Y = 266, AST_WARP_W = 56, AST_WARP_H = 28 };
/* Burrow: the garden's top-left corner on screen. */
enum { BUR_X = (SCREEN_W - BUR_COLS * BUR_CELL) / 2, BUR_Y = 53 };
int app_launch(ArcadeApp *app,int game);
int app_menu_visible(const ArcadeApp *app);
int app_menu_first(const ArcadeApp *app);
/* The open pop-up's box and its first row's y: the pause menu, game over or New Game?; no rows, none. */
typedef struct { int rows, y, h, top; } AppPopup;
AppPopup app_popup(const ArcadeApp *app);
void app_init(ArcadeApp *app, unsigned seed, unsigned best_blocks, unsigned best_breakout);
int app_input(ArcadeApp *app, const char *message);
int app_tick(ArcadeApp *app, unsigned elapsed_ms);
int app_animated(const ArcadeApp *app);
void app_render(const ArcadeApp *app, u32 *frame, unsigned stride);
#endif
