/* SPDX-License-Identifier: GPL-3.0-or-later
 * Host-only captures of the real game renderer; no device I/O or save files.
 */
#include "app.h"
#include "browse.h"
#include <stdio.h>
static ArcadeApp app;
static u32 frame[SCREEN_W*SCREEN_H];
int main(int argc,char **argv){
    if(argc!=2)return 1;
    for(int game=ARCADE_SUDOKU;game<ARCADE_GAME_COUNT;++game){
        const char *uri=arcade_game_uri(game);
        if(!uri)return 1;
        app_init(&app,42,0,0);
        if(!app_launch(&app,game))return 1;
        if(game==ARCADE_MINES||game==ARCADE_ORBIT||game==ARCADE_TEMPEST||game==ARCADE_ASTEROIDS||game==ARCADE_BURROW)
            app_input(&app,"k u 218");
        if(game==ARCADE_DIAMOND){
            app_input(&app,"k d 218");
            for(int i=0;i<150&&app.diamond.phase!=DS_INPUT;++i)app_tick(&app,17);
        }
        if(game==ARCADE_TEMPEST||game==ARCADE_ORBIT||game==ARCADE_ASTEROIDS)
            for(int i=0;i<30;++i)app_tick(&app,17);
        if(game==ARCADE_BURROW)
            for(int i=0;i<400;++i){if(i==150)app_input(&app,"w -26");app_tick(&app,17);}
        app_render(&app,frame,SCREEN_H);
        char path[1024];
        int n=snprintf(path,sizeof path,"%s/%s.ppm",argv[1],uri);
        if(n<0||(size_t)n>=sizeof path)return 1;
        FILE *fp=fopen(path,"wb");
        if(!fp)return 1;
        if(fprintf(fp,"P6\n%d %d\n255\n",SCREEN_W,SCREEN_H)<0){fclose(fp);return 1;}
        for(int y=0;y<SCREEN_H;++y)for(int x=0;x<SCREEN_W;++x){
            u32 px=frame[x*SCREEN_H+SCREEN_H-1-y];
            unsigned char rgb[3]={(unsigned char)(px>>16),(unsigned char)(px>>8),(unsigned char)px};
            if(fwrite(rgb,1,3,fp)!=3){fclose(fp);return 1;}
        }
        if(fclose(fp))return 1;
    }
    return 0;
}
