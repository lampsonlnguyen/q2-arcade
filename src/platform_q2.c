/* SPDX-License-Identifier: GPL-3.0-or-later
 * Q2 card runtime using the Linux/MIPS system-call ABI and framebuffer contract.
 * Startup/syscall pattern adapted from DiamondBond's Buddy/q2-fidget card.
 */
#include "app.h"
#include "browse.h"
#include "q2_lang.h"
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

enum { SYS_FORK=4002,SYS_EXECVE=4011,SYS_WAIT4=4114,
       SYS_READ=4003,SYS_WRITE=4004,SYS_OPEN=4005,SYS_CLOSE=4006,
       SYS_UNLINK=4010,SYS_RENAME=4038,SYS_IOCTL=4054,SYS_MMAP=4090,
       SYS_MUNMAP=4091,SYS_FSYNC=4118,SYS_BIND=4169,SYS_RECV=4175,
       SYS_SOCKET=4183,SYS_POLL=4188,SYS_CLOCK_GETTIME=4263,
       FB_VSCREEN=0x4600,FB_FSCREEN=0x4602,FB_PAN=0x4606,
       O_WRONLY=1,O_RDWR=2,O_CREAT=0x100,O_TRUNC=0x200,O_CLOEXEC=0x80000,
       MSG_DONTWAIT=0x40,FRAME_MS=17 };
