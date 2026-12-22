/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "app.h"
#include "browse.h"
#include <assert.h>
#include <string.h>
int main(void){
    char out[2048];int music=0;
    size_t n=arcade_menu_reply("Q2SPOT/1\n42\tmenu\t\t\n",out,sizeof out,&music,0);
    assert(n==strlen(out)&&n>0);
    const char *expected[]={"sudoku","bricks","solitaire","snake","pong","tetris","breakout","asteroids","minesweeper","pool","orbit","diamond-says","diamond-crush","tempest","mahjong","oni-out"};
    const char *pos=out;
    for(int i=0;i<16;i++){
        const char *row=strstr(pos,expected[i]);assert(row&&row>pos);
        pos=row+strlen(expected[i]);
        int game=arcade_uri(expected[i]);assert(game==ARCADE_SUDOKU+i);
        ArcadeApp app;app_init(&app,42,0,0);
        assert(app_launch(&app,game)&&app.view==VIEW_PLAY&&app.native_menu);
        if(game==ARCADE_MAHJONG){
            assert(mj_remaining(&app.mahjong.mj_game)==64);
            assert(app_input(&app,"k u 170")&&app.mahjong.mj_mode==MJ_MENU);
            assert(app_input(&app,"k u 170")&&app.quit);
            continue;
        }
        if(game==ARCADE_CRUSH){
            assert(crush_game_has_move(&app.crush.game));
            assert(app_input(&app,"k u 170")&&app.crush.game.paused);
            assert(app_input(&app,"k u 170")&&app.quit);
            continue;
        }
        if(game==ARCADE_DIAMOND){
            assert(app_input(&app,"k d 218")&&app_animated(&app));
            assert(app_input(&app,"k d 170")&&!app_animated(&app));
            assert(app_input(&app,"k d 170")&&app.quit);
            continue;
        }
        assert(app_input(&app,"k u 170")&&app.view==VIEW_PAUSE);
        app.option=2;assert(app_input(&app,"k u 218")&&app.quit);
    }
    assert(!strstr(pos,"screen\t"));
    assert(!strcmp(pos,"\tOni Out\t\t\t\nswitch\tmusic\tMusic in Games\toff\t\t\n"));
    assert(arcade_menu_reply("Q2SPOT/1\n7\tmusic\n",out,sizeof out,&music,0)&&music==1);
    assert(!strcmp(out,"Q2SPOT/1\n7\tok\t\t\n"));
    assert(arcade_menu_reply("Q2SPOT/1\n8\tmenu\n",out,sizeof out,&music,0)&&strstr(out,"Music in Games\ton\t"));
    assert(arcade_menu_reply("Q2SPOT/1\n9\tmusic\n",out,sizeof out,&music,0)&&music==0);
    assert(!arcade_menu_reply("garbage",out,sizeof out,&music,0));
    assert(!arcade_menu_reply("Q2SPOT/1\n42\tmenu\n",out,8,&music,0));
    assert(arcade_menu_reply("Q2SPOT/1\n42\tunknown\n",out,sizeof out,&music,0)&&strstr(out,"unsupported")&&!music);
    assert(arcade_has_cap("art\ncovers screen\r\n","covers"));
    assert(!arcade_has_cap("nocovers covers2\n","covers"));
    assert(!arcade_has_cap(0,"covers"));
    /* With covers the menu itself is Cover Flow: every game a cover, Music in Games last. */
    for(int op=0;op<2;op++){
        assert(arcade_menu_reply(op?"Q2SPOT/1\n51\tcovers\n":"Q2SPOT/1\n50\tmenu\n",out,sizeof out,&music,1));
        const char *head=op?"Q2SPOT/1\n51\tok\tcovers\t\n":"Q2SPOT/1\n50\tok\tcovers\t\n";
        assert(!strncmp(out,head,strlen(head)));
        assert(!strstr(out,"list\t"));
        pos=out;
        for(int i=0;i<16;i++){
            char prefix[64];
            assert(!strcmp(arcade_game_uri(ARCADE_SUDOKU+i),expected[i]));
            strcpy(prefix,"screen\t");strcat(prefix,expected[i]);strcat(prefix,"\t");
            const char *row=strstr(pos,prefix);assert(row);
            pos=strstr(row,"\t\tcover\t\n");assert(pos);pos+=strlen("\t\tcover\t\n");
        }
        assert(!strcmp(pos,"switch\tmusic\tMusic in Games\toff\t\t\n")&&!music);
    }
    assert(!arcade_game_uri(ARCADE_MENU));
    assert(arcade_menu_reply("Q2SPOT/1\n52\tcovers\n",out,sizeof out,&music,0));
    assert(strstr(out,"unsupported")&&!strstr(out,"screen\t"));
    char *env[]={"OTHER=1","Q2_URI=tetris",0};
    assert(!strcmp(arcade_env(env,"Q2_URI"),"tetris"));
    assert(!arcade_env(env,"Q2_UR"));
    assert(arcade_uri("unknown")==ARCADE_MENU);
    return 0;
}
