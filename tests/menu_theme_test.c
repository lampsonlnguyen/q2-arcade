/* SPDX-License-Identifier: GPL-3.0-or-later
 * The look on the screen: the bar, the pages and the pop-ups in each theme.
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
    assert(count_color(app.theme.page)>60000); /* uncovered cells are the page */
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
    for(int y=arcade_bar_h(&app.theme);y<SCREEN_H;y++)
        for(int x=0;x<SCREEN_W;x++)
            if(!q2_game_ui_safe_point(SCREEN_W,SCREEN_H,x,y))
                assert(pixel((unsigned)x,(unsigned)y)==0x2b7437);
}

static void show(ArcadeApp *app, const char *config) {
    unsigned n=0;
    while(config[n])++n;
    arcade_theme_read(&app->theme,config,n,0,0,0);
    app_render(app,frame,SCREEN_H);
}
static void themes(void) {
    /* the chosen row, the bar and the page, as the firmware's lists have them */
    static const struct {const char *config; uint32_t bar,page,row,left;} looks[]={
        {"[IPOD]\n",                                       0x000000,0x000000,0x424242,0x000000},
        {"[IPOD]\nLIGHT=1\n",                              0xf4f4f4,0xf4f4f4,0xbbbbbb,0xf4f4f4},
        {"[IPOD]\nTHEME=2\nACCENT=4\n",                    0x000000,0x000000,0x2a6ad8,0x2a6ad8},
        {"[IPOD]\nTHEME=2\nACCENT=10\nLIGHT=1\n",          0xdedede,0xf4f4f4,0xffbbdd,0xffbbdd},
        {"[IPOD]\nTHEME=1\n",                              0x1c1c1c,0x000000,0x0081de,0x0081de},
        {"[IPOD]\nTHEME=3\nLIGHT=1\n",                     0xcecbce,0xffffff,0x0081de,0x0081de},
        {"[IPOD]\nTHEME=3\nCLASSIC_LIGHT_ACCENT=1\n",      0x1c1c1c,0x000000,0xe8123f,0xe8123f}};
    for(unsigned i=0;i<sizeof looks/sizeof *looks;i++){
        ArcadeApp app;
        app_init(&app,42,0,0);
        show(&app,looks[i].config);
        unsigned top=(unsigned)arcade_bar_h(&app.theme),row=(unsigned)arcade_row_h(&app.theme);
        assert(pixel(60,4)==looks[i].bar);
        assert(pixel(300,top+row/2)==looks[i].row);  /* Minimal's card is 6 px in */
        assert(pixel(2,top+row/2)==looks[i].left);
        assert(pixel(300,top+row+row/2)==looks[i].page);
        /* a pop-up: its box in the middle, its rows flat */
        assert(app_launch(&app,ARCADE_SUDOKU)&&app_input(&app,"k u 170"));
        show(&app,looks[i].config);
        AppPopup p=app_popup(&app);
        assert(pixel(POP_X+250,(unsigned)p.top+POP_ROW*3/2)==app.theme.popup.box);
        uint32_t chosen=pixel(POP_X+14,(unsigned)p.top+3);
        for(unsigned y=3;y<POP_ROW-3;y++)assert(pixel(POP_X+14,(unsigned)p.top+y)==chosen);
        assert(chosen==(app.theme.popup.style==ARCADE_MINIMAL?app.theme.popup.box:app.theme.popup.pick));
    }
}

int main(void) {
    solitaire_screen_margins();
    themes();
    ArcadeApp app;
    app_init(&app,42,0,0);
    game_art();
    assert(app_launch(&app,ARCADE_POOL));
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0x206a3d)>100);
    assert(count_color(0xf6c332)>10);
    puts("menu_theme: all tests passed");
    return 0;
}
