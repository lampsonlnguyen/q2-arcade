/* MIPS startup and syscall trampoline from Buddy by Diamond Bond.
 * See ../LICENSE.txt.
 */
#include "screen.h"

long sc(long n, long a, long b, long c, long d, long e, long f);
__asm__(".text\n.set noreorder\n.globl sc\nsc:\n"
        "move $2, $4\nmove $4, $5\nmove $5, $6\nmove $6, $7\n"
        "lw $7, 16($29)\nlw $8, 20($29)\nlw $9, 24($29)\n"
        "addiu $29, $29, -32\nsw $8, 16($29)\nsw $9, 20($29)\n"
        "syscall\naddiu $29, $29, 32\n"
        "beqz $7, 1f\nnop\nsubu $2, $0, $2\n1: jr $31\nnop\n"
        ".globl __start\n__start:\n"
        "lw $4, 0($29)\naddiu $5, $29, 4\nli $8, -8\nand $29, $29, $8\naddiu $29, $29, -32\n"
        "jal q2_main\nnop\nmove $4, $2\nli $2, 4246\nsyscall\n1: b 1b\nnop\n.set reorder\n");

#define SYS_read 4003
#define SYS_write 4004
#define SYS_open 4005
#define SYS_close 4006
#define SYS_unlink 4010
#define SYS_rename 4038
#define SYS_ioctl 4054
#define SYS_mmap 4090
#define SYS_munmap 4091
#define SYS_fsync 4118
#define SYS_bind 4169
#define SYS_recv 4175
#define SYS_socket 4183
#define SYS_poll 4188
#define SYS_clock_gettime 4263

#define FBIOGET_VSCREENINFO 0x4600
#define FBIOGET_FSCREENINFO 0x4602
#define FBIOPAN_DISPLAY 0x4606
#define O_WRONLY 1
#define O_RDWR 2
#define O_CREAT 0x100
#define O_TRUNC 0x200
#define O_CLOEXEC 0x80000
#define MSG_DONTWAIT 0x40

#define INPUT_SOCKET "/tmp/q2-mahjong.input.sock"
#define SAVE_FILE "/mnt/mmc/.mahjong/state"
#define SAVE_TEMP "/mnt/mmc/.mahjong/state.new"
#define SAVE_VERSION 0x4d4a0001u

struct savefile {
    u32 version;
    struct game game;
};

static struct app app;

void *memset(void *dest, int value, __SIZE_TYPE__ length)
{
    unsigned char *p = dest;
    while (length--)
        *p++ = (unsigned char)value;
    return dest;
}

void *memcpy(void *dest, const void *src, __SIZE_TYPE__ length)
{
    unsigned char *d = dest;
    const unsigned char *s = src;
    while (length--)
        *d++ = *s++;
    return dest;
}

static void load(void)
{
    struct savefile file;
    int fd = (int)sc(SYS_open, (long)SAVE_FILE, O_CLOEXEC, 0, 0, 0, 0);
    if (fd >= 0) {
        long size = sc(SYS_read, fd, (long)&file, sizeof file, 0, 0, 0);
        sc(SYS_close, fd, 0, 0, 0, 0, 0);
        if (size == (long)sizeof file && file.version == SAVE_VERSION) {
            if (valid(&file.game) && remaining(&file.game)) {
                app.game = file.game;
                return;
            }
        }
    }
    deal(&app, 1);
}

static void save(void)
{
    struct savefile file = {.version = SAVE_VERSION, .game = app.game};
    int fd =
        (int)sc(SYS_open, (long)SAVE_TEMP, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644, 0, 0, 0);
    if (fd < 0) {
        app.save_failed = 1;
        return;
    }
    int ok = sc(SYS_write, fd, (long)&file, sizeof file, 0, 0, 0) == (long)sizeof file &&
             sc(SYS_fsync, fd, 0, 0, 0, 0, 0) == 0;
    if (sc(SYS_close, fd, 0, 0, 0, 0, 0))
        ok = 0;
    app.save_failed = !ok || sc(SYS_rename, (long)SAVE_TEMP, (long)SAVE_FILE, 0, 0, 0, 0) != 0;
    if (app.save_failed)
        sc(SYS_unlink, (long)SAVE_TEMP, 0, 0, 0, 0, 0);
}

static int bind_input(void)
{
    struct {
        unsigned short family;
        char path[108];
    } address = {1, INPUT_SOCKET};
    int fd = (int)sc(SYS_socket, 1, 1, 0, 0, 0, 0); /* AF_UNIX, MIPS SOCK_DGRAM */
    if (fd < 0)
        return -1;
    sc(SYS_unlink, (long)INPUT_SOCKET, 0, 0, 0, 0, 0);
    if (!sc(SYS_bind, fd, (long)&address, sizeof address, 0, 0, 0))
        return fd;
    sc(SYS_close, fd, 0, 0, 0, 0, 0);
    return -1;
}

/* Q2 Pod's [IPOD] LIGHT=0/1 is dark/light; Auto inherits the
 * existing framebuffer appearance before the game draws over it. */
static int screen_light(const u32 *pixels, unsigned stride)
{
    unsigned bright = 0, count = 0;
    for (int x = 45; x < 330; x += 45)
        for (int y = 60; y < 270; y += 35) {
            u32 c = pixels[x * stride + HEIGHT - 1 - y];
            unsigned l = ((c >> 16) & 255u) * 299u + ((c >> 8) & 255u) * 587u + (c & 255u) * 114u;
            bright += l > 128000u;
            ++count;
        }
    return bright > count / 2;
}

