/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ARCADE_BROWSE_H
#define ARCADE_BROWSE_H
#include <stddef.h>
int arcade_uri(const char *uri);
const char *arcade_game_uri(int game);
int arcade_has_cap(const char *caps,const char *name);
const char *arcade_env(char **env,const char *key);
/* What the rows' names go through: q2l_menu, in the language Q2 Pod shows. */
void arcade_menu_language(const char *(*translate)(const char *));
size_t arcade_menu_reply(const char *request,char *out,size_t capacity,int *music,int covers_supported);
int arcade_menu_serve(void);
int arcade_music(void);
#endif
