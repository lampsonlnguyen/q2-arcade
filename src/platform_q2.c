/* SPDX-License-Identifier: GPL-3.0-or-later
 * Q2 card runtime using the Linux/MIPS system-call ABI and framebuffer contract.
 * Startup/syscall pattern adapted from DiamondBond's Buddy/q2-fidget card.
 */
#include "app.h"
#include "browse.h"
long sc(long n,long a,long b,long c,long d,long e,long f);
__asm__(".text\n.set noreorder\n.globl sc\nsc:\n"
        "move $2, $4\nmove $4, $5\nmove $5, $6\nmove $6, $7\n"
        "lw $7, 16($29)\nlw $8, 20($29)\nlw $9, 24($29)\n"
        "addiu $29, $29, -32\nsw $8, 16($29)\nsw $9, 20($29)\n"
        "syscall\naddiu $29, $29, 32\n"
        "beqz $7, 1f\nnop\nsubu $2, $0, $2\n1: jr $31\nnop\n"
        ".globl __start\n__start:\n"
        "lw $4, 0($29)\naddiu $5, $29, 4\nli $8, -8\nand $29, $29, $8\n"
        "addiu $29, $29, -32\njal q2_main\nnop\nmove $4, $2\nli $2, 4246\nsyscall\n1: b 1b\nnop\n.set reorder\n");

enum { SYS_READ=4003,SYS_WRITE=4004,SYS_OPEN=4005,SYS_CLOSE=4006,
       SYS_UNLINK=4010,SYS_RENAME=4038,SYS_IOCTL=4054,SYS_MMAP=4090,
       SYS_MUNMAP=4091,SYS_FSYNC=4118,SYS_BIND=4169,SYS_RECV=4175,
       SYS_SOCKET=4183,SYS_POLL=4188,SYS_CLOCK_GETTIME=4263,
       FB_VSCREEN=0x4600,FB_FSCREEN=0x4602,FB_PAN=0x4606,
       O_WRONLY=1,O_RDWR=2,O_CREAT=0x100,O_TRUNC=0x200,O_CLOEXEC=0x80000,
       MSG_DONTWAIT=0x40,FRAME_MS=17 };
#define INPUT_SOCKET "/tmp/q2-arcade.input.sock"
#define SAVE_FILE "/mnt/mmc/.arcade/highscores"
#define SAVE_TEMP "/mnt/mmc/.arcade/highscores.new"
#define SOL_FILE "/mnt/mmc/.arcade/solitaire"
#define SOL_TEMP "/mnt/mmc/.arcade/solitaire.new"
#define SOL_FIRMWARE "/mnt/data/ringnav-solitaire"
#define SAVE_MAGIC 0x51324143u
static ArcadeApp app;

