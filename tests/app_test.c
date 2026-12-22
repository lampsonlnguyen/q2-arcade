/* Host-only integration tests for the downloadable card app's input contract. */
#include "../src/app.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>

static void test_launcher(void) {
    ArcadeApp a;
    app_init(&a, 42, 321, 123);
    assert(a.view==VIEW_SELECT && a.best_blocks==321);
    assert(app_input(&a,"w -50"));
    assert(a.selection==1);
    a.selection=ARCADE_BLOCKS-ARCADE_SUDOKU;
    assert(app_input(&a,"k u 218"));
    assert(a.game==ARCADE_BLOCKS && a.view==VIEW_PLAY);
    assert(a.blocks.level==1);
}
static void test_blocks(void) {
    ArcadeApp a;
    app_init(&a, 42, 0, 0);
    a.selection=ARCADE_BLOCKS-ARCADE_SUDOKU;
    assert(app_input(&a,"k u 218"));
    int x=a.blocks.x;
    assert(app_input(&a,"k u 223"));
    assert(a.blocks.x==x+1);
    assert(app_input(&a,"k u 222"));
    assert(a.blocks.x==x);
    unsigned rotation=a.blocks.rotation;
    /* Small wheel movement should accumulate, not rotate immediately. */
    assert(!app_input(&a,"w -15"));
    assert(!app_input(&a,"w -15"));
    assert(app_input(&a,"w -20"));
    assert(a.blocks.rotation==(rotation+1)%4);
    assert(app_input(&a,"w 50"));
    assert(a.blocks.rotation==rotation);
    /* Large bursts cannot rotate a piece multiple times per packet. */
    assert(app_input(&a,"w -160"));
    assert(a.blocks.rotation==(rotation+1)%4);
    assert(app_input(&a,"w 50"));
    assert(a.blocks.rotation==rotation);
    int y=a.blocks.y;
    assert(app_input(&a,"k u 171"));
    assert(a.blocks.y>y && a.view==VIEW_PLAY);
    assert(app_input(&a,"k u 218"));
    assert(a.blocks.score>0);
    assert(app_input(&a,"k u 170"));
    assert(a.view==VIEW_PAUSE);
    assert(app_input(&a,"k u 218"));
    assert(a.view==VIEW_PLAY);
    assert(app_input(&a,"k u 170"));
    assert(app_input(&a,"k u 170"));
    assert(a.view==VIEW_SELECT);
}
static void test_breakout(void) {
    ArcadeApp a;
    app_init(&a, 11, 0, 0);
    assert(app_input(&a,"w -56"));
    assert(a.selection==2);
    a.selection=ARCADE_BREAKOUT-ARCADE_SUDOKU;
    assert(app_input(&a,"k u 218"));
    assert(a.breakout.remaining==40 && a.breakout.waiting);
    assert(app_input(&a,"k u 218"));
    assert(!a.breakout.waiting);
    assert(app_tick(&a,40));
    assert(a.breakout.ball_y<214);
    assert(app_input(&a,"k u 170"));
    assert(a.view==VIEW_PAUSE && !app_animated(&a));
}
static void test_handheld(void) {
    ArcadeApp a;
    app_init(&a,31,0,0);
    for(int n=0;n<ARCADE_MINES-ARCADE_SUDOKU;n++)assert(app_input(&a,"w -28"));
    assert(a.selection==ARCADE_MINES-ARCADE_SUDOKU);
    assert(app_input(&a,"k u 218")&&a.game==ARCADE_MINES&&a.view==VIEW_PLAY);
    assert(app_input(&a,"w -50"));
    assert(a.mini.ready&&a.mines_level==MS_INTERMEDIATE);
    assert(app_input(&a,"k u 218")&&app_input(&a,"k u 218"));
    assert(app_animated(&a));
    for(int t=0;t<10;t++)assert(app_tick(&a,100));
    assert(a.mini.elapsed_s==2);
    assert(app_input(&a,"k u 170")&&a.view==VIEW_PAUSE);
    assert(app_input(&a,"k u 170")&&a.view==VIEW_SELECT);
}
static void test_asteroids(void){
    ArcadeApp a;app_init(&a,5,0,0);
    assert(app_launch(&a,ARCADE_ASTEROIDS)&&a.asteroids.ready&&app_animated(&a));
    assert(app_tick(&a,100)); /* the title drifts */
    assert(!app_input(&a,"w -50")); /* no turning on the title */
    assert(!app_input(&a,"k d 218")&&app_input(&a,"k u 218")&&!a.asteroids.ready);
    Q2Asteroids *g=&a.asteroids;
    assert(g->alive&&g->lives==3&&g->angle==768);
    /* wheel turns: clockwise is negative travel; a quarter turn of the wheel, a quarter turn */
    assert(app_input(&a,"w -50")&&g->angle==(768+256)%1024);
    assert(app_input(&a,"w 50")&&g->angle==768);
    /* Centre held fires repeatedly, up to four shots on screen */
    for(int i=0;i<AST_ROCKS;i++)g->rocks[i].size=0;
    g->wave_ms=1;g->invulnerable_ms=0;
    assert(app_input(&a,"k d 218")&&g->firing&&g->shots[0].life);
    for(int i=0;i<55;i++)app_tick(&a,10);
    int live=0;for(int i=0;i<AST_SHOTS;i++)live+=g->shots[i].life!=0;
    assert(live==AST_SHOTS);
    assert(!app_input(&a,"k u 218")&&!g->firing);
    /* a finger on the field thrusts, lifting it stops; the bar tap is Back */
    int y=g->y;
    assert(app_input(&a,"t d 187 200")&&g->thrust);
    for(int i=0;i<30;i++)app_tick(&a,10);
    assert(g->y<y&&g->vy<0);
    assert(app_input(&a,"t u 187 200")&&!g->thrust);
    char warp[40];snprintf(warp,sizeof warp,"t d %d %d",AST_WARP_X+5,AST_WARP_Y+5);
    assert(app_input(&a,warp)&&g->hyper_ms&&!g->thrust);
    assert(!app_input(&a,warp)); /* cooling down */
    assert(app_input(&a,"t u 300 10")&&a.view==VIEW_PAUSE);
    assert(app_input(&a,"k u 218")&&a.view==VIEW_PLAY);
    /* a hit scores and splits; the high score follows */
    for(int i=0;i<60;i++)app_tick(&a,10);
    for(int i=0;i<AST_SHOTS;i++)g->shots[i].life=0;
    g->rocks[0]=(AstRock){g->x+40*256,g->y,0,0,3,0,0,1u};
    g->angle=0;g->fire_ms=0;g->invulnerable_ms=0;
    assert(app_input(&a,"k d 218"));app_input(&a,"k u 218");
    for(int i=0;i<20;i++)app_tick(&a,10);
    int medium=0;for(int i=0;i<AST_ROCKS;i++)medium+=g->rocks[i].size==2;
    assert(g->score==20&&medium==2&&a.best_asteroids==20);
    /* losing the last ship ends the game */
    for(int i=0;i<AST_ROCKS;i++)g->rocks[i].size=0;
    g->lives=1;g->invulnerable_ms=0;g->hyper_ms=0;g->alive=1;
    g->rocks[0]=(AstRock){g->x,g->y,0,0,2,0,0,1u};
    for(int i=0;i<400&&a.view==VIEW_PLAY;i++)app_tick(&a,10);
    assert(g->ended&&a.view==VIEW_OVER&&!g->lives);
    assert(app_input(&a,"k u 218")&&a.view==VIEW_PLAY&&!g->ready&&g->lives==3&&g->score==0);
    /* with the buttons: Right held thrusts, Left warps, Play pauses */
    assert(app_input(&a,"k d 223")&&g->thrust&&app_input(&a,"k u 223")&&!g->thrust);
    g->invulnerable_ms=0;
    assert(app_input(&a,"k u 222")&&g->hyper_ms);
    assert(app_input(&a,"k u 171")&&a.view==VIEW_PAUSE);
}
static void test_wheel_sensitivity(void){
    ArcadeApp a;app_init(&a,1,0,0);
    const char config[]="[Q2POD]\nWHEELSENSITIVITY=10\n";
    arcade_theme_read(&a.theme,config,sizeof config-1,0,0,0);
    for(int i=0;i<139;i++)assert(!app_input(&a,"w -1"));
    assert(app_input(&a,"w -1")&&a.selection==1);
    app_init(&a,1,0,0);a.theme.wheel_percent=100;
    assert(!app_input(&a,"w -13"));
    assert(app_input(&a,"w -1")&&a.selection==1);
    app_init(&a,1,0,0);a.theme.wheel_percent=200;
    assert(app_input(&a,"w -7")&&a.selection==1);
    app_init(&a,1,0,0);a.theme.wheel_percent=160;
    for(int i=0;i<34;i++)(void)app_input(&a,"w -1");
    assert(a.selection==3); /* threshold is 8.75, not rounded to 8 */
    assert(app_input(&a,"w -1")&&a.selection==4);
}
static void test_originals(void){
    for(int i=0;i<ORIGINAL_COUNT;i++){
        ArcadeApp a;app_init(&a,42,0,0);a.selection=i;
        assert(app_input(&a,"k u 218")&&a.game==ARCADE_SUDOKU+i);
        assert(a.runner.status==Q2_GAME_RUNNING);
        assert(app_input(&a,"k u 170")&&a.runner.status==Q2_GAME_PAUSED);
        assert(!app_tick(&a,100));
        assert(app_input(&a,"k u 218")&&a.runner.status==Q2_GAME_RUNNING);
        if(i==ORIGINAL_BRICKS){assert(app_input(&a,"k u 218"));assert(app_animated(&a));assert(app_tick(&a,40));}
        if(i==ORIGINAL_SNAKE){assert(a.original.state.snake.len==3);assert(app_tick(&a,40));}
        if(i==ORIGINAL_SOLITAIRE){assert(a.original.state.sol.len[STOCK]==24);assert(app_input(&a,"k u 218"));assert(a.original.state.sol.len[WASTE]==1);}
        if(i==ORIGINAL_SUDOKU){int n=0;for(int j=0;j<81;j++)n+=!!(a.original.state.sud.cell[j]&CLUE);assert(n>0&&n<81);}
    }
}
/* Music in Games: touch stands in for the side buttons; off, touch is as before. */
static void test_music(void){
    ArcadeApp a;
    app_init(&a,42,0,0);
    assert(app_launch(&a,ARCADE_BLOCKS));
    int x=a.blocks.x,y=a.blocks.y;
    assert(!app_input(&a,"t d 160 150")&&!app_input(&a,"t m 200 150"));
    assert(a.blocks.x==x&&a.blocks.y==y);
    a.music=1;
    assert(!app_input(&a,"t m 200 150")); /* no drag before a touch starts */
    assert(!app_input(&a,"t d 160 150"));
    assert(!app_input(&a,"t m 175 152"));
    assert(app_input(&a,"t m 205 158")&&a.blocks.x==x+2&&a.blocks.y==y);
    assert(!app_input(&a,"t u 205 158")&&a.blocks.y==y); /* no tap after a drag */
    assert(!app_input(&a,"t d 160 100"));
    assert(app_input(&a,"t m 170 145")&&a.blocks.x==x+2&&a.blocks.y==y+2);
    assert(!app_input(&a,"t u 170 145"));
    assert(!app_input(&a,"t d 30 150")&&app_input(&a,"t u 30 150")&&a.blocks.x==x+1); /* a tap */
    for(int i=0;i<40&&a.blocks.y>=y;++i){
        if(!i)assert(!app_input(&a,"t d 160 0"));
        char m[24];snprintf(m,sizeof m,"t m 160 %d",(i+1)*20);app_input(&a,m);
    }
    int top=a.blocks.y;
    assert(a.dragged==2&&!app_input(&a,"t m 160 1000")&&a.blocks.y==top); /* landed: the next piece stays put */

    ArcadeApp m;
    app_init(&m,42,0,0);
    assert(app_launch(&m,ARCADE_MINES)&&m.mini.ready&&!app_animated(&m));
    assert(app_input(&m,"k u 218")&&!m.mini.ready&&m.mini.level==MS_BEGINNER);
    MinesLayout l=app_mines_layout(&m);
    char c00[40],c01[40];
    snprintf(c00,sizeof c00,"t u %d %d",l.x+5,l.y+5);
    snprintf(c01,sizeof c01,"t u %d %d",l.x+l.cell+5,l.y+5);
    m.music=1;m.now=1000;
    assert(!app_input(&m,"t d 80 70"));
    m.now=1500;
    assert(app_input(&m,c00)&&m.mini.flagged[0][0]&&!m.mini.revealed[0][0]);
    m.now=2000;assert(!app_input(&m,"t d 80 70"));
    m.now=2100;assert(!app_input(&m,c00)&&m.mini.flagged[0][0]); /* a tap: a flag isn't revealed */
    m.now=3000;assert(!app_input(&m,"t d 80 70"));
    m.now=3500;assert(app_input(&m,c00)&&m.mini.flagged[0][0]==2); /* a question mark */
    m.music=0;m.now=4000;assert(!app_input(&m,"t d 105 70"));
    m.now=5000;assert(app_input(&m,c01)&&m.mini.revealed[0][1]&&app_animated(&m)); /* off: a long press reveals */
    /* The face starts a new game at the same level; the bar returns. */
    char face[40];snprintf(face,sizeof face,"t u %d %d",l.face_x+MS_FACE/2,l.face_y+MS_FACE/2);
    assert(app_input(&m,face)&&!m.mini.started&&!m.mini.ready&&m.view==VIEW_PLAY);
    /* A finished board stays on screen until Centre opens Restart/Games. */
    assert(app_input(&m,"k u 218")&&m.mini.started);
    for(int i=0;i<81;i++)if(m.mini.mines[i/9][i%9]){m.mini.cursor=i;break;}
    assert(app_input(&m,"k u 218")&&m.mini.finished&&m.view==VIEW_PLAY&&!app_animated(&m));
    assert(app_input(&m,"k u 218")&&m.view==VIEW_OVER);
    assert(app_input(&m,"k u 218")&&m.view==VIEW_PLAY&&!m.mini.ready&&!m.mini.started);
    /* A win records the level's best time. */
    assert(app_input(&m,"k u 218"));
    m.mini.elapsed_s=33;
    for(int i=0;i<81;i++)if(!m.mini.mines[i/9][i%9]&&!m.mini.revealed[i/9][i%9]){m.mini.cursor=i;(void)app_input(&m,"k u 218");}
    assert(m.mini.won&&m.best_mines[MS_BEGINNER]==33&&m.mines_record&&m.dirty);
    /* The chooser: the wheel and Left/Right pick a level; a tapped row starts it. */
    assert(app_launch(&m,ARCADE_MINES)&&m.mini.ready&&m.mines_level==MS_BEGINNER);
    assert(app_input(&m,"k u 223")&&m.mines_level==MS_INTERMEDIATE&&m.mini.cols==16);
    assert(app_input(&m,"k u 222")&&m.mines_level==MS_BEGINNER);
    char row[40];snprintf(row,sizeof row,"t u 187 %d",MS_CHOOSER_Y+MS_CHOOSER_HEAD+2*MS_CHOOSER_ROW+10);
    assert(app_input(&m,row)&&!m.mini.ready&&m.mini.level==MS_EXPERT&&m.mini.mine_total==99);
    /* Left/Right step a row; the wheel runs along it. */
    int cur=m.mini.cursor;
    assert(app_input(&m,"k u 223")&&m.mini.cursor==cur+30);
    assert(app_input(&m,"k u 222")&&m.mini.cursor==cur);
    assert(app_input(&m,"k u 171")&&m.mini.flagged[cur/30][cur%30]==1);
}
static void test_solitaire_resume(void) {
    ArcadeApp a;
    app_init(&a,42,0,0);
    assert(app_launch(&a,ARCADE_SOLITAIRE));
    assert(a.solitaire_dirty && sol_valid(&a.solitaire));
    assert(app_input(&a,"t u 25 53"));
    assert(a.solitaire.len[STOCK]==23 && a.solitaire.len[WASTE]==1);
    assert(app_input(&a,"k u 171") && a.solitaire_confirm);
    assert(!app_input(&a,"t u 25 53") && a.solitaire.len[STOCK]==23);
    assert(app_input(&a,"k u 170") && !a.solitaire_confirm);
    assert(app_launch(&a,ARCADE_SOLITAIRE) && a.original.state.sol.len[WASTE]==1);
    /* New Game? opens on Cancel */
    assert(app_input(&a,"k u 171") && a.option==0 && app_input(&a,"k u 218"));
    assert(!a.solitaire_confirm && a.solitaire.len[STOCK]==23);
    assert(app_input(&a,"k u 171") && app_input(&a,"w -28") && a.option==1 && app_input(&a,"k u 218"));
    assert(!a.solitaire_confirm && a.solitaire.len[STOCK]==24 && sol_valid(&a.solitaire));
    assert(app_input(&a,"t u 25 104") && a.original.picking);
    assert(app_input(&a,"k u 170") && !a.original.picking && a.view==VIEW_PLAY);
    assert(app_input(&a,"t u 185 305") && a.view==VIEW_PAUSE);
}
/* A tap chooses the pop-up's row under it, in every pop-up and theme; one off the rows does nothing. */
static void test_popup_touch(void) {
    for(int theme=0;theme<4;theme++) {
        char config[40],tap[24];
        int n=snprintf(config,sizeof config,"[IPOD]\nTHEME=%d\n",theme);
        ArcadeApp a;
        app_init(&a,42,0,0);
        arcade_theme_read(&a.theme,config,(unsigned)n,0,0,0);
        assert(app_launch(&a,ARCADE_SOLITAIRE) && !app_popup(&a).rows);
        assert(app_input(&a,"k u 170"));
        AppPopup p=app_popup(&a);
        assert(p.rows==4 && p.y>0 && p.y+p.h<SCREEN_H && p.top+4*POP_ROW<=p.y+p.h);
        snprintf(tap,sizeof tap,"t u 187 %d",p.y+POP_ROW/2); /* the title */
        assert(!app_input(&a,tap) && a.view==VIEW_PAUSE);
        snprintf(tap,sizeof tap,"t u %d %d",POP_X-1,p.top+1);
        assert(!app_input(&a,tap) && a.view==VIEW_PAUSE);
        snprintf(tap,sizeof tap,"t u 187 %d",p.top+POP_ROW-1); /* Resume */
        assert(app_input(&a,tap) && a.view==VIEW_PLAY);
        assert(app_input(&a,"t u 25 53") && a.solitaire.len[WASTE]==1);
        assert(app_input(&a,"k u 171"));
        p=app_popup(&a);
        assert(p.rows==2);
        snprintf(tap,sizeof tap,"t u 187 %d",p.top); /* Cancel */
        assert(app_input(&a,tap) && a.view==VIEW_PLAY && !a.solitaire_confirm && a.solitaire.len[WASTE]==1);
        assert(app_input(&a,"k u 171"));
        snprintf(tap,sizeof tap,"t u 187 %d",p.top+POP_ROW); /* New Game */
        assert(app_input(&a,tap) && !a.solitaire_confirm && a.solitaire.len[WASTE]==0);
        assert(app_input(&a,"k u 170"));
        p=app_popup(&a);
        snprintf(tap,sizeof tap,"t u 187 %d",p.top+4*POP_ROW-1); /* Exit */
        assert(app_input(&a,tap) && a.quit);
    }
}