static int config_light(int fallback)
{
    char data[4096];
    int fd = (int)sc(SYS_open, (long)"/mnt/data/config.ini", O_CLOEXEC, 0, 0, 0, 0);
    if (fd < 0)
        return fallback;
    long n = sc(SYS_read, fd, (long)data, sizeof data - 1, 0, 0, 0);
    sc(SYS_close, fd, 0, 0, 0, 0, 0);
    if (n <= 0)
        return fallback;
    data[n] = 0;
    int ipod = 0;
    for (char *p = data; *p;) {
        char *end = p;
        while (*end && *end != '\n')
            ++end;
        char *q = p;
        while (q < end && (*q == ' ' || *q == '\t'))
            ++q;
        if (q < end && *q == '[') {
            const char tag[] = "[IPOD]";
            int i = 0;
            while (i < 6 && q + i < end && q[i] == tag[i])
                ++i;
            ipod = i == 6;
        } else if (ipod && end - q >= 5 && q[0] == 'L' && q[1] == 'I' && q[2] == 'G' &&
                   q[3] == 'H' && q[4] == 'T') {
            q += 5;
            while (q < end && (*q == ' ' || *q == '\t'))
                ++q;
            if (q < end && *q++ == '=') {
                while (q < end && (*q == ' ' || *q == '\t'))
                    ++q;
                if (q < end && *q == '0')
                    return 0;
                if (q < end && *q == '1')
                    return 1;
                return fallback;
            }
        }
        p = *end ? end + 1 : end;
    }
    return fallback;
}

int q2_main(void)
{
    unsigned var[40], fix[17];
    int fb = (int)sc(SYS_open, (long)"/dev/fb0", O_RDWR | O_CLOEXEC, 0, 0, 0, 0);
    if (fb < 0 || sc(SYS_ioctl, fb, FBIOGET_VSCREENINFO, (long)var, 0, 0, 0) ||
        sc(SYS_ioctl, fb, FBIOGET_FSCREENINFO, (long)fix, 0, 0, 0))
        return 1;
    unsigned stride = fix[11] / sizeof(u32), front = var[5];
    if (var[0] != HEIGHT || var[1] != WIDTH || var[4] || var[6] != 32 || var[8] != 16 ||
        fix[11] % sizeof(u32) || stride < HEIGHT)
        return 1;
    unsigned rows = fix[5] / fix[11];
    if (rows > var[3])
        rows = var[3];
    if (rows < WIDTH || front > rows - WIDTH)
        return 1;
    long mapped = sc(SYS_mmap, 0, (long)fix[5], 3, 1, fb, 0); /* RW, MAP_SHARED */
    if (mapped < 0 && mapped >= -4095)
        return 1;
    u32 *memory = (u32 *)mapped;
    int input = bind_input();
    if (input < 0)
        return 1;

    long now[2] = {0};
    sc(SYS_clock_gettime, 1, (long)now, 0, 0, 0, 0); /* CLOCK_MONOTONIC */
    app.rng = (u32)now[0] ^ (u32)now[1];
    app.light = config_light(screen_light(memory + front * stride, stride));
    load();
    reset_focus(&app);
    unsigned visible = front;
    int can_pan = rows >= 2 * WIDTH && (front == 0 || front == WIDTH);
    struct {
        int fd;
        short events, revents;
    } poll_input = {input, 1, 0};
    int redraw = 1;
    while (app.mode != EXIT) {
        if (redraw) {
            if (can_pan) {
                unsigned back = visible ? 0 : WIDTH;
                render(&app, memory + back * stride, stride);
                var[5] = back;
                if (sc(SYS_ioctl, fb, FBIOPAN_DISPLAY, (long)var, 0, 0, 0) == 0)
                    visible = back;
                else
                    can_pan = 0;
            }
            /* Some framebuffer modes reject page flips. Draw on the visible page. */
            if (!can_pan)
                render(&app, memory + visible * stride, stride);
            redraw = 0;
        }

        long ready = sc(SYS_poll, (long)&poll_input, 1, -1, 0, 0, 0);
        if (ready == 0 || ready == -4) /* No events or EINTR. */
            continue;
        if (ready < 0 || !(poll_input.revents & 1))
            break;
        char message[64];
        long bytes = sc(SYS_recv, input, (long)message, sizeof message - 1, MSG_DONTWAIT, 0, 0);
        if (bytes > 0) {
            message[bytes] = '\0';
            if (app_input(&app, message))
                save();
            redraw = message[0] == 'w' || (bytes >= 3 && message[2] == 'u');
        }
    }

    if (visible != front) {
        var[5] = front;
        sc(SYS_ioctl, fb, FBIOPAN_DISPLAY, (long)var, 0, 0, 0);
    }
    sc(SYS_close, input, 0, 0, 0, 0, 0);
    sc(SYS_unlink, (long)INPUT_SOCKET, 0, 0, 0, 0, 0);
    sc(SYS_munmap, mapped, (long)fix[5], 0, 0, 0, 0);
    sc(SYS_close, fb, 0, 0, 0, 0, 0);
    return app.mode == EXIT ? 0 : 1;
}
