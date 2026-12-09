/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "orbit_core.h"
#include "original_games.h"

const char *orbit_name(int mode) {
    static const char *const names[] = {"Orbit", "Hexagon", "Chaos", "Zen"};
    return names[mode >= 0 && mode < ORBIT_MODES ? mode : 0];
}
int orbit_gap(int angle, int gap) {
    int d = (angle - gap + 1536) & 1023;
    d -= 512;
    return d < 0 ? -d : d;
}
int orbit_open(const OrbitRing *r, int angle, int margin) {
    return orbit_gap(angle,r->gap)+margin < r->half ||
           (r->twin && orbit_gap(angle,r->gap+512)+margin < r->half);
}
int orbit_level(const Q2Orbit *o) {
    unsigned level=o->time_ms/10000u;
    return level>12u?12:(int)level;
}
const char *orbit_pattern_name(int pattern) {
    static const char *const names[]={"Sweep","Zigzag","Twin gates","Spiral","Rush"};
    return names[pattern>=0&&pattern<ORBIT_PATTERNS?pattern:0];
}
int orbit_shape_radius(int mode, int radius, int angle) {
    if (mode != ORBIT_HEXAGON) return radius;
    int offset = (((angle & 1023)*6 + 512) & 1023) - 512;
    return radius * 56756 / original_cos(offset / 6);
}
void orbit_init(Q2Orbit *o, unsigned seed, int mode, int ready) {
    *o = (Q2Orbit){0};
    o->seed = seed;
    o->mode = mode >= 0 && mode < ORBIT_MODES ? mode : ORBIT_CLASSIC;
    o->ready = ready;
    o->angle = 768;
    o->last_gap = o->angle;
    o->spawn_ms = 0;
    o->next_ms = 80;
}
void orbit_move(Q2Orbit *o, int raw, int percent) {
    if (o->ready || o->ended) return;
    if (raw > 1000) raw = 1000;
    if (raw < -1000) raw = -1000;
    if (percent < 10) percent = 10;
    if (percent > 200) percent = 200;
    /* Negative raw travel is clockwise; 200 units/revolution at 50%. */
    o->fraction -= raw * 1024 * percent;
    o->angle = (o->angle + o->fraction / 10000) & 1023;
    o->fraction %= 10000;
}
static unsigned rnd(Q2Orbit *o, unsigned n) {
    o->seed=o->seed*1664525u+1013904223u;
    return (o->seed>>16)%n;
}
/* Sequences are short coherent runs (2-4 rings) of one pattern, and the
 * next run is a different pattern picked at random from those unlocked, so
 * the stream is mixed rather than a fixed rotation. The entire stream shares
 * a radial velocity so a later ring never overtakes another. */