void *memset(void *dest,int value,__SIZE_TYPE__ length) {
    unsigned char *p=dest;
    while(length--)*p++=(unsigned char)value;
    return dest;
}
void *memcpy(void *dest,const void *src,__SIZE_TYPE__ length) {
    unsigned char *p=dest; const unsigned char *q=src;
    while(length--)*p++=*q++;
    return dest;
}
static unsigned now_ms(void) {
    long time[2]={0};
    sc(SYS_CLOCK_GETTIME,1,(long)time,0,0,0,0);
    return (unsigned)time[0]*1000u+(unsigned)time[1]/1000000u;
}
struct save {
    u32 magic,blocks,breakout,checksum;
};
static struct save saved;
static void load(void) {
    struct save file;
    int fd=(int)sc(SYS_OPEN,(long)SAVE_FILE,O_CLOEXEC,0,0,0,0);
    if(fd<0)return;
    long n=sc(SYS_READ,fd,(long)&file,sizeof file,0,0,0);
    sc(SYS_CLOSE,fd,0,0,0,0,0);
    if(n==(long)sizeof file && file.magic==SAVE_MAGIC &&
       file.checksum==(SAVE_MAGIC^file.blocks^file.breakout^0xa5a55a5au))
        saved=file;
}
static void save(void) {
    struct save file={SAVE_MAGIC,app.best_blocks,app.best_breakout,0};
    file.checksum=SAVE_MAGIC^file.blocks^file.breakout^0xa5a55a5au;
    int fd=(int)sc(SYS_OPEN,(long)SAVE_TEMP,O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,
                   0644,0,0,0);
    if(fd<0)return;
    int good=sc(SYS_WRITE,fd,(long)&file,sizeof file,0,0,0)==(long)sizeof file &&
             sc(SYS_FSYNC,fd,0,0,0,0,0)==0;
    if(sc(SYS_CLOSE,fd,0,0,0,0,0))good=0;
    if(good && !sc(SYS_RENAME,(long)SAVE_TEMP,(long)SAVE_FILE,0,0,0,0)) {
        app.dirty=0;return;
    }
    sc(SYS_UNLINK,(long)SAVE_TEMP,0,0,0,0,0);
}
static int load_solitaire(const char *path) {
    int fd=(int)sc(SYS_OPEN,(long)path,O_CLOEXEC,0,0,0,0);
    if(fd<0)return 0;
    struct solitaire file;
    long n=sc(SYS_READ,fd,(long)&file,sizeof file,0,0,0);
    sc(SYS_CLOSE,fd,0,0,0,0,0);
    if(n!=(long)sizeof file || !sol_valid(&file))return 0;
    app.solitaire=file;
    return 1;
}
static void save_solitaire(void) {
    int fd=(int)sc(SYS_OPEN,(long)SOL_TEMP,O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644,0,0,0);
    if(fd<0)return;
    int good=sc(SYS_WRITE,fd,(long)&app.solitaire,sizeof app.solitaire,0,0,0)==(long)sizeof app.solitaire &&
             sc(SYS_FSYNC,fd,0,0,0,0,0)==0;
    if(sc(SYS_CLOSE,fd,0,0,0,0,0))good=0;
    if(good && !sc(SYS_RENAME,(long)SOL_TEMP,(long)SOL_FILE,0,0,0,0))
        app.solitaire_dirty=0;
    else
        sc(SYS_UNLINK,(long)SOL_TEMP,0,0,0,0,0);
}
static int bind_input(void) {
    struct { unsigned short family;char path[108]; }addr={1,INPUT_SOCKET};
    int fd=(int)sc(SYS_SOCKET,1,1,0,0,0,0);
    if(fd<0)return -1;
    sc(SYS_UNLINK,(long)INPUT_SOCKET,0,0,0,0,0);
    if(!sc(SYS_BIND,fd,(long)&addr,sizeof addr,0,0,0))return fd;
    sc(SYS_CLOSE,fd,0,0,0,0,0);
    return -1;
}
static void load_theme(const u32 *pixels, unsigned stride) {
    static char config[16384];
    int fd=(int)sc(SYS_OPEN,(long)"/mnt/data/config.ini",O_CLOEXEC,0,0,0,0);
    unsigned used=0;
    if(fd>=0) {
        while(used<sizeof config-1) {
            long n=sc(SYS_READ,fd,(long)(config+used),sizeof config-1-used,0,0,0);
            if(n==-4)continue;
            if(n<=0)break;
            used+=(unsigned)n;
        }
        sc(SYS_CLOSE,fd,0,0,0,0,0);
    }
    config[used]=0;
    /* Auto light mode: inherit the already-rendered firmware screen's light
     * half, avoiding a second timezone/clock implementation in a card app. */
    int bright=0,total=0;
    for(int x=40;x<SCREEN_W-40;x+=40)
        for(int y=60;y<SCREEN_H-30;y+=35) {
            u32 c=pixels[x*stride+SCREEN_H-1-y];
            unsigned l=((c>>16)&255)*299+((c>>8)&255)*587+(c&255)*114;
            bright+=l>128000; ++total;
        }
    app_theme(config,bright>total/2);
    arcade_theme_parse(&app.theme,config,used);
    if (app.theme.light==2) app.theme.light=bright>total/2 ? 1 : 0;
}
/* q2app's audio=2: the game asks for the sound, and with it the side buttons, unless Music in
 * Games is on; the firmware gives the music back when the game ends. */
