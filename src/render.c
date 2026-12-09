/* SPDX-License-Identifier: GPL-3.0-or-later
 * Q2 framebuffer renderer: logical 375x320 landscape, portrait stride.
 * Simple integer rectangles and Q2 Pod's faces (font.h); no image assets or system UI.
 */
#include "app.h"
#include "font.h"

static const ArcadeTheme *T; /* the look, for the frame app_render draws */
static int dimmed;           /* what is drawn now lies under a pop-up's shade, black at half */
static u32 shaded(u32 color) { return dimmed ? color >> 1 & 0x7f7f7f : color; }
static const u32 palette[] = {
    0, 0x32cbe6, 0xe8cd47, 0xaf80e7, 0x4bc785,
    0xe86666, 0x578bdf, 0xf39b40
};
static void fill(u32 *dst, unsigned stride, int x, int y, int w, int h, u32 color) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCREEN_W) w = SCREEN_W - x;
    if (y + h > SCREEN_H) h = SCREEN_H - y;
    if (w <= 0 || h <= 0) return;
    color = 0xff000000u | shaded(color);
    for (int xx = x; xx < x + w; ++xx) {
        u32 *row = dst + xx * stride;
        for (int yy = y; yy < y + h; ++yy)
            row[SCREEN_H - 1 - yy] = color;
    }
}
static void border(u32 *d, unsigned s, int x, int y, int w, int h, u32 c) {
    fill(d,s,x,y,w,1,c); fill(d,s,x,y+h-1,w,1,c);
    fill(d,s,x,y,1,h,c); fill(d,s,x+w-1,y,1,h,c);
}
/* One pixel of color over what is there, alpha 0 to 255. */
static void dab(u32 *d, unsigned s, int x, int y, u32 color, unsigned alpha) {
    u32 under=d[x*s+SCREEN_H-1-y],out=0;
    color=shaded(color);
    for(int c=0;c<24;c+=8)
        out|=(((under>>c)&255)*(255-alpha)+((color>>c)&255)*alpha)/255<<c;
    d[x*s+SCREEN_H-1-y]=0xff000000u|out;
}
/* Q2 Pod's face for a role: the stock one, bold in Modern's bar, or Classic's own. ROW is a list's
 * row, a value and a pop-up's title; CHOICE a pop-up's row. */
enum { CAPTION, ROW, CHOICE, BAR };
enum { LEFT, MID, RIGHT };
static const struct face *face_of(int role) {
    static const struct face *const faces[2][4]={{&sans14,&sans17,&sans15,&sans17},
                                                 {&heros15,&heros19,&heros16,&heros15}};
    return role==BAR&&T->style==ARCADE_MODERN?&bold18:faces[arcade_classic(T)][role];
}
/* track: the space after each letter, 2 for Minimal's capitals */
static int face_width(const struct face *f,const char *str,int track) {
    int width=0;
    for(;*str;++str)width+=f->adv[*str>=32&&*str<=126?*str-32:0]+track;
    return width-track;
}
/* str with its capitals centred on the h rows from y, from x, centred on it or ending at it. It is
 * laid out inside the glass; a pixel off the frame is dropped. */
