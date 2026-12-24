/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "browse.h"
#include "q2_lang.h"
extern long sc(long,long,long,long,long,long,long);
enum {READ=4003,OPEN=4005,CLOSE=4006,UNLINK=4010,ACCEPT=4168,BIND=4169,
      LISTEN=4174,SEND=4178,SETSOCKOPT=4181,SOCKET=4183};
#define SOCK "/tmp/q2-arcade.browse.sock"
/* Music in Games is on unless this file is there (2.0 on). Before 2.0 it was off unless
 * /mnt/mmc/.arcade/music was there; that file is now dropped when the switch is turned off. */
#define Q2_APP_ID "arcade"
#define Q2FS_SC sc
#include "q2_app_dir_fs.h"
#define MUSIC_OFF q2_app_path("music-off")
#define MUSIC_OLD q2_app_path("music")
static void close_fd(int fd){sc(CLOSE,fd,0,0,0,0,0);}
int arcade_music(void){
    int fd=(int)sc(OPEN,(long)MUSIC_OFF,0x80000,0,0,0,0);
    if(fd<0)return 1;
    close_fd(fd);return 0;
}
static void set_music(int on){
    if(on){sc(UNLINK,(long)MUSIC_OFF,0,0,0,0,0);return;}
    sc(UNLINK,(long)MUSIC_OLD,0,0,0,0,0);
    int fd=(int)sc(OPEN,(long)MUSIC_OFF,0x80000|0x100|1,0644,0,0,0);
    if(fd>=0)close_fd(fd);
}
static long read_text(const char *path,void *to,unsigned long size){
    int fd=(int)sc(OPEN,(long)path,0x80000,0,0,0,0);
    unsigned long used=0;
    if(fd<0)return -1;
    while(used<size){
        long n=sc(READ,fd,(long)((char *)to+used),(long)(size-used),0,0,0);
        if(n==-4)continue;
        if(n<=0)break;
        used+=(unsigned long)n;
    }
    close_fd(fd);return (long)used;
}
static int supports_covers(void){
    char caps[4096];
    int fd=(int)sc(OPEN,(long)"/tmp/q2-addon.caps",0x80000,0,0,0,0);
    if(fd<0)return 0;
    long n=sc(READ,fd,(long)caps,sizeof caps-1,0,0,0);
    close_fd(fd);
    if(n<=0||n>=(long)sizeof caps-1)return 0;
    caps[n]=0;return arcade_has_cap(caps,"covers");
}
static void reply(int fd){
    char request[8193],out[4096];unsigned used=0;
    long timeout[2]={2,0};
    sc(SETSOCKOPT,fd,0xffff,0x1006,(long)timeout,sizeof timeout,0);
    sc(SETSOCKOPT,fd,0xffff,0x1005,(long)timeout,sizeof timeout,0);
    while(used<sizeof request-1){
        long n=sc(READ,fd,(long)(request+used),sizeof request-1-used,0,0,0);
        if(n==-4)continue;
        if(n<0)return;
        if(!n)break;
        used+=(unsigned)n;
    }
    if(used==sizeof request-1)return;
    request[used]=0;
    int music=arcade_music(),was=music;
    size_t len=arcade_menu_reply(request,out,sizeof out,&music,supports_covers()),sent=0;
    if(music!=was)set_music(music);
    while(sent<len){
        long n=sc(SEND,fd,(long)(out+sent),len-sent,0x4000,0,0);
        if(n==-4)continue;
        if(n<=0)break;
        sent+=(size_t)n;
    }
}
int arcade_menu_serve(void){
    struct {unsigned short family;char path[108];} addr={1,SOCK};
    /* Read once, into memory: the card can go, and a new language restarts the Q2. */
    if(q2l_menu_init(read_text,"/mnt/data",q2_app_path("lang")))arcade_menu_language(q2l_menu);
    int fd=(int)sc(SOCKET,1,2,0,0,0,0);
    if(fd<0)return 1;
    sc(UNLINK,(long)SOCK,0,0,0,0,0);
    if(sc(BIND,fd,(long)&addr,sizeof addr,0,0,0)||sc(LISTEN,fd,4,0,0,0,0)){
        close_fd(fd);sc(UNLINK,(long)SOCK,0,0,0,0,0);return 1;
    }
    for(;;){
        int client=(int)sc(ACCEPT,fd,0,0,0,0,0);
        if(client==-4)continue;
        if(client<0)break;
        reply(client);close_fd(client);
    }
    close_fd(fd);sc(UNLINK,(long)SOCK,0,0,0,0,0);return 1;
}
