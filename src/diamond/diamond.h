/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef DIAMOND_SAYS_H
#define DIAMOND_SAYS_H
enum { DS_WIDTH=375, DS_HEIGHT=320, DS_MAX_SEQUENCE=128, DS_POP_ROW=32 };
typedef unsigned int u32;
enum diamond_phase { DS_READY, DS_SHOW, DS_INPUT, DS_LOST, DS_PAUSED, DS_FINISHED, DS_CELEBRATE };
/* Q2_POPUP's styles; DS_OWN is the game's look on firmware that sends none. */
enum diamond_style { DS_OWN, DS_MINIMAL, DS_MODERN, DS_CLASSIC };
enum { DS_MENU_CONTINUE, DS_MENU_SOUND, DS_MENU_QUIT, DS_MENU_ROWS };
struct diamond_theme {
 int style;
 u32 bg,panel,box,frame,title,text,muted,pick,pick_text,head[DS_POP_ROW],band[DS_POP_ROW];
};
struct diamond {
 unsigned char sequence[DS_MAX_SEQUENCE], shine[4];
 unsigned rng,timer,length,shown,entered,score,best,tick;
 int phase,previous_phase,selected,lit,wheel,quit,save_pending,record,choice;
 int sound_event,sound_pending,sounds,dark_mode;
 struct diamond_theme theme;
};
int diamond_init(struct diamond *,unsigned long);
/* The theme from Q2_POPUP's value (0: the game's own, by dark_mode). */
void diamond_theme(struct diamond *,const char *);
int diamond_input(struct diamond *,const char *);
void diamond_tick(struct diamond *,unsigned);
void diamond_render(const struct diamond *,u32 *,unsigned);
int diamond_animated(const struct diamond *);
#endif