static void face_text(u32 *d,unsigned s,const struct face *f,int x,int y,int h,const char *str,u32 color,int align,int track) {
    x-=face_width(f,str,track)*align/2;
    y+=(h-f->cap)/2-f->cap_top;
    for(;*str;++str) {
        int c=*str>=32&&*str<=126?*str-32:0,width=f->adv[c];
        const unsigned char *px=f->px+f->off[c];
        for(int row=0;row<f->rows;++row)
            for(int col=0;col<width;++col) {
                unsigned alpha=px[row*((width+1)/2)+col/2]>>(col&1?0:4)&15;
                if(alpha&&x+col>=0&&x+col<SCREEN_W&&y+row>=0&&y+row<SCREEN_H)
                    dab(d,s,x+col,y+row,color,alpha*17);
            }
        x+=width+track;
    }
}
static void text(u32 *d,unsigned s,int x,int y,int h,const char *str,u32 color,int role,int align) {
    face_text(d,s,face_of(role),x,y,h,str,color,align,0);
}
static const char *digits(unsigned value) {
    static char out[12];
    char *p=out+sizeof out-1;
    do { *--p=(char)('0'+value%10); value/=10; } while(value);
    return p;
}
/* A caption and its number on the 20 rows from y, from x or ending at it. */
static void count(u32 *d,unsigned s,int x,int y,const char *name,unsigned value,u32 quiet,u32 ink,int align) {
    const char *n=digits(value);
    int width=face_width(face_of(CAPTION),name,0)+5;
    if(align==RIGHT)x-=width+face_width(face_of(CAPTION),n,0);
    text(d,s,x,y,20,name,quiet,CAPTION,LEFT);
    text(d,s,x+width,y,20,n,ink,CAPTION,LEFT);
}
/* In the line under the bar. */
static void score(u32 *d,unsigned s,int x,const char *name,unsigned value,int align) {
    count(d,s,x,36,name,value,T->quiet,T->ink,align);
}
static void caption_over(u32 *d,unsigned s,int x,int y,const char *name,const char *value) {
    text(d,s,x,y,16,name,T->quiet,CAPTION,MID);
    text(d,s,x,y+18,20,value,T->ink,ROW,MID);
}
static void bar(u32 *d,unsigned s,const char *title) {
    int h=arcade_bar_h(T);
    fill(d,s,0,0,SCREEN_W,h,T->bar);
    if(T->bar_line!=T->bar)fill(d,s,0,h-1,SCREEN_W,1,T->bar_line);
    text(d,s,SCREEN_W/2,0,h,title,T->ink,BAR,MID);
}
static int root(int v) {
    int r=0;
    while((r+1)*(r+1)<=v)++r;
    return r;
}
static void round_box(u32 *d,unsigned s,int x,int y,int w,int h,int radius,u32 color) {
    for(int i=0;i<h;++i) {
        int k=i<radius?radius-i:i>=h-radius?i-(h-radius)+1:0; /* rows into a corner */
        int in=k?radius*16-root(radius*radius*256-(k*16-8)*(k*16-8)):0; /* sixteenths cut off */
        fill(d,s,x+(in+15)/16,y+i,w-2*((in+15)/16),1,color);
        if(in%16) {
            dab(d,s,x+in/16,y+i,color,(unsigned)(16-in%16)*15);
            dab(d,s,x+w-1-in/16,y+i,color,(unsigned)(16-in%16)*15);
        }
    }
}
/* Q2 Pod's pop-up (its Games' popup()) in the colours it hands a run, flat under Classic too. */
static void popup(u32 *d,unsigned s,const ArcadeApp *a,const char *title,const char *const *names) {
    const ArcadePopup *look=&T->popup;
    AppPopup p=app_popup(a);
    int classic=look->style==ARCADE_CLASSIC,modern=look->style==ARCADE_MODERN;
    int track=look->style==ARCADE_MINIMAL?2:0,radius=look->style==ARCADE_MINIMAL?6:12;
    if(!classic) { /* a frame of two, inside the box */
        round_box(d,s,POP_X,p.y,POP_W,p.h,radius,look->frame);
        round_box(d,s,POP_X+2,p.y+2,POP_W-4,p.h-4,radius-2,look->box);
    } else { /* a line round it, and the title's strip, as the bar */
        round_box(d,s,POP_X-1,p.y-1,POP_W+2,p.h+2,radius+1,look->frame);
        round_box(d,s,POP_X,p.y,POP_W,p.h,radius,look->box);
        round_box(d,s,POP_X,p.y,POP_W,2*radius,radius,T->bar);
        fill(d,s,POP_X,p.y+radius,POP_W,POP_ROW-radius,T->bar);
        fill(d,s,POP_X,p.y+POP_ROW,POP_W,1,look->frame);
    }
    for(int i=-1;i<p.rows;++i) {
        char caps[24];
        const char *str=i<0?title:names[i];
        int n=0,y=i<0?p.y+(classic?0:4):p.top+i*POP_ROW,on=i==a->option;
        for(;str[n]&&n<23;++n)caps[n]=track&&str[n]>='a'&&str[n]<='z'?(char)(str[n]-32):str[n];
        caps[n]=0;
        if(i<0) {
            face_text(d,s,face_of(classic?BAR:ROW),SCREEN_W/2,y,POP_ROW,caps,look->title,MID,track);
            continue;
        }
        if(on&&classic) {
            int last=i==p.rows-1;
            fill(d,s,POP_X,y,POP_W,last?POP_ROW-radius:POP_ROW,look->pick);
            if(last)round_box(d,s,POP_X,y+POP_ROW-2*radius,POP_W,2*radius,radius,look->pick);
        } else if(on&&modern) round_box(d,s,POP_X+10,y+1,POP_W-20,POP_ROW-2,6,look->pick);
        else if(on) round_box(d,s,POP_X+76,y+(POP_ROW-6)/2,6,6,3,look->pick);
        face_text(d,s,face_of(CHOICE),modern?SCREEN_W/2:POP_X+(classic?16:92),y,POP_ROW,caps,
                  on?look->pick_text:look->text,modern?MID:LEFT,track);
    }
}
/* The in-app list, the firmware's own page when it starts Arcade: its rows, and its chosen row. */
static void menu(u32*d,unsigned s,const ArcadeApp *a) {
    static const char*const names[]={"Sudoku","Bricks","Solitaire","Snake","Pong","Tetris","Breakout",
        "Battleship","Minesweeper","8-Ball Pool","Orbit"};
    int first=app_menu_first(a),h=arcade_row_h(T);
    bar(d,s,"Arcade");
    for(int row=0;row<app_menu_visible(a)&&first+row<ARCADE_GAME_COUNT-ARCADE_SUDOKU;row++){
        int y=arcade_bar_h(T)+row*h,on=first+row==a->selection;
        if(on&&T->style==ARCADE_MINIMAL)round_box(d,s,6,y,SCREEN_W-12,h,h/2,T->pick);
        else if(on)fill(d,s,0,y,SCREEN_W,h,T->pick);
        text(d,s,arcade_classic(T)?20:38,y,h,names[first+row],on?T->pick_ink:T->ink,ROW,LEFT);
    }
}
static void pong(u32*d,unsigned s,const ArcadeApp *a) {
    const Q2Pong*p=&a->pong;
    bar(d,s,"Pong");
    score(d,s,27,"You",p->player_score,LEFT);
    score(d,s,348,"CPU",p->cpu_score,RIGHT);
    fill(d,s,27,68,321,217,T->rest);
    for(int y=77;y<270;y+=22)fill(d,s,187,y,2,12,T->quiet);
    fill(d,s,34,68+p->player_y*214/240,8,48*214/240,T->lit);
    fill(d,s,333,68+p->cpu_y*214/240,8,48*214/240,T->ink);
    fill(d,s,27+p->ball_x,68+p->ball_y*214/240,7,7,T->lit);
}
static void blocks(u32*d,unsigned s,const ArcadeApp*a) {
    const Q2Blocks*b=&a->blocks;
    bar(d,s,"Tetris");
    caption_over(d,s,54,72,"Score",digits(b->score));
    caption_over(d,s,54,136,"Best",digits(a->best_blocks));
    caption_over(d,s,294,72,"Level",digits(b->level));
    text(d,s,294,136,16,"Next",T->quiet,CAPTION,MID);
    for(int y=0;y<Q2_BOARD_H;++y)
        for(int x=0;x<Q2_BOARD_W;++x){
            int cell=q2_blocks_cell(b,x,y);
            fill(d,s,103+x*11,67+y*11,10,10,
                 cell>0&&cell<8?palette[cell]:T->rest);
        }
    for(int y=0;y<4;++y)
        for(int x=0;x<4;++x){
            int cell=q2_blocks_next_cell(b,x,y);
            if(cell>0&&cell<8)
                fill(d,s,269+x*13,160+y*13,12,12,palette[cell]);
        }
}
static void breakout(u32*d,unsigned s,const ArcadeApp*a) {
    const Q2Breakout*b=&a->breakout;
    bar(d,s,"Breakout");
    score(d,s,27,"Score",b->score,LEFT);
    score(d,s,210,"Lives",b->lives,RIGHT);
    score(d,s,348,"Level",b->level,RIGHT);
    fill(d,s,27,68,321,217,T->rest);
    for(int y=0;y<5;++y)
        for(int x=0;x<8;++x){
            int cell=b->bricks[y][x];
            if(cell) fill(d,s,43+x*36,68+(27+y*16)*214/240,32,12,palette[cell]);
        }
    fill(d,s,27+b->paddle_x,68+220*214/240,48,6,T->lit);
    fill(d,s,27+b->ball_x-3,68+b->ball_y*214/240-3,7,7,T->ink);
    if(b->waiting)text(d,s,SCREEN_W/2,206,20,"Centre to launch",T->quiet,CAPTION,MID);
}
/* Original fixed-point/pixel primitives: no textures, heap or SDL. */
static void disc(u32*d,unsigned s,int cx,int cy,int radius,u32 color){
    for(int y=-radius;y<=radius;y++)
        for(int x=-radius;x<=radius;x++)
            if(x*x+y*y<=radius*radius)fill(d,s,cx+x,cy+y,1,1,color);
}
static void stroke(u32*d,unsigned s,int x0,int y0,int x1,int y1,u32 color,int thick){
    int dx=x1>x0?x1-x0:x0-x1;
    int dy=y1>y0?y1-y0:y0-y1;
    int sx=x0<x1?1:-1,sy=y0<y1?1:-1,err=dx-dy;
    for(;;){
        fill(d,s,x0-thick/2,y0-thick/2,thick,thick,color);
        if(x0==x1&&y0==y1)break;
        int e=2*err;
        if(e>-dy){err-=dy;x0+=sx;}
        if(e<dx){err+=dx;y0+=sy;}
    }
}
static void ocean(u32*d,unsigned s,int x,int y,int w,int h){
    fill(d,s,x,y,w,h,0x075070);
    for(int j=0;j<h;j+=18){
        fill(d,s,x,y+j,w,8,(j/18)%2?0x0e617f:0x0a5777);
        for(int i=8+(j%23);i<=w-17;i+=33)
            fill(d,s,x+i,y+j+5,17,1,0x278ca2);
    }
}
static void ship_icon(u32*d,unsigned s,int x,int y,int w,int h,u32 color){
    /* Top-down gunboat: bow, stern, bridge, deck, hatches and wakes. */
    fill(d,s,x+4,y+h/2-3,w-8,6,0x062d43);
    fill(d,s,x+7,y+h/2-5,w-14,10,color);
    fill(d,s,x+12,y+h/2-2,w-24,4,0xc9d5d6);
    fill(d,s,x+w/2-5,y+h/2-4,10,8,0x1a3347);
    fill(d,s,x+w/2-2,y+h/2-7,4,14,0xdfe6d9);
    stroke(d,s,x+4,y+h/2,x,y+h/2-1,0xb0e8e9,1);
    stroke(d,s,x+4,y+h/2,x,y+h/2+1,0xb0e8e9,1);
}
static void battleship(u32*d,unsigned s,const ArcadeApp*a){
    const Q2Mini*g=&a->mini;
    bar(d,s,"Battleship");
    /* Always-visible ship silhouette advertises the naval setting. */
    ocean(d,s,25,49,326,237);
    ship_icon(d,s,29,51,64,16,0x9ebbc4);
    count(d,s,107,49,"Hits",(unsigned)g->score,0xddf5fb,0xffce60,LEFT);
    count(d,s,209,49,"Shots",(unsigned)(g->lives-g->moves),0xddf5fb,0xffce60,LEFT);
    for(int y=0;y<6;y++)for(int x=0;x<6;x++){
        int xx=56+x*44,yy=69+y*36;
        int selected=g->cursor==y*6+x;
        int mark=g->board[y][x];
        int id=(int)g->ship_id[y][x];
        fill(d,s,xx+1,yy+1,42,34,((x+y)&1)?0x116381:0x0d5b79);
        if(id&&(g->ship_hits[id-1]==g->ship_length[id-1]||g->finished)){
            /* Reveal each ship segment with a tiny steel hull. */
            fill(d,s,xx+7,yy+11,30,13,0x223c4d);
            fill(d,s,xx+9,yy+13,26,9,0x98b5bd);
            fill(d,s,xx+19,yy+15,6,5,0xe8f0e8);
        }
        if(mark==1){
            disc(d,s,xx+22,yy+18,11,0xf04c3e);
            disc(d,s,xx+22,yy+18,5,0xffc262);
            stroke(d,s,xx+14,yy+10,xx+30,yy+26,0xffebc4,2);
        }else if(mark==3){
            disc(d,s,xx+22,yy+18,8,0x7ed1e5);
            disc(d,s,xx+22,yy+18,4,0x135575);
        }
        if(selected){
            border(d,s,xx+1,yy+1,42,34,0xffdb61);
            fill(d,s,xx+19,yy+2,6,3,0xffdb61);
        }
    }
    static const char *const results[]={"","Direct Hit","Splash","Ship Sunk"};
    if(g->last_result>0&&g->last_result<4)
        text(d,s,SCREEN_W/2,290,20,results[g->last_result],T->ink,CAPTION,MID);
}
static void mine_icon(u32*d,unsigned s,int cx,int cy,u32 ink){
    /* Spiked mine with a white glint, readable at one board cell. */
    stroke(d,s,cx-7,cy,cx+7,cy,ink,2);
    stroke(d,s,cx,cy-7,cx,cy+7,ink,2);
    stroke(d,s,cx-5,cy-5,cx+5,cy+5,ink,2);
    stroke(d,s,cx-5,cy+5,cx+5,cy-5,ink,2);
    disc(d,s,cx,cy,6,ink);
    disc(d,s,cx-2,cy-2,2,ink==0x222222?0xeeeeec:0x222222);
}
static void flag_icon(u32*d,unsigned s,int x,int y,u32 ink){
    fill(d,s,x+7,y+5,2,15,ink);
    fill(d,s,x+9,y+5,9,5,0xe83d42);
    fill(d,s,x+9,y+10,6,3,0xe83d42);
    fill(d,s,x+5,y+20,7,2,ink);
}
static void minesweeper(u32*d,unsigned s,const ArcadeApp*a){
    const Q2Mini*g=&a->mini;
    static const u32 counts[9]={0,0x4a90d9,0x4bc785,0xe86666,
        0x2a4a8a,0x8c2f2f,0x13838d,0,0x949294};
    u32 art=T->light?0x222222:0xd8d8d8; /* a mine's and a flag pole's, on a cell at rest */
    bar(d,s,"Minesweeper");
    score(d,s,MS_BOARD_X,"Mines",(unsigned)(g->mine_total-g->flags_placed),LEFT);
    score(d,s,MS_BOARD_X+MINI_MS_COLS*MS_CELL,"Time",g->elapsed_s,RIGHT);
    fill(d,s,MS_BOARD_X-1,MS_BOARD_Y-1,
         MINI_MS_COLS*MS_CELL+2,MINI_MS_ROWS*MS_CELL+2,T->line);
    for(int row=0;row<MINI_MS_ROWS;row++)for(int col=0;col<MINI_MS_COLS;col++){
        int x=MS_BOARD_X+col*MS_CELL,y=MS_BOARD_Y+row*MS_CELL;
        int mine=g->mines[row][col],show_mine=g->finished&&!g->won&&mine;
        int show_flag=g->flagged[row][col]||(g->finished&&g->won&&mine);
        int hit=g->finished&&!g->won&&mine&&g->cursor==row*MINI_MS_COLS+col;
        if(g->revealed[row][col]&&!show_mine){
            fill(d,s,x,y,MS_CELL,MS_CELL,T->page);
            int n=g->adj[row][col];
            if(n){
                char digit[2]={(char)('0'+n),0};
                face_text(d,s,&bold14,x+MS_CELL/2+1,y,MS_CELL,digit,n==7?T->ink:counts[n],MID,0);
            }
        }else{
            fill(d,s,x,y,MS_CELL,MS_CELL,hit?0xe83d42:T->rest);
            if(show_flag)flag_icon(d,s,x,y,art);
            else if(show_mine)mine_icon(d,s,x+MS_CELL/2,y+MS_CELL/2,hit?0x222222:art);
        }
        if(g->cursor==row*MINI_MS_COLS+col)
            border(d,s,x+1,y+1,MS_CELL-2,MS_CELL-2,0xffcf64);
        border(d,s,x,y,MS_CELL,MS_CELL,T->line);
    }
}

