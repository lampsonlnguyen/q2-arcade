/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "app.h"
#include "browse.h"
static const struct {const char *uri,*title;int game;} games[]={
    {"sudoku","Sudoku",ARCADE_SUDOKU},{"bricks","Bricks",ARCADE_BRICKS},
    {"solitaire","Solitaire",ARCADE_SOLITAIRE},{"snake","Snake",ARCADE_SNAKE},
    {"pong","Pong",ARCADE_PONG},{"tetris","Tetris",ARCADE_BLOCKS},
    {"breakout","Breakout",ARCADE_BREAKOUT},{"asteroids","Asteroids",ARCADE_ASTEROIDS},
    {"minesweeper","Minesweeper",ARCADE_MINES},{"pool","8-Ball Pool",ARCADE_POOL},
    {"orbit","Orbit",ARCADE_ORBIT},{"diamond-says","Diamond Says",ARCADE_DIAMOND},
    {"diamond-crush","Diamond Bonded",ARCADE_CRUSH},
    {"tempest","Tempest",ARCADE_TEMPEST},{"mahjong","Mahjong",ARCADE_MAHJONG},
    {"oni-out","Oni Out",ARCADE_ONI}
};
static const char *plain(const char *s){return s;}
static const char *(*say)(const char *)=plain;
void arcade_menu_language(const char *(*translate)(const char *)){say=translate;}
static int eq(const char *a,const char *b){
    if(!a||!b)return 0;
    while(*a&&*a==*b){++a;++b;}
    return *a==*b;
}
const char *arcade_game_uri(int game){
    for(unsigned i=0;i<sizeof games/sizeof games[0];++i)
        if(game==games[i].game)return games[i].uri;
    return 0;
}
static int space(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
int arcade_has_cap(const char *caps,const char *name){
    if(!caps||!name||!*name)return 0;
    while(*caps){
        while(space(*caps))++caps;
        const char *p=caps,*n=name;
        while(*p&&*n&&*p==*n){++p;++n;}
        if(!*n&&(!*p||space(*p)))return 1;
        while(*caps&&!space(*caps))++caps;
    }
    return 0;
}
int arcade_uri(const char *uri){
    for(unsigned i=0;i<sizeof games/sizeof games[0];++i)
        if(eq(uri,games[i].uri))return games[i].game;
    return ARCADE_MENU;
}
const char *arcade_env(char **env,const char *key){
    for(;env&&*env;++env){
        const char *p=*env,*k=key;
        while(*k&&*p==*k){++p;++k;}
        if(!*k&&*p=='=')return p+1;
    }
    return 0;
}
static int append(char **at,size_t *left,const char *s){
    while(*s){if(*left<=1)return 0;*(*at)++=*s++;--*left;}
    **at=0;return 1;
}
/* The game selection. Where the firmware can (caps word covers), the menu itself is Cover Flow:
 * a cover per game, then Music in Games as the last cover; elsewhere it is a list. covers is the
 * same level, kept for a page that asks for it. Music in Games' op flips *music. */
size_t arcade_menu_reply(const char *req,char *out,size_t capacity,int *music,int covers_supported){
    const char *magic="Q2SPOT/1\n";
    if(!req||!out||!capacity)return 0;
    while(*magic)if(*req++!=*magic++)return 0;
    char id[24],op[24];unsigned n=0;
    while(*req>='0'&&*req<='9'&&n<23)id[n++]=*req++;
    if(!n||*req++!='\t')return 0;
    id[n]=0;n=0;
    while(*req&&*req!='\t'&&*req!='\r'&&*req!='\n'&&n<23)op[n++]=*req++;
    if(n==23&&*req&&*req!='\t'&&*req!='\r'&&*req!='\n')return 0;
    op[n]=0;
    char *at=out;size_t left=capacity;
    int flip=eq(op,"music"),covers=(eq(op,"menu")||eq(op,"covers"))&&covers_supported,menu=eq(op,"menu")||covers;
    if(flip)*music=!*music;
    if(!append(&at,&left,"Q2SPOT/1\n")||!append(&at,&left,id)||
       !append(&at,&left,covers?"\tok\tcovers\t\n":menu||flip?"\tok\t\t\n":"\tunsupported\t\t\n"))return 0;
    if(menu)for(unsigned i=0;i<sizeof games/sizeof games[0];++i){
        if(!append(&at,&left,"screen\t")||!append(&at,&left,games[i].uri)||
           !append(&at,&left,"\t")||!append(&at,&left,say(games[i].title))||
           !append(&at,&left,covers?"\t\tcover\t\n":"\t\t\t\n"))return 0;
    }
    if(menu&&(!append(&at,&left,"switch\tmusic\t")||
              !append(&at,&left,say("Music in Games"))||!append(&at,&left,"\t")||
              !append(&at,&left,*music?"on":"off")||!append(&at,&left,"\t\t\n")))return 0;
    return (size_t)(at-out);
}
