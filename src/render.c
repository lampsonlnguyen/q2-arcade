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
        "Asteroids","Minesweeper","8-Ball Pool","Orbit","Diamond Says","Diamond Bonded","Tempest","Mahjong","Burrow"};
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
/* Asteroids: glowing antialiased vector lines on black, like the 1979
 * cabinet's monitor. Coordinates in 1/16 px; the field wraps, so a shape
 * near an edge is drawn again on the far side. */
static int ast_clip_top;
static void ast_plot(u32*d,unsigned s,int x,int y,u32 c,int alpha){
    if(x<0||x>=SCREEN_W||y<ast_clip_top||y>=SCREEN_H||alpha<=0)return;
    dab(d,s,x,y,c,(unsigned)(alpha>255?255:alpha));
}
static void ast_wu(u32*d,unsigned s,int x0,int y0,int x1,int y1,u32 c,int alpha){
    int steep=(y1>y0?y1-y0:y0-y1)>(x1>x0?x1-x0:x0-x1);
    if(steep){int t=x0;x0=y0;y0=t;t=x1;x1=y1;y1=t;}
    if(x0>x1){int t=x0;x0=x1;x1=t;t=y0;y0=y1;y1=t;}
    int dx=x1-x0,dy=y1-y0;
    int gradient=dx?(dy<<16)/dx:0; /* 32-bit: the firmware has no 64-bit division */
    for(int x=(x0+15)>>4;x<=x1>>4;++x){
        int yy=y0+(int)((((long long)(x<<4)-x0)*gradient)>>16);
        int iy=yy>>4,frac=yy&15;
        if(steep){ast_plot(d,s,iy,x,c,alpha*(16-frac)/16);ast_plot(d,s,iy+1,x,c,alpha*frac/16);}
        else{ast_plot(d,s,x,iy,c,alpha*(16-frac)/16);ast_plot(d,s,x,iy+1,c,alpha*frac/16);}
    }
    if(dx==0&&dy==0)ast_plot(d,s,steep?y0>>4:x0>>4,steep?x0>>4:y0>>4,c,alpha);
}
static void ast_line(u32*d,unsigned s,int x0,int y0,int x1,int y1,u32 c){
    /* a soft halo, then the bright core */
    static const int off[4][2]={{16,0},{-16,0},{0,16},{0,-16}};
    for(int i=0;i<4;i++)ast_wu(d,s,x0+off[i][0],y0+off[i][1],x1+off[i][0],y1+off[i][1],c,46);
    ast_wu(d,s,x0,y0,x1,y1,c,255);
}
/* A field point (1/256 px) on screen in 1/16 px, plus a wrap offset in px. */
static int ast_sx(int x,int ox){return x/16+ox*16;}
static int ast_sy(int y,int oy){return y/16+(AST_TOP+oy)*16;}
/* the offsets at which a shape of radius r at (x, y) is visible */
static int ast_copies(int x,int y,int r,int out[4][2]){
    int px=x/256,py=y/256,n=0;
    int xs[2]={0,0},ys[2]={0,0},nx=1,ny=1;
    if(px<r)xs[nx++]=AST_W;else if(px>AST_W-r)xs[nx++]=-AST_W;
    if(py<r)ys[ny++]=AST_H;else if(py>AST_H-r)ys[ny++]=-AST_H;
    for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){out[n][0]=xs[i];out[n][1]=ys[j];n++;}
    return n;
}
static void ast_rock(u32*d,unsigned s,const AstRock*r){
    int radius=ast_radius(r->size),pts[AST_VERTS][2],copies[4][2];
    unsigned shape=r->shape;
    for(int v=0;v<AST_VERTS;v++){
        int scale=72+(int)((shape>>((v*3)%27))&7)*6; /* 72..114% */
        if(v%4==1)scale-=18;                          /* a notch or two */
        int a=r->angle+v*1024/AST_VERTS;
        pts[v][0]=ast_cos(a)/256*radius*scale/100/16;   /* 1/16 px */
        pts[v][1]=ast_sin(a)/256*radius*scale/100/16;
    }
    u32 c=r->size==3?0xc9d4e8:r->size==2?0xd8e2f2:0xe8eefa;
    int n=ast_copies(r->x,r->y,radius+3,copies);
    for(int k=0;k<n;k++){
        int cx=ast_sx(r->x,copies[k][0]),cy=ast_sy(r->y,copies[k][1]);
        for(int v=0;v<AST_VERTS;v++){
            int w=(v+1)%AST_VERTS;
            ast_line(d,s,cx+pts[v][0],cy+pts[v][1],cx+pts[w][0],cy+pts[w][1],c);
        }
    }
}
/* the classic ship: a dart with a notched tail; flame behind while thrusting */
static void ast_ship_at(u32*d,unsigned s,int cx,int cy,int angle,int scale,int flame,u32 c){
    static const int shape[5][2]={{10,0},{-7,-6},{-4,0},{-7,6},{10,0}}; /* px, pointing along angle */
    int co=ast_cos(angle),si=ast_sin(angle),pts[5][2];
    for(int i=0;i<5;i++){
        int x=shape[i][0]*scale,y=shape[i][1]*scale; /* 1/16 px when scale 16 */
        pts[i][0]=cx+(int)(((long long)x*co-(long long)y*si)>>16);
        pts[i][1]=cy+(int)(((long long)x*si+(long long)y*co)>>16);
    }
    for(int i=0;i<4;i++)ast_line(d,s,pts[i][0],pts[i][1],pts[i+1][0],pts[i+1][1],c);
    if(flame){
        static const int fl[3][2]={{-6,-3},{-13,0},{-6,3}};
        int fp[3][2];
        for(int i=0;i<3;i++){
            int x=fl[i][0]*scale,y=fl[i][1]*scale;
            fp[i][0]=cx+(int)(((long long)x*co-(long long)y*si)>>16);
            fp[i][1]=cy+(int)(((long long)x*si+(long long)y*co)>>16);
        }
        ast_line(d,s,fp[0][0],fp[0][1],fp[1][0],fp[1][1],0xffb347);
        ast_line(d,s,fp[1][0],fp[1][1],fp[2][0],fp[2][1],0xffb347);
    }
}
static void ast_saucer(u32*d,unsigned s,int cx,int cy,int small,u32 c){
    int k=small?10:16; /* 1/16 px per unit */
    static const int hull[8][2]={{-9,0},{-4,-3},{4,-3},{9,0},{4,3},{-4,3},{-9,0},{9,0}};
    for(int i=0;i<7;i++)ast_line(d,s,cx+hull[i][0]*k,cy+hull[i][1]*k,cx+hull[i+1][0]*k,cy+hull[i+1][1]*k,c);
    ast_line(d,s,cx-4*k,cy-3*k,cx-2*k,cy-6*k,c);
    ast_line(d,s,cx-2*k,cy-6*k,cx+2*k,cy-6*k,c);
    ast_line(d,s,cx+2*k,cy-6*k,cx+4*k,cy-3*k,c);
}
static void ast_dot(u32*d,unsigned s,int x,int y,u32 c,int alpha){
    int px=x/256,py=y/256+AST_TOP;
    ast_plot(d,s,px,py,c,alpha);
    ast_plot(d,s,px+1,py,c,alpha*3/5);ast_plot(d,s,px,py+1,c,alpha*3/5);
    ast_plot(d,s,px-1,py,c,alpha/3);ast_plot(d,s,px,py-1,c,alpha/3);
}
static void asteroids(u32*d,unsigned s,const ArcadeApp*a){
    const Q2Asteroids*g=&a->asteroids;
    int bar_h=arcade_bar_h(T);
    fill(d,s,0,0,SCREEN_W,SCREEN_H,0x02040a);
    /* faint fixed stars */
    for(int i=0;i<70;i++){
        unsigned h=(unsigned)i*2654435761u;
        int x=(int)(h%SCREEN_W),y=bar_h+(int)((h>>12)%(unsigned)(SCREEN_H-bar_h));
        dab(d,s,x,y,0x8aa0c8,(unsigned)(30+(h>>24)%70));
    }
    ast_clip_top=bar_h;
    for(int i=0;i<AST_ROCKS;i++)if(g->rocks[i].size)ast_rock(d,s,&g->rocks[i]);
    for(int i=0;i<AST_PARTS;i++){
        const AstPart*p=&g->parts[i];
        if(!p->life)continue;
        int alpha=(int)(p->life*255/p->total);
        if(p->len){ /* a spinning piece of the ship */
            int hx=ast_cos(p->angle)/256*p->len/32,hy=ast_sin(p->angle)/256*p->len/32; /* half, 1/16 px */
            int cx=ast_sx(p->x,0),cy=ast_sy(p->y,0);
            ast_wu(d,s,cx-hx,cy-hy,cx+hx,cy+hy,0xe8eefa,alpha);
        }else ast_dot(d,s,p->x,p->y,0xffe2a8,alpha);
    }
    for(int i=0;i<AST_SHOTS;i++)if(g->shots[i].life)ast_dot(d,s,g->shots[i].x,g->shots[i].y,0xffffff,255);
    for(int i=0;i<AST_UFO_SHOTS;i++)if(g->ufo_shots[i].life)ast_dot(d,s,g->ufo_shots[i].x,g->ufo_shots[i].y,0xff7a6b,255);
    if(g->ufo){
        int copies[4][2],n=ast_copies(g->ufo_x,g->ufo_y,14,copies);
        for(int k=0;k<n;k++)ast_saucer(d,s,ast_sx(g->ufo_x,copies[k][0]),ast_sy(g->ufo_y,copies[k][1]),g->ufo_small,g->ufo_small?0xff8fa3:0x9cf2c2);
    }
    if(g->alive&&!g->hyper_ms&&!g->ready&&!(g->invulnerable_ms&&(g->invulnerable_ms/120)%2)){
        int copies[4][2],n=ast_copies(g->x,g->y,12,copies);
        for(int k=0;k<n;k++)ast_ship_at(d,s,ast_sx(g->x,copies[k][0]),ast_sy(g->y,copies[k][1]),g->angle,16,g->thrust&&g->flame,0xffffff);
    }
    ast_clip_top=0;
    bar(d,s,"Asteroids");
    if(g->ready){
        text(d,s,187,92,34,"ASTEROIDS",0xffffff,BAR,MID);
        text(d,s,187,140,20,"Wheel: turn    Centre: fire (hold)",0xc9d4e8,CAPTION,MID);
        text(d,s,187,162,20,"Hold the screen: thrust",0xc9d4e8,CAPTION,MID);
        text(d,s,187,184,20,"Warp button: hyperspace",0xc9d4e8,CAPTION,MID);
        if(a->best_asteroids)count(d,s,187-40,212,"Best",a->best_asteroids,0x8b9bb8,0xffffff,LEFT);
        text(d,s,187,246,22,"Centre to start",0xffe16a,ROW,MID);
        return;
    }
    /* score top left, ships left top right, both inside the rounded glass */
    text(d,s,50,bar_h+3,20,digits(g->score),0xffffff,ROW,LEFT);
    for(unsigned i=0;i<g->lives&&i<5;i++)
        ast_ship_at(d,s,(318-(int)i*16)*16,(bar_h+13)*16,768,11,0,0xffffff);
    if(g->lives>5){char n[8]={'x',0};const char*v=digits(g->lives);int k=1;while(*v&&k<6)n[k++]=*v++;n[k]=0;
        text(d,s,326,bar_h+30,16,n,0xc9d4e8,CAPTION,RIGHT);}
    /* the Warp button, for touch */
    int ready_warp=g->alive&&!g->hyper_cool_ms;
    fill(d,s,AST_WARP_X,AST_WARP_Y,AST_WARP_W,AST_WARP_H,0x060b18);
    border(d,s,AST_WARP_X,AST_WARP_Y,AST_WARP_W,AST_WARP_H,ready_warp?0x6fb7ff:0x2a3a55);
    text(d,s,AST_WARP_X+AST_WARP_W/2,AST_WARP_Y+4,20,"Warp",ready_warp?0x9fd0ff:0x3e5577,CAPTION,MID);
    if(g->wave_ms&&g->wave_ms<1800){
        char w[16]="Wave ";int k=5;const char*v=digits(g->wave+1);while(*v&&k<14)w[k++]=*v++;w[k]=0;
        text(d,s,187,150,24,w,0xffe16a,ROW,MID);
    }
    if(!g->alive&&g->lives&&!g->respawn_ms)text(d,s,187,150,20,"Clearing a path...",0xc9d4e8,CAPTION,MID);
}
/* Minesweeper in the Windows XP look: a grey window with bevels, red LED
 * counters, the face button and the classic number colours. */