/* The four suit shapes, drawn at one or two framebuffer pixels per cell. */
static void suit_pip(u32 *d, unsigned s, int x, int y, int suit, int scale, u32 ink) {
    static const unsigned short rows[4][11] = {
        {0x020,0x070,0x0f8,0x1fc,0x3fe,0x7ff,0x7ff,0x7ff,0x3ae,0x020,0x070},
        {0x000,0x38e,0x7df,0x7ff,0x7ff,0x7ff,0x3fe,0x1fc,0x0f8,0x070,0x020},
        {0x020,0x070,0x0f8,0x1fc,0x3fe,0x7ff,0x3fe,0x1fc,0x0f8,0x070,0x020},
        {0x070,0x0f8,0x0f8,0x070,0x3ae,0x7ff,0x7ff,0x7ff,0x38e,0x020,0x070},
    };
    for(int j=0;j<11;j++)
        for(int i=0;i<11;i++)
            if(rows[suit][j] & (1u << i))fill(d,s,x+i*scale,y+j*scale,scale,scale,ink);
}

static void card_box(u32 *d, unsigned s, int x, int y, int w, int h, u32 color) {
    fill(d,s,x+3,y,w-6,h,color);
    fill(d,s,x+1,y+1,w-2,h-2,color);
    fill(d,s,x,y+3,w,h-6,color);
}

