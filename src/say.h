/* SPDX-License-Identifier: GPL-3.0-or-later
 * A text in Q2 Pod's language (q2_lang.h), for each game's own text drawing. */
#ifndef Q2_ARCADE_SAY_H
#define Q2_ARCADE_SAY_H
#include <stdint.h>
/* Draws the translation with its line centred on the h rows from y: from x (align 0), centred on x
 * (1) or ending at x (2), at most px tall and in room pixels when any size fits. Its width, or 0
 * with nothing drawn when there is none: the caller draws its English. */
int say(uint32_t *frame,unsigned stride,int x,int y,int h,const char *english,int px,int room,uint32_t color,int align);
int say_width(const char *english,int px,int room);
/* "Wave %" with its number in the translation, else in the English; good until the next call. */
const char *say_number(const char *english,unsigned number);
#endif
