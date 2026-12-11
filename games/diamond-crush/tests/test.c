/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
static void swipe(int dx,int dy) {
    CrushApp a;crush_init(&a,42,0);
    int from=2*CRUSH_COLS+3,to=from+dy*CRUSH_COLS+dx;
    CrushGame probe=a.game;int valid=crush_game_swap(&probe,from,to);
    uint8_t before[CRUSH_ROWS][CRUSH_COLS];memcpy(before,a.game.cell,sizeof before);
    char msg[64];int x=CRUSH_GRID_X+3*CRUSH_PITCH+18,y=CRUSH_GRID_Y+2*CRUSH_PITCH+18;
    snprintf(msg,sizeof msg,"t d %d %d",x,y);crush_input(&a,msg);
    snprintf(msg,sizeof msg,"t u %d %d",x+dx*25,y+dy*25);
    assert(crush_input(&a,msg));assert(a.animation==1);
    assert(a.swap_a==from&&a.swap_b==to);
    crush_tick(&a,90);assert(a.animation==1);
    crush_tick(&a,90);
    if(valid){assert(!a.animation);assert(a.game.swaps==1);}
    else {assert(a.animation==2);crush_tick(&a,140);assert(!a.animation);
          assert(!memcmp(before,a.game.cell,sizeof before));}
    assert(!crush_game_has_matches(&a.game));assert(crush_game_has_move(&a.game));
}
int main(void){
    swipe(1,0);swipe(-1,0);swipe(0,1);swipe(0,-1);
    assert(CRUSH_COLS==8 && CRUSH_ROWS==5 && CRUSH_CELLS==40);
    assert(CRUSH_GRID_X>=0 && CRUSH_GRID_X+CRUSH_COLS*CRUSH_PITCH<=CRUSH_SCREEN_W);
    assert(CRUSH_GRID_Y+CRUSH_ROWS*CRUSH_PITCH<=CRUSH_SCREEN_H);
    CrushApp a;crush_init(&a,1234,0);
    assert(!crush_game_has_matches(&a.game));
    assert(crush_game_has_move(&a.game));
    for(unsigned i=1;i<200;i++){
        CrushGame g;crush_game_init(&g,i,0);
        assert(!crush_game_has_matches(&g));
        assert(crush_game_has_move(&g));
    }
    assert(crush_input(&a,"w -18"));
    assert(a.game.cursor==(CRUSH_ROWS/2)*CRUSH_COLS+CRUSH_COLS/2+1);
    assert(crush_input(&a,"k u 218"));
    assert(a.game.selected==(CRUSH_ROWS/2)*CRUSH_COLS+CRUSH_COLS/2+1);
    assert(a.game.sound==4); /* selection sound requested */
    assert(crush_input(&a,"k u 170"));
    assert(a.game.paused);
    assert(crush_input(&a,"k u 218"));
    assert(!a.game.paused);
    unsigned ok=0;
    for(int y=0;y<CRUSH_ROWS;y++)for(int x=0;x<CRUSH_COLS;x++){
        int cell=y*CRUSH_COLS+x;
        if(x<CRUSH_COLS-1){CrushGame g=a.game;if(crush_game_swap(&g,cell,cell+1)){ok=1;assert(g.sound==2||g.sound==3);assert(!crush_game_has_matches(&g));assert(crush_game_has_move(&g));}}
        if(y<CRUSH_ROWS-1){CrushGame g=a.game;if(crush_game_swap(&g,cell,cell+CRUSH_COLS)){ok=1;assert(!crush_game_has_matches(&g));assert(crush_game_has_move(&g));}}
    }
    assert(ok);
    crush_init(&a,5,0);
    char msg[64];
    snprintf(msg,sizeof msg,"t d %d %d",CRUSH_GRID_X+18,CRUSH_GRID_Y+18);crush_input(&a,msg);
    snprintf(msg,sizeof msg,"t u %d %d",CRUSH_GRID_X-10,CRUSH_GRID_Y+18);crush_input(&a,msg);
    assert(!a.animation);
    a.game.cursor=CRUSH_CELLS-1;crush_input(&a,"w -18");assert(a.game.cursor==0);
    puts("Diamond Crush core and controls passed");
    return 0;
}