static void sol_card(u32 *d, unsigned s, int x, int y, int card, int whole, int fan) {
    static const char *const ranks[]={"A","2","3","4","5","6","7","8","9","10","J","Q","K"};
    if(whole)card_box(d,s,x+1,y+2,SOL_W,SOL_H,0x20512a);
    card_box(d,s,x,y,SOL_W,SOL_H,0x858585);
    card_box(d,s,x+1,y+1,SOL_W-2,SOL_H-2,0xfffdf7);
    if(!(card & UP)){
        card_box(d,s,x+3,y+3,SOL_W-6,SOL_H-6,0x2252a8);
        fill(d,s,x+6,y+4,SOL_W-12,2,0x5481cf);
        if(whole)
            for(int j=8;j<SOL_H-5;j+=4)
                for(int i=6+(j&4)/2;i<SOL_W-5;i+=4)
                    fill(d,s,x+i,y+j,2,1,0x7197db);
        return;
    }
    int value=card & ~UP, suit=value/13;
    u32 ink=suit==1 || suit==2 ? 0xd01818 : 0x101010;
    face_text(d,s,fan>=17 ? &bold14 : &bold10,x+5,y+2,fan>=17 ? 13 : 10,ranks[value%13],ink,LEFT,0);
    suit_pip(d,s,x+28,y+2,suit,1,ink);
    if(whole)suit_pip(d,s,x+(SOL_W-22)/2,y+20,suit,2,ink);
}

