/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "app.h"
enum { BACK=170,PLAY=171,PREV=172,NEXT=173,CENTER=218,LEFT=222,RIGHT=223 };
void crush_init(CrushApp *a,unsigned seed,unsigned best) {
    *a=(CrushApp){0};a->accent=0x9e80ff;crush_game_init(&a->game,seed,best);a->drag=-1;
}
static int value(const char **p) {
    while(**p==' ')++*p;
    int sign=1;
    if(**p=='-')sign=-1,++*p;
    if(**p<'0'||**p>'9')return 1000000;
    int n=0;while(**p>='0'&&**p<='9'&&n<100000)n=n*10+*(*p)++-'0';
    return n*sign;
}
static int swap_start(CrushApp *a,int from,int to) {
    int dx=from%CRUSH_COLS-to%CRUSH_COLS,dy=from/CRUSH_COLS-to/CRUSH_COLS;
    if(from<0||to<0||from>=CRUSH_CELLS||to>=CRUSH_CELLS||dx*dx+dy*dy!=1)return 0;
    a->swap_a=from;a->swap_b=to;a->animation=1;a->animation_ms=0;
    a->game.sound=4; /* swap-start tick */
    a->game.selected=-1;return 1;
}
int crush_tick(CrushApp *a,unsigned elapsed) {
    if(!a->animation||a->game.paused)return 0;
    a->animation_ms+=elapsed;
    unsigned duration=a->animation==1?180:140;
    if(a->animation_ms>=duration) {
        a->animation_ms=0;
        if(a->animation==1 && !crush_game_swap(&a->game,a->swap_a,a->swap_b))
            a->animation=2;
        else a->animation=0;
    }
    return 1;
}
static int grid_pos(int x,int y) {
    if(x<CRUSH_GRID_X||x>=CRUSH_GRID_X+CRUSH_COLS*CRUSH_PITCH||y<CRUSH_GRID_Y||y>=CRUSH_GRID_Y+CRUSH_ROWS*CRUSH_PITCH)return -1;
    return (y-CRUSH_GRID_Y)/CRUSH_PITCH*CRUSH_COLS+(x-CRUSH_GRID_X)/CRUSH_PITCH;
}
static int choose(CrushApp *a,int pos) {
    CrushGame *g=&a->game;
    if(g->paused)return 0;
    if(g->selected<0) {g->selected=pos;g->cursor=pos;g->sound=4;return 1;}
    if(g->selected==pos) {g->selected=-1;return 1;}
    int old=g->selected;
    if(swap_start(a,old,pos))return 1;
    g->selected=pos;g->cursor=pos;return 1;
}
int crush_input(CrushApp *a,const char *message) {
    if(!message || !message[0] || message[1]!=' ')return 0;
    CrushGame *g=&a->game;
    if(message[0]=='w') {
        if(a->animation||g->paused)return 0;
        const char *p=message+2;int delta=value(&p);
        if(delta>1000||delta< -1000)return 0;
        a->wheel_rem-=delta;
        int steps=a->wheel_rem/18;
        a->wheel_rem%=18;
        if(steps>12)steps=12;
        if(steps< -12)steps=-12;
        /* Full ring navigation, then wrap; every board tile is reachable. */
        if(steps)g->cursor=(g->cursor+steps%CRUSH_CELLS+CRUSH_CELLS)%CRUSH_CELLS;
        return steps!=0;
    }
    if(!message[2] || message[3]!=' ')return 0;
    const char *p=message+4;int x=value(&p);
    if(message[0]=='k' && message[2]=='u') {
        if(x==BACK) {
            a->animation=0;a->drag=-1;
            if(g->paused)g->quit=1;
            else g->paused=1;
            g->selected=-1;return 1;
        }
        if(a->animation)return 0;
        if(g->paused) {
            if(x==CENTER || x==PLAY) {g->paused=0;return 1;}
            return 0;
        }
        if(x==CENTER)return choose(a,g->cursor);
        if(x==LEFT||x==PREV)g->cursor=(g->cursor+CRUSH_CELLS-1)%CRUSH_CELLS;
        else if(x==RIGHT||x==NEXT)g->cursor=(g->cursor+1)%CRUSH_CELLS;
        else if(x==PLAY)g->selected=-1;
        else return 0;
        return 1;
    }
    if(message[0]=='t' && (message[2]=='d'||message[2]=='u')) {
        if(a->animation)return 0;
        int y=value(&p);
        if(x<0||x>=CRUSH_SCREEN_W||y<0||y>=CRUSH_SCREEN_H){a->drag=-1;return 0;}
        if(message[2]=='d') {
            a->drag=grid_pos(x,y);a->drag_x=x;a->drag_y=y;return 0;
        }
        int from=a->drag;a->drag=-1;
        if(a->animation)return 0;
        if(g->paused) {g->paused=0;return 1;}
        if(y<40) {g->paused=1;g->selected=-1;return 1;}
        int dx=x-a->drag_x,dy=y-a->drag_y;
        int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
        if(from>=0 && (ax>=12||ay>=12)) {
            int col=from%CRUSH_COLS,row=from/CRUSH_COLS;
            if(ax>ay)col+=dx>0?1:-1;else row+=dy>0?1:-1;
            if(col<0||col>=CRUSH_COLS||row<0||row>=CRUSH_ROWS)return 0;
            return swap_start(a,from,row*CRUSH_COLS+col);
        }
        int pos=grid_pos(x,y);
        if(pos>=0)return choose(a,pos);
    }
    return 0;
}
