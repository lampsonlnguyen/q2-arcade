/* SPDX-License-Identifier: GPL-3.0-only */
#include "audio.h"
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
int main(int argc,char **argv){
    if(argc!=4)return 1;
    int fd=atoi(argv[1]);
    if(fd<0)return 1;
    (void)audio_start(argv[0],argv[2],argv[3]);
    for(;;){unsigned char event;ssize_t n=read(fd,&event,1);
        if(n<0&&errno==EINTR)continue;
        if(n!=1)break;
        audio_play(event);
    }
    audio_stop();close(fd);return 0;
}