static void solitaire(u32 *d, unsigned s, const ArcadeApp *a) {
    const OriginalGame *g=&a->original;
    const struct solitaire *b=&g->state.sol;
    const u32 hand=0xffd23c;
    fill(d,s,0,0,SCREEN_W,SCREEN_H,0x2b7437);
    bar(d,s,"Solitaire");
    for(int p=0;p<PILES;p++){
        int n=b->len[p], x=SOL_X+SOL_PITCH*sol_column[p];
        int y=p<TABLEAU ? SOL_Y : SOL_TABLE_Y;
        int i=p<TABLEAU && n ? n-1 : 0;
        int down=0, fan=20, first=y;
        if(p>=TABLEAU){
            while(down<n && !(b->card[p][down]&UP))++down;
            int room=SOL_BOTTOM-4-y-SOL_H-6*down;
            if(n-down>1 && (n-down-1)*fan>room)fan=room/(n-down-1);
            first=y+6*down;
        }
        if(!n)card_box(d,s,x,y,SOL_W,SOL_H,0x21582b);
        for(;i<n;i++){
            int card=b->card[p][i], whole=i==n-1;
            sol_card(d,s,x,y,card,whole,whole?20:fan);
            if(!whole)y+=card&UP ? fan : 6;
        }
        if(g->picking && p==g->pick)
            border(d,s,x-2,first-2,SOL_W+4,y-first+SOL_H+4,hand);
        if(p==b->cur)
            border(d,s,x-1,y-1,SOL_W+2,SOL_H+2,g->picking ? 0xffffff : hand);
    }
}