static void take_sound(void) {
    int fd=(int)sc(SYS_OPEN,(long)"/tmp/q2-arcade.audio",O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644,0,0,0);
    if(fd<0)return;
    sc(SYS_WRITE,fd,(long)"game\n",5,0,0,0);
    sc(SYS_CLOSE,fd,0,0,0,0,0);
}
static int is_menu(const char *arg){
    const char *want="--menu";
    while(*want&&*arg==*want){++arg;++want;}
    return !*want&&!*arg;
}
int q2_main(int argc,char **argv) {
    char **env=argv+argc+1;
    if(argc>1&&is_menu(argv[1]))return arcade_menu_serve();
    const char *uri=arcade_env(env,"Q2_URI");
    int game=arcade_uri(uri);
    if(uri&&game==ARCADE_MENU)return 1;
    unsigned var[40],fix[17];
    int fb=(int)sc(SYS_OPEN,(long)"/dev/fb0",O_RDWR|O_CLOEXEC,0,0,0,0);
    if(fb<0)return 1;
    if(sc(SYS_IOCTL,fb,FB_VSCREEN,(long)var,0,0,0) ||
       sc(SYS_IOCTL,fb,FB_FSCREEN,(long)fix,0,0,0)) {
        sc(SYS_CLOSE,fb,0,0,0,0,0);return 1;
    }
    unsigned stride=fix[11]/sizeof(u32),front=var[5];
    if(var[0]!=SCREEN_H||var[1]!=SCREEN_W||var[4]||var[6]!=32||
       var[8]!=16||fix[11]%sizeof(u32)||stride<SCREEN_H) {
        sc(SYS_CLOSE,fb,0,0,0,0,0);return 1;
    }
    unsigned rows=fix[5]/fix[11];
    if(rows>var[3])rows=var[3];
    if(rows<SCREEN_W||front>rows-SCREEN_W) {
        sc(SYS_CLOSE,fb,0,0,0,0,0);return 1;
    }
    long mapped=sc(SYS_MMAP,0,(long)fix[5],3,1,fb,0);
    if(mapped<0 && mapped>=-4095) {
        sc(SYS_CLOSE,fb,0,0,0,0,0);return 1;
    }
    u32 *pixels=(u32*)mapped;
    int input=bind_input();
    if(input<0) {
        sc(SYS_MUNMAP,mapped,(long)fix[5],0,0,0,0);
        sc(SYS_CLOSE,fb,0,0,0,0,0);return 1;
    }
    load();
    app_init(&app,now_ms(),saved.blocks,saved.breakout);
    if((game==ARCADE_SOLITAIRE || game==ARCADE_MENU) &&
       !load_solitaire(SOL_FILE) && load_solitaire(SOL_FIRMWARE))
        app.solitaire_dirty=1;
    load_theme(pixels+front*stride,stride);
    app.music=arcade_music();
    if(!app.music)take_sound();
    if(game!=ARCADE_MENU)app_launch(&app,game);
    unsigned visible=front;
    int can_pan=rows>=2*SCREEN_W && (front==0||front==SCREEN_W);
    struct {int fd;short events,revents;} poll_input={input,1,0};
    unsigned previous=now_ms(),deadline=previous;
    int redraw=1;
    while(!app.quit) {
        unsigned now=now_ms();
        int animated=app_animated(&app);
        if((animated&&(int)(deadline-now)<=0)||redraw) {
            unsigned elapsed=now-previous;
            if(elapsed>2*FRAME_MS)elapsed=2*FRAME_MS;
            previous=now;
            deadline=now+FRAME_MS;
            if(animated)app_tick(&app,elapsed);
            unsigned target=can_pan?(visible?0:SCREEN_W):visible;
            app_render(&app,pixels+target*stride,stride);
            if(can_pan){
                var[5]=target;
                if(!sc(SYS_IOCTL,fb,FB_PAN,(long)var,0,0,0))
                    visible=target;
                else {
                    can_pan=0;
                    app_render(&app,pixels+visible*stride,stride);
                }
            }
            if(app.dirty)save();
            if(app.solitaire_dirty)save_solitaire();
            redraw=0;
        }
        animated=app_animated(&app);
        int remaining=(int)(deadline-now_ms());
        if(remaining<0)remaining=0;
        long ready=sc(SYS_POLL,(long)&poll_input,1,animated?remaining:-1,0,0,0);
        if(ready==0||ready==-4)continue;
        if(ready<0||!(poll_input.revents&1))break;
        char message[64];
        long n=sc(SYS_RECV,input,(long)message,sizeof message-1,MSG_DONTWAIT,0,0);
        if(n>0){
            message[n]=0;
            app.now=now_ms();
            if(app_input(&app,message))redraw=1;
        }
    }
    if(app.dirty)save();
    if(app.solitaire_dirty)save_solitaire();
    if(visible!=front){
        var[5]=front;
        sc(SYS_IOCTL,fb,FB_PAN,(long)var,0,0,0);
    }
    sc(SYS_CLOSE,input,0,0,0,0,0);
    sc(SYS_UNLINK,(long)INPUT_SOCKET,0,0,0,0,0);
    sc(SYS_MUNMAP,mapped,(long)fix[5],0,0,0,0);
    sc(SYS_CLOSE,fb,0,0,0,0,0);
    return app.quit?0:1;
}
