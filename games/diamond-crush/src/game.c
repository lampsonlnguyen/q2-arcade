/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "game.h"
static unsigned rnd(CrushGame *g) {
    g->seed ^= g->seed << 13;
    g->seed ^= g->seed >> 17;
    g->seed ^= g->seed << 5;
    return g->seed;
}
static void exchange(CrushGame *g,int a,int b) {
    uint8_t t=g->cell[a/CRUSH_COLS][a%CRUSH_COLS];
    g->cell[a/CRUSH_COLS][a%CRUSH_COLS]=g->cell[b/CRUSH_COLS][b%CRUSH_COLS];
    g->cell[b/CRUSH_COLS][b%CRUSH_COLS]=t;
}
static int marks(const CrushGame *g,uint8_t mark[CRUSH_ROWS][CRUSH_COLS]) {
    int count=0;
    for(int y=0;y<CRUSH_ROWS;y++) for(int x=0;x<CRUSH_COLS;x++) mark[y][x]=0;
    for(int y=0;y<CRUSH_ROWS;y++) for(int x=0;x<CRUSH_COLS;) {
        int end=x+1;
        while(end<CRUSH_COLS && g->cell[y][end]==g->cell[y][x]) end++;
        if(end-x>=3) for(int k=x;k<end;k++) mark[y][k]=1;
        x=end;
    }
    for(int x=0;x<CRUSH_COLS;x++) for(int y=0;y<CRUSH_ROWS;) {
        int end=y+1;
        while(end<CRUSH_ROWS && g->cell[end][x]==g->cell[y][x]) end++;
        if(end-y>=3) for(int k=y;k<end;k++) mark[k][x]=1;
        y=end;
    }
    for(int y=0;y<CRUSH_ROWS;y++) for(int x=0;x<CRUSH_COLS;x++) count+=mark[y][x];
    return count;
}
int crush_game_has_matches(const CrushGame *g) {
    uint8_t mark[CRUSH_ROWS][CRUSH_COLS]; return marks(g,mark)>0;
}
int crush_game_has_move(const CrushGame *g) {
    CrushGame t=*g;
    for(int y=0;y<CRUSH_ROWS;y++) for(int x=0;x<CRUSH_COLS;x++) {
        int a=y*CRUSH_COLS+x;
        if(x+1<CRUSH_COLS) {exchange(&t,a,a+1);
            if(crush_game_has_matches(&t)) return 1;
            exchange(&t,a,a+1);}
        if(y+1<CRUSH_ROWS) {exchange(&t,a,a+CRUSH_COLS);
            if(crush_game_has_matches(&t)) return 1;
            exchange(&t,a,a+CRUSH_COLS);}
    }
    return 0;
}
void crush_game_shuffle(CrushGame *g) {
    /* Build with no initial matches; regenerate until at least one legal swap.
       Cap attempts to avoid an unbounded startup loop on a broken RNG. */
    for(int attempt=0;attempt<10000;attempt++) {
        for(int y=0;y<CRUSH_ROWS;y++) for(int x=0;x<CRUSH_COLS;x++) {
            unsigned v=rnd(g)%CRUSH_TYPES;
            for(int tries=0;tries<CRUSH_TYPES;tries++,v=(v+1)%CRUSH_TYPES) {
                if(x>=2 && g->cell[y][x-1]==v && g->cell[y][x-2]==v) continue;
                if(y>=2 && g->cell[y-1][x]==v && g->cell[y-2][x]==v) continue;
                break;
            }
            g->cell[y][x]=(uint8_t)v;
        }
        if(crush_game_has_move(g)) return;
    }
    /* The fallback board is always legal: swapping the centre pair
       produces a horizontal triple of diamonds. */
    for(int y=0;y<CRUSH_ROWS;y++) for(int x=0;x<CRUSH_COLS;x++)
        g->cell[y][x]=(uint8_t)((x+2*y)%CRUSH_TYPES);
    g->cell[2][1]=1;g->cell[2][2]=2;g->cell[2][3]=1;g->cell[3][2]=1;
}
void crush_game_init(CrushGame *g,uint32_t seed,uint32_t best) {
    *g=(CrushGame){0};g->seed=seed?seed:0x1234abcd;
    g->best=best;g->selected=-1;g->cursor=(CRUSH_ROWS/2)*CRUSH_COLS+CRUSH_COLS/2;crush_game_shuffle(g);
}
int crush_game_swap(CrushGame *g,int a,int b) {
    if(g->paused || a<0 || b<0 || a>=CRUSH_CELLS || b>=CRUSH_CELLS ||
       (a/CRUSH_COLS==b/CRUSH_COLS ? (a-b!=1 && b-a!=1) :
        (a%CRUSH_COLS!=b%CRUSH_COLS || (a-b!=CRUSH_COLS && b-a!=CRUSH_COLS)))) return 0;
    exchange(g,a,b);
    if(!crush_game_has_matches(g)) {
        exchange(g,a,b);g->sound=1;return 0;
    }
    ++g->swaps;
    int chain=0;
    uint8_t mark[CRUSH_ROWS][CRUSH_COLS];
    while(chain<256) {
        int n=marks(g,mark);
        if(!n) break;
        chain++;
        g->score+=(uint32_t)n*10u*(unsigned)(chain<8?chain:8);
        for(int x=0;x<CRUSH_COLS;x++) {
            int write=CRUSH_ROWS-1;
            for(int y=CRUSH_ROWS-1;y>=0;y--)
                if(!mark[y][x]) g->cell[write--][x]=g->cell[y][x];
            while(write>=0) g->cell[write--][x]=(uint8_t)(rnd(g)%CRUSH_TYPES);
        }
    }
    if(g->score>g->best)g->best=g->score;
    if(!crush_game_has_move(g) || crush_game_has_matches(g)) crush_game_shuffle(g);
    g->selected=-1;g->cursor=b;g->sound=chain>1?3:2;
    return 1;
}