static void originals(u32*d,unsigned s,const ArcadeApp*a){
    const OriginalGame*g=&a->original;
    if(g->kind==ORIGINAL_SUDOKU){
        const struct sudoku*b=&g->state.sud;
        bar(d,s,"Sudoku");
        for(int i=0;i<81;i++){
            int x=SUD_X+i%9*SUD_CELL,y=SUD_Y+i/9*SUD_CELL,v=b->cell[i]&15,on=i==b->cur;
            fill(d,s,x,y,SUD_CELL,SUD_CELL,on?T->pick:b->cell[i]&CLUE?T->rest:T->page);
            if(v)text(d,s,x+SUD_CELL/2+1,y+1,SUD_CELL,digits((unsigned)v),on?T->pick_ink:T->ink,ROW,MID);
            border(d,s,x,y,SUD_CELL,SUD_CELL,T->line);
        }
        for(int i=0;i<=9;i+=3){
            fill(d,s,SUD_X+i*SUD_CELL,SUD_Y,2,9*SUD_CELL+2,T->ink);
            fill(d,s,SUD_X,SUD_Y+i*SUD_CELL,9*SUD_CELL+2,2,T->ink);
        }
        if(g->picking)caption_over(d,s,SUD_X/2,157,"Digit",digits((unsigned)g->pick));
    }else if(g->kind==ORIGINAL_BRICKS){
        const struct bricks*b=&g->state.bricks;
        bar(d,s,"Bricks");
        score(d,s,27,"Score",(unsigned)b->score,LEFT);
        score(d,s,348,"Lives",(unsigned)b->lives,RIGHT);
        for(int ring=0;ring<RINGS;ring++)for(int seg=0;seg<SEGS;seg++)if(b->brick[ring]&(1u<<seg)){
            int rad=R_B+ring*BRICK_T+BRICK_T/2;
            for(int angle=seg*64+3;angle<(seg+1)*64-3;angle+=3)
                disc(d,s,187+rad*original_cos(angle)/65536,174+rad*original_sin(angle)/65536,5,palette[ring+2]);
        }
        for(int angle=b->pa-PAD_HALF;angle<=b->pa+PAD_HALF;angle+=3)
            disc(d,s,187+R_PAD*original_cos(angle)/65536,174+R_PAD*original_sin(angle)/65536,3,T->lit);
        disc(d,s,187+b->x/65536,174+b->y/65536,4,T->ink);
        if(b->state==AIM){
            text(d,s,187,156,18,"Centre",T->quiet,CAPTION,MID);
            text(d,s,187,174,18,"to launch",T->quiet,CAPTION,MID);
        }
    }else if(g->kind==ORIGINAL_SOLITAIRE){
        solitaire(d,s,a);
    }else{
        const struct snake*b=&g->state.snake;
        bar(d,s,"Snake");
        score(d,s,77,"Score",(unsigned)b->score,LEFT);
        fill(d,s,77,62,220,220,T->rest);
        for(int i=0;i<b->len;i++){int pos=b->body[(b->tail+i)%SN_CELLS];fill(d,s,78+pos%20*11,63+pos/20*11,9,9,i==b->len-1?T->ink:T->lit);}
        disc(d,s,82+b->food%20*11,67+b->food/20*11,4,0xe86666);
    }
}

static u32 blend(u32 a, u32 b, unsigned n, unsigned total) {
    if (n > total) n = total;
    unsigned r = (((a >> 16) & 255u) * (total - n) + ((b >> 16) & 255u) * n) / total;
    unsigned g = (((a >> 8) & 255u) * (total - n) + ((b >> 8) & 255u) * n) / total;
    unsigned bl = ((a & 255u) * (total - n) + (b & 255u) * n) / total;
    return r << 16 | g << 8 | bl;
}
static void pool_line(u32*d,unsigned s,int x,int y,int tx,int ty,u32 c,int radius){
    int dx=tx-x,dy=ty-y,n=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    if(ay>n)n=ay;
    if(!n)return;
    for(int i=0;i<=n;i++)disc(d,s,x+dx*i/n,y+dy*i/n,radius,c);
}
static void pool_render(u32*d,unsigned s,const ArcadeApp*a){
    const Q2Pool*p=&a->pool;
    static const u32 colors[]={0xf8f8ee,0xf6c332,0x2559cc,0xd02f35,0x753ba2,0xf08025,0x15875b,0x872e28,0x171717};
    bar(d,s,"8-Ball Pool");
    text(d,s,27,34,20,"Player",p->turn?T->quiet:T->ink,CAPTION,LEFT);
    text(d,s,348,34,20,p->local?"Player 2":"CPU",p->turn?T->ink:T->quiet,CAPTION,RIGHT);
    for(int k=0;k<2;k++)for(int i=0;i<7;i++){
        int g=p->group[k],ball=g==2?9+i:1+i;
        int x=k?205+i*10:95+i*10;
        disc(d,s,x,44,4,g&& !p->balls[ball].live?colors[(ball-1)%8+1]:T->rest);
    }
    fill(d,s,8,59,359,213,0x512f1b);
    for(int y=0;y<7;y++){
        u32 c=blend(0xb07c43,0x55321c,(unsigned)y,7);
        fill(d,s,12,59+y,351,1,c);fill(d,s,12,265+y,351,1,c);
    }
    fill(d,s,19,66,337,198,0x10482d);
    fill(d,s,POOL_LEFT,POOL_TOP,POOL_RIGHT-POOL_LEFT+1,POOL_BOTTOM-POOL_TOP+1,0x206a3d);
    for(int y=POOL_TOP+2;y<POOL_BOTTOM-1;y++){
        int dy=y-160;if(dy<0)dy=-dy;
        fill(d,s,POOL_LEFT+2,y,POOL_RIGHT-POOL_LEFT-3,1,blend(0x2c8c4e,0x185c35,(unsigned)dy,95));
    }
    for(int i=0;i<3;i++)for(int k=0;k<2;k++){
        int x=i==0?POOL_LEFT:i==1?187:POOL_RIGHT,y=k?POOL_BOTTOM:POOL_TOP;
        disc(d,s,x,y,11,0x151e17);disc(d,s,x,y,9,0x030604);
    }
    for(int x=70;x<340;x+=38){disc(d,s,x,62,1,0xe8d8ba);disc(d,s,x,268,1,0xe8d8ba);}
    fill(d,s,100,78,1,164,0x438b56);
    const PoolBall *cue=&p->balls[0];
    if(cue->live&&!p->moving&&!p->ended&&!p->ball_in_hand){
        int x=cue->x/POOL_SCALE,y=cue->y/POOL_SCALE,dx=original_cos(p->angle)/256,dy=original_sin(p->angle)/256;
        int lastx=x,lasty=y;
        for(int i=8;i<320;i+=3){
            int xx=x+dx*i/256,yy=y+dy*i/256,hit=0;
            if(xx<POOL_LEFT+6||xx>POOL_RIGHT-6||yy<POOL_TOP+6||yy>POOL_BOTTOM-6)break;
            for(int j=1;j<16;j++)if(p->balls[j].live){
                int bx=xx-p->balls[j].x/POOL_SCALE,by=yy-p->balls[j].y/POOL_SCALE;
                if(bx*bx+by*by<144){hit=1;break;}
            }
            lastx=xx;lasty=yy;
            if(hit)break;
            if(i%2==0)disc(d,s,xx,yy,1,0x9ce3b2);
        }
        for(int i=0;i<16;i++)disc(d,s,lastx+original_cos(i*64)*6/65536,lasty+original_sin(i*64)*6/65536,1,0xc6efce);
        int off=12+(p->charging?p->power/5:0);
        pool_line(d,s,x-dx*(off+65)/256,y-dy*(off+65)/256,x-dx*off/256,y-dy*off/256,0x543623,2);
        pool_line(d,s,x-dx*(off+65)/256,y-dy*(off+65)/256,x-dx*off/256,y-dy*off/256,0xe6bd76,1);
    }
    for(int i=0;i<16;i++)if(p->balls[i].live){
        int x=p->balls[i].x/POOL_SCALE,y=p->balls[i].y/POOL_SCALE;
        u32 c=colors[i>8?i-8:i];
        disc(d,s,x+1,y+2,7,0x16412a);disc(d,s,x,y,6,i>8?0xf2f1e9:c);
        if(i>8)for(int yy=-3;yy<=3;yy++){int w=yy==3||yy==-3?4:5;fill(d,s,x-w,y+yy,w*2+1,1,c);}
        if(i){disc(d,s,x,y,3,0xf9f9f5);/* tiny binary-coded number glyph */
            static const unsigned short digits[]={0x7b6f,0x2492,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf};
            int n=i%10;for(int yy=0;yy<5;yy++)for(int xx=0;xx<3;xx++)if(digits[n]&(1u<<(14-yy*3-xx)))fill(d,s,x-1+xx,y-2+yy,1,1,0x242424);
        }else disc(d,s,x-2,y-2,2,0xffffff);
    }
    text(d,s,27,276,18,"Power",T->quiet,CAPTION,LEFT);
    fill(d,s,POOL_POWER_X,281,POOL_POWER_W,9,T->rest);
    fill(d,s,POOL_POWER_X,281,p->power*POOL_POWER_W/100,9,0xe8bc42);
    text(d,s,348,276,18,p->ball_in_hand?"Place Cue Ball":p->moving?"Rolling":p->turn&&!p->local?"CPU Aiming":"Aim",
         T->ink,CAPTION,RIGHT);
}

