/* SPDX-License-Identifier: GPL-3.0-or-later
 * Single card app, shared wheel/button routing and per-game portable rules.
 * No firmware patch or bespoke MIPS game adapter required.
 */
#include "app.h"
enum { KEY_RETURN = 170, KEY_PLAY = 171, KEY_PREV = 172, KEY_NEXT = 173,
       KEY_CENTER = 218, KEY_LEFT = 222, KEY_RIGHT = 223 };
/* Q2 reports about 200 wheel units per full turn. One quarter turn rotates
 * Blocks one step, rather than ten rotations per revolution. */
enum { WHEEL_STEP = 50 };
/* Music in Games touch: a drag's step and a long press. Tune on a Q2. */
enum { DRAG_PX = 20, HOLD_MS = 400 };
static unsigned next_seed(ArcadeApp *a) { return a->seed = a->seed * 1664525u + 1013904223u; }
void app_init(ArcadeApp *a, unsigned seed, unsigned best_blocks, unsigned best_breakout) {
    *a = (ArcadeApp){0};
    arcade_theme_read(&a->theme, 0, 0, 0, 0, 0);
    a->seed = seed ? seed : 42u;
    a->best_blocks = best_blocks;
    a->best_breakout = best_breakout;
}
int app_menu_visible(const ArcadeApp *a) {
    return arcade_classic(&a->theme)?8:6; /* a ninth of Classic's would sit under the glass */
}
int app_menu_first(const ArcadeApp *a) {
    int over=a->selection-app_menu_visible(a)+1;
    return over>0?over:0;
}
AppPopup app_popup(const ArcadeApp *a) {
    AppPopup p = {a->view==VIEW_PAUSE?4:a->view==VIEW_OVER||a->solitaire_confirm?2:0,0,0,0};
    int classic=a->theme.popup.style==ARCADE_CLASSIC;
    int head=POP_ROW+(classic?1:6);
    p.h=head+p.rows*POP_ROW+(classic?0:8);
    p.y=(SCREEN_H-p.h)/2;
    p.top=p.y+head;
    return p;
}
static int popup_row(const ArcadeApp *a,int x,int y) {
    AppPopup p=app_popup(a);
    if(x<POP_X||x>=POP_X+POP_W||y<p.top||y>=p.top+p.rows*POP_ROW)return -1;
    return (y-p.top)/POP_ROW;
}
MinesLayout app_mines_layout(const ArcadeApp *a) {
    const Q2Mini *g=&a->mini;
    MinesLayout l;
    int big=g->rows>9,bar=arcade_bar_h(&a->theme);
    l.cell=big?15:24;
    l.vis=g->cols<MINI_MS_VIEW_COLS?g->cols:MINI_MS_VIEW_COLS;
    l.w=l.vis*l.cell;l.h=g->rows*l.cell;
    l.x=(SCREEN_W-l.w)/2;
    l.head_h=big?28:30;
    l.head_y=bar+(big?3:8);
    l.head_x=l.x-3;l.head_w=l.w+6;
    l.y=l.head_y+l.head_h+(big?3:5)+3;
    l.face_x=SCREEN_W/2-MS_FACE/2;l.face_y=l.head_y+(l.head_h-MS_FACE)/2;
    return l;
}
static int original_game(const ArcadeApp *a){return a->game>=ARCADE_SUDOKU&&a->game<=ARCADE_SNAKE;}
static int original_event(ArcadeApp *a,Q2GameAction action,int value,int x,int y){
    int changed=q2_game_input(&a->runner,(Q2GameInput){action,value,x,y});
    if(a->game==ARCADE_SOLITAIRE && a->original.sol_changed){
        a->solitaire=a->original.state.sol;
        sol_seal(&a->solitaire);
        a->solitaire_dirty=1;
        a->original.sol_changed=0;
    }
    if(a->original.ended){q2_game_over(&a->runner);a->view=VIEW_OVER;a->option=0;}
    return changed;
}
static int pool_event(ArcadeApp *a,Q2GameAction action,int value,int x,int y){
    return q2_game_input(&a->runner,(Q2GameInput){action,value,x,y});
}
static void start(ArcadeApp *a, int game, int restart) {
    a->game = game;
    a->view = VIEW_PLAY;
    a->wheel_remainder = a->wheel_pixel_remainder = 0;
    a->accumulator = 0;
    a->dragged = 2; /* no drag until a touch starts in the game */
    if(original_game(a)){
        a->original=(OriginalGame){0};a->original.kind=game-ARCADE_SUDOKU;
        a->original.seed=next_seed(a);a->original.wheel_percent=a->theme.wheel_percent;
        q2_game_init(&a->runner,&original_hooks,&a->original,10);
        a->solitaire_confirm=0;
        if(game==ARCADE_SOLITAIRE){
            if(!restart && sol_valid(&a->solitaire)){
                a->original.state.sol=a->solitaire;
                if(sol_won(&a->solitaire)){
                    a->original.ended=a->original.won=1;
                    q2_game_over(&a->runner);
                    a->view=VIEW_OVER;
                    a->option=0;
                }
            }else{
                a->solitaire=a->original.state.sol;
                sol_seal(&a->solitaire);
                a->solitaire_dirty=1;
            }
        }
    } else if(game==ARCADE_DIAMOND){
        diamond_init(&a->diamond,a->diamond.best);
        a->diamond.rng=next_seed(a);
        a->diamond.dark_mode=!a->theme.light;
        diamond_theme(&a->diamond,a->popup_env);
    } else if(game==ARCADE_CRUSH){
        crush_init(&a->crush,next_seed(a),a->crush.game.best);
        a->crush.light=a->theme.light;
    } else if(game==ARCADE_MAHJONG){
        struct mj_game previous=a->mahjong.mj_game;
        a->mahjong=(struct mj_app){0};
        a->mahjong.rng=next_seed(a);
        a->mahjong.light=a->theme.light;
        a->mahjong.wheel_percent=a->theme.wheel_percent;
        if(!restart && mj_valid(&previous) && mj_remaining(&previous)){
            a->mahjong.mj_game=previous;
            mj_reset_focus(&a->mahjong);
        }else{
            mj_deal(&a->mahjong,1);
            a->mahjong_dirty=1;
        }
    } else if(game==ARCADE_TEMPEST){
        tempest_init(&a->tempest,next_seed(a),!restart);
    } else if(game==ARCADE_ASTEROIDS){
        ast_init(&a->asteroids,next_seed(a),!restart);
    } else if(game==ARCADE_BURROW){
        bur_init(&a->burrow,next_seed(a),!restart);
    } else if(game==ARCADE_ORBIT){
        orbit_init(&a->orbit,next_seed(a),restart?a->orbit.mode:ORBIT_CLASSIC,!restart);
    } else if(game==ARCADE_POOL){
        pool_init(&a->pool,next_seed(a),0);
        a->pool.wheel_percent=a->theme.wheel_percent;
        q2_game_init(&a->runner,&pool_hooks,&a->pool,10);
    } else if (game == ARCADE_PONG) q2_pong_init(&a->pong);
    else if (game == ARCADE_BLOCKS) q2_blocks_init(&a->blocks, next_seed(a));
    else if (game == ARCADE_BREAKOUT) q2_breakout_init(&a->breakout);
    else if (game == ARCADE_MINES) {
        mini_init(&a->mini, MINI_MINES, next_seed(a));
        a->mini.ready=!restart;
        mini_mines_level(&a->mini,a->mines_level);
        a->mines_record=0;
    }
}
static int mines_choose(ArcadeApp *a,int dir){
    a->mines_level=(a->mines_level+MS_LEVELS+dir)%MS_LEVELS;
    mini_mines_level(&a->mini,a->mines_level);
    a->dirty=1; /* the level is remembered for next time */
    return 1;
}
int app_launch(ArcadeApp *a,int game){
    if(game<ARCADE_SUDOKU||game>=ARCADE_GAME_COUNT)return 0;
    a->native_menu=1;
    a->selection=game-ARCADE_SUDOKU;
    start(a,game,0);
    return 1;
}
static void save_best(ArcadeApp *a) {
    if(a->game==ARCADE_TEMPEST && a->tempest.score>a->best_tempest)
        a->best_tempest=a->tempest.score;
    if(a->game==ARCADE_ASTEROIDS && a->asteroids.score>a->best_asteroids)
        a->best_asteroids=a->asteroids.score;
    if(a->game==ARCADE_BURROW && a->burrow.score>a->best_burrow)
        a->best_burrow=a->burrow.score;
    if(a->game==ARCADE_MINES&&a->mini.won&&a->mini.level>=0&&a->mini.level<MS_LEVELS){
        unsigned *best=&a->best_mines[a->mini.level];
        if(!*best||a->mini.elapsed_s<*best){*best=a->mini.elapsed_s;a->dirty=1;a->mines_record=1;}
    }
    if(a->game==ARCADE_ORBIT && a->orbit.mode!=ORBIT_ZEN &&
       a->orbit.time_ms>a->best_orbit[a->orbit.mode]){
        a->best_orbit[a->orbit.mode]=a->orbit.time_ms;a->dirty=1;
    }
    if (a->game == ARCADE_BLOCKS && a->blocks.score > a->best_blocks) {
        a->best_blocks = a->blocks.score; a->dirty = 1;
    }
    if (a->game == ARCADE_BREAKOUT && a->breakout.score > a->best_breakout) {
        a->best_breakout = a->breakout.score; a->dirty = 1;
    }
}
static void finish(ArcadeApp *a) {
    /* Like Windows, a finished board stays in view with its face; Centre or
     * a tap then opens Restart/Games, and the face starts a new game. */
    if(a->game==ARCADE_MINES){
        if(a->mini.finished&&!a->mines_record&&a->mini.won)save_best(a);
        return;
    }
    if ((a->game == ARCADE_BLOCKS && a->blocks.game_over) ||
        (a->game == ARCADE_BREAKOUT && a->breakout.game_over)) {
        save_best(a);
        a->view = VIEW_OVER;
        a->option = 0;
    }
}
static int select_option(ArcadeApp *a) {
    if (a->solitaire_confirm) {
        a->solitaire_confirm = 0;
        if (a->option == 1) start(a, ARCADE_SOLITAIRE, 1);
    } else if (a->view == VIEW_SELECT) {
        start(a, ARCADE_SUDOKU + a->selection, 0);
    } else if (a->view == VIEW_PAUSE) {
        if (a->option == 0) { a->view = VIEW_PLAY; if(original_game(a)||a->game==ARCADE_POOL)q2_game_resume(&a->runner); }
        else if (a->option == 1) { save_best(a); start(a, a->game, 1); }
        else if (a->option == 2) { save_best(a); if(a->native_menu)a->quit=1;else a->view = VIEW_SELECT; }
        else { save_best(a); a->quit = 1; }
    } else if (a->view == VIEW_OVER) {
        if (a->option == 0) start(a, a->game, 1);
        else { save_best(a); if(a->native_menu)a->quit=1;else a->view = VIEW_SELECT; }
    } else if(a->game==ARCADE_TEMPEST){
        if(a->tempest.ready){a->tempest.ready=0;return 1;}
        return tempest_fire(&a->tempest);
    } else if(a->game==ARCADE_ASTEROIDS){
        if(a->asteroids.ready)return ast_start(&a->asteroids);
        return ast_fire(&a->asteroids);
    } else if(a->game==ARCADE_BURROW){
        if(a->burrow.phase==BUR_TITLE)return bur_start(&a->burrow);
        return bur_plug(&a->burrow);
    } else if(a->game==ARCADE_ORBIT){
        if(!a->orbit.ready)return 0;
        /* Restart the scheduler for the selected mode without changing the seed. */
        orbit_init(&a->orbit,a->orbit.seed,a->orbit.mode,0);a->wheel_remainder=0;
    } else if(a->game==ARCADE_POOL){
        return pool_event(a,Q2_GAME_CENTER,0,0,0);
    } else if(original_game(a)) {
        return original_event(a,Q2_GAME_CENTER,0,0,0);
    } else if (a->game == ARCADE_BLOCKS) {
        (void)q2_blocks_drop(&a->blocks);
        finish(a);
    } else if (a->game == ARCADE_BREAKOUT) {
        q2_breakout_launch(&a->breakout);
    } else if(a->game==ARCADE_MINES){
        if(a->mini.ready){a->mini.ready=0;return 1;}
        if(a->mini.finished){a->view=VIEW_OVER;a->option=0;return 1;}
        int acted=mini_select(&a->mini);
        finish(a);
        return acted;
    }
    return 1;
}
static int shift_option(ArcadeApp *a, int direction) {
    int count = a->view == VIEW_SELECT ? ARCADE_GAME_COUNT - ARCADE_SUDOKU : a->view == VIEW_PAUSE ? 4 : 2;
    int *choice = a->view == VIEW_SELECT ? &a->selection : &a->option;
    *choice = (*choice + (direction > 0 ? 1 : count - 1)) % count;
    return 1;
}
static int wheel(ArcadeApp *a, int movement) {
    if (movement > 1000) movement = 1000;
    if (movement < -1000) movement = -1000;
    if (!movement) return 0;
    if(a->view==VIEW_PLAY&&a->game==ARCADE_TEMPEST)
        return tempest_move(&a->tempest,movement,a->theme.wheel_percent);
    if(a->view==VIEW_PLAY&&a->game==ARCADE_ASTEROIDS)
        return ast_rotate(&a->asteroids,movement,a->theme.wheel_percent);
    if(a->view==VIEW_PLAY&&a->game==ARCADE_BURROW)
        return bur_wheel(&a->burrow,movement,a->theme.wheel_percent);
    if(a->view==VIEW_PLAY&&a->game==ARCADE_ORBIT){
        if(a->orbit.ready){
            a->wheel_remainder-=movement*a->theme.wheel_percent;
            if(a->wheel_remainder>=1000||a->wheel_remainder<=-1000){
                a->orbit.mode=(a->orbit.mode+(a->wheel_remainder>0?1:ORBIT_MODES-1))%ORBIT_MODES;
                a->wheel_remainder=0;return 1;
            }
            return 0;
        }
        orbit_move(&a->orbit,movement,a->theme.wheel_percent);return 1;
    }
    if(a->view==VIEW_PLAY&&a->game==ARCADE_MINES&&a->mini.ready){
        a->wheel_remainder-=movement*a->theme.wheel_percent;
        if(a->wheel_remainder>=1000||a->wheel_remainder<=-1000){
            int dir=a->wheel_remainder>0?1:-1;a->wheel_remainder=0;
            return mines_choose(a,dir);
        }
        return 0;
    }
    if(a->view==VIEW_PLAY&&a->game==ARCADE_POOL)return pool_event(a,Q2_GAME_WHEEL,movement,0,0);
    if(a->view==VIEW_PLAY&&original_game(a)&&!a->solitaire_confirm)return original_event(a,Q2_GAME_WHEEL,movement,0,0);
    int pct=a->theme.wheel_percent;
    /* Q2 games receive unscaled raw travel. Match the firmware's sixteenth-unit
     * tick threshold (28 units at 50%), retaining fractional packet travel. */
    int units=(28*16*50+pct/2)/pct;
    /* Blocks keeps its quarter-turn rotation at 50%, scaled by the same setting. */
    if(a->view==VIEW_PLAY&&a->game==ARCADE_BLOCKS)units=(WHEEL_STEP*16*50+pct/2)/pct;
    /* Q2 input protocol gives negative travel for clockwise motion. */
    if (a->view == VIEW_PLAY && a->game == ARCADE_PONG) {
        a->wheel_pixel_remainder-=movement*2*pct;
        int pixels=a->wheel_pixel_remainder/50;a->wheel_pixel_remainder%=50;
        q2_pong_move(&a->pong,pixels); return pixels!=0;
    }
    if (a->view == VIEW_PLAY && a->game == ARCADE_BREAKOUT) {
        a->wheel_pixel_remainder-=movement*2*pct;
        int pixels=a->wheel_pixel_remainder/50;a->wheel_pixel_remainder%=50;
        q2_breakout_move(&a->breakout,pixels); return pixels!=0;
    }
    int travel=-movement*16;
    if((travel>0&&a->wheel_remainder<0)||(travel<0&&a->wheel_remainder>0))a->wheel_remainder=0;
    a->wheel_remainder += travel;
    int steps = a->wheel_remainder / units;
    a->wheel_remainder %= units;
    if (a->view == VIEW_PLAY && a->game == ARCADE_BLOCKS) {
        /* A fast wheel flick must not spin a piece multiple times in a
         * single UI frame. One turn per packet is predictable on hardware. */
        if (steps) {
            (void)q2_blocks_rotate_dir(&a->blocks, steps > 0 ? 1 : -1);
            /* Do not carry the unused portion of a flick into the next,
             * possibly opposite, turn. */
            a->wheel_remainder = 0;
        }
        return steps != 0;
    }
    if (a->view == VIEW_PLAY && a->game == ARCADE_MINES) {
        if(steps) (void)mini_move(&a->mini, steps);
        return steps != 0;
    }
    if (steps > 8) steps = 8;
    if (steps < -8) steps = -8;
    for (int i = 0; i < (steps < 0 ? -steps : steps); ++i)
        shift_option(a, steps > 0 ? 1 : -1);
    return steps != 0;
}
static int key(ArcadeApp *a, int button) {
    if(a->solitaire_confirm){
        if(button==KEY_CENTER)return select_option(a);
        if(button==KEY_LEFT||button==KEY_PREV)return shift_option(a,-1);
        if(button==KEY_RIGHT||button==KEY_NEXT)return shift_option(a,1);
        if(button!=KEY_RETURN)return 0;
        a->solitaire_confirm=0;
        return 1;
    }
    if(a->game==ARCADE_SOLITAIRE && button==KEY_PLAY){
        if(a->view==VIEW_OVER)start(a,ARCADE_SOLITAIRE,1);
        else if(a->view==VIEW_PLAY){a->solitaire_confirm=1;a->option=0;a->wheel_remainder=0;}
        else return 0;
        return 1;
    }
    if (button == KEY_RETURN) {
        if (a->view == VIEW_SELECT) a->quit = 1;
        else if (a->view == VIEW_PLAY) {
            if(original_game(a)&&a->original.picking)return original_event(a,Q2_GAME_RETURN,0,0,0);
            if(original_game(a)||a->game==ARCADE_POOL)q2_game_pause(&a->runner);
            if(a->game==ARCADE_POOL)a->pool.charging=0;
            if(a->game==ARCADE_TEMPEST){a->tempest.held=0;a->tempest.wheel_carry=0;}
            if(a->game==ARCADE_ASTEROIDS){a->asteroids.firing=a->asteroids.thrust=0;a->asteroids.wheel_carry=0;}
            if(a->game==ARCADE_BURROW)a->burrow.wheel_carry=0;
            a->view = VIEW_PAUSE; a->option = 0;
        }
        else if (a->view == VIEW_PAUSE) { save_best(a); if(a->native_menu)a->quit=1;else a->view = VIEW_SELECT; }
        else if(a->native_menu) a->quit=1;
        else a->view = VIEW_SELECT;
        a->wheel_remainder = 0;
        return 1;
    }
    if (button == KEY_CENTER) return select_option(a);
    if (a->view != VIEW_PLAY) {
        if (button == KEY_LEFT || button == KEY_PREV) return shift_option(a, -1);
        if (button == KEY_RIGHT || button == KEY_NEXT) return shift_option(a, 1);
        return 0;
    }
    if(a->game==ARCADE_ASTEROIDS){
        /* With the buttons (Music in Games off): Left warps, Right thrusts (see the k d/u
         * handling), Play pauses. */
        if(button==KEY_LEFT||button==KEY_PREV)return ast_hyperspace(&a->asteroids);
        if(button==KEY_PLAY){a->asteroids.firing=a->asteroids.thrust=0;a->view=VIEW_PAUSE;a->option=0;return 1;}
        return 0;
    }
    if(a->game==ARCADE_BURROW){ /* the turns are taken on the press: see burrow_input */
        if(button==KEY_PLAY){a->view=VIEW_PAUSE;a->option=0;return 1;}
        return 0;
    }
    if(a->game==ARCADE_TEMPEST){
        int dir=button==KEY_LEFT||button==KEY_PREV?-1:button==KEY_RIGHT||button==KEY_NEXT?1:0;
        if(dir)return tempest_shift(&a->tempest,dir);
        if(button==KEY_PLAY){a->tempest.held=0;a->view=VIEW_PAUSE;a->option=0;return 1;}
        return 0;
    }
    if(a->game==ARCADE_ORBIT){
        int dir=button==KEY_LEFT||button==KEY_PREV?-1:button==KEY_RIGHT||button==KEY_NEXT?1:0;
        if(dir){
            if(a->orbit.ready)a->orbit.mode=(a->orbit.mode+ORBIT_MODES+dir)%ORBIT_MODES;
            else orbit_move(&a->orbit,-dir*10,a->theme.wheel_percent);
            return 1;
        }
        if(button==KEY_PLAY){a->view=VIEW_PAUSE;a->option=0;return 1;}
        return 0;
    }
    if(a->game==ARCADE_POOL){
        if(button==KEY_LEFT||button==KEY_PREV)return pool_event(a,Q2_GAME_PREV,0,0,0);
        if(button==KEY_RIGHT||button==KEY_NEXT)return pool_event(a,Q2_GAME_NEXT,0,0,0);
        if(button==KEY_PLAY)return pool_event(a,Q2_GAME_PLAY,0,0,0);
        return 0;
    }
    if(original_game(a)){
        if(button==KEY_PLAY){q2_game_pause(&a->runner);a->view=VIEW_PAUSE;a->option=0;return 1;}
        if(button==KEY_LEFT||button==KEY_PREV)return original_event(a,Q2_GAME_PREV,0,0,0);
        if(button==KEY_RIGHT||button==KEY_NEXT)return original_event(a,Q2_GAME_NEXT,0,0,0);
        return 0;
    }
    if (a->game == ARCADE_BLOCKS) {
        if (button == KEY_LEFT) return q2_blocks_move(&a->blocks, -1);
        if (button == KEY_RIGHT) return q2_blocks_move(&a->blocks, 1);
        if (button == KEY_PLAY) {
            /* The physical bottom button is Down; accelerate, don't pause. */
            for (int i = 0; i < 3 && !a->blocks.game_over; ++i)
                if (q2_blocks_tick(&a->blocks) != 0) break;
            finish(a);
            return 1;
        }
    } else if (a->game == ARCADE_PONG) {
        if (button == KEY_LEFT) { q2_pong_move(&a->pong, -14); return 1; }
        if (button == KEY_RIGHT) { q2_pong_move(&a->pong, 14); return 1; }
        if (button == KEY_PLAY) { a->view = VIEW_PAUSE; a->option = 0; return 1; }
    } else if (a->game == ARCADE_MINES) {
        int dir=button==KEY_LEFT||button==KEY_PREV?-1:button==KEY_RIGHT||button==KEY_NEXT?1:0;
        if(a->mini.ready)return dir?mines_choose(a,dir):0;
        /* The wheel runs along the rows; Left/Right step up and down a row. */
        if(dir)return mini_move_row(&a->mini,dir);
        if(button == KEY_PLAY)return mini_flag(&a->mini);
        return 0;
    } else if (a->game == ARCADE_BREAKOUT) {
        if (button == KEY_LEFT) { q2_breakout_move(&a->breakout, -14); return 1; }
        if (button == KEY_RIGHT) { q2_breakout_move(&a->breakout, 14); return 1; }
        if (button == KEY_PLAY) { a->view = VIEW_PAUSE; a->option = 0; return 1; }
    }
    return 0;
}
static int number(const char **at) {
    const char *p = *at;
    while (*p == ' ') ++p;
    int sign = 1;
    if (*p == '-') { sign = -1; ++p; }
    if (*p < '0' || *p > '9') return 2000000;
    int n = 0;
    while (*p >= '0' && *p <= '9') {
        if (n > 100000) return 2000000;
        n = n * 10 + (*p++ - '0');
    }
    *at = p;
    return n * sign;
}
/* Music in Games, Tetris: a drag moves the piece a column for each DRAG_PX sideways and drops
 * it a row for each DRAG_PX down, whichever way it went further; a step drops the other way's
 * drift, and once the piece lands the rest of that drag does nothing. */
