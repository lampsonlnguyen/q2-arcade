/* SPDX-License-Identifier: GPL-3.0-or-later
 * Battleship: randomized non-overlapping ships, hits, misses, sunk status
 * (sehundpark/battleship reference). All game code reimplemented for Q2.
 * Minesweeper: Beginner, Intermediate and Expert boards, safe first reveal,
 * flood-fill uncover, chording, flags and marks, mine counter and timer (Rockbox apps/plugins/minesweeper.c
 * reference). All game code reimplemented for Q2.
 */
#include "mini_games.h"
static void zero(void *p,unsigned n){unsigned char *b=p;while(n--)*b++=0;}
static uint32_t rnd(Q2Mini *g){
    uint32_t x=g->rng;
    x^=x<<13;x^=x>>17;x^=x<<5;
    return g->rng=x?x:0x12345678u;
}
static void battle_place(Q2Mini *g){
    static const uint8_t size[4]={3,2,2,1};
    for(int id=0;id<4;id++){
        g->ship_length[id]=size[id];
        int placed=0;
        for(int tries=0;tries<500&&!placed;tries++){
            int vertical=(int)(rnd(g)&1u);
            int x=(int)(rnd(g)%6u),y=(int)(rnd(g)%6u);
            int ok=1;
            for(int k=0;k<size[id];k++){
                int xx=x+(vertical?0:k),yy=y+(vertical?k:0);
                if(xx>=6||yy>=6||g->ship_id[yy][xx]){ok=0;break;}
            }
            if(!ok)continue;
            for(int k=0;k<size[id];k++){
                int xx=x+(vertical?0:k),yy=y+(vertical?k:0);
                g->ship_id[yy][xx]=(uint8_t)(id+1);
                g->ships[yy][xx]=1;
            }
            g->target+=size[id];placed=1;
        }
        /* A bounded fallback guarantees fleet completion on any RNG. */
        if(!placed){
            for(int y=0;y<6&&!placed;y++)
                for(int x=0;x<=6-size[id]&&!placed;x++){
                    int ok=1;
                    for(int k=0;k<size[id];k++)if(g->ship_id[y][x+k])ok=0;
                    if(!ok)continue;
                    for(int k=0;k<size[id];k++){
                        g->ship_id[y][x+k]=(uint8_t)(id+1);g->ships[y][x+k]=1;
                    }
                    g->target+=size[id];placed=1;
                }
        }
    }
}
/* Minesweeper: mines are placed on the first reveal, never on or adjacent
 * to the clicked cell, so the first move always opens an area. Adjacent
 * counts are computed once at placement; uncovering a zero-count cell
 * flood-fills its neighbours with a bounded explicit stack. Centre on an
 * uncovered number whose flags are all placed "chords": it uncovers the
 * rest of its neighbours, as a middle click does in Windows. */