#define INPUT_SOCKET "/tmp/q2-arcade.input.sock"
#define Q2_APP_ID "arcade"
#include "q2_app_dir_fs.h"
/* "<another app's folder>/name", wherever Q2 Pod keeps that app. */
static const char *other_app_path(const char *id,const char *name) {
    static char path[256];
    if(!q2fs_join(path,sizeof path,q2_other_app_dir(id),"/",name))path[0]=0;
    return path;
}
#define SAVE_FILE q2_app_path("highscores")
#define SAVE_TEMP q2_app_path("highscores.new")
#define DIAMOND_FILE q2_app_path("diamond-says.best")
#define DIAMOND_FILE_NEW q2_app_path("diamond-says.best.new")
#define DIAMOND_LEGACY other_app_path("diamond-says","best")
#define CRUSH_BEST q2_app_path("diamond-crush.best")
#define CRUSH_BEST_NEW q2_app_path("diamond-crush.best.new")
#define CRUSH_AUDIO q2_app_path("diamond-crush/audio-worker")
#define MAHJONG_FILE q2_app_path("mahjong.state")
#define MAHJONG_FILE_NEW q2_app_path("mahjong.state.new")
#define MAHJONG_LEGACY other_app_path("mahjong","state")
#define MAHJONG_VERSION 0x4d4a0001u
struct mahjong_save { u32 version; struct mj_game board; };
#define SOL_FILE q2_app_path("solitaire")
#define SOL_TEMP q2_app_path("solitaire.new")
#define SOL_FIRMWARE "/mnt/data/ringnav-solitaire"
#define SAVE_MAGIC 0x51324143u
static ArcadeApp app;
static u32 crush_saved_best,tempest_saved_best,asteroids_saved_best,oni_saved_best;
#define TEMPEST_BEST q2_app_path("tempest.best")
#define TEMPEST_BEST_NEW q2_app_path("tempest.best.new")
#define ASTEROIDS_BEST q2_app_path("asteroids.best")
#define ASTEROIDS_BEST_NEW q2_app_path("asteroids.best.new")
#define ONI_BEST q2_app_path("oni-out.best")
#define ONI_BEST_NEW q2_app_path("oni-out.best.new")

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
    u32 orbit[ORBIT_MODES],orbit_checksum;
    u32 mines[MS_LEVELS],mines_level,mines_checksum; /* added in 1.9; older files stop before */
};
enum { SAVE_ORBIT_END=(4+ORBIT_MODES+1)*4 };
static struct save saved;
static void load(void) {
    struct save file={0};
    int fd=(int)sc(SYS_OPEN,(long)SAVE_FILE,O_CLOEXEC,0,0,0,0);
    if(fd<0)return;
    long n=sc(SYS_READ,fd,(long)&file,sizeof file,0,0,0);
    sc(SYS_CLOSE,fd,0,0,0,0,0);
    if(n>=16 && file.magic==SAVE_MAGIC &&
       file.checksum==(SAVE_MAGIC^file.blocks^file.breakout^0xa5a55a5au)){
        saved.blocks=file.blocks;saved.breakout=file.breakout;
        u32 check=0x4f524231u;
        for(int i=0;i<ORBIT_MODES;i++)check^=file.orbit[i];
        if(n>=(long)SAVE_ORBIT_END && check==file.orbit_checksum)
            for(int i=0;i<ORBIT_MODES;i++)if(file.orbit[i]<=359999100u)saved.orbit[i]=file.orbit[i];
        u32 mines=0x4d494e45u^file.mines_level;
        for(int i=0;i<MS_LEVELS;i++)mines^=file.mines[i];
        if(n==(long)sizeof file && mines==file.mines_checksum && file.mines_level<MS_LEVELS){
            for(int i=0;i<MS_LEVELS;i++)if(file.mines[i]<=999u)saved.mines[i]=file.mines[i];
            saved.mines_level=file.mines_level;
        }
    }
}
static void save(void) {
    struct save file={0};
    file.magic=SAVE_MAGIC;file.blocks=app.best_blocks;file.breakout=app.best_breakout;
    file.orbit_checksum=0x4f524231u;
    for(int i=0;i<ORBIT_MODES;i++){file.orbit[i]=app.best_orbit[i];file.orbit_checksum^=file.orbit[i];}
    file.mines_level=(u32)app.mines_level;file.mines_checksum=0x4d494e45u^file.mines_level;
    for(int i=0;i<MS_LEVELS;i++){file.mines[i]=app.best_mines[i];file.mines_checksum^=file.mines[i];}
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
static int write_save(const char *path,const char *temp,const void *data,unsigned size) {
    int fd=(int)sc(SYS_OPEN,(long)temp,O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644,0,0,0);
    if(fd<0)return 0;
    int good=sc(SYS_WRITE,fd,(long)data,size,0,0,0)==(long)size &&
             sc(SYS_FSYNC,fd,0,0,0,0,0)==0;
    if(sc(SYS_CLOSE,fd,0,0,0,0,0))good=0;
    if(good && !sc(SYS_RENAME,(long)temp,(long)path,0,0,0,0))return 1;
    sc(SYS_UNLINK,(long)temp,0,0,0,0,0);
    return 0;
}
static int load_mahjong(const char *path) {
    struct mahjong_save file;
    int fd=(int)sc(SYS_OPEN,(long)path,O_CLOEXEC,0,0,0,0);
    if(fd<0)return 0;
    long n=sc(SYS_READ,fd,(long)&file,sizeof file,0,0,0);
    sc(SYS_CLOSE,fd,0,0,0,0,0);
    if(n!=(long)sizeof file || file.version!=MAHJONG_VERSION || !mj_valid(&file.board))return 0;
    app.mahjong.mj_game=file.board;
    return 1;
}
static void save_games(void) {
    if(app.mahjong_dirty){
        struct mahjong_save file={MAHJONG_VERSION,app.mahjong.mj_game};
        if(write_save(MAHJONG_FILE,MAHJONG_FILE_NEW,&file,sizeof file)){
            app.mahjong_dirty=0;
            app.mahjong.save_failed=0;
        }else app.mahjong.save_failed=1;
    }
    if(app.best_tempest>tempest_saved_best &&
       write_save(TEMPEST_BEST,TEMPEST_BEST_NEW,&app.best_tempest,sizeof app.best_tempest))
        tempest_saved_best=app.best_tempest;
    if(app.best_asteroids>asteroids_saved_best &&
       write_save(ASTEROIDS_BEST,ASTEROIDS_BEST_NEW,&app.best_asteroids,sizeof app.best_asteroids))
        asteroids_saved_best=app.best_asteroids;
    if(app.best_oni>oni_saved_best &&
       write_save(ONI_BEST,ONI_BEST_NEW,&app.best_oni,sizeof app.best_oni))
        oni_saved_best=app.best_oni;
    if(app.dirty)save();
    if(app.crush.game.best>crush_saved_best &&
       write_save(CRUSH_BEST,CRUSH_BEST_NEW,&app.crush.game.best,sizeof app.crush.game.best))
        crush_saved_best=app.crush.game.best;
    if(app.solitaire_dirty && write_save(SOL_FILE,SOL_TEMP,&app.solitaire,sizeof app.solitaire))
        app.solitaire_dirty=0;
    if(app.diamond.save_pending &&
       write_save(DIAMOND_FILE,DIAMOND_FILE_NEW,&app.diamond.best,sizeof app.diamond.best))
        app.diamond.save_pending=0;
}
/* Small optional Q2 MCU click effect. A short-lived child runs the firmware's
 * buzzer command; failures are silent and must never prevent the game from running.
 * Prefer calling cmd_mcu directly rather than through a shell on every pad.
 */
static int sound_child = -1;
static void sound_poll(void)
{
    if (sound_child > 0) {
        long status = 0;
        long done = sc(SYS_WAIT4, sound_child, (long)&status, 1, 0, 0, 0);
        if (done == sound_child || done < 0)
            sound_child = -1;
    }
}
static void sound_play(int event)
{
    (void)event;
    sound_poll();
    if (sound_child > 0)
        return;
    long child = sc(SYS_FORK, 0, 0, 0, 0, 0, 0);
    if (child == 0) {
        char *const argv[] = {"cmd_mcu", "write_str", "buzzer", 0};
        char *const env[] = {"PATH=/usr/bin:/bin:/usr/sbin:/sbin", 0};
        sc(SYS_EXECVE, (long)"/usr/bin/cmd_mcu", (long)argv, (long)env, 0, 0, 0);
        sc(SYS_EXECVE, (long)"/bin/cmd_mcu", (long)argv, (long)env, 0, 0, 0);
        /* Firmware variants may keep the executable elsewhere on PATH. */
        char *const fallback[] = {"/bin/sh", "-c", "cmd_mcu write_str buzzer", 0};
        sc(SYS_EXECVE, (long)fallback[0], (long)fallback, (long)env, 0, 0, 0);
        sc(4246, 127, 0, 0, 0, 0, 0);
        for (;;) {}
    }
    if (child > 0)
        sound_child = (int)child;
}

static void diamond_sound(void) {
    if(app.diamond.sound_pending){
        sound_play(app.diamond.sound_event);
        app.diamond.sound_pending=0;
    }else sound_poll();
}
/* Keep Arcade freestanding; the original ALSA worker is isolated. */
static int crush_fd=-1,crush_pid=-1,crush_active;
static char **crush_env;
static const char *crush_device,*crush_volume;
static void crush_audio_stop(void){
    if(crush_fd>=0){sc(SYS_CLOSE,crush_fd,0,0,0,0,0);crush_fd=-1;}
    if(crush_pid>0){
        long status=0,done;
        do {done=sc(SYS_WAIT4,crush_pid,(long)&status,0,0,0,0);} while(done==-4);
        crush_pid=-1;
    }
    crush_active=0;
}
static void crush_audio_start(void){
    int fd[2];
    crush_active=1;
    if(sc(4184,1,2,0,(long)fd,0,0))return; /* socketpair */
    long pid=sc(SYS_FORK,0,0,0,0,0,0);
    if(pid==0){
        sc(SYS_CLOSE,fd[0],0,0,0,0,0);
        char digits[16];unsigned n=(unsigned)fd[1],i=sizeof digits-1;
        digits[i]=0;do{digits[--i]=(char)('0'+n%10);n/=10;}while(n);
        const char *argv[]={CRUSH_AUDIO,digits+i,crush_device,crush_volume,0};
        sc(SYS_EXECVE,(long)CRUSH_AUDIO,(long)argv,(long)crush_env,0,0,0);
        sc(4246,127,0,0,0,0,0);for(;;){}
    }
    sc(SYS_CLOSE,fd[1],0,0,0,0,0);
    if(pid<0){sc(SYS_CLOSE,fd[0],0,0,0,0,0);return;}
    crush_fd=fd[0];crush_pid=(int)pid;
}
static void crush_sound(void){
    int active=app.game==ARCADE_CRUSH && app.view==VIEW_PLAY && !app.quit && !app.music;
    if(active&&!crush_active)crush_audio_start();
    if(!active&&crush_active)crush_audio_stop();
    if(app.crush.game.sound){
        unsigned char event=(unsigned char)app.crush.game.sound;
        app.crush.game.sound=0;
        if(crush_fd>=0)sc(4178,crush_fd,(long)&event,1,0x4040,0,0);
    }
}
static int bind_input(void) {
    struct { unsigned short family;char path[108]; }addr={1,INPUT_SOCKET};
    int fd=(int)sc(SYS_SOCKET,1,1|O_CLOEXEC,0,0,0,0);
    if(fd<0)return -1;
    sc(SYS_UNLINK,(long)INPUT_SOCKET,0,0,0,0,0);
    if(!sc(SYS_BIND,fd,(long)&addr,sizeof addr,0,0,0))return fd;
    sc(SYS_CLOSE,fd,0,0,0,0,0);
    return -1;
}
static unsigned read_file(const char *path,char *out,unsigned size) {
    int fd=(int)sc(SYS_OPEN,(long)path,O_CLOEXEC,0,0,0,0);
    unsigned used=0;
    if(fd<0)return 0;
    while(used<size) {
        long n=sc(SYS_READ,fd,(long)(out+used),size-used,0,0,0);
        if(n==-4)continue;
        if(n<=0)break;
        used+=(unsigned)n;
    }
    sc(SYS_CLOSE,fd,0,0,0,0,0);
    return used;
}
static long read_text(const char *path,void *to,unsigned long size) {
    return (long)read_file(path,to,(unsigned)size);
}
static unsigned diamond_best(const char *path) {
    u32 best;
    return read_file(path,(char *)&best,sizeof best)==sizeof best && best<=DS_MAX_SEQUENCE?best:0;
}
static void load_theme(char **env) {
    static char config[16384],card[16385]; /* a card theme's 16 KB and one more, to see one too long */
    unsigned n=read_file("/mnt/data/config.ini",config,sizeof config);
    unsigned m=read_file("/mnt/data/q2pod-theme",card,sizeof card);
    app.popup_env=arcade_env(env,"Q2_POPUP");
    arcade_theme_read(&app.theme,config,n,card,m,app.popup_env);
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
    q2_app_dir_init(argc,argv);
    if(argc>1&&is_menu(argv[1]))return arcade_menu_serve();
    crush_env=env;
    crush_device=argc>1?argv[1]:"plughw:0,0";
    crush_volume=argc>2?argv[2]:"";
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
    for(int i=0;i<ORBIT_MODES;i++)app.best_orbit[i]=saved.orbit[i];
    for(int i=0;i<MS_LEVELS;i++)app.best_mines[i]=saved.mines[i];
    app.mines_level=(int)saved.mines_level;
    if((game==ARCADE_SOLITAIRE || game==ARCADE_MENU) &&
       !load_solitaire(SOL_FILE) && load_solitaire(SOL_FIRMWARE))
        app.solitaire_dirty=1;
    load_theme(env);
    q2l_init(read_text,"/mnt/data",q2_app_path("lang"));
    app.music=arcade_music();
    if(!app.music)take_sound();
    if(game==ARCADE_CRUSH || game==ARCADE_MENU){
        u32 best=0;
        if(read_file(CRUSH_BEST,(char *)&best,sizeof best)==sizeof best)
            app.crush.game.best=crush_saved_best=best;
    }
    if(game==ARCADE_TEMPEST || game==ARCADE_MENU){
        u32 best=0;
        if(read_file(TEMPEST_BEST,(char *)&best,sizeof best)==sizeof best && best<=99999999u)
            app.best_tempest=tempest_saved_best=best;
    }
    if(game==ARCADE_ASTEROIDS || game==ARCADE_MENU){
        u32 best=0;
        if(read_file(ASTEROIDS_BEST,(char *)&best,sizeof best)==sizeof best && best<=99999999u)
            app.best_asteroids=asteroids_saved_best=best;
    }
    if(game==ARCADE_ONI || game==ARCADE_MENU){
        u32 best=0;
        if(read_file(ONI_BEST,(char *)&best,sizeof best)==sizeof best && best<=99999999u)
            app.best_oni=oni_saved_best=best;
    }
    if((game==ARCADE_MAHJONG || game==ARCADE_MENU) &&
       !load_mahjong(MAHJONG_FILE) && load_mahjong(MAHJONG_LEGACY))
        app.mahjong_dirty=1;
    if(game!=ARCADE_MENU)app_launch(&app,game);
    if(game==ARCADE_DIAMOND || game==ARCADE_MENU){
        app.diamond.best=diamond_best(DIAMOND_FILE);
        unsigned legacy=diamond_best(DIAMOND_LEGACY);
        if(legacy>app.diamond.best){
            app.diamond.best=legacy;
            app.diamond.save_pending=1;
        }
    }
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
            diamond_sound();
            crush_sound();
            save_games();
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
            diamond_sound();
            crush_sound();
        }
    }
    crush_audio_stop();
    save_games();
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
