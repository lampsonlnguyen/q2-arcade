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
enum { SCREEN_W = 375, SCREEN_H = 320 };
/* Q2 Pod's pop-up: a title, then rows of POP_ROW */
enum { POP_W = 281, POP_X = (SCREEN_W - POP_W) / 2, POP_ROW = 32 };
enum { MS_CELL = 25, MS_BOARD_X = 75, MS_BOARD_Y = 64 };
enum { ARCADE_MENU, ARCADE_SUDOKU, ARCADE_BRICKS, ARCADE_SOLITAIRE, ARCADE_SNAKE, ARCADE_PONG, ARCADE_BLOCKS, ARCADE_BREAKOUT,
       ARCADE_BATTLE, ARCADE_MINES, ARCADE_POOL, ARCADE_ORBIT, ARCADE_GAME_COUNT };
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
    unsigned best_orbit[ORBIT_MODES];
    ArcadeTheme theme;
    int wheel_pixel_remainder;
    unsigned best_blocks, best_breakout, seed, accumulator;
    int game, view, selection, option, wheel_remainder, dirty, quit, native_menu;
    int music;                    /* Music in Games: the side buttons are the music's */
    int touch_x, touch_y, dragged; /* the touch's start; dragged: 1 moved, 2 landed */
    unsigned now, touch_at;       /* now: set by the platform before app_input */
} ArcadeApp;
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
