/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "app.h"
#include "../../../src/say.h"
static void fill(uint32_t*d,unsigned s,int x,int y,int w,int h,uint32_t c){
    if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
    if(x+w>CRUSH_SCREEN_W)w=CRUSH_SCREEN_W-x;
    if(y+h>CRUSH_SCREEN_H)h=CRUSH_SCREEN_H-y;
    if(w<=0||h<=0)return;
    for(int i=x;i<x+w;i++)for(int j=y;j<y+h;j++)d[i*s+CRUSH_SCREEN_H-1-j]=0xff000000u|c;
}
static void border(uint32_t*d,unsigned s,int x,int y,int w,int h,uint32_t c){
    fill(d,s,x,y,w,1,c);fill(d,s,x,y+h-1,w,1,c);
    fill(d,s,x,y,1,h,c);fill(d,s,x+w-1,y,1,h,c);
}
/* 5x7 pixel font: uppercase, digits, spaces, and small punctuation. */
static const unsigned char glyph[40][7]={
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
{14,17,16,23,17,17,14},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
{1,1,1,1,17,17,14},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},
{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
{14,17,17,15,1,2,12},{0,0,0,0,0,0,0},{0,4,4,4,4,0,4},
{0,0,0,31,0,0,0},{0,0,0,0,0,6,6}
};
static int index(char c){
    if(c>='a'&&c<='z')c-=32;
    if(c>='A'&&c<='Z')return c-'A';
    if(c>='0'&&c<='9')return c-'0'+26;
    if(c=='!')return 37;
    if(c=='-')return 38;
    if(c=='.')return 39;
    return 36;
}
static void text(uint32_t*d,unsigned s,int x,int y,const char*t,int k,uint32_t c){
    while(*t){
        const unsigned char *p=glyph[index(*t++)];
        for(int row=0;row<7;row++)for(int col=0;col<5;col++)
            if(p[row]&(16>>col))fill(d,s,x+col*k,y+row*k,k,k,c);
        x+=6*k;
    }
}
static void number(uint32_t*d,unsigned s,int x,int y,uint32_t n,int k,uint32_t c){
    char str[12];int len=0;do{str[len++]=(char)('0'+n%10);n/=10;}while(n&&len<10);
    for(int i=0;i<len/2;i++){char q=str[i];str[i]=str[len-1-i];str[len-1-i]=q;}
    str[len]=0;text(d,s,x,y,str,k,c);
}
/* Generated at build-time from assets/sprites PNG files; no runtime PNG decoder. */
#include "sprites.inc"
static void piece(uint32_t *dst,unsigned stride,int x,int y,int type,int light){
    (void)light;
    if(type<0 || type>=6)return;
    for(int sy=0;sy<32;sy++)for(int sx=0;sx<32;sx++){
        int xx=x+sx,yy=y+sy;
        if(xx<0||xx>=CRUSH_SCREEN_W||yy<0||yy>=CRUSH_SCREEN_H)continue;
        uint32_t p=sprite_pixels[type][sy*32+sx];
        unsigned a=p>>24;
        if(!a)continue;
        uint32_t *target=dst+xx*stride+CRUSH_SCREEN_H-1-yy;
        if(a==255){*target=0xff000000u|(p&0xffffffu);continue;}
        uint32_t old=*target;
        unsigned r=(((p>>16)&255u)*a+((old>>16)&255u)*(255-a))/255u;
        unsigned g=(((p>>8)&255u)*a+((old>>8)&255u)*(255-a))/255u;
        unsigned b=((p&255u)*a+(old&255u)*(255-a))/255u;
        *target=0xff000000u|(r<<16)|(g<<8)|b;
    }
}
void crush_render(const CrushApp *a,uint32_t*d,unsigned s){
    uint32_t bg=a->light?0xf3f3f5:0x080b14;
    uint32_t panel=a->light?0xffffff:0x111827;
    uint32_t tile=a->light?0x304762:0x172237;
    uint32_t ink=a->light?0x20242c:0xf3f2fa;
    uint32_t dim=a->light?0x646978:0xa1a8bb;
    uint32_t border_c=a->light?0x607b9c:0x354259;
    fill(d,s,0,0,CRUSH_SCREEN_W,CRUSH_SCREEN_H,bg);
    /* Keep the two small PNG sprites; draw the high-contrast banner in C.
       Light mode uses a dark navy header so white title and cat remain clear. */
    uint32_t banner_bg=a->light?0x243652:panel;
    uint32_t banner_ink=a->light?0xffffff:ink;
    uint32_t banner_sub=a->light?0xdbe6f5:dim;
    uint32_t banner_edge=a->light?0x54759c:border_c;
    fill(d,s,36,7,303,40,banner_bg);
    border(d,s,36,7,303,40,banner_edge);
    fill(d,s,37,45,301,2,a->light?0x53cbd9:0x53658e);
    piece(d,s,41,9,0,a->light);
    text(d,s,82,12,"DIAMOND BONDED",2,banner_ink);
    piece(d,s,298,9,1,a->light);
    text(d,s,82,35,"Q2 POD",1,banner_sub);
    if(!say(d,s,294,31,14,"ENDLESS MATCH 3",11,160,banner_sub,2))text(d,s,232,35,"ENDLESS MATCH 3",1,banner_sub);
    if(!say(d,s,40,46,14,"SCORE",11,90,dim,0))text(d,s,40,50,"SCORE",1,dim);
    number(d,s,40,61,a->game.score,1,ink);
    if(!say(d,s,284,46,14,"BEST",11,64,dim,0))text(d,s,284,50,"BEST",1,dim);
    number(d,s,284,61,a->game.best,1,ink);
    /* Light-mode board matches the header's dark navy / crisp outline.
       Sprites remain small prepacked RGBA icons; backing is drawn in C. */
    if(a->light){
        fill(d,s,CRUSH_GRID_X-5,CRUSH_GRID_Y-5,CRUSH_COLS*CRUSH_PITCH+9,CRUSH_ROWS*CRUSH_PITCH+9,0x243652);
        border(d,s,CRUSH_GRID_X-5,CRUSH_GRID_Y-5,CRUSH_COLS*CRUSH_PITCH+9,CRUSH_ROWS*CRUSH_PITCH+9,0x54759c);
    }
    for(int y=0;y<CRUSH_ROWS;y++)for(int x=0;x<CRUSH_COLS;x++){
        int i=y*CRUSH_COLS+x,px=CRUSH_GRID_X+x*CRUSH_PITCH,py=CRUSH_GRID_Y+y*CRUSH_PITCH;
        uint32_t tc=tile,frame=border_c;
        if(a->game.selected==i)tc=a->light?0x4c5d82:0x303859;
        fill(d,s,px,py,CRUSH_CELL,CRUSH_CELL,tc);
        border(d,s,px,py,CRUSH_CELL,CRUSH_CELL,frame);
        if(!a->animation || (i!=a->swap_a && i!=a->swap_b))
            piece(d,s,px+2,py+2,a->game.cell[y][x],a->light);
        if(a->game.cursor==i) {
            border(d,s,px-1,py-1,CRUSH_CELL+2,CRUSH_CELL+2,a->accent);
            border(d,s,px+1,py+1,CRUSH_CELL-2,CRUSH_CELL-2,a->accent);
        }
        if(a->game.selected==i) {
            fill(d,s,px+2,py+2,4,4,a->accent);
            fill(d,s,px+CRUSH_CELL-6,py+CRUSH_CELL-6,4,4,a->accent);
        }
    }
    if(a->animation) {
        unsigned duration=a->animation==1?180:140;
        unsigned t=a->animation_ms>duration?duration:a->animation_ms;
        /* Integer smoothstep easing; no floating point or extra frame buffers. */
        int u=(int)(t*256/duration);
        int progress=u*u*(768-2*u)/65536;
        if(a->animation==2)progress=256-progress;
        int from=a->swap_a,to=a->swap_b;
        int fx=CRUSH_GRID_X+(from%CRUSH_COLS)*CRUSH_PITCH+2,fy=CRUSH_GRID_Y+(from/CRUSH_COLS)*CRUSH_PITCH+2;
        int tx=CRUSH_GRID_X+(to%CRUSH_COLS)*CRUSH_PITCH+2,ty=CRUSH_GRID_Y+(to/CRUSH_COLS)*CRUSH_PITCH+2;
        int dx=(tx-fx)*progress/256,dy=(ty-fy)*progress/256;
        piece(d,s,tx-dx,ty-dy,a->game.cell[to/CRUSH_COLS][to%CRUSH_COLS],a->light);
        piece(d,s,fx+dx,fy+dy,a->game.cell[from/CRUSH_COLS][from%CRUSH_COLS],a->light);
    }
    if(!say(d,s,187,298,14,"WHEEL SELECT  CENTER SWAP  BACK PAUSE",11,270,dim,1))
        text(d,s,54,302,"WHEEL SELECT  CENTER SWAP  BACK PAUSE",1,dim);
    if(a->game.paused){
        fill(d,s,56,115,263,97,panel);
        border(d,s,56,115,263,97,a->accent);
        if(!say(d,s,187,132,28,"PAUSED",18,250,ink,1))text(d,s,118,135,"PAUSED",3,ink);
        if(!say(d,s,187,174,18,"CENTER RESUME  BACK EXIT",13,250,dim,1))
            text(d,s,95,180,"CENTER RESUME  BACK EXIT",1,dim);
    }
}
