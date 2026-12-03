/* SPDX-License-Identifier: GPL-3.0-or-later
 * Smoke test all three theme-specific Arcade launcher layouts.
 */
#include "../src/app.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t frame[SCREEN_W*SCREEN_H];
static uint32_t pixel(unsigned x, unsigned y) {
    assert(x < SCREEN_W && y < SCREEN_H);
    return frame[x*SCREEN_H + SCREEN_H - 1 - y] & 0xffffffu;
}
/* Regression tests: the new games use identifiable original artwork
 * rather than generic monochrome rectangles. */
static int count_color(uint32_t color) {
    int n=0;
    for(int i=0;i<SCREEN_W*SCREEN_H;i++)
        n+=(frame[i]&0xffffffu)==color;
    return n;
}
static void game_art(void) {
    ArcadeApp app;
    app_init(&app,88,0,0);
    app.view=VIEW_PLAY;
    app.game=ARCADE_BATTLE;
    mini_init(&app.mini,MINI_BATTLE,12);
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0x075070)>10); /* sea */
    assert(count_color(0x9ebbc4)>10); /* ship */
    app.game=ARCADE_MINES;
    mini_init(&app.mini,MINI_MINES,12);
    app_render(&app,frame,SCREEN_H);
    assert(count_color(app.theme.rest)>10000); /* unrevealed cells */
    app.mini.flagged[0][0]=1;
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0xe83d42)>25); /* flag */
    (void)mini_select(&app.mini);
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0x11161c)>100); /* uncovered cells */
}
static void solitaire_screen_margins(void) {
    ArcadeApp app;
    app_init(&app,42,0,0);
    assert(app_launch(&app,ARCADE_SOLITAIRE));
    struct solitaire *board=&app.original.state.sol;
    /* A tall outer column tests the compressed fan, shadow and cursor as well. */
    const int pile=PILES-1;
    board->cur=pile;
    board->len[pile]=19;
    for(int i=0;i<19;i++)board->card[pile][i]=i<6 ? 0 : (unsigned char)(UP | (18-i));
    app_render(&app,frame,SCREEN_H);
    for(int y=0;y<SCREEN_H;y++)
        for(int x=0;x<SCREEN_W;x++)
            if(!q2_game_ui_safe_point(SCREEN_W,SCREEN_H,x,y))
                assert(pixel((unsigned)x,(unsigned)y)==0x2b7437);
}
static uint32_t row_colour(ArcadeApp *app, const char *config) {
    unsigned n = 0;
    while (config[n]) ++n;
    arcade_theme_read(&app->theme, config, n, 0, 0, 0);
    app_render(app,frame,SCREEN_H);
    return pixel(145, 52);
}

int main(void) {
    solitaire_screen_margins();
    ArcadeApp app;
    app_init(&app, 42, 0, 0);
    /* Selected row, away from glyphs and borders. */
    uint32_t minimal = row_colour(&app, "[IPOD]\n");
    assert(minimal == 0x424242);
    assert(row_colour(&app, "[IPOD]\nTHEME=2\nACCENT=4\n") == 0x2a6ad8);
    assert(row_colour(&app, "[IPOD]\nLIGHT=1\nMINIMAL_ACCENT=1\n") == 0xe8123f);
    uint32_t classic = row_colour(&app, "[IPOD]\nTHEME=3\n");
    assert(classic != minimal && classic == row_colour(&app, "[IPOD]\nTHEME=1\n"));
    game_art();
    assert(app_launch(&app,ARCADE_POOL));
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0x206a3d)>100);
    assert(count_color(0xf6c332)>10);
    puts("menu_theme: all tests passed");
    return 0;
}
