/* SPDX-License-Identifier: GPL-3.0-or-later
 * Framebuffer canvas operations needed by the original Solitaire painter.
 * No runtime font parsing, allocation or floating point.
 */
#include "solitaire_font.h"
typedef struct { u32 *d; unsigned s; int own; } canvas_t;
typedef struct { int x,y,w,h; } rect_t;
static void scrub_row(canvas_t *c,unsigned color,int x,int y,int w) {
    if(y<0||y>=SCREEN_H||w<=0)return;
    if(x<0){w+=x;x=0;}
    if(x+w>SCREEN_W)w=SCREEN_W-x;
    unsigned a=color>>24;
    if(!a||w<=0)return;
    if(a==255){fill(c->d,c->s,x,y,w,1,color);return;}
    for(int i=0;i<w;i++){
        u32 *p=&c->d[(x+i)*c->s+SCREEN_H-1-y];
        *p=0xff000000u|blend(*p,color,a,255);
    }
}
/* Four-by-four coverage on corners; straight spans bypass sampling. */
static unsigned sol_cover(int x,int y,int w,int h,int r) {
    if(x<0||y<0||x>=w||y>=h)return 0;
    if(r<=0)return 255;
    int xx=x<r?x:x>=w-r?w-1-x:r;
    int yy=y<r?y:y>=h-r?h-1-y:r;
    if(xx>=r||yy>=r)return 255;
    int n=0;
    for(int j=0;j<4;j++)for(int i=0;i<4;i++){
        int dx=8*r-(8*xx+2*i+1),dy=8*r-(8*yy+2*j+1);
        n+=dx*dx+dy*dy<=64*r*r;
    }
    return (unsigned)n*255/16;
}
static void round_row(canvas_t *c,const rect_t *r,int R,int i,unsigned color) {
    if(i<0||i>=r->h||r->w<=0)return;
    if(R>r->w/2)R=r->w/2;
    if(R>r->h/2)R=r->h/2;
    if(i>=R&&i<r->h-R){scrub_row(c,color,r->x,r->y+i,r->w);return;}
    scrub_row(c,color,r->x+R,r->y+i,r->w-2*R);
    for(int j=0;j<R;j++){
        unsigned a=(color>>24)*sol_cover(j,i,r->w,r->h,R)/255;
        unsigned ink=(a<<24)|(color&0xffffffu);
        scrub_row(c,ink,r->x+j,r->y+i,1);
        scrub_row(c,ink,r->x+r->w-1-j,r->y+i,1);
    }
}
static void box(canvas_t *c,int x,int y,int w,int h,unsigned rgb) {
    fill(c->d,c->s,x,y,w,h,rgb);
}
static void round_box(canvas_t *c,int x,int y,int w,int h,unsigned rgb,int r) {
    rect_t rect={x,y,w,h};
    for(int j=0;j<h;j++)round_row(c,&rect,r,j,0xff000000u|rgb);
}
static void frame_rect(canvas_t *c,int x,int y,int w,int h,unsigned rgb,int r) {
    for(int j=0;j<h;j++){
        if(j>=r&&j<h-r){scrub_row(c,0xff000000u|rgb,x,y+j,2);scrub_row(c,0xff000000u|rgb,x+w-2,y+j,2);continue;}
        for(int i=0;i<w;i++){
            unsigned a=sol_cover(i,j,w,h,r),b=sol_cover(i-2,j-2,w-4,h-4,r-2);
            if(a>b)scrub_row(c,((a-b)<<24)|rgb,x+i,y+j,1);
        }
    }
}
static int sol_glyph_index(unsigned ch) {
    static const unsigned chars[]={ 'A','2','3','4','5','6','7','8','9','1','0','J','Q','K',0x2660,0x2665,0x2666,0x2663 };
    for(int i=0;i<18;i++)if(chars[i]==ch)return i;
    return 0;
}
static void draw_centred(canvas_t *c,const unsigned *text,unsigned n,const int *r,unsigned px,unsigned ink) {
    int face=c->own&&text[0]<128?1:0;
    /* Stock default face is unavailable in the source repository.
     * Use Liberation as its temporary replacement; Classic ranks use Heros. */
    if(c->own&&!face)px=(px*83+50)/100;
    if(px<4)px=4;
    if(px>26)px=26;
    int width=0;
    for(unsigned j=0;j<n;j++)width+=sol_font[face][px-4][sol_glyph_index(text[j])].advance;
    int x=r[0]+(r[2]-width)/2;
    const SolFontSize *m=&sol_metrics[face][px-4];
    int y=r[1]+(r[3]-m->ascent-m->descent)/2+m->ascent;
    for(unsigned j=0;j<n;j++){
        const SolGlyph *g=&sol_font[face][px-4][sol_glyph_index(text[j])];
        for(int yy=0;yy<g->h;yy++)for(int xx=0;xx<g->w;xx++){
            int dx=x+g->left+xx,dy=y+g->top+yy;
            if(dx<r[0]||dx>=r[0]+r[2]||dy<r[1]||dy>=r[1]+r[3])continue;
            unsigned a=sol_pixels[g->offset+yy*g->w+xx];
            if(a)scrub_row(c,(a<<24)|(ink&0xffffffu),dx,dy,1);
        }
        x+=g->advance;
    }
}