enum { XP_FACE=0xc0c0c0, XP_LIGHT=0xffffff, XP_SHADOW=0x808080, XP_INK=0x000000 };
static void bevel(u32*d,unsigned s,int x,int y,int w,int h,int t,u32 top,u32 bottom){
    for(int i=0;i<t;i++){
        fill(d,s,x+i,y+i,w-2*i,1,top);fill(d,s,x+i,y+i,1,h-2*i,top);
        fill(d,s,x+i,y+h-1-i,w-2*i,1,bottom);fill(d,s,x+w-1-i,y+i+1,1,h-2*i-1,bottom);
    }
}
static void raised(u32*d,unsigned s,int x,int y,int w,int h,int t){bevel(d,s,x,y,w,h,t,XP_LIGHT,XP_SHADOW);}
static void sunken(u32*d,unsigned s,int x,int y,int w,int h,int t){bevel(d,s,x,y,w,h,t,XP_SHADOW,XP_LIGHT);}
/* One seven-segment digit, 11x21; '-' lights the middle bar only. */
static void led_digit(u32*d,unsigned s,int x,int y,char c){
    static const unsigned char segs[10]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
    unsigned on=c=='-'?0x40u:c>='0'&&c<='9'?segs[c-'0']:0u;
    enum{W=11,H=21};
    for(int k=0;k<7;k++){
        u32 col=on&(1u<<k)?0xff0000:0x260000;
        switch(k){
        case 0:fill(d,s,x+2,y,W-4,2,col);break;                  /* top */
        case 3:fill(d,s,x+2,y+H-2,W-4,2,col);break;              /* bottom */
        case 6:fill(d,s,x+2,y+H/2-1,W-4,2,col);break;            /* middle */
        case 5:fill(d,s,x,y+2,2,H/2-3,col);break;                /* top left */
        case 1:fill(d,s,x+W-2,y+2,2,H/2-3,col);break;            /* top right */
        case 4:fill(d,s,x,y+H/2+1,2,H/2-2,col);break;            /* bottom left */
        case 2:fill(d,s,x+W-2,y+H/2+1,2,H/2-2,col);break;        /* bottom right */
        }
    }
}
static void led(u32*d,unsigned s,int x,int y,int value){
    char str[3];
    if(value>999)value=999;
    if(value<-99)value=-99;
    int v=value<0?-value:value;
    str[0]=value<0?'-':(char)('0'+v/100);str[1]=(char)('0'+v/10%10);str[2]=(char)('0'+v%10);
    sunken(d,s,x,y,41,25,1);
    fill(d,s,x+1,y+1,39,23,0x000000);
    for(int i=0;i<3;i++)led_digit(d,s,x+2+i*13,y+2,str[i]);
}
/* The face: smiling, cool in sunglasses after a win, crossed out after a mine. */
static void smiley(u32*d,unsigned s,int x,int y,int mood){
    raised(d,s,x,y,MS_FACE,MS_FACE,2);
    fill(d,s,x+2,y+2,MS_FACE-4,MS_FACE-4,XP_FACE);
    int cx=x+MS_FACE/2,cy=y+MS_FACE/2;
    disc(d,s,cx,cy,9,XP_INK);disc(d,s,cx,cy,8,0xffff00);
    if(mood==1){ /* sunglasses */
        fill(d,s,cx-7,cy-3,14,1,XP_INK);
        fill(d,s,cx-6,cy-3,5,3,XP_INK);fill(d,s,cx+1,cy-3,5,3,XP_INK);
        fill(d,s,cx-8,cy-4,2,1,XP_INK);fill(d,s,cx+6,cy-4,2,1,XP_INK);
    }else if(mood==2){ /* crossed eyes */
        for(int i=-1;i<=1;i++){fill(d,s,cx-4+i,cy-3+i,1,1,XP_INK);fill(d,s,cx-4+i,cy-3-i,1,1,XP_INK);
                               fill(d,s,cx+3+i,cy-3+i,1,1,XP_INK);fill(d,s,cx+3+i,cy-3-i,1,1,XP_INK);}
    }else{fill(d,s,cx-4,cy-4,2,2,XP_INK);fill(d,s,cx+2,cy-4,2,2,XP_INK);}
    if(mood==2){ /* frown */
        fill(d,s,cx-2,cy+3,5,1,XP_INK);fill(d,s,cx-4,cy+4,2,1,XP_INK);fill(d,s,cx+3,cy+4,2,1,XP_INK);
        fill(d,s,cx-5,cy+5,1,1,XP_INK);fill(d,s,cx+5,cy+5,1,1,XP_INK);
    }else{ /* smile */
        fill(d,s,cx-5,cy+2,1,1,XP_INK);fill(d,s,cx+5,cy+2,1,1,XP_INK);
        fill(d,s,cx-4,cy+3,2,1,XP_INK);fill(d,s,cx+3,cy+3,2,1,XP_INK);
        fill(d,s,cx-2,cy+4,5,1,XP_INK);
    }
}
static void mine_icon(u32*d,unsigned s,int cx,int cy,int cell){
    int r=cell*5/16,spike=r+cell/8+1,diag=spike*7/10;
    stroke(d,s,cx-spike,cy,cx+spike,cy,XP_INK,1);
    stroke(d,s,cx,cy-spike,cx,cy+spike,XP_INK,1);
    stroke(d,s,cx-diag,cy-diag,cx+diag,cy+diag,XP_INK,1);
    stroke(d,s,cx-diag,cy+diag,cx+diag,cy-diag,XP_INK,1);
    disc(d,s,cx,cy,r,XP_INK);
    int g=cell>20?3:2;
    fill(d,s,cx-r/2-1,cy-r/2-1,g,g,XP_LIGHT);
}
static void flag_icon(u32*d,unsigned s,int x,int y,int cell){
    int cx=x+cell/2+1,top=y+cell*3/16,h=cell*6/16+1,pole=y+cell*12/16;
    int w=cell*6/16;
    for(int i=0;i<h;i++){ /* a red pennant pointing left */
        int half=h/2,len=w*(i<=half?i:h-1-i)/(half?half:1);
        fill(d,s,cx-len,top+i,len+1,1,0xff0000);
    }
    fill(d,s,cx,top,1,pole-top,XP_INK);
    fill(d,s,cx-cell/8,pole,cell/4+1,1,XP_INK);
    fill(d,s,cx-cell/4,pole+1,cell/2+1,cell>20?2:1,XP_INK);
}
static void mark_icon(u32*d,unsigned s,int x,int y,int cell){
    if(cell>20)face_text(d,s,&bold18,x+cell/2,y,cell,"?",XP_INK,MID,0);
    else{face_text(d,s,&sans14,x+cell/2,y,cell,"?",XP_INK,MID,0);
         face_text(d,s,&sans14,x+cell/2+1,y,cell,"?",XP_INK,MID,0);}
}
static void mines_chooser(u32*d,unsigned s,const ArcadeApp*a){
    static const char *const names[MS_LEVELS]={"Beginner","Intermediate","Expert"};
    static const char *const sizes[MS_LEVELS]={"9 x 9, 10 mines","16 x 16, 40 mines","30 x 16, 99 mines"};
    int x=MS_CHOOSER_X,y=MS_CHOOSER_Y,w=SCREEN_W-2*MS_CHOOSER_X;
    int h=MS_CHOOSER_HEAD+MS_LEVELS*MS_CHOOSER_ROW+28;
    fill(d,s,x+3,y+3,w,h,0x404040);                     /* drop shadow */
    fill(d,s,x,y,w,h,0x0054e3);                         /* Luna frame */
    for(int i=0;i<MS_CHOOSER_HEAD;i++)                  /* title bar */
        fill(d,s,x,y+i,w,1,i<MS_CHOOSER_HEAD/2?0x0a5fe8-0x000300*(unsigned)(MS_CHOOSER_HEAD/2-i):0x0058e6);
    text(d,s,x+10,y+5,20,"Game Level",XP_LIGHT,ROW,LEFT);
    fill(d,s,x+3,y+MS_CHOOSER_HEAD,w-6,h-MS_CHOOSER_HEAD-3,0xece9d8);
    for(int i=0;i<MS_LEVELS;i++){
        int ry=y+MS_CHOOSER_HEAD+i*MS_CHOOSER_ROW,on=i==a->mines_level;
        u32 ink=on?XP_LIGHT:XP_INK,quiet=on?0xdce6f8:0x555555;
        if(on)fill(d,s,x+6,ry+3,w-12,MS_CHOOSER_ROW-4,0x316ac5);
        /* a radio button */
        disc(d,s,x+20,ry+MS_CHOOSER_ROW/2+1,6,on?XP_LIGHT:0x7f9db9);
        disc(d,s,x+20,ry+MS_CHOOSER_ROW/2+1,5,XP_LIGHT);
        if(on)disc(d,s,x+20,ry+MS_CHOOSER_ROW/2+1,2,0x21a121);
        text(d,s,x+34,ry+2,20,names[i],ink,ROW,LEFT);
        text(d,s,x+34,ry+21,16,sizes[i],quiet,CAPTION,LEFT);
        unsigned best=a->best_mines[i];
        char str[16];int n=0;
        if(best){const char*v=digits(best);while(*v&&n<10)str[n++]=*v++;str[n++]='s';}
        else{str[n++]='-';str[n++]='-';}
        str[n]=0;
        text(d,s,x+w-14,ry+2,20,"Best",quiet,CAPTION,RIGHT);
        text(d,s,x+w-14,ry+19,20,str,ink,ROW,RIGHT);
    }
    text(d,s,SCREEN_W/2,y+h-27,22,"Wheel to choose, Centre to start",0x333333,CAPTION,MID);
}
static void minesweeper(u32*d,unsigned s,const ArcadeApp*a){
    const Q2Mini*g=&a->mini;
    static const u32 counts[9]={0,0x0000ff,0x008000,0xff0000,0x000080,0x800000,0x008080,0x000000,0x808080};
    MinesLayout l=app_mines_layout(a);
    int bar_h=arcade_bar_h(T),c=l.cell,lost=g->finished&&!g->won;
    fill(d,s,0,bar_h,SCREEN_W,SCREEN_H-bar_h,XP_FACE);
    bar(d,s,"Minesweeper");
    /* the window's raised frame, the header and the board's well */
    raised(d,s,l.head_x-6,bar_h,l.head_w+12,l.y+l.h+3+5-bar_h,3);
    sunken(d,s,l.head_x,l.head_y,l.head_w,l.head_h,2);
    led(d,s,l.head_x+5,l.head_y+(l.head_h-25)/2,g->mine_total-g->flags_placed);
    led(d,s,l.head_x+l.head_w-5-41,l.head_y+(l.head_h-25)/2,(int)g->elapsed_s);
    smiley(d,s,l.face_x,l.face_y,g->won?1:lost?2:0);
    sunken(d,s,l.x-3,l.y-3,l.w+6,l.h+6,3);
    for(int row=0;row<g->rows;row++)for(int vc=0;vc<l.vis;vc++){
        int col=g->view+vc,i=row*g->cols+col;
        int x=l.x+vc*c,y=l.y+row*c;
        int mine=g->mines[row][col],flag=g->flagged[row][col];
        if(g->revealed[row][col]||(lost&&mine&&flag!=1)||(lost&&flag==1&&!mine)){
            fill(d,s,x,y,c,c,i==g->boom?0xff0000:XP_FACE);
            fill(d,s,x,y,c,1,XP_SHADOW);fill(d,s,x,y,1,c,XP_SHADOW);
            if(mine)mine_icon(d,s,x+c/2,y+c/2,c);
            else if(flag==1&&lost){ /* a wrong flag: the mine crossed out in red */
                mine_icon(d,s,x+c/2,y+c/2,c);
                stroke(d,s,x+3,y+3,x+c-3,y+c-3,0xff0000,c>20?2:1);
                stroke(d,s,x+3,y+c-3,x+c-3,y+3,0xff0000,c>20?2:1);
            }else if(g->adj[row][col]){
                char digit[2]={(char)('0'+g->adj[row][col]),0};
                face_text(d,s,c>20?&bold14:&bold10,x+c/2+1,y+1,c,digit,counts[g->adj[row][col]],MID,0);
            }
        }else{
            fill(d,s,x,y,c,c,XP_FACE);
            raised(d,s,x,y,c,c,2);
            if(flag==1)flag_icon(d,s,x,y,c);
            else if(flag==2)mark_icon(d,s,x,y,c);
        }
        if(i==g->cursor&&!g->ready&&!g->finished){
            border(d,s,x,y,c,c,XP_INK);
            border(d,s,x+1,y+1,c-2,c-2,0xffe000);
            border(d,s,x+2,y+2,c-4,c-4,0xffe000);
            if(c>20)border(d,s,x+3,y+3,c-6,c-6,XP_INK);
        }
    }
    /* Expert scrolls: arrows show more columns either side. */
    if(g->cols>l.vis){
        int my=l.y+l.h/2;
        for(int i=0;i<6;i++){
            if(g->view>0)fill(d,s,l.x-12+i,my-i,1,2*i+1,XP_INK);
            if(g->view+l.vis<g->cols)fill(d,s,l.x+l.w+11-i,my-i,1,2*i+1,XP_INK);
        }
    }
    if(g->ready)mines_chooser(d,s,a);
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
    /* A directional triangular player. */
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
    /* Inset from the panel's rounded bottom corners. */
    text(d,s,58,294,17,orbit_name(o->mode),accent,CAPTION,LEFT);
    if(!o->ready){
        text(d,s,187,294,17,orbit_pattern_name(o->pattern),accent,CAPTION,MID);
        count(d,s,317,294,"Streak",o->combo,0xaab8ce,0xffffff,RIGHT);
    }
}
/* Original vector tube: a twelve-sided web with a claw on its outer rim. */
typedef struct {int x,y;} TempestPoint;
static TempestPoint tempest_point(int lane,int depth){
    int a=lane*1024/TEMPEST_LANES;
    int scale=120+depth*880/1000;
    return (TempestPoint){TEMPEST_CX+original_cos(a)*112/65536*scale/1000,
                         TEMPEST_CY+original_sin(a)*108/65536*scale/1000};
}
static TempestPoint tempest_mid(int lane,int depth){
    TempestPoint a=tempest_point(lane,depth),b=tempest_point((lane+1)%TEMPEST_LANES,depth);
    return (TempestPoint){(a.x+b.x)/2,(a.y+b.y)/2};
}
static void tempest_line(u32*d,unsigned s,TempestPoint a,TempestPoint b,u32 c,int thick){
    stroke(d,s,a.x,a.y,b.x,b.y,c,thick);
}
static void tempest_render(u32*d,unsigned s,const ArcadeApp*a){
    const Q2Tempest*g=&a->tempest;
    static const u32 colors[]={0x39aaff,0xab83ff,0x39e6ba,0xff9965};
    u32 web=colors[(g->wave-1u)%4u];
    fill(d,s,0,0,SCREEN_W,SCREEN_H,0x050913);
    bar(d,s,"Tempest");
    count(d,s,28,38,"Score",g->score,0x9fb2d0,0xffffff,LEFT);
    count(d,s,347,38,"Best",a->best_tempest,0x9fb2d0,0xffffff,RIGHT);
    count(d,s,28,58,"Wave",g->wave,0x9fb2d0,0xffffff,LEFT);
    count(d,s,347,58,"Lives",g->lives,0x9fb2d0,0xffdf58,RIGHT);
    for(int i=0;i<TEMPEST_LANES;i++){
        int next=(i+1)%TEMPEST_LANES;
        tempest_line(d,s,tempest_point(i,0),tempest_point(i,1000),web,1);
        for(int z=0;z<=1000;z+=200)
            tempest_line(d,s,tempest_point(i,z),tempest_point(next,z),web,z==1000?2:1);
    }
    TempestPoint p=tempest_point(g->lane,1000),q=tempest_point((g->lane+1)%TEMPEST_LANES,1000);
    tempest_line(d,s,p,q,0xffe16a,3);
    for(int i=0;i<TEMPEST_SHOTS;i++){
        const TempestShot*b=&g->shots[i];
        if(!b->active)continue;
        int end=b->depth+65;if(end>1000)end=1000;
        tempest_line(d,s,tempest_mid(b->lane,b->depth),tempest_mid(b->lane,end),0xfff6a2,2);
    }
    for(int i=0;i<TEMPEST_ENEMIES;i++){
        const TempestEnemy*e=&g->enemies[i];if(!e->active)continue;
        TempestPoint v=tempest_mid(e->lane,e->depth);
        int size=3+e->depth/150;
        u32 c=e->kind?0xff598b:0xffb23d;
        if(e->kind){
            stroke(d,s,v.x-size,v.y-size,v.x+size,v.y+size,c,2);
            stroke(d,s,v.x+size,v.y-size,v.x-size,v.y+size,c,2);
            stroke(d,s,v.x-size,v.y-size,v.x+size,v.y-size,c,1);
            stroke(d,s,v.x-size,v.y+size,v.x+size,v.y+size,c,1);
        }else{
            stroke(d,s,v.x,v.y-size,v.x+size,v.y,c,2);
            stroke(d,s,v.x+size,v.y,v.x,v.y+size,c,2);
            stroke(d,s,v.x,v.y+size,v.x-size,v.y,c,2);
            stroke(d,s,v.x-size,v.y,v.x,v.y-size,c,2);
        }
    }
    /* Claw spans the selected rim segment; inward prongs point down its lane. */
    TempestPoint left={(3*p.x+q.x)/4,(3*p.y+q.y)/4};
    TempestPoint right={(p.x+3*q.x)/4,(p.y+3*q.y)/4};
    TempestPoint inner=tempest_mid(g->lane,850);
    u32 ship=g->invulnerable_ms&&(g->invulnerable_ms/100u)%2u?0x998745:0xfff4a1;
    tempest_line(d,s,left,right,ship,3);
    tempest_line(d,s,left,inner,ship,2);
    tempest_line(d,s,right,inner,ship,2);
    if(g->ready||g->intermission_ms){
        fill(d,s,83,133,209,77,0x10182b);
        border(d,s,83,133,209,77,web);
        text(d,s,187,139,29,g->ready?"TEMPEST":"WAVE CLEARED",0xffe16a,BAR,MID);
        text(d,s,187,174,25,g->ready?"Centre to start":"Next wave incoming",0xffffff,CAPTION,MID);
    }
    text(d,s,187,297,18,"Wheel: steer   Centre: fire   Back: pause",0xb4c7e3,CAPTION,MID);
}
/* Burrow: a garden cut away, warm earth with dark tunnels. The earth is drawn once for each maze
 * and kept; the mole, the beetles and what they eat go over it. Sizes in 1/16 px. */
