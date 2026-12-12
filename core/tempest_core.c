/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "tempest_core.h"

static unsigned rng(Q2Tempest *g) {
    g->seed=g->seed*1664525u+1013904223u;
    return g->seed>>8;
}
static unsigned wave_size(unsigned wave) { return 6u+2u*(wave<17u?wave:17u); }
static int wrap(int lane) { return (lane+TEMPEST_LANES)%TEMPEST_LANES; }
static unsigned dec(unsigned value,unsigned ms) { return value>ms?value-ms:0; }
void tempest_init(Q2Tempest *g,unsigned seed,int ready) {
    *g=(Q2Tempest){0};
    g->seed=seed?seed:42u;
    g->wave=1;g->lives=3;g->remaining=wave_size(1);
    g->spawn_ms=450;g->ready=ready;
}
int tempest_shift(Q2Tempest *g,int dir) {
    if(g->ready||g->ended||!dir)return 0;
    g->lane=wrap(g->lane+(dir>0?1:-1));return 1;
}
int tempest_move(Q2Tempest *g,int raw,int percent) {
    if(g->ready||g->ended||!raw)return 0;
    if(percent<10||percent>200)percent=50;
    if(raw>200)raw=200;
    if(raw< -200)raw=-200;
    int delta=-raw*percent;
    if((g->wheel_carry<0&&delta>0)||(g->wheel_carry>0&&delta<0))g->wheel_carry=0;
    g->wheel_carry+=delta;
    int steps=g->wheel_carry/800;
    g->wheel_carry%=800;
    if(!steps)return 0;
    g->lane=(g->lane+steps%TEMPEST_LANES+TEMPEST_LANES)%TEMPEST_LANES;
    return 1;
}
int tempest_fire(Q2Tempest *g) {
    if(g->ready||g->ended||g->fire_ms||g->intermission_ms)return 0;
    for(int i=0;i<TEMPEST_SHOTS;i++)if(!g->shots[i].active){
        g->shots[i]=(TempestShot){g->lane,TEMPEST_RIM,1};
        g->fire_ms=150;return 1;
    }
    return 0;
}
static void damage(Q2Tempest *g) {
    if(g->invulnerable_ms)return;
    if(g->lives)--g->lives;
    g->invulnerable_ms=1300;
    if(!g->lives){g->ended=1;g->held=0;}
}
static void spawn(Q2Tempest *g) {
    for(int i=0;i<TEMPEST_ENEMIES;i++)if(!g->enemies[i].active){
        unsigned r=rng(g);
        g->enemies[i]=(TempestEnemy){(int)(r%TEMPEST_LANES),0,
            g->wave>=2u&&(r/12u)%3u==0u,1,450,0};
        --g->remaining;
        unsigned level=g->wave<12u?g->wave:12u;
        g->spawn_ms=1000u-level*55u;
        return;
    }
}
static void step10(Q2Tempest *g) {
    g->fire_ms=dec(g->fire_ms,10);
    g->invulnerable_ms=dec(g->invulnerable_ms,10);
    if(g->intermission_ms){
        g->intermission_ms=dec(g->intermission_ms,10);
        if(!g->intermission_ms){
            if(g->wave<9999u)++g->wave;
            g->remaining=wave_size(g->wave);g->spawn_ms=350;
        }
        return;
    }
    if(g->held)tempest_fire(g);
    g->spawn_ms=dec(g->spawn_ms,10);
    if(!g->spawn_ms&&g->remaining)spawn(g);
    unsigned level=g->wave<16u?g->wave:16u;
    int speed=3+(int)(level/2u);
    for(int i=0;i<TEMPEST_ENEMIES;i++){
        TempestEnemy *e=&g->enemies[i];
        if(!e->active)continue;
        if(e->depth<TEMPEST_RIM){
            e->depth+=speed;
            if(e->depth>TEMPEST_RIM)e->depth=TEMPEST_RIM;
            if(e->kind&&e->depth>250&&e->depth<850){
                e->shift_ms=dec(e->shift_ms,10);
                if(!e->shift_ms){e->lane=wrap(e->lane+((rng(g)&1u)?1:-1));e->shift_ms=550;}
            }
        }else{
            e->rim_ms+=10;
            if(e->rim_ms%300u==0u){
                int diff=(g->lane-e->lane+TEMPEST_LANES)%TEMPEST_LANES;
                if(diff)e->lane=wrap(e->lane+(diff<=TEMPEST_LANES/2?1:-1));
            }
        }
    }
    /* Shots sweep inward against the outward enemies. Pick the nearest
       intersected enemy in the same lane, including an enemy on the rim. */
    for(int i=0;i<TEMPEST_SHOTS;i++){
        TempestShot *s=&g->shots[i];
        if(!s->active)continue;
        int old=s->depth, next=old-24, hit=-1;
        for(int j=0;j<TEMPEST_ENEMIES;j++){
            TempestEnemy *e=&g->enemies[j];
            if(e->active&&e->lane==s->lane&&e->depth>=next&&e->depth<=old+speed&&
               (hit<0||e->depth>g->enemies[hit].depth))hit=j;
        }
        if(hit>=0){
            TempestEnemy *e=&g->enemies[hit];e->active=0;s->active=0;
            unsigned points=e->kind?150u:100u;
            if(g->score<=99999999u-points)g->score+=points;
        }else if(next<0)s->active=0;
        else s->depth=next;
    }
    int active=0;
    for(int i=0;i<TEMPEST_ENEMIES;i++){
        TempestEnemy *e=&g->enemies[i];
        if(!e->active)continue;
        if(e->depth==TEMPEST_RIM&&(e->lane==g->lane||e->rim_ms>=2100u)){
            e->active=0;damage(g);
            if(g->ended)return;
        }else ++active;
    }
    if(!active&&!g->remaining){
        for(int i=0;i<TEMPEST_SHOTS;i++)g->shots[i].active=0;
        g->intermission_ms=1200;
    }
}
void tempest_step(Q2Tempest *g,unsigned ms) {
    if(g->ready||g->ended)return;
    if(ms>100u)ms=100u;
    g->accumulator+=ms;
    while(g->accumulator>=10u&&!g->ended){
        g->accumulator-=10u;
        step10(g);
    }
}