static void orbit_dot(u32*d,unsigned s,int mode,int radius,int angle,int size,u32 color){
    int r=orbit_shape_radius(mode,radius,angle);
    disc(d,s,187+r*original_cos(angle)/65536,175+r*original_sin(angle)/65536,size,color);
}
static void orbit_time(u32*d,unsigned s,int x,int y,unsigned ms,int align,u32 color){
    char str[16]; const char *n=digits(ms/1000u);int i=0;
    while(*n&&i<12)str[i++]=*n++;
    str[i++]='.';str[i++]=(char)('0'+ms/100u%10u);str[i++]='s';str[i]=0;
    text(d,s,x,y,20,str,color,ROW,align);
}
static void orbit_render(u32*d,unsigned s,const ArcadeApp*a){
    const Q2Orbit*o=&a->orbit;
    static const u32 neon[]={0x35d6ef,0x9d91ff,0xf8b44e,0x56d99b};
    fill(d,s,0,0,SCREEN_W,SCREEN_H,0x080d19);
    bar(d,s,"Orbit");
    text(d,s,28,36,20,"TIME",0xaab8ce,CAPTION,LEFT);
    orbit_time(d,s,78,36,o->time_ms,LEFT,0xffffff);
    text(d,s,347,36,20,o->mode==ORBIT_ZEN?"PRACTICE":"BEST",0xaab8ce,CAPTION,RIGHT);
    if(o->mode!=ORBIT_ZEN)orbit_time(d,s,347,56,a->best_orbit[o->mode],RIGHT,0xffffff);
    int level=orbit_level(o);
    u32 accent=neon[(o->mode+(unsigned)level)%4u];
    int phase=(int)(o->time_ms/20u)&1023;
    /* Slowly rotating radial spokes, with no full-screen flashing. */
    for(int i=0;i<12;i++){
        int angle=i*1024/12+phase;
        int x=original_cos(angle),y=original_sin(angle);
        stroke(d,s,187+x*47/65536,175+y*47/65536,
               187+x*122/65536,175+y*122/65536,0x142236,1);
    }
    for(int angle=0;angle<1024;angle+=4){
        orbit_dot(d,s,o->mode,ORBIT_OUTER+6,angle,1,0x23364c);
        orbit_dot(d,s,o->mode,ORBIT_RADIUS,angle,1,0x32465f);
    }
    for(int i=0;i<o->count;i++){
        const OrbitRing*r=&o->rings[i];
        u32 c=neon[(o->mode+i+(unsigned)o->passed)%4u];
        for(int angle=0;angle<1024;angle+=4)
            if(!orbit_open(r,angle,0))
                orbit_dot(d,s,o->mode,r->radius_mpx/1000,angle,4,c);
        /* Small bright endcaps make the safe gates readable in motion. */
        for(int k=0;k<(r->twin?2:1);k++){
            orbit_dot(d,s,o->mode,r->radius_mpx/1000,r->gap+k*512-r->half,4,0xe5f7ff);
            orbit_dot(d,s,o->mode,r->radius_mpx/1000,r->gap+k*512+r->half,4,0xe5f7ff);
        }
    }
    for(int angle=0;angle<1024;angle+=8){
        orbit_dot(d,s,o->mode,17,angle,1,accent);
        if(o->flash_ms)orbit_dot(d,s,o->mode,19+(int)(180-o->flash_ms)/12,angle,1,accent);
    }
    if(!o->ready)text(d,s,187,165,20,digits((unsigned)level+1u),0xffffff,ROW,MID);
    /* A directional triangular player with a short neon tail. */
    for(int i=3;i>0;--i)
        orbit_dot(d,s,o->mode,ORBIT_RADIUS,o->angle-i*17,4-i,accent);
    int ar=orbit_shape_radius(o->mode,ORBIT_RADIUS,o->angle);
    int px=187+ar*original_cos(o->angle)/65536,py=175+ar*original_sin(o->angle)/65536;
    int ax=187+(ar+7)*original_cos(o->angle)/65536,ay=175+(ar+7)*original_sin(o->angle)/65536;
    int bx=px+5*original_cos(o->angle+256)/65536,by=py+5*original_sin(o->angle+256)/65536;
    int cx=px+5*original_cos(o->angle-256)/65536,cy=py+5*original_sin(o->angle-256)/65536;
    stroke(d,s,bx,by,ax,ay,0xffffff,2);
    stroke(d,s,cx,cy,ax,ay,0xffffff,2);
    stroke(d,s,bx,by,cx,cy,0xffffff,2);
    if(o->ready){
        fill(d,s,84,113,207,124,0x101d31);
        text(d,s,187,119,25,"SELECT MODE",0xaab8ce,CAPTION,MID);
        text(d,s,187,149,28,orbit_name(o->mode),neon[o->mode],BAR,MID);
        text(d,s,99,149,28,"<",0xffffff,ROW,MID);
        text(d,s,276,149,28,">",0xffffff,ROW,MID);
        text(d,s,187,181,22,"Wheel to select",0xaab8ce,CAPTION,MID);
        text(d,s,187,205,22,"Centre to start",0xffffff,ROW,MID);
    }
    text(d,s,28,298,17,orbit_name(o->mode),accent,CAPTION,LEFT);
    if(!o->ready){
        text(d,s,187,298,17,orbit_pattern_name(o->pattern),accent,CAPTION,MID);
        count(d,s,347,298,"Streak",o->combo,0xaab8ce,0xffffff,RIGHT);
    }
}
void app_render(const ArcadeApp *a, u32 *d, unsigned s) {
    T=&a->theme;
    dimmed=app_popup(a).rows>0;
    fill(d,s,0,0,SCREEN_W,SCREEN_H,T->page);
    if(a->view==VIEW_SELECT){menu(d,s,a);return;}
    if(a->game>=ARCADE_SUDOKU&&a->game<=ARCADE_SNAKE)originals(d,s,a);
    else if(a->game==ARCADE_PONG)pong(d,s,a);
    else if(a->game==ARCADE_BLOCKS)blocks(d,s,a);
    else if(a->game==ARCADE_BREAKOUT)breakout(d,s,a);
    else if(a->game==ARCADE_BATTLE)battleship(d,s,a);
    else if(a->game==ARCADE_POOL)pool_render(d,s,a);
    else if(a->game==ARCADE_ORBIT)orbit_render(d,s,a);
    else minesweeper(d,s,a);
    dimmed=0;
    if(a->view==VIEW_PAUSE) {
        static const char *const names[]={"Resume","Restart","Games","Exit"};
        popup(d,s,a,"Paused",names);
    } else if(a->view==VIEW_OVER) {
        static const char *const names[]={"Restart","Games"};
        const char *heading="Game Over";
        if(a->game>=ARCADE_SUDOKU&&a->game<=ARCADE_SNAKE&&a->original.won)heading="You Win";
        if(a->game==ARCADE_POOL)heading=a->pool.winner==0?"You Win":"CPU Wins";
        if(a->game>=ARCADE_BATTLE&&a->game<=ARCADE_MINES) {
            if(a->mini.outcome==1)heading=a->game==ARCADE_BATTLE?"Fleet Sunk":"You Win";
            else if(a->mini.outcome==2)heading="CPU Wins";
            else if(a->game==ARCADE_BATTLE)heading="Out of Shots";
            else if(a->game==ARCADE_MINES)heading="Mine Hit";
        }
        popup(d,s,a,heading,names);
    } else if(a->solitaire_confirm) {
        static const char *const names[]={"Cancel","New Game"};
        popup(d,s,a,"New Game?",names);
    }
}