int mini_mines_level_info(int level,int *cols,int *rows){
    static const int c[MS_LEVELS]={9,16,30},r[MS_LEVELS]={9,16,16},m[MS_LEVELS]={10,40,99};
    if(level<0||level>=MS_LEVELS)level=0;
    if(cols)*cols=c[level];
    if(rows)*rows=r[level];
    return m[level];
}
static int ms_inside(const Q2Mini *g,int x,int y){return x>=0&&x<g->cols&&y>=0&&y<g->rows;}
static void ms_follow(Q2Mini *g){
    int x=g->cursor%g->cols;
    if(g->cols<=MINI_MS_VIEW_COLS){g->view=0;return;}
    if(x<g->view+1)g->view=x-1;
    if(x>g->view+MINI_MS_VIEW_COLS-2)g->view=x-MINI_MS_VIEW_COLS+2;
    if(g->view<0)g->view=0;
    if(g->view>g->cols-MINI_MS_VIEW_COLS)g->view=g->cols-MINI_MS_VIEW_COLS;
}
void mini_mines_level(Q2Mini *g,int level){
    uint32_t rng=g->rng;int ready=g->ready;
    zero(g,sizeof *g);
    g->kind=MINI_MINES;g->rng=rng?rng:1;g->ready=ready;
    g->level=level>=0&&level<MS_LEVELS?level:0;
    g->mine_total=mini_mines_level_info(g->level,&g->cols,&g->rows);
    g->cursor=(g->rows/2)*g->cols+g->cols/2;
    g->boom=-1;
    ms_follow(g);
}
static void ms_place(Q2Mini *g,int safe_x,int safe_y){
    int placed=0;
    while(placed<g->mine_total){
        int x=(int)(rnd(g)%(uint32_t)g->cols),y=(int)(rnd(g)%(uint32_t)g->rows);
        if(g->mines[y][x])continue;
        if(x>=safe_x-1&&x<=safe_x+1&&y>=safe_y-1&&y<=safe_y+1)continue;
        g->mines[y][x]=1;placed++;
    }
    for(int y=0;y<g->rows;y++)for(int x=0;x<g->cols;x++){
        int n=0;
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
            if(!dx&&!dy)continue;
            int nx=x+dx,ny=y+dy;
            if(ms_inside(g,nx,ny))n+=g->mines[ny][nx];
        }
        g->adj[y][x]=(uint8_t)n;
    }
    g->started=1;g->elapsed_s=1;
}
static void ms_reveal(Q2Mini *g,int x,int y){
    /* Explicit stack: a cell is uncovered as it is pushed, so each is pushed
     * at most once and the stack never exceeds the board. */
    enum{CAP=MINI_MS_MAX_ROWS*MINI_MS_MAX_COLS};
    static int16_t stack[CAP][2];
    int top=0;
    if(!ms_inside(g,x,y)||g->revealed[y][x]||g->flagged[y][x]==1)return;
    g->revealed[y][x]=1;g->flagged[y][x]=0;g->revealed_count++;
    stack[top][0]=(int16_t)x;stack[top][1]=(int16_t)y;top++;
    while(top){
        --top;
        int cx=stack[top][0],cy=stack[top][1];
        if(g->adj[cy][cx])continue;
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
            int nx=cx+dx,ny=cy+dy;
            if((!dx&&!dy)||!ms_inside(g,nx,ny)||g->revealed[ny][nx]||g->flagged[ny][nx]==1)continue;
            g->revealed[ny][nx]=1;g->flagged[ny][nx]=0;g->revealed_count++;
            stack[top][0]=(int16_t)nx;stack[top][1]=(int16_t)ny;top++;
        }
    }
}
static void ms_lose(Q2Mini *g,int x,int y){
    g->revealed[y][x]=1;g->boom=y*g->cols+x;
    g->finished=1;g->outcome=3;
}
static void ms_check_win(Q2Mini *g){
    if(g->finished||g->revealed_count!=g->cols*g->rows-g->mine_total)return;
    g->finished=1;g->won=1;g->outcome=1;
    /* As in Windows, a cleared board flags every mine. */
    for(int y=0;y<g->rows;y++)for(int x=0;x<g->cols;x++)
        if(g->mines[y][x])g->flagged[y][x]=1;
    g->flags_placed=g->mine_total;
}
static int ms_chord(Q2Mini *g,int x,int y){
    int flags=0,hidden=0;
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
        int nx=x+dx,ny=y+dy;
        if((!dx&&!dy)||!ms_inside(g,nx,ny)||g->revealed[ny][nx])continue;
        if(g->flagged[ny][nx]==1)flags++;else hidden++;
    }
    if(flags!=g->adj[y][x]||!hidden)return 0;
    g->moves++;
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
        int nx=x+dx,ny=y+dy;
        if((!dx&&!dy)||!ms_inside(g,nx,ny)||g->revealed[ny][nx]||g->flagged[ny][nx]==1)continue;
        if(g->mines[ny][nx]){ms_lose(g,nx,ny);return 1;}
        ms_reveal(g,nx,ny);
    }
    ms_check_win(g);
    return 1;
}
static int ms_select(Q2Mini *g){
    if(g->ready)return 0;
    int x=g->cursor%g->cols,y=g->cursor/g->cols;
    if(g->revealed[y][x])return g->adj[y][x]?ms_chord(g,x,y):0;
    if(g->flagged[y][x]==1)return 0;
    if(!g->started)ms_place(g,x,y);
    g->moves++;
    if(g->mines[y][x]){ms_lose(g,x,y);return 1;}
    ms_reveal(g,x,y);
    ms_check_win(g);
    return 1;
}
void mini_init(Q2Mini *g,int kind,uint32_t seed){
    zero(g,sizeof *g);g->kind=kind;g->rng=seed?seed:1;
    if(kind==MINI_BATTLE){battle_place(g);g->lives=26;}
    if(kind==MINI_MINES)mini_mines_level(g,MS_BEGINNER);
}
int mini_move(Q2Mini *g,int steps){
    if(g->finished||!steps)return 0;
    if(g->kind==MINI_MINES&&g->ready)return 0;
    int count=g->kind==MINI_BATTLE?36:g->cols*g->rows;
    int v=(g->cursor+steps)%count;
    g->cursor=v<0?v+count:v;
    if(g->kind==MINI_MINES)ms_follow(g);
    return 1;
}
int mini_move_row(Q2Mini *g,int rows){
    if(g->kind!=MINI_MINES||g->finished||g->ready||!rows)return 0;
    int x=g->cursor%g->cols,y=(g->cursor/g->cols+rows)%g->rows;
    if(y<0)y+=g->rows;
    g->cursor=y*g->cols+x;
    return 1;
}
int mini_flag(Q2Mini *g){
    if(g->finished||g->kind!=MINI_MINES||g->ready)return 0;
    int x=g->cursor%g->cols,y=g->cursor/g->cols;
    if(g->revealed[y][x])return 0;
    /* Flag, then question mark, then nothing, as Windows does with Marks on.
     * Like Windows, flags may outnumber mines: the counter goes negative. */
    if(g->flagged[y][x]==1){g->flagged[y][x]=2;g->flags_placed--;}
    else if(g->flagged[y][x]==2)g->flagged[y][x]=0;
    else{g->flagged[y][x]=1;g->flags_placed++;}
    return 1;
}
int mini_select(Q2Mini *g){
    if(g->finished)return 0;
    if(g->kind==MINI_BATTLE){
        int x=g->cursor%6,y=g->cursor/6,id=(int)g->ship_id[y][x];
        if(g->board[y][x])return 0;
        g->moves++;
        if(id){
            g->board[y][x]=1;g->score++;
            g->ship_hits[id-1]++;
            g->last_result=g->ship_hits[id-1]==g->ship_length[id-1]?3:1;
        }else{g->board[y][x]=3;g->last_result=2;}
        if(g->score==g->target){g->finished=g->won=1;g->outcome=1;}
        else if(g->moves>=g->lives){g->finished=1;g->outcome=3;}
        return 1;
    }
    if(g->kind==MINI_MINES)return ms_select(g);
    return 0;
}
int mini_tick(Q2Mini *g){
    if(g->kind==MINI_MINES){
        /* One tick per second from the app: run the game timer only once
         * play has started and before the board is finished. */
        if(g->started&&!g->finished&&g->elapsed_s<999u)g->elapsed_s++;
        return 1;
    }
    return 0;
}
