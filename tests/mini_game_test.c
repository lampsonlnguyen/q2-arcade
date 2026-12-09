/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "mini_games.h"
#include <assert.h>
#include <stdio.h>
static int select_turn(Q2Mini *g){return mini_select(g);}
static void battle(void){
    Q2Mini g;mini_init(&g,MINI_BATTLE,42);
    assert(g.target==8&&g.lives==26);
    int count=0;for(int y=0;y<6;y++)for(int x=0;x<6;x++)count+=g.ships[y][x];
    assert(count==8);
    assert(select_turn(&g));assert(g.moves==1);
    assert(!select_turn(&g));assert(g.moves==1);
    /* Every ship has an ID, and an eventual sink can be identified. */
    for(int id=1;id<=4;id++){
        int found=0;
        for(int y=0;y<6;y++)for(int x=0;x<6;x++)if(g.ship_id[y][x]==id)found++;
        assert(found==g.ship_length[id-1]);
    }
}
static void sinking(void){
    Q2Mini g;mini_init(&g,MINI_BATTLE,42);
    /* All segments of one small ship must raise a SUNK event. */
    int last=-1;
    for(int y=0;y<6;y++)for(int x=0;x<6;x++)
        if(g.ship_id[y][x]==4)last=y*6+x;
    assert(last>=0);
    g.cursor=last;
    assert(select_turn(&g));
    assert(g.last_result==3&&g.ship_hits[3]==1);
    assert(!select_turn(&g)); /* duplicate shots cannot consume ammo */
}
static void minesweeper(void){
    Q2Mini g;mini_init(&g,MINI_MINES,7);
    assert(g.kind==MINI_MINES&&g.mine_total==10&&g.cursor==40&&!g.started);
    /* The timer does not run before the first reveal. */
    assert(mini_tick(&g)&&g.elapsed_s==0);
    /* The first reveal is always safe and starts the timer. */
    assert(mini_select(&g)&&g.started&&!g.finished&&g.revealed_count>0&&g.elapsed_s==1);
    assert(mini_tick(&g)&&g.elapsed_s==2);
    g.elapsed_s=999;assert(mini_tick(&g)&&g.elapsed_s==999); /* the counter stops at 999 */
    assert(g.boom==-1&&g.cols==9&&g.rows==9);
    /* Flag a hidden cell, try to reveal it while flagged, then unflag it. */
    int hidden=-1;
    for(int i=0;i<81;i++)if(!g.revealed[i/9][i%9]){hidden=i;break;}
    assert(hidden>=0);
    g.cursor=hidden;
    assert(mini_flag(&g)&&g.flags_placed==1&&g.flagged[hidden/9][hidden%9]==1);
    assert(!mini_select(&g));
    /* Flag, question mark, nothing; a question mark can still be uncovered. */
    assert(mini_flag(&g)&&g.flags_placed==0&&g.flagged[hidden/9][hidden%9]==2);
    assert(mini_flag(&g)&&g.flags_placed==0&&!g.flagged[hidden/9][hidden%9]);
    /* Hitting a mine ends the game as a loss; no moves after game over. */
    int mine=-1;
    for(int i=0;i<81;i++)if(g.mines[i/9][i%9]){mine=i;break;}
    assert(mine>=0);
    g.cursor=mine;
    assert(mini_select(&g)&&g.finished&&g.outcome==3&&!g.won&&g.boom==mine);
    assert(!mini_select(&g)&&!mini_flag(&g));
    /* Winning: reveal every safe cell. */
    mini_init(&g,MINI_MINES,7);
    (void)mini_select(&g); /* place mines with a safe start */
    for(int i=0;i<81;i++){
        if(g.mines[i/9][i%9]||g.revealed[i/9][i%9])continue;
        g.cursor=i;(void)mini_select(&g);
    }
    assert(g.finished&&g.won&&g.outcome==1);
    assert(g.revealed_count==71&&g.flags_placed==10); /* a cleared board flags its mines */
    /* Flood fill: a zero cell uncovers its whole region at once. */
    mini_init(&g,MINI_MINES,7);
    (void)mini_select(&g);
    int zero=-1;
    for(int i=0;i<81;i++)
        if(!g.mines[i/9][i%9]&&g.adj[i/9][i%9]==0&&!g.revealed[i/9][i%9]){zero=i;break;}
    if(zero>=0){
        int before=g.revealed_count;
        g.cursor=zero;assert(mini_select(&g));
        assert(g.revealed_count>before+1);
    }
    /* Like Windows, flags may outnumber the mines: the counter goes negative. */
    mini_init(&g,MINI_MINES,7);
    (void)mini_select(&g);
    int flagged=0;
    for(int i=0;i<81&&flagged<12;i++){
        if(g.revealed[i/9][i%9])continue;
        g.cursor=i;if(mini_flag(&g))flagged++;
    }
    assert(g.flags_placed==12&&g.mine_total-g.flags_placed==-2);
    /* Chording: Centre on a number with its flags placed uncovers the rest. */
    for(int seed=1;seed<60;seed++){
        mini_init(&g,MINI_MINES,(uint32_t)seed);
        (void)mini_select(&g);
        int target=-1;
        for(int i=0;i<81&&target<0;i++){
            int x=i%9,y=i/9,hidden=0;
            if(!g.revealed[y][x]||!g.adj[y][x])continue;
            for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
                int nx=x+dx,ny=y+dy;
                if(nx>=0&&nx<9&&ny>=0&&ny<9&&!g.revealed[ny][nx]&&!g.mines[ny][nx])hidden=1;
            }
            if(hidden)target=i;
        }
        if(target<0)continue;
        int x=target%9,y=target/9;
        g.cursor=target;assert(!mini_select(&g)); /* flags not placed yet: nothing */
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
            int nx=x+dx,ny=y+dy;
            if(nx>=0&&nx<9&&ny>=0&&ny<9&&g.mines[ny][nx]){g.cursor=ny*9+nx;assert(mini_flag(&g));}
        }
        int before=g.revealed_count;
        g.cursor=target;assert(mini_select(&g)&&g.revealed_count>before&&!(g.finished&&!g.won));
        /* A wrong flag makes a chord hit a mine. */
        mini_init(&g,MINI_MINES,(uint32_t)seed);(void)mini_select(&g);
        int safe=-1,bomb=-1;
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
            int nx=x+dx,ny=y+dy;
            if(nx<0||nx>=9||ny<0||ny>=9||g.revealed[ny][nx])continue;
            if(g.mines[ny][nx])bomb=ny*9+nx;else if(safe<0)safe=ny*9+nx;
        }
        if(g.adj[y][x]!=1||safe<0)continue;
        g.cursor=safe;assert(mini_flag(&g));
        g.cursor=target;assert(mini_select(&g)&&g.finished&&!g.won&&g.boom==bomb);
        break;
    }
    /* Intermediate and Expert, and Expert's scrolling window. */
    mini_init(&g,MINI_MINES,9);
    mini_mines_level(&g,MS_EXPERT);
    assert(g.cols==30&&g.rows==16&&g.mine_total==99&&g.cursor==8*30+15);
    (void)mini_select(&g);assert(g.started&&!g.finished);
    for(int i=0;i<30;i++){(void)mini_move(&g,1);int x=g.cursor%30;assert(x>=g.view&&x<g.view+MINI_MS_VIEW_COLS);}
    int row=g.cursor/30,col=g.cursor%30;
    assert(mini_move_row(&g,-9)&&g.cursor/30==(row+7)%16&&g.cursor%30==col);
    mini_init(&g,MINI_MINES,9);mini_mines_level(&g,MS_INTERMEDIATE);
    assert(g.cols==16&&g.rows==16&&g.mine_total==40&&g.view==0);
    g.cursor=0;assert(mini_move_row(&g,-1)&&g.cursor==15*16);
    (void)mini_select(&g);
    int mines=0;for(int i=0;i<256;i++)mines+=g.mines[i/16][i%16];
    assert(mines==40);
}
int main(void){
    battle();sinking();minesweeper();
    puts("Handheld mini-game tests passed");
    return 0;
}
