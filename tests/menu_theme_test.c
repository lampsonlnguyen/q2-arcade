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
/* pixels at least this bright in every channel: antialiased vector cores */
static int count_bright(unsigned floor) {
    int n=0;
    for(int i=0;i<SCREEN_W*SCREEN_H;i++){
        uint32_t c=frame[i];
        n+=(c>>16&255)>=floor&&(c>>8&255)>=floor&&(c&255)>=floor;
    }
    return n;
}
static void diamond_game(void) {
    ArcadeApp a;
    app_init(&a,88,0,0);
    a.selection=11;
    app_render(&a,frame,SCREEN_H);
    assert(app_input(&a,"k u 218") && a.game==ARCADE_DIAMOND);
    assert(app_input(&a,"k d 218"));
    for(int i=0;i<150 && a.diamond.phase!=DS_INPUT;i++)app_tick(&a,17);
    assert(a.diamond.phase==DS_INPUT);
    app_render(&a,frame,SCREEN_H);
    assert(pixel(60,70)==0xf07820);
    const char *pads[]={"t d 107 96","t d 267 96","t d 267 207","t d 107 207"};
    assert(app_input(&a,pads[a.diamond.sequence[0]]));
    assert(a.diamond.best==1 && a.diamond.save_pending && a.diamond.sound_pending);
    assert(app_input(&a,"k d 170") && !app_tick(&a,100));
    assert(!app_input(&a,"k u 170"));
    assert(app_input(&a,"k d 170") && a.view==VIEW_SELECT);
    assert(!app_input(&a,"k u 170") && !a.quit);
    assert(app_input(&a,"k u 218") && a.diamond.best==1 && a.diamond.phase==DS_READY);
}
static void game_art(void) {
    diamond_game();
    ArcadeApp app;
    app_init(&app,88,0,0);
    app.view=VIEW_PLAY;
    app.game=ARCADE_ASTEROIDS;
    ast_init(&app.asteroids,12,0);
    app.asteroids.invulnerable_ms=0;
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0x02040a)>60000); /* deep space */
    int lit=count_bright(0xb0);
    assert(lit>300); /* rock outlines, the ship and the score */
    app.asteroids.alive=0;app.asteroids.respawn_ms=1000;
    app_render(&app,frame,SCREEN_H);
    assert(count_bright(0xb0)<lit); /* the ship was drawn */
    app.game=ARCADE_BURROW;
    bur_init(&app.burrow,12,0);
    app.burrow.phase=BUR_RUN; /* no Ready? over the seeds */
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0x21140d)>15000); /* the tunnels */
    int seeds=count_color(0xf3dfa6);
    assert(seeds>=app.burrow.seeds_left-4); /* each has a clear middle */
    for(int c=2;c<8;c++)app.burrow.food[1][c]=BUR_NONE;
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0xf3dfa6)<seeds); /* an eaten seed is gone */
    app.game=ARCADE_MINES;
    mini_init(&app.mini,MINI_MINES,12);
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0xc0c0c0)>40000); /* the Windows grey */
    assert(count_color(0xffffff)>2000&&count_color(0x808080)>2000); /* raised cells */
    assert(count_color(0xff0000)>40&&count_color(0xffff00)>100); /* LEDs and the face */
    int red=count_color(0xff0000);
    app.mini.flagged[0][0]=1;
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0xff0000)>red+15); /* a flag */
    (void)mini_select(&app.mini);
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0x0000ff)>20); /* blue ones */
    /* Every level's board and counters stay inside the glass in each theme. */
    for(int classic=0;classic<2;classic++)for(int level=0;level<MS_LEVELS;level++){
        const char config[]="[IPOD]\nTHEME=1\n";
        if(classic)arcade_theme_read(&app.theme,config,sizeof config-1,0,0,0);
        else arcade_theme_read(&app.theme,0,0,0,0,0);
        mini_mines_level(&app.mini,level);
        MinesLayout l=app_mines_layout(&app);
        int xs[]={l.x,l.x+l.w-1,l.head_x+5,l.head_x+l.head_w-6},ys[]={l.y,l.y+l.h-1,l.head_y,l.head_y+l.head_h-1};
        for(int i=0;i<4;i++)for(int j=0;j<2;j++)
            assert(q2_game_ui_safe_point(SCREEN_W,SCREEN_H,xs[i],ys[i<2?j:2+j]));
        assert(l.head_y>=arcade_bar_h(&app.theme)&&arcade_classic(&app.theme)==classic);
    }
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
        {"[IPOD]\nTHEME=1\n",                              0x1c1c1c,0x000000,0x007dde,0x007dde},
        {"[IPOD]\nTHEME=3\nLIGHT=1\n",                     0xcecbce,0xffffff,0x007dde,0x007dde},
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