static const struct {u32 earth,rim,tunnel,grass;} garden[BUR_MAZES]={
    {0x6b4529,0x9c6b41,0x21140d,0x4f8a3c},{0x7c3f2c,0xb26a4a,0x260f0b,0x6d8f35},
    {0x4a5236,0x7d8857,0x14180d,0x3f7d55},{0x514458,0x84718f,0x17111c,0x55737e}};
static u32 bur_soil[SCREEN_W*SCREEN_H];
static u32 bur_sown[SCREEN_W*SCREEN_H];           /* the earth with this garden's seeds on it */
static unsigned char bur_seeds[BUR_ROWS][BUR_COLS]; /* the seeds drawn there */
static int bur_soil_of=-1;
static u32 mix(u32 a,u32 b,int k){ /* k of 16 of b */
    u32 out=0;
    for(int c=0;c<24;c+=8)out|=((((a>>c)&255)*(u32)(16-k)+((b>>c)&255)*(u32)k)/16)<<c;
    return out;
}
static unsigned grain(int x,int y){
    unsigned h=(unsigned)x*374761393u+(unsigned)y*668265263u;
    h=(h^(h>>13))*1274126177u;
    return h^(h>>16);
}
static int root_fast(unsigned v){ /* root() counts up; a frame here needs thousands */
    unsigned r=0,bit=1u<<18;
    while(bit>v)bit>>=2;
    for(;bit;bit>>=2){
        if(v>=r+bit){v-=r+bit;r=(r>>1)+bit;}
        else r>>=1;
    }
    return (int)r;
}
/* Squared distance, 1/16 px, from a pixel to the nearest tunnel's middle line. */
static int bur_reach(int maze,int px,int py){
    int c=px/BUR_CELL,r=py/BUR_CELL,best=1<<20;
    for(int rr=r-1;rr<=r+1;rr++)for(int cc=c-1;cc<=c+1;cc++){
        if(cc<-1||cc>BUR_COLS||rr<0||rr>=BUR_ROWS||!bur_open(maze,cc,rr))continue;
        int dx=(px-cc*BUR_CELL)*16+8-BUR_CELL*8,dy=(py-rr*BUR_CELL)*16+8-BUR_CELL*8;
        for(int dir=0;dir<4;dir++){ /* half way to each open neighbour */
            int sc=bur_step_c(dir),sr=bur_step_r(dir),ex=dx,ey=dy;
            if(bur_open(maze,cc+sc,rr+sr)){
                int along=dx*sc+dy*sr,half=BUR_CELL*8;
                along=along<0?0:along>half?half:along;
                ex-=along*sc;ey-=along*sr;
            }
            int dd=ex*ex+ey*ey;
            if(dd<best)best=dd;
        }
    }
    return best;
}
static void bur_dig(int maze){
    enum{IN=100,RIM=122,W=BUR_COLS*BUR_CELL,H=BUR_ROWS*BUR_CELL}; /* a tunnel's half width, and its rim's */
    u32 earth=garden[maze].earth,rim=garden[maze].rim,tunnel=garden[maze].tunnel,grass=garden[maze].grass;
    for(int y=0;y<SCREEN_H;y++)for(int x=0;x<SCREEN_W;x++){
        unsigned g=grain(x,y),clod=grain(x/5+y/7,y/4);
        u32 c=mix(earth,0,(int)(clod%3)+(g%11==0?3:0));
        if(g%61==0)c=mix(c,rim,9);
        int blade=BUR_Y-7+(int)(grain(x/2,3)%6); /* the lawn's edge over the earth */
        if(y<blade)c=mix(grass,0,10-(y>blade-3?5:0)+(int)(grain(x/2,y/6)%2));
        int fx=x-BUR_X,fy=y-BUR_Y;
        if(fy>=0&&fy<H&&fx>=-BUR_X&&fx<W+BUR_X){
            int past=fx<0||fx>=W,dd=past?1<<20:bur_reach(maze,fx,fy);
            if(past){ /* the way round runs off the glass */
                int row=fy/BUR_CELL;
                if(bur_open(maze,0,row)){int dy=(fy-row*BUR_CELL)*16+8-BUR_CELL*8;dd=dy*dy;}
            }
            if(dd<(RIM+16)*(RIM+16)){
                int v=root_fast((unsigned)dd);
                if(v>=RIM)c=mix(rim,c,v-RIM);
                else if(v>=IN+16)c=rim;
                else if(v>=IN)c=mix(tunnel,rim,v-IN);
                else c=g%23==0?mix(tunnel,rim,3):tunnel;
            }
        }
        bur_soil[x*SCREEN_H+SCREEN_H-1-y]=bur_sown[x*SCREEN_H+SCREEN_H-1-y]=0xff000000u|c;
    }
    for(int r=0;r<BUR_ROWS;r++)for(int c=0;c<BUR_COLS;c++)bur_seeds[r][c]=0;
    bur_soil_of=maze;
}
/* An antialiased ellipse, its long half rx along (co, si) in 65536ths. */
static void blob(u32*d,unsigned s,int cx,int cy,int rx,int ry,int co,int si,u32 color,int alpha){
    int big=(rx>ry?rx:ry)+16;
    if(rx<4||ry<4)return;
    int small=rx<ry?rx:ry;
    int whole=256-8*256/small,solid=whole>0?whole*whole:-1; /* inside this, no edge to soften */
    for(int x=(cx-big)>>4;x<=(cx+big)>>4;x++)for(int y=(cy-big)>>4;y<=(cy+big)>>4;y++){
        if(x<0||x>=SCREEN_W||y<0||y>=SCREEN_H)continue;
        int dx=x*16+8-cx,dy=y*16+8-cy;
        int u=(dx*co+dy*si)>>16,v=(dy*co-dx*si)>>16;
        /* how far out along this ray, 256 on the edge */
        int uu=u*256/rx,vv=v*256/ry,q=uu*uu+vv*vv;
        if(q>=400*400)continue;
        int k=q<=solid?16:(256-root_fast((unsigned)q))*small/256+8; /* 1/16 px inside */
        if(k>0)dab(d,s,x,y,color,(unsigned)(k>=16?alpha:alpha*k/16));
    }
}
/* Only the seeds that came or went since the last frame are drawn. */
static void bur_sow(const Q2Burrow*g){
    int shade=dimmed;
    dimmed=0;
    for(int r=0;r<BUR_ROWS;r++)for(int c=0;c<BUR_COLS;c++){
        int seed=g->food[r][c]==BUR_SEED,left=BUR_X+c*BUR_CELL,top=BUR_Y+r*BUR_CELL;
        if(seed==bur_seeds[r][c])continue;
        bur_seeds[r][c]=(unsigned char)seed;
        if(seed)blob(bur_sown,SCREEN_H,left*16+BUR_CELL*8,top*16+BUR_CELL*8,30,19,46341,(r+c)&1?46341:-46341,0xf3dfa6,255);
        else for(int x=left;x<left+BUR_CELL;x++)for(int y=top;y<top+BUR_CELL;y++)
            bur_sown[x*SCREEN_H+SCREEN_H-1-y]=bur_soil[x*SCREEN_H+SCREEN_H-1-y];
    }
    dimmed=shade;
}
static void bur_disc(u32*d,unsigned s,int cx,int cy,int r,u32 color,int alpha){blob(d,s,cx,cy,r,r,65536,0,color,alpha);}
/* (u, v) along and across a heading, onto the screen */
typedef struct {int x,y,co,si;} BurPose;
static int pose_x(const BurPose*p,int u,int v){return p->x+(int)(((long long)u*p->co-(long long)v*p->si)>>16);}
static int pose_y(const BurPose*p,int u,int v){return p->y+(int)(((long long)u*p->si+(long long)v*p->co)>>16);}
static void part(u32*d,unsigned s,const BurPose*p,int u,int v,int ru,int rv,u32 c){
    blob(d,s,pose_x(p,u,v),pose_y(p,u,v),ru,rv,p->co,p->si,c,255);
}
/* From above: velvet body, spade paws rowing at the sides, pink snout and a miner's lamp. */
static void mole(u32*d,unsigned s,int x,int y,int angle,int size,int stride,int lamp){
    BurPose p={x,y,ast_cos(angle),ast_sin(angle)};
    #define Z(n) ((n)*size/16)
    int row=stride<8?stride-4:12-stride; /* -4..4 */
    for(int side=-1;side<=1;side+=2){
        part(d,s,&p,Z(34+side*row*7),Z(side*74),Z(34),Z(22),0xf0a58c);
        part(d,s,&p,Z(-66-side*row*5),Z(side*56),Z(20),Z(16),0xd98a74);
    }
    part(d,s,&p,Z(-112),0,Z(24),Z(8),0xd98a74);
    part(d,s,&p,Z(-14),0,Z(100),Z(78),0x4c4a5e);
    part(d,s,&p,Z(-30),0,Z(68),Z(50),0x67647d);
    part(d,s,&p,Z(62),0,Z(48),Z(44),0x5a576e);
    part(d,s,&p,Z(102),0,Z(24),Z(22),0xff9db0);
    for(int side=-1;side<=1;side+=2)part(d,s,&p,Z(72),Z(side*24),Z(10),Z(10),0x0b0a10);
    part(d,s,&p,Z(36),0,Z(20),Z(24),lamp?0xfff3b0:0xb9b4c9);
    #undef Z
}
static void beetle(u32*d,unsigned s,int x,int y,int dir,int size,int stride,u32 shell,int scared){
    int angle=dir*256+768;
    BurPose p={x,y,ast_cos(angle),ast_sin(angle)};
    #define Z(n) ((n)*size/16)
    u32 leg=scared?0x9a917c:0x0d0b0a,head=scared?0xb8ae96:0x2a2422;
    int row=(stride<4?stride:8-stride)*5-10;
    ast_clip_top=0;
    for(int side=-1;side<=1;side+=2){
        for(int i=-1;i<=1;i++){
            int kick=(i&1?row:-row)*side;
            int kx=pose_x(&p,Z(i*44-8+kick/2),Z(side*84)),ky=pose_y(&p,Z(i*44-8+kick/2),Z(side*84));
            u32 c=shaded(scared?leg:0x8d7b66);
            ast_wu(d,s,pose_x(&p,Z(i*30-6),Z(side*40))-8,pose_y(&p,Z(i*30-6),Z(side*40))-8,kx-8,ky-8,c,255);
            ast_wu(d,s,kx-8,ky-8,pose_x(&p,Z(i*62-8+kick),Z(side*108))-8,pose_y(&p,Z(i*62-8+kick),Z(side*108))-8,c,255);
        }
        part(d,s,&p,Z(94),Z(side*26),Z(24),Z(9),scared?leg:0xd8c7a8); /* jaws */
    }
    part(d,s,&p,Z(62),0,Z(36),Z(40),head);
    part(d,s,&p,Z(-12),0,Z(80),Z(64),mix(shell,0,7));
    for(int side=-1;side<=1;side+=2){
        part(d,s,&p,Z(-14),Z(side*30),Z(70),Z(28),shell);
        part(d,s,&p,Z(4),Z(side*36),Z(28),Z(9),mix(shell,0xffffff,8));
        part(d,s,&p,Z(72),Z(side*22),Z(12),Z(12),scared?0x3a3428:0xffffff);
    }
    #undef Z
}
static void glowcap(u32*d,unsigned s,int cx,int cy,int pulse){
    bur_disc(d,s,cx,cy-8,150+pulse*4,0x58f0c0,34);
    bur_disc(d,s,cx,cy-8,110+pulse*3,0x58f0c0,44);
    blob(d,s,cx,cy+44,30,46,65536,0,0xf4ead2,255);
    blob(d,s,cx,cy-12,88,60,65536,0,0x37c89b,255);
    blob(d,s,cx-22,cy-34,34,18,65536,0,0x9ffbe0,255);
    bur_disc(d,s,cx+38,cy-14,14,0xd6fff2,255);
}
static void truffle(u32*d,unsigned s,int cx,int cy){
    bur_disc(d,s,cx,cy+4,92,0x2e1d16,255);
    bur_disc(d,s,cx-34,cy-16,54,0x5a3a2a,255);
    bur_disc(d,s,cx+36,cy-24,48,0x4d3024,255);
    bur_disc(d,s,cx+8,cy+34,52,0x54362a,255);
    bur_disc(d,s,cx-44,cy-34,16,0xb98d66,255);
    bur_disc(d,s,cx+30,cy-42,12,0xb98d66,255);
}
static void plug(u32*d,unsigned s,int cx,int cy,int maze,unsigned ms){
    u32 earth=garden[maze].earth,rim=garden[maze].rim;
    int k=ms>1500?16:6+(int)(ms*10/1500); /* it crumbles away */
    if(ms>BUR_PLUG_MS-120)k=11;
    static const int clod[6][3]={{-58,-40,52},{46,-54,50},{62,34,52},{-44,50,54},{4,0,70},{6,-70,34}};
    for(int i=0;i<6;i++)bur_disc(d,s,cx+clod[i][0]*k/16,cy+clod[i][1]*k/16,clod[i][2]*k/16,i&1?mix(earth,rim,9):mix(earth,rim,4),255);
    bur_disc(d,s,cx-20*k/16,cy-24*k/16,22*k/16,mix(rim,0xffffff,4),255);
}
static void burrow_render(u32*d,unsigned s,const ArcadeApp*a){
    static const u32 shells[BUR_BEETLES]={0x2f9e62,0x8a4fd0,0xc9702c,0x3f7fb8};
    const Q2Burrow*g=&a->burrow;
    int bar_h=arcade_bar_h(T),title=g->phase==BUR_TITLE,mx,my;
    if(bur_soil_of!=g->maze)bur_dig(g->maze);
    bur_sow(g);
    for(int x=0;x<SCREEN_W;x++){
        const u32*from=bur_sown+x*SCREEN_H;
        u32*to=d+x*s;
        if(dimmed)for(int y=0;y<SCREEN_H;y++)to[y]=0xff000000u|shaded(from[y]);
        else for(int y=0;y<SCREEN_H;y++)to[y]=from[y];
    }
    int flash=g->phase==BUR_CLEARED&&(g->phase_ms/200)%2;
    int pulse=(int)(g->clock_ms/60%16);
    pulse=pulse<8?pulse:16-pulse;
    bur_pos(&g->mole,&mx,&my);
    int sx=BUR_X*16+mx/16,sy=BUR_Y*16+my/16;
    if(g->glow_ms&&!(g->glow_ms<1600&&(g->glow_ms/160)%2)) /* lamp light round the mole */
        for(int i=0;i<3;i++)bur_disc(d,s,sx,sy,(44-i*11)*16+pulse*6,0xffdf80,20);
    for(int r=0;r<BUR_ROWS;r++)for(int c=0;c<BUR_COLS;c++){
        int cx=(BUR_X+c*BUR_CELL)*16+BUR_CELL*8,cy=(BUR_Y+r*BUR_CELL)*16+BUR_CELL*8;
        if(g->food[r][c]==BUR_GLOWCAP)glowcap(d,s,cx,cy,pulse);
    }
    for(int i=0;i<bur_beetles(g);i++){ /* the holes they come from, lit up just before */
        const BurBeetle*b=&g->beetles[i];
        int cx=(BUR_X+b->hole_c*BUR_CELL)*16+BUR_CELL*8,cy=(BUR_Y+b->hole_r*BUR_CELL)*16+BUR_CELL*8;
        bur_disc(d,s,cx,cy,100,mix(shells[i],0,b->state==BEETLE_HIDDEN?6:10),255);
        bur_disc(d,s,cx,cy,78,0x050302,255);
        if(b->state==BEETLE_HIDDEN&&b->wait_ms<900&&!title)beetle(d,s,cx,cy,BUR_UP,16-(int)(b->wait_ms*10/900),0,shells[i],0);
    }
    if(g->truffle_ms&&!(g->truffle_ms<2000&&(g->truffle_ms/200)%2))
        truffle(d,s,(BUR_X+g->start_c*BUR_CELL)*16+BUR_CELL*8,(BUR_Y+g->start_r*BUR_CELL)*16+BUR_CELL*8);
    for(int i=0;i<BUR_PLUGS;i++)if(g->plugs[i].ms)
        plug(d,s,(BUR_X+g->plugs[i].c*BUR_CELL)*16+BUR_CELL*8,(BUR_Y+g->plugs[i].r*BUR_CELL)*16+BUR_CELL*8,g->maze,g->plugs[i].ms);
    enum{ROUND=BUR_COLS*BUR_CELL*16};
    if(g->phase!=BUR_CLEARED)for(int i=0;i<bur_beetles(g);i++){
        const BurBeetle*b=&g->beetles[i];
        if(b->state!=BEETLE_OUT||(g->phase==BUR_CAUGHT&&g->phase_ms<900))continue;
        int bx,by,pale=b->scared&&!(g->glow_ms<1600&&(g->glow_ms/160)%2);
        bur_pos(&b->at,&bx,&by);
        bx=BUR_X*16+bx/16;by=BUR_Y*16+by/16;
        int legs=(int)(g->clock_ms/(b->scared?50:35)%8);
        for(int k=-1;k<=1;k++)if(!k||(k<0?bx>(SCREEN_W-BUR_X)*16:bx<BUR_X*16))
            beetle(d,s,bx+k*ROUND,by,b->at.dir,16,legs,pale?0xe6dcc2:shells[i],pale);
    }
    int angle=g->mole.dir*256+768,size=16;
    if(g->phase==BUR_CAUGHT){ /* it spins down into the ground */
        int gone=1400-(int)g->phase_ms;
        if(gone>400){angle+=(gone-400)*2;size=16-(gone-400)*16/900;}
    }
    if(size>2&&!g->ended)for(int k=-1;k<=1;k++)if(!k||(k<0?sx>(SCREEN_W-BUR_X)*16:sx<BUR_X*16))
        mole(d,s,sx+k*ROUND,sy,angle&1023,size,g->moving&&g->phase==BUR_RUN?(int)(g->clock_ms/20%16):4,g->glow_ms>0);
    if(g->wish!=g->mole.dir&&(g->phase==BUR_RUN||g->phase==BUR_READY)){ /* the turn it will take */
        int wx=sx+bur_step_c(g->wish)*200,wy=sy+bur_step_r(g->wish)*200;
        int ux=bur_step_c(g->wish)*40,uy=bur_step_r(g->wish)*40;
        ast_clip_top=bar_h;
        for(int o=-8;o<=8;o+=8){
            int ox=uy?0:o,oy=uy?o:0;
            ast_wu(d,s,wx-uy+ox-8,wy-ux+oy-8,wx+ux+ox-8,wy+uy+oy-8,0xffe16a,255);
            ast_wu(d,s,wx+uy+ox-8,wy+ux+oy-8,wx+ux+ox-8,wy+uy+oy-8,0xffe16a,255);
        }
        ast_clip_top=0;
    }
    if(g->pop_ms&&g->phase!=BUR_CAUGHT){
        int px=BUR_X+g->pop_x,py=BUR_Y+g->pop_y-18-(int)(800-g->pop_ms)/80;
        px=px<40?40:px>SCREEN_W-40?SCREEN_W-40:px;
        text(d,s,px+1,py+1,16,digits(g->pop),0,CAPTION,MID);
        text(d,s,px,py,16,digits(g->pop),0xffe16a,CAPTION,MID);
    }
    bar(d,s,"Burrow");
    if(title){
        round_box(d,s,48,74,279,204,10,garden[g->maze].rim);
        round_box(d,s,50,76,275,200,8,0x1a100a);
        mole(d,s,112*16,102*16,0,30,4,1);
        beetle(d,s,262*16,102*16,BUR_LEFT,28,2,shells[0],0);
        text(d,s,187,85,34,"BURROW",0xffffff,BAR,MID);
        text(d,s,187,126,20,"Wheel or swipe: turn",0xe8d9bd,CAPTION,MID);
        text(d,s,187,146,20,"Centre: plug the tunnel behind",0xe8d9bd,CAPTION,MID);
        text(d,s,187,170,20,"Glowcaps make beetles run",0xbfae90,CAPTION,MID);
        if(a->best_burrow){
            int w=face_width(face_of(CAPTION),"Best",0)+5+face_width(face_of(CAPTION),digits(a->best_burrow),0);
            count(d,s,187-w/2,200,"Best",a->best_burrow,0xbfae90,0xffffff,LEFT);
        }
        text(d,s,187,238,22,"Centre to start",0xffe16a,ROW,MID);
        return;
    }
    /* score, plugs ready, lives: inside the rounded glass */
    int mid=bar_h+(BUR_Y-3-bar_h)/2;
    text(d,s,44,mid-10,20,digits(g->score),0xffffff,ROW,LEFT);
    for(int i=0;i<BUR_MAX_CHARGES;i++){
        int cx=(172+i*15)*16;
        bur_disc(d,s,cx,mid*16,84,0x000000,110);
        if((unsigned)i<g->charges){bur_disc(d,s,cx,mid*16,68,garden[g->maze].rim,255);bur_disc(d,s,cx-20,mid*16-22,20,0xf0d2ac,255);}
    }
    for(unsigned i=0;i+1<g->lives;i++)mole(d,s,(324-(int)i*19)*16,mid*16,768,13,4,0);
    if(g->phase==BUR_READY||flash){
        const char*say=flash?"Garden cleared!":g->level==1?"Ready?":0;
        char w[16]="Garden ";
        if(!say){int k=7;const char*v=digits(g->level);while(*v&&k<14)w[k++]=*v++;w[k]=0;say=w;}
        int wide=face_width(face_of(ROW),say,0)+32;
        round_box(d,s,187-wide/2,143,wide,30,8,0x1a100a);
        text(d,s,187,143,30,say,0xffe16a,ROW,MID);
    }
}
void app_render(const ArcadeApp *a, u32 *d, unsigned s) {
    if(a->view==VIEW_PLAY && a->game==ARCADE_MAHJONG){mj_render(&a->mahjong,d,s);return;}
    if(a->view==VIEW_PLAY && a->game==ARCADE_CRUSH){
        crush_render(&a->crush,d,s);
        return;
    }
    if(a->view==VIEW_PLAY && a->game==ARCADE_DIAMOND){
        diamond_render(&a->diamond,d,s);
        return;
    }
    T=&a->theme;
    dimmed=app_popup(a).rows>0;
    fill(d,s,0,0,SCREEN_W,SCREEN_H,T->page);
    if(a->view==VIEW_SELECT){menu(d,s,a);return;}
    if(a->game>=ARCADE_SUDOKU&&a->game<=ARCADE_SNAKE)originals(d,s,a);
    else if(a->game==ARCADE_PONG)pong(d,s,a);
    else if(a->game==ARCADE_BLOCKS)blocks(d,s,a);
    else if(a->game==ARCADE_BREAKOUT)breakout(d,s,a);
    else if(a->game==ARCADE_ASTEROIDS)asteroids(d,s,a);
    else if(a->game==ARCADE_POOL)pool_render(d,s,a);
    else if(a->game==ARCADE_ORBIT)orbit_render(d,s,a);
    else if(a->game==ARCADE_TEMPEST)tempest_render(d,s,a);
    else if(a->game==ARCADE_BURROW)burrow_render(d,s,a);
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
        if(a->game==ARCADE_MINES)heading=!a->mini.won?"Mine Hit":a->mines_record?"New Best Time":"Board Cleared";
        if(a->game==ARCADE_ASTEROIDS&&a->asteroids.score&&a->asteroids.score>=a->best_asteroids)heading="New High Score";
        if(a->game==ARCADE_BURROW&&a->burrow.score&&a->burrow.score>=a->best_burrow)heading="New High Score";
        popup(d,s,a,heading,names);
    } else if(a->solitaire_confirm) {
        static const char *const names[]={"Cancel","New Game"};
        popup(d,s,a,"New Game?",names);
    }
}