static void spawn(Q2Orbit *o, int level) {
    if (o->count == ORBIT_CAP) return;
    /* A new pattern every 8 seconds; all five are in play after 32 s. */
    unsigned unlocked=1u+o->time_ms/8000u;
    if(unlocked>ORBIT_PATTERNS)unlocked=ORBIT_PATTERNS;
    if(o->mode==ORBIT_ZEN)unlocked=ORBIT_BURST;
    if(!o->wave){o->pattern=ORBIT_SWEEP;o->run=3;o->step=0;o->sign=1;}
    else if(o->run<=0){
        int next=(int)rnd(o,unlocked);
        if(unlocked>1u&&next==o->pattern)next=(next+1+(int)rnd(o,unlocked-1u))%(int)unlocked;
        o->pattern=next;
        o->run=2+(int)rnd(o,level>=6?2u:3u); /* shorter runs later: more switching */
        o->step=0;
        o->sign=rnd(o,2u)?-1:1;
    }
    int group=o->pattern,sign=o->sign,step=o->step;
    int jitter=(int)rnd(o,41u)-20;
    int delta=0,spin=0,twin=0;
    int half=o->mode==ORBIT_ZEN?180:o->mode==ORBIT_CHAOS?132-level*5:156-level*5;
    switch(group){
    case ORBIT_SWEEP:
        delta=sign*(75+level*4+jitter);
        if(level>=6&&(step&1))spin=-sign*(18+level*2); /* gaps drift against you */
        break;
    case ORBIT_ZIGZAG: delta=(step&1?-1:1)*sign*(150+level*5+jitter);break;
    case ORBIT_TWIN:
        delta=sign*(108+level*3+jitter);twin=1;half-=12;
        if(level>=3)spin=(step&1?-1:1)*sign*(20+level*2);
        break;
    case ORBIT_SPIRAL:
        delta=sign*(110+level*3+jitter);
        /* Counter-rotating rings once past the opening minute. */
        spin=(level>=4&&(step&1)?-1:1)*sign*(36+level*3);
        break;
    case ORBIT_BURST:
        delta=(rnd(o,2u)?-1:1)*(140+level*4+jitter);half-=6;break;
    }
    if(o->mode!=ORBIT_ZEN&&half<80)half=80;
    if(!o->wave)delta=0; /* a readable first gate */
    o->last_gap=(o->last_gap+delta)&1023;
    o->rings[o->count++]=(OrbitRing){ORBIT_OUTER*1000,o->last_gap,half,spin,0,twin};
    ++o->wave;++o->step;--o->run;
    unsigned seconds=o->time_ms/1000u;
    if(seconds>120u)seconds=120u;
    unsigned interval=o->mode==ORBIT_ZEN?1150u:
                      o->mode==ORBIT_CHAOS?1060u-seconds*4u:1250u-seconds*5u;
    if(group==ORBIT_BURST&&o->mode!=ORBIT_ZEN)interval-=120u;
    o->next_ms=interval;
}
void orbit_step(Q2Orbit *o, unsigned ms) {
    if(o->ready||o->ended)return;
    if(ms>100)ms=100;
    while(ms&&!o->ended){
        unsigned dt=ms>10?10:ms;
        ms-=dt;
        if(o->time_ms<359999000u)o->time_ms+=dt;
        o->flash_ms=o->flash_ms>dt?o->flash_ms-dt:0;
        int level=orbit_level(o);
        unsigned seconds=o->time_ms/1000u;
        if(seconds>120u)seconds=120u;
        /* Smooth one-pixel/s increments, not sudden jumps at level changes. */
        int speed=o->mode==ORBIT_ZEN?48:
                  o->mode==ORBIT_CHAOS?82+(int)(seconds*7u/10u):62+(int)(seconds*3u/5u);
        for(int i=0;i<o->count;){
            OrbitRing*r=&o->rings[i];
            int before=r->radius_mpx;
            r->radius_mpx-=speed*(int)dt;
            r->drift+=r->spin*(int)dt;
            r->gap=(r->gap+r->drift/1000)&1023;
            r->drift%=1000;
            if(before>=(ORBIT_RADIUS-ORBIT_MARGIN)*1000 &&
               r->radius_mpx<=(ORBIT_RADIUS+ORBIT_MARGIN)*1000 &&
               !orbit_open(r,o->angle,28)){
                if(o->mode!=ORBIT_ZEN){o->ended=1;return;}
                o->combo=0;
            }
            if(r->radius_mpx<(ORBIT_RADIUS-ORBIT_MARGIN)*1000){
                ++o->passed;
                if(orbit_open(r,o->angle,28)){
                    ++o->combo;
                    if(o->combo>o->best_combo)o->best_combo=o->combo;
                    o->flash_ms=180;
                }
                for(int j=i+1;j<o->count;++j)o->rings[j-1]=o->rings[j];
                --o->count;
            }else ++i;
        }
        o->spawn_ms+=dt;
        if(o->spawn_ms>=o->next_ms){
            o->spawn_ms-=o->next_ms;
            spawn(o,level);
        }
    }
}