static int drag(ArcadeApp *a, int x, int y) {
    int moved = 0;
    while (a->dragged != 2) {
        int dx = x - a->touch_x, dy = y - a->touch_y, adx = dx < 0 ? -dx : dx;
        if (adx >= DRAG_PX && adx >= dy) {
            (void)q2_blocks_move(&a->blocks, dx > 0 ? 1 : -1);
            a->touch_x += dx > 0 ? DRAG_PX : -DRAG_PX; a->touch_y = y;
            a->dragged = 1;
        } else if (dy >= DRAG_PX) {
            a->dragged = q2_blocks_tick(&a->blocks) ? 2 : 1;
            a->touch_y += DRAG_PX; a->touch_x = x;
        } else break;
        moved = 1;
    }
    finish(a);
    return moved;
}
/* Minesweeper's taps: the bar returns, the face starts a new game, a level
 * row in the chooser starts it, and a cell is uncovered (a long press with
 * Music in Games flags it, as Play does). */
static int mines_touch(ArcadeApp *a,int x,int y){
    MinesLayout l=app_mines_layout(a);
    if(y<arcade_bar_h(&a->theme))return key(a,KEY_RETURN);
    if(a->mini.ready){
        int row=(y-MS_CHOOSER_Y-MS_CHOOSER_HEAD)/MS_CHOOSER_ROW;
        if(x<MS_CHOOSER_X||x>=SCREEN_W-MS_CHOOSER_X||y<MS_CHOOSER_Y+MS_CHOOSER_HEAD||row>=MS_LEVELS)return 0;
        if(row!=a->mines_level){a->mines_level=row;mini_mines_level(&a->mini,row);a->dirty=1;}
        a->mini.ready=0;
        return 1;
    }
    if(x>=l.face_x-4&&x<l.face_x+MS_FACE+4&&y>=l.face_y-4&&y<l.face_y+MS_FACE+4){
        start(a,ARCADE_MINES,1);
        return 1;
    }
    if(a->mini.finished){a->view=VIEW_OVER;a->option=0;return 1;}
    if(x<l.x||x>=l.x+l.w||y<l.y||y>=l.y+l.h)return 0;
    a->mini.cursor=((y-l.y)/l.cell)*a->mini.cols+a->mini.view+(x-l.x)/l.cell;
    int acted=a->music&&a->now-a->touch_at>=HOLD_MS?mini_flag(&a->mini):mini_select(&a->mini);
    finish(a);
    return acted;
}
/* Burrow's keys and touch. A turn is wanted the moment it is asked for, so the buttons act when
 * pressed and a swipe as soon as it has gone SWIPE_PX; the finger can stay down and swipe on.
 * A tap sends the mole that way from where it is, and a tap on the mole kicks up a plug. */