static void test_orbit(void) {
    ArcadeApp a;app_init(&a,42,0,0);
    assert(app_launch(&a,ARCADE_ORBIT)&&a.orbit.ready&&!app_animated(&a));
    assert(app_input(&a,"k u 223")&&a.orbit.mode==ORBIT_HEXAGON);
    assert(app_input(&a,"k u 218")&&!a.orbit.ready);
    assert(app_input(&a,"w -50")&&a.orbit.angle==0);
    assert(app_input(&a,"k u 170")&&a.view==VIEW_PAUSE);
    assert(!app_tick(&a,100)&&a.orbit.time_ms==0);
    assert(app_input(&a,"k u 218")&&a.view==VIEW_PLAY);
    a.orbit.count=1;
    a.orbit.rings[0]=(OrbitRing){.radius_mpx=ORBIT_RADIUS*1000,.gap=512,.half=120};
    assert(app_tick(&a,10)&&a.view==VIEW_OVER&&a.best_orbit[ORBIT_HEXAGON]==10);
    assert(app_input(&a,"k u 218")&&a.view==VIEW_PLAY&&!a.orbit.ready);
    assert(a.orbit.mode==ORBIT_HEXAGON&&a.orbit.time_ms==0);
    Q2Orbit o;orbit_init(&o,42,ORBIT_CLASSIC,0);
    assert(orbit_gap(1010,10)==24);
    o.count=1;o.rings[0]=(OrbitRing){.radius_mpx=ORBIT_RADIUS*1000,.gap=o.angle,.half=120};
    for(int i=0;i<20;i++)orbit_step(&o,10);
    assert(!o.ended&&o.passed==1&&o.combo==1&&o.flash_ms>0);
    OrbitRing twin={.gap=40,.half=100,.twin=1};
    assert(orbit_open(&twin,40,28)&&orbit_open(&twin,552,28)&&!orbit_open(&twin,296,28));
    orbit_init(&o,42,ORBIT_ZEN,0);
    o.count=1;o.rings[0]=(OrbitRing){.radius_mpx=90000,.gap=0,.half=100,.spin=100};
    orbit_step(&o,100);assert(o.rings[0].gap==10);
    orbit_init(&o,42,ORBIT_ZEN,0);
    o.count=1;o.rings[0]=(OrbitRing){.radius_mpx=ORBIT_RADIUS*1000,.gap=0,.half=100};
    orbit_step(&o,100);assert(!o.ended);
    for(int i=0;i<500;i++)orbit_step(&o,100);
    assert(o.count<=ORBIT_CAP&&o.passed>10&&orbit_level(&o)>=5);
    /* Competitive runs begin slowly and only unlock patterns over time. */
    orbit_init(&o,42,ORBIT_CLASSIC,0);
    orbit_step(&o,80);
    assert(o.count==1&&o.next_ms==1250u&&o.rings[0].half==156&&o.pattern==ORBIT_SWEEP);
    int radius=o.rings[0].radius_mpx;
    orbit_step(&o,100);
    assert(radius-o.rings[0].radius_mpx==6200);
    /* Only Sweep before 8 s. */
    o.time_ms=7000;
    for(int i=0;i<12;i++){o.count=0;o.next_ms=1;o.spawn_ms=0;orbit_step(&o,1);assert(o.pattern==ORBIT_SWEEP);}
    /* After 32 s every pattern is mixed in short runs of 2-4, never the same twice in a row. */
    o.time_ms=45000;unsigned mixed=0;int prev=-1,len=0,runs=0;
    for(int i=0;i<400;i++){
        o.count=0;o.next_ms=1;o.spawn_ms=0;o.time_ms=45000;orbit_step(&o,1);
        mixed|=1u<<(unsigned)o.pattern;
        if(o.step==1){if(prev>=0){assert(len>=2&&len<=4);++runs;}assert(o.pattern!=prev);prev=o.pattern;len=0;}
        ++len;
        assert(o.rings[0].half>=80&&o.next_ms<1250u);
        if(o.pattern==ORBIT_BURST)assert(o.next_ms==1250u-45u*5u-120u);
    }
    assert(mixed==31u&&runs>80);
    radius=o.rings[0].radius_mpx;
    orbit_step(&o,100);
    assert(radius-o.rings[0].radius_mpx==8900);
    /* A seeded practice run cycles through every non-rush pattern. */
    orbit_init(&o,42,ORBIT_ZEN,0);unsigned seen=0;
    for(int i=0;i<300;i++){orbit_step(&o,100);seen|=1u<<(unsigned)o.pattern;}
    assert((seen&15u)==15u);
}
static void test_tempest(void) {
    ArcadeApp a;app_init(&a,42,0,0);
    assert(app_launch(&a,ARCADE_TEMPEST)&&a.tempest.ready&&!app_animated(&a));
    assert(app_input(&a,"k u 218")&&app_animated(&a));
    assert(!app_input(&a,"w -8"));
    assert(app_input(&a,"w -8")&&a.tempest.lane==1);
    assert(app_input(&a,"k d 218")&&a.tempest.held);
    assert(!app_input(&a,"k u 218")&&!a.tempest.held);
    assert(app_input(&a,"k u 170")&&a.view==VIEW_PAUSE);
    assert(!app_tick(&a,100));
    assert(app_input(&a,"k u 218")&&a.view==VIEW_PLAY);
    a.tempest.enemies[0]=(TempestEnemy){.lane=1,.depth=990,.active=1};
    assert(app_tick(&a,10)&&a.tempest.score==100&&a.best_tempest==100);
    assert(!a.tempest.enemies[0].active);
    a.tempest.lives=1;
    a.tempest.enemies[0]=(TempestEnemy){.lane=1,.depth=1000,.active=1};
    assert(app_tick(&a,10)&&a.view==VIEW_OVER);
    assert(app_input(&a,"k u 218")&&a.view==VIEW_PLAY&&a.tempest.lives==3);
    assert(a.best_tempest==100);
    Q2Tempest g;tempest_init(&g,1,0);
    assert(tempest_move(&g,16,50)&&g.lane==11);
    assert(tempest_move(&g,-16,50)&&g.lane==0);
    assert(tempest_shift(&g,-1)&&g.lane==11);
    g.remaining=0;
    tempest_step(&g,10);assert(g.intermission_ms==1200);
    for(int i=0;i<12;i++)tempest_step(&g,100);
    assert(g.wave==2&&g.remaining>0&&!g.intermission_ms);
    tempest_init(&g,9,0);g.held=1;
    for(int i=0;i<2000&&!g.ended;i++){
        (void)tempest_move(&g,-2,50);tempest_step(&g,10);
        assert(g.lane>=0&&g.lane<TEMPEST_LANES&&g.lives<=3);
    }
}
static void test_burrow_mazes(void) {
    for(int m=0;m<BUR_MAZES;m++){
        Q2Burrow g;bur_init(&g,1,0);
        g.level=(unsigned)(m?m:BUR_MAZES);g.phase=BUR_CLEARED;g.phase_ms=10;
        bur_step(&g,10);
        assert(g.maze==m&&g.phase==BUR_READY&&g.seeds_left>150);
        int queue[BUR_ROWS*BUR_COLS],seen[BUR_ROWS*BUR_COLS]={0},head=0,tail=0,open=0,caps=0,holes=0;
        queue[tail++]=g.start_r*BUR_COLS+g.start_c;seen[queue[0]]=1;
        while(head<tail){
            int c=queue[head]%BUR_COLS,r=queue[head]/BUR_COLS,ways=0;++head;
            for(int d=0;d<4;d++){
                int nc=(c+bur_step_c(d)+BUR_COLS)%BUR_COLS,nr=r+bur_step_r(d);
                if(!bur_open(m,nc,nr))continue;
                ++ways;
                if(!seen[nr*BUR_COLS+nc]){seen[nr*BUR_COLS+nc]=1;queue[tail++]=nr*BUR_COLS+nc;}
            }
            assert(ways>=2); /* no dead ends */
        }
        for(int r=0;r<BUR_ROWS;r++)for(int c=0;c<BUR_COLS;c++){
            assert(bur_open(m,c,r)==bur_open(m,BUR_COLS-1-c,r));
            open+=bur_open(m,c,r);caps+=g.food[r][c]==BUR_GLOWCAP;
            assert(!g.food[r][c]||bur_open(m,c,r));
        }
        for(int i=0;i<BUR_BEETLES;i++)holes+=g.beetles[i].hole_r>0&&bur_open(m,g.beetles[i].hole_c,g.beetles[i].hole_r);
        assert(tail==open&&caps==4&&holes==4); /* all of it can be reached */
    }
}
static void test_burrow(void) {
    ArcadeApp a;app_init(&a,42,0,0);
    assert(app_launch(&a,ARCADE_BURROW)&&a.burrow.phase==BUR_TITLE&&!app_animated(&a));
    assert(!app_input(&a,"k d 218")&&app_input(&a,"k u 218")&&a.burrow.phase==BUR_READY&&app_animated(&a));
    Q2Burrow *g=&a.burrow;
    /* The wheel: half a step does nothing, a whole one turns once, and it goes back. */
    g->mole.dir=g->wish=BUR_RIGHT;
    assert(!app_input(&a,"w -12")&&app_input(&a,"w -12")&&g->wish==BUR_DOWN);
    assert(app_input(&a,"w 200")&&g->wish==BUR_RIGHT);
    assert(!app_input(&a,"w 12"));
    for(int i=0;i<30;i++)bur_step(g,10);
    assert(!app_input(&a,"w 12")); /* old travel is forgotten */
    /* The buttons act on the press, a swipe on the move, a tap on the release. */
    assert(app_input(&a,"k d 223")&&g->wish==BUR_DOWN&&!app_input(&a,"k u 223"));
    assert(app_input(&a,"k d 222")&&g->wish==BUR_RIGHT&&!app_input(&a,"k u 222"));
    assert(!app_input(&a,"t d 100 100")&&!app_input(&a,"t m 108 100"));
    assert(app_input(&a,"t m 100 80")&&g->wish==BUR_UP&&app_input(&a,"t m 70 82")&&g->wish==BUR_LEFT);
    assert(!app_input(&a,"t u 70 82")&&g->wish==BUR_LEFT);
    assert(!app_input(&a,"t d 340 230")&&app_input(&a,"t u 340 230")&&g->wish==BUR_RIGHT);
    /* Seeds, and the best only written between runs. */
    while(g->phase==BUR_READY)app_tick(&a,20);
    for(int i=0;i<100;i++){bur_steer(g,BUR_UP);app_tick(&a,20);}
    assert(g->score>=20&&g->score%10==0&&!a.best_burrow);
    /* A plug holds a beetle back, and the mole digs through it. */
    bur_init(g,5,0);g->phase=BUR_RUN;
    g->mole=(BurMover){5,1,BUR_RIGHT,0};g->wish=BUR_RIGHT;g->food[1][5]=BUR_NONE;
    assert(app_input(&a,"k d 218")&&g->charges==0&&g->plugs[0].ms&&g->plugs[0].c==4&&g->plugs[0].r==1);
    assert(!app_input(&a,"k d 218"));
    g->beetles[0].state=BEETLE_OUT;g->beetles[0].at=(BurMover){3,1,BUR_RIGHT,0};g->hunting=1;g->mood_ms=9000;
    bur_step(g,100);
    assert(g->beetles[0].at.dir==BUR_LEFT);
    assert(bur_steer(g,BUR_LEFT));
    for(int i=0;i<40&&g->plugs[0].ms;i++)bur_step(g,10);
    assert(!g->plugs[0].ms);
    /* A glowcap: the beetle turns, is worth points, and goes home. */
    bur_init(g,5,0);g->phase=BUR_RUN;
    g->mole=(BurMover){1,4,BUR_DOWN,0};g->wish=BUR_DOWN;
    g->beetles[0].state=BEETLE_OUT;g->beetles[0].at=(BurMover){1,8,BUR_UP,0};
    for(int i=0;i<25&&!g->glow_ms;i++)bur_step(g,10);
    assert(g->glow_ms&&g->beetles[0].scared);
    g->beetles[0].at=g->mole;
    unsigned before=g->score;
    bur_step(g,10);
    assert(g->score>=before+150&&g->beetles[0].state==BEETLE_HIDDEN&&g->phase==BUR_RUN);
    /* Caught without one: three lives, then the pop-up, and the best is kept. */
    for(int life=3;life>0;life--){
        g->phase=BUR_RUN;g->glow_ms=0;
        g->beetles[0].state=BEETLE_OUT;g->beetles[0].scared=0;g->beetles[0].at=g->mole;
        app_tick(&a,10);
        assert(g->phase==BUR_CAUGHT&&(int)g->lives==life);
        for(int i=0;i<16;i++)app_tick(&a,100);
    }
    assert(a.view==VIEW_OVER&&g->score&&a.best_burrow==g->score);
    assert(app_input(&a,"k u 218")&&a.view==VIEW_PLAY&&a.burrow.phase==BUR_READY&&a.burrow.lives==3);
    assert(app_input(&a,"k u 170")&&a.view==VIEW_PAUSE&&!app_tick(&a,100));
    /* Clearing the garden brings the next one. */
    a.view=VIEW_PLAY;g->phase=BUR_RUN;
    for(int r=0;r<BUR_ROWS;r++)for(int c=0;c<BUR_COLS;c++)g->food[r][c]=BUR_NONE;
    g->mole=(BurMover){3,1,BUR_RIGHT,0};g->wish=BUR_RIGHT;g->food[1][4]=BUR_SEED;g->seeds_left=1;
    for(int i=0;i<60;i++)app_tick(&a,100);
    assert(g->level==2&&g->maze==1&&g->seeds_left>150);
    /* Anything may be pressed: nothing leaves the tunnels. */
    bur_init(g,77,0);
    unsigned r=9;
    for(int i=0;i<200000;i++){
        r=r*1664525u+1013904223u;
        if(i%20==0)bur_steer(g,(int)(r>>9&3));
        if((r>>12)%300==0)bur_plug(g);
        bur_step(g,10);
        assert(bur_open(g->maze,g->mole.c,g->mole.r)&&g->mole.p>=0&&g->mole.p<BUR_UNIT);
        for(int k=0;k<BUR_BEETLES;k++)assert(bur_open(g->maze,g->beetles[k].at.c,g->beetles[k].at.r));
        if(g->ended)bur_init(g,r,0);
    }
}
static void test_mahjong(void) {
    ArcadeApp a;app_init(&a,42,0,0);
    assert(app_launch(&a,ARCADE_MAHJONG)&&mj_remaining(&a.mahjong.mj_game)==64);
    a.mahjong_dirty=0;
    int old=a.mahjong.cursor;
    assert(!app_input(&a,"w -27"));
    assert(app_input(&a,"w -1")&&a.mahjong.cursor!=old);
    assert(app_input(&a,"k u 170")&&a.mahjong.mj_mode==MJ_MENU);
    assert(!app_input(&a,"w -27"));
    assert(app_input(&a,"w -1")&&a.mahjong.choice==1);
    assert(app_input(&a,"k u 218")&&a.mahjong.hint>=0);
    assert(app_input(&a,"k u 218")&&a.mahjong_dirty&&mj_remaining(&a.mahjong.mj_game)==62);
    assert(app_launch(&a,ARCADE_MAHJONG)&&mj_remaining(&a.mahjong.mj_game)==62);
    assert(app_input(&a,"k u 170")&&app_input(&a,"k u 170")&&a.quit);
}
int main(void) {
    test_burrow_mazes();
    test_burrow();
    test_mahjong();
    test_tempest();
    test_orbit();
    test_solitaire_resume();
    test_popup_touch();
    test_music();
    test_originals();
    ArcadeApp pool;app_init(&pool,42,0,0);
    assert(app_launch(&pool,ARCADE_POOL));
    assert(app_input(&pool,"k d 218"));
    assert(app_tick(&pool,100));
    assert(app_input(&pool,"k u 218")&&pool.pool.moving);
    assert(app_input(&pool,"k u 170")&&pool.runner.status==Q2_GAME_PAUSED);
    assert(!app_tick(&pool,100));
    assert(app_input(&pool,"k u 218")&&pool.runner.status==Q2_GAME_RUNNING);
    assert(ARCADE_GAME_COUNT-ARCADE_SUDOKU==16);
    test_wheel_sensitivity();
    test_launcher();test_blocks();test_breakout();test_handheld();test_asteroids();test_asteroids();
    puts("Q2 Arcade card-app input and game integration tests passed");
    return 0;
}