/* the columns from x0 to x1 that hold color on the h rows from y: 0, or last less first and one */
static int span(int x0, int x1, int y, int h, uint32_t color) {
    int first=-1,last=-2;
    for(int x=x0;x<x1;x++)
        for(int yy=y;yy<y+h;yy++)
            if(pixel((unsigned)x,(unsigned)yy)==color){if(first<0)first=x;last=x;}
    return last-first+1;
}
/* The pop-up against the firmware's own (popup_env and, up to 1.9.6, popup() in its games.c). */
static void popups(void) {
    int title[4],bar[4];
    for(int theme=0;theme<4;theme++)for(int light=0;light<2;light++){
        char config[40];
        snprintf(config,sizeof config,"[IPOD]\nTHEME=%d\nLIGHT=%d\n",theme,light);
        ArcadeApp app;
        app_init(&app,42,0,0);
        assert(app_launch(&app,ARCADE_SUDOKU));
        show(&app,config);
        bar[theme]=span(0,SCREEN_W,0,arcade_bar_h(&app.theme)-1,app.theme.ink);
        uint32_t page=pixel(40,300),cell=pixel(SUD_X+4,SUD_Y+9*SUD_CELL-6);
        assert(app_input(&app,"k u 170")&&app_input(&app,"w -28")&&app.option==1);
        show(&app,config);
        assert(pixel(40,300)==(page>>1&0x7f7f7f)); /* black at half over the game */
        assert(pixel(SUD_X+4,SUD_Y+9*SUD_CELL-6)==(cell>>1&0x7f7f7f));
        const ArcadePopup *look=&app.theme.popup;
        AppPopup p=app_popup(&app);
        unsigned mid=(unsigned)(p.top+3*POP_ROW+POP_ROW/2),chosen=(unsigned)(p.top+POP_ROW);
        int minimal=look->style==ARCADE_MINIMAL,classic=look->style==ARCADE_CLASSIC;
        if(classic)assert(pixel(POP_X-1,mid)==look->frame&&pixel(POP_X,mid)==look->box);
        else assert(pixel(POP_X,mid)==look->frame&&pixel(POP_X+1,mid)==look->frame&&pixel(POP_X+2,mid)==look->box);
        unsigned mark=POP_X+(minimal?79:200); /* the dot, or the bar past its text */
        assert(pixel(mark,chosen+POP_ROW/2)==look->pick&&pixel(mark,mid)==look->box);
        assert(span(POP_X+(classic?10:88),POP_X+POP_W-12,(int)chosen+4,POP_ROW-8,look->pick_text)>30);
        assert(span(POP_X+(classic?10:88),POP_X+POP_W-12,(int)chosen+POP_ROW+4,POP_ROW-8,look->text)>30);
        title[theme]=span(POP_X+10,POP_X+POP_W-10,p.y+(classic?4:8),POP_ROW-8,look->title);
    }
    assert(title[0]>title[2]+15); /* Minimal's capitals, two apart */
    assert(title[1]==title[3]&&title[1]<title[2]); /* Classic's own face */
    assert(bar[0]<bar[2]&&bar[1]==bar[3]&&bar[1]<bar[0]); /* bold in Modern's bar alone */
}
static void new_game(void) {
    ArcadeApp app;
    app_init(&app,42,0,0);
    assert(app_launch(&app,ARCADE_SOLITAIRE));
    show(&app,"[IPOD]\nTHEME=2\n");
    assert(pixel(60,4)==app.theme.bar&&span(100,275,0,30,app.theme.ink)>40);
    assert(app_input(&app,"k u 171"));
    show(&app,"[IPOD]\nTHEME=2\n");
    AppPopup p=app_popup(&app);
    assert(pixel(POP_X+14,(unsigned)p.top+3)==app.theme.popup.pick);
    assert(pixel(POP_X+14,(unsigned)p.top+POP_ROW+3)==app.theme.popup.box);
}
/* A tap acts on what is drawn under it. */
static void touch(void) {
    ArcadeApp app;
    char tap[24];
    app_init(&app,42,0,0);
    assert(app_launch(&app,ARCADE_SUDOKU));
    for(int i=0;i<81;i++){
        int x=79+i%9*24+4,y=67+i/9*24+4;
        for(int at=-4;at<20;at+=23){ /* the cell's first pixel, then its last */
            snprintf(tap,sizeof tap,"t u %d %d",x+at,y+at);
            assert(app_input(&app,tap)&&app.original.state.sud.cur==i);
        }
        show(&app,"[IPOD]\nTHEME=2\nACCENT=4\n");
        assert(pixel((unsigned)x,(unsigned)y)==app.theme.pick);
    }
    app_init(&app,42,0,0);
    assert(app_launch(&app,ARCADE_POOL));
    for(int x=100;x<215;x+=19){
        snprintf(tap,sizeof tap,"t u %d 285",x);
        assert(app_input(&app,tap));
        show(&app,"");
        int end=POOL_POWER_X+span(POOL_POWER_X,SCREEN_W,285,1,0xe8bc42);
        assert(pixel(POOL_POWER_X,285)==0xe8bc42&&pixel(POOL_POWER_X-1,285)==app.theme.page);
        assert(end>=x-2&&end<=x+1);
    }
}

int main(void) {
    solitaire_screen_margins();
    themes();
    popups();
    new_game();
    touch();
    ArcadeApp app;
    app_init(&app,42,0,0);
    game_art();
    assert(app_launch(&app,ARCADE_TEMPEST));
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0x39aaff)>100&&count_color(0xffe16a)>10);
    assert(app_input(&app,"k u 218"));
    assert(app_input(&app,"k d 218"));
    app_tick(&app,100);
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0xfff6a2)>2);
    assert(app_launch(&app,ARCADE_POOL));
    app_render(&app,frame,SCREEN_H);
    assert(count_color(0x206a3d)>100);
    assert(count_color(0xf6c332)>10);
    puts("menu_theme: all tests passed");
    return 0;
}