enum { SWIPE_PX = 16, MOLE_PX = 16 };
static int burrow_input(ArcadeApp *a,char kind,char edge,int x,int y){
    Q2Burrow *g=&a->burrow;
    if(kind=='k'){
        int turn=x==KEY_LEFT||x==KEY_PREV?-1:x==KEY_RIGHT||x==KEY_NEXT?1:0;
        if(edge=='d'){
            if(turn)return bur_turn(g,turn);
            return x==KEY_CENTER?bur_plug(g):0;
        }
        if(edge!='u'||turn)return 0;
        if(x==KEY_CENTER)return bur_start(g);
        return key(a,x);
    }
    if(edge=='d'){a->touch_x=x;a->touch_y=y;a->dragged=0;return 0;}
    int dx=x-a->touch_x,dy=y-a->touch_y;
    if(edge=='u'){
        if(a->dragged)return 0;
        if(y<arcade_bar_h(&a->theme))return key(a,KEY_RETURN);
        if(g->phase==BUR_TITLE)return bur_start(g);
        int mx,my;
        bur_pos(&g->mole,&mx,&my);
        dx=x-BUR_X-mx/256;dy=y-BUR_Y-my/256;
        if(dx*dx+dy*dy<MOLE_PX*MOLE_PX)return bur_plug(g);
    }else if(edge!='m'||a->dragged==2||g->phase==BUR_TITLE||
             (dx<SWIPE_PX&&dx>-SWIPE_PX&&dy<SWIPE_PX&&dy>-SWIPE_PX))return 0;
    else{a->touch_x=x;a->touch_y=y;a->dragged=1;}
    int across=(dx<0?-dx:dx)>(dy<0?-dy:dy);
    return bur_steer(g,across?(dx>0?BUR_RIGHT:BUR_LEFT):dy>0?BUR_DOWN:BUR_UP);
}
int app_input(ArcadeApp *a, const char *message) {
    if (!message || !message[0] || message[1] != ' ') return 0;
    if(a->game==ARCADE_MAHJONG && a->view==VIEW_PLAY){
        int cursor=a->mahjong.cursor,choice=a->mahjong.choice,selected=a->mahjong.selected;
        int hint=a->mahjong.hint,blocked=a->mahjong.blocked,mode=a->mahjong.mj_mode;
        if(mj_input(&a->mahjong,message))a->mahjong_dirty=1;
        if(a->mahjong.mj_mode==MJ_EXIT){
            if(a->native_menu)a->quit=1;
            else a->view=VIEW_SELECT;
            return 1;
        }
        return a->mahjong_dirty || cursor!=a->mahjong.cursor || choice!=a->mahjong.choice ||
            selected!=a->mahjong.selected || hint!=a->mahjong.hint ||
            blocked!=a->mahjong.blocked || mode!=(int)a->mahjong.mj_mode;
    }
    if(a->game==ARCADE_CRUSH && a->view==VIEW_PLAY){
        int changed=crush_input(&a->crush,message);
        if(a->crush.game.quit){
            if(a->native_menu)a->quit=1;
            else a->view=VIEW_SELECT;
        }
        return changed;
    }
    if(a->game==ARCADE_DIAMOND){
        if(a->view==VIEW_PLAY){
            int changed=diamond_input(&a->diamond,message);
            if(a->diamond.quit){
                if(a->native_menu)a->quit=1;
                else a->view=VIEW_SELECT;
            }
            return changed;
        }
        /* Quit acts on press. Keep the release out of the launcher. */
        if(a->diamond.quit && (message[0]=='k'||message[0]=='t')){
            a->diamond.quit=0;
            if(message[2]=='u')return 0;
        }
    }
    if (message[0] == 'w') {
        const char *p = message + 2;
        int movement = number(&p);
        return movement >= -2000 && movement <= 2000 ? wheel(a, movement) : 0;
    }
    if (message[2] != ' ' && message[3] != ' ') return 0;
    if (!message[2] || message[3] != ' ') return 0;
    const char *p = message + 4;
    int x = number(&p);
    if(a->game==ARCADE_BURROW&&a->view==VIEW_PLAY&&(message[0]=='k'||message[0]=='t')){
        const char *q=p;int y=message[0]=='t'?number(&q):0;
        return x<2000000&&y<2000000?burrow_input(a,message[0],message[2],x,y):0;
    }
    if(a->game==ARCADE_ASTEROIDS&&a->view==VIEW_PLAY){
        Q2Asteroids *g=&a->asteroids;
        if(message[0]=='k'&&x==KEY_CENTER){ /* held: autofire */
            if(message[2]=='d'){if(g->ready)return 0;g->firing=1;return ast_fire(g);}
            if(message[2]=='u'){if(g->ready)return select_option(a);g->firing=0;return 0;}
        }
        if(message[0]=='k'&&(x==KEY_RIGHT||x==KEY_NEXT)&&!g->ready){ /* held: thrust */
            if(message[2]=='d'){g->thrust=1;return 1;}
            if(message[2]=='u'){g->thrust=0;return 1;}
        }
        if(message[0]=='t'){ /* a finger held on the field thrusts; Warp hyperspaces */
            const char *q=p;int y=number(&q);
            if(x>=2000000||y>=2000000)return 0;
            int warp=x>=AST_WARP_X&&x<AST_WARP_X+AST_WARP_W&&y>=AST_WARP_Y&&y<AST_WARP_Y+AST_WARP_H;
            if(message[2]=='u'&&y<arcade_bar_h(&a->theme)&&!g->thrust)return key(a,KEY_RETURN);
            if(g->ready)return message[2]=='u'?select_option(a):0;
            if(message[2]=='d'){
                if(warp)return ast_hyperspace(g);
                if(y>=arcade_bar_h(&a->theme)){g->thrust=1;return 1;}
                return 0;
            }
            if(message[2]=='u'){int was=g->thrust;g->thrust=0;return was;}
            return 0;
        }
    }
    if(message[0]=='k'&&x==KEY_CENTER&&a->game==ARCADE_TEMPEST&&a->view==VIEW_PLAY){
        if(message[2]=='d'){
            if(a->tempest.ready)return 0;
            a->tempest.held=1;return tempest_fire(&a->tempest);
        }
        if(message[2]=='u'){
            if(a->tempest.ready)return select_option(a);
            a->tempest.held=0;return 0;
        }
    }
    if(message[0]=='k'&&x==KEY_CENTER&&a->game==ARCADE_POOL&&a->view==VIEW_PLAY){
        if(message[2]=='d'){
            if(a->pool.moving||a->pool.ended||a->pool.ball_in_hand||(!a->pool.local&&a->pool.turn==1))return 0;
            if(!a->pool.charging){a->pool.charging=1;a->pool.power=20;}
            return 1;
        }
        if(message[2]=='u'&&a->pool.charging){a->pool.charging=0;return pool_event(a,Q2_GAME_CENTER,0,0,0);}
    }
    if (message[0] == 'k' && message[2] == 'u' && x < 2000000)
        return key(a, x);
    if (message[0] == 't' && a->music && a->view == VIEW_PLAY &&
        (a->game == ARCADE_BLOCKS || a->game == ARCADE_MINES)) {
        const char *q = p;
        int y = number(&q);
        if (x >= 2000000 || y >= 2000000) return 0;
        if (message[2] == 'd') { a->touch_x = x; a->touch_y = y; a->touch_at = a->now; a->dragged = 0; return 0; }
        if (message[2] == 'm') return a->game == ARCADE_BLOCKS ? drag(a, x, y) : 0;
        if (message[2] == 'u' && a->dragged) return 0;
    }
    if (message[0] == 't' && message[2] == 'u') {
        int y = number(&p);
        if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) return 0;
        if (a->view == VIEW_SELECT) {
            int top=arcade_bar_h(&a->theme),row=(y-top)/arcade_row_h(&a->theme);
            if(y<top||row>=app_menu_visible(a))return 0;
            a->selection=app_menu_first(a)+row;
            if(a->selection>=ARCADE_GAME_COUNT-ARCADE_SUDOKU){a->selection=ARCADE_GAME_COUNT-ARCADE_SUDOKU-1;return 0;}
            return select_option(a);
        }
        if (app_popup(a).rows) {
            int row=popup_row(a,x,y);
            if(row<0)return 0;
            a->option=row;
            return select_option(a);
        }
        if (a->view == VIEW_PLAY) {
            if(a->game==ARCADE_SOLITAIRE){
                if(y>=SOL_BOTTOM)return key(a,KEY_RETURN);
                return original_event(a,Q2_GAME_TOUCH_UP,0,x,y);
            }
            if(a->game==ARCADE_MINES)return mines_touch(a,x,y);
            if (y < 48) return key(a, KEY_RETURN);
            if(a->game==ARCADE_TEMPEST){
                if(a->tempest.ready)return select_option(a);
                int dx=x-TEMPEST_CX,dy=y-TEMPEST_CY;
                if(dx*dx+dy*dy>24*24){
                    int angle=original_angle(dy*112,dx*108)&1023;
                    a->tempest.lane=(angle*TEMPEST_LANES/1024);
                    a->tempest.wheel_carry=0;
                }
                (void)tempest_fire(&a->tempest);
                return 1;
            }
            if(a->game==ARCADE_ORBIT){
                if(a->orbit.ready){
                    if(x<125)return key(a,KEY_LEFT);
                    if(x>250)return key(a,KEY_RIGHT);
                    return select_option(a);
                }
                /* Touch is an alternate direction input, not a teleport. */
                int target=original_angle(y-175,x-187);
                int delta=((target-a->orbit.angle+1536)&1023)-512;
                return key(a,delta<0?KEY_LEFT:KEY_RIGHT);
            }
            if(a->game==ARCADE_POOL)return pool_event(a,Q2_GAME_TOUCH_UP,0,x,y);
            if(original_game(a))return original_event(a,Q2_GAME_TOUCH_UP,0,x,y);
            if (a->game == ARCADE_BLOCKS) {
                if (x < 125) return key(a, KEY_LEFT);
                if (x > 235) return key(a, KEY_RIGHT);
                return key(a, KEY_PLAY);
            }
            if (a->game == ARCADE_BREAKOUT) {
                q2_breakout_move(&a->breakout, x - 27 - a->breakout.paddle_x - 24);
                return 1;
            }
            q2_pong_move(&a->pong, y - 65 - a->pong.player_y - 24);
            return 1;
        }
    }
    return 0;
}
int app_animated(const ArcadeApp *a) {
    if(a->game==ARCADE_MAHJONG)return 0;
    if(a->game==ARCADE_TEMPEST)return a->view==VIEW_PLAY&&!a->tempest.ready&&!a->tempest.ended;
    if(a->game==ARCADE_ASTEROIDS)return a->view==VIEW_PLAY&&!a->asteroids.ended; /* the title drifts too */
    if(a->game==ARCADE_BURROW)return a->view==VIEW_PLAY&&a->burrow.phase!=BUR_TITLE&&!a->burrow.ended;
    if(a->game==ARCADE_CRUSH)return a->view==VIEW_PLAY&&a->crush.animation&&!a->crush.game.paused;
    if(a->game==ARCADE_DIAMOND)return a->view==VIEW_PLAY&&diamond_animated(&a->diamond);
    if(a->game==ARCADE_ORBIT)return a->view==VIEW_PLAY&&!a->orbit.ready&&!a->orbit.ended;
    if(a->game==ARCADE_POOL)return a->view==VIEW_PLAY&&pool_animated(&a->pool);
    if(original_game(a))return a->view==VIEW_PLAY&&original_animated(&a->original);
    if(a->game==ARCADE_MINES)return a->view==VIEW_PLAY&&a->mini.started&&!a->mini.finished;
    return a->view == VIEW_PLAY && a->game < ARCADE_ASTEROIDS;
}
int app_tick(ArcadeApp *a, unsigned elapsed_ms) {
    if (!app_animated(a)) return 0;
    if(a->game==ARCADE_TEMPEST){
        tempest_step(&a->tempest,elapsed_ms);
        save_best(a);
        if(a->tempest.ended){a->view=VIEW_OVER;a->option=0;}
        return elapsed_ms!=0;
    }
    if(a->game==ARCADE_ASTEROIDS){
        ast_step(&a->asteroids,elapsed_ms);
        save_best(a);
        if(a->asteroids.ended){a->view=VIEW_OVER;a->option=0;}
        return elapsed_ms!=0;
    }
    if(a->game==ARCADE_BURROW){
        bur_step(&a->burrow,elapsed_ms);
        /* A best is written to the card, so between runs and not at every seed. */
        if(a->burrow.phase!=BUR_RUN)save_best(a);
        if(a->burrow.ended){a->view=VIEW_OVER;a->option=0;}
        return elapsed_ms!=0;
    }
    if(a->game==ARCADE_CRUSH)return crush_tick(&a->crush,elapsed_ms);
    if(a->game==ARCADE_DIAMOND){diamond_tick(&a->diamond,elapsed_ms);return 1;}
    if(a->game==ARCADE_ORBIT){
        orbit_step(&a->orbit,elapsed_ms);
        if(a->orbit.ended){save_best(a);a->view=VIEW_OVER;a->option=0;}
        return elapsed_ms!=0;
    }
    if(a->game==ARCADE_POOL){
        unsigned ticks=q2_game_advance(&a->runner,elapsed_ms);
        if(a->pool.ended){q2_game_over(&a->runner);a->view=VIEW_OVER;a->option=0;}
        return ticks!=0;
    }
    if(original_game(a)){
        unsigned ticks=q2_game_advance(&a->runner,elapsed_ms);
        if(a->original.ended){q2_game_over(&a->runner);a->view=VIEW_OVER;a->option=0;}
        return ticks!=0;
    }
    if (elapsed_ms > 100) elapsed_ms = 100;
    if (a->game == ARCADE_PONG || a->game == ARCADE_BREAKOUT) {
        a->accumulator += elapsed_ms * 60u;
        for (int n = 0; n < 6 && a->accumulator >= 1000u; ++n) {
            a->accumulator -= 1000u;
            if (a->game == ARCADE_PONG) q2_pong_tick(&a->pong);
            else q2_breakout_tick(&a->breakout);
        }
    } else if (a->game == ARCADE_MINES) {
        /* One-second timer ticks; the core only counts while play runs. */
        a->accumulator += elapsed_ms;
        if(a->accumulator >= 1000u){a->accumulator%=1000u;(void)mini_tick(&a->mini);}
    } else if (a->game == ARCADE_BLOCKS) {
        unsigned steps = a->blocks.level < 13 ? a->blocks.level - 1 : 12;
        unsigned delay = 650u - steps * 45u;
        if (delay < 85u) delay = 85u;
        a->accumulator += elapsed_ms;
        if (a->accumulator >= delay) {
            a->accumulator %= delay;
            (void)q2_blocks_tick(&a->blocks);
        }
    }
    finish(a);
    return 1;
}
