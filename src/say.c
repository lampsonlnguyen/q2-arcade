/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "say.h"
#include "q2_lang.h"
enum { WIDTH=375, HEIGHT=320 };
struct ink { uint32_t *frame; unsigned stride; uint32_t color; };
static char numbered[96]; /* a text say_number made: it is what it says, in any language */
static int made;          /* numbered came from a translation */

static void put(void *context,int x,int y,unsigned alpha) {
    const struct ink *ink=context;
    if(x<0||x>=WIDTH||y<0||y>=HEIGHT)return;
    uint32_t *pixel=ink->frame+(unsigned)x*ink->stride+HEIGHT-1-y;
    *pixel=q2l_blend(*pixel,ink->color&0xffffffu,alpha);
}
static const char *find(const char *english) {
    return english==numbered?(made?numbered:0):q2l_tr(english);
}
int say_width(const char *english,int px,int room) {
    const char *text=find(english);
    return text?q2l_width(text,q2l_fit(text,px,room)):0;
}
int say(uint32_t *frame,unsigned stride,int x,int y,int h,const char *english,int px,int room,uint32_t color,int align) {
    const char *text=find(english);
    if(!text)return 0;
    struct ink ink={frame,stride,color};
    int size=q2l_fit(text,px,room),width=q2l_width(text,size);
    q2l_draw(text,size,x-width*align/2,y+(h-q2l_height(size))/2,put,&ink);
    return width;
}
const char *say_number(const char *english,unsigned number) {
    const char *from=q2l_tr(english);
    char digits[12];
    unsigned at=0,n=0;
    made=from!=0;
    if(!from)from=english;
    do digits[n++]=(char)('0'+number%10),number/=10; while(number);
    for(;*from&&at+sizeof digits<sizeof numbered;++from) {
        if(*from!='%')numbered[at++]=*from;
        else while(n)numbered[at++]=digits[--n];
    }
    numbered[at]=0;
    return numbered;
}
