#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "screen.h"

static mj_u32 fb[MJ_WIDTH][MJ_HEIGHT + 4];
static void draw(struct mj_app *a, int export)
{
    mj_render(a, &fb[0][0], MJ_HEIGHT + 4);
    for (int x = 0; x < MJ_WIDTH; x++)
        for (int y = MJ_HEIGHT; y < MJ_HEIGHT + 4; y++)
            assert(!fb[x][y]);
    if (export) {
        FILE *file = fopen("build/mahjong-preview.ppm", "wb");
        assert(file);
        fprintf(file, "P6\n%d %d\n255\n", MJ_WIDTH, MJ_HEIGHT);
        for (int y = 0; y < MJ_HEIGHT; y++)
            for (int x = 0; x < MJ_WIDTH; x++) {
                mj_u32 c = fb[x][MJ_HEIGHT - 1 - y];
                fputc(c >> 16, file);
                fputc(c >> 8, file);
                fputc(c, file);
            }
        fclose(file);
    }
}
static int tap(struct mj_app *a, int x, int y)
{
    char msg[40];
    sprintf(msg, "t d %d %d", x, y);
    mj_input(a, msg);
    msg[2] = 'u';
    return mj_input(a, msg);
}
static int tile(struct mj_app *a, int i)
{
    struct mj_rect r = mj_tile_rect(i);
    return tap(a, r.x + 15, r.y + 15);
}
int main(void)
{
    struct mj_app a = {.rng = 42};
    mj_deal(&a, 1);
    draw(&a, 1);
    assert(!mj_free_tile(&a.mj_game, 22) && !mj_free_tile(&a.mj_game, 61) && mj_free_tile(&a.mj_game, 60));
    int old = a.cursor;
    mj_input(&a, "w -28");
    assert(a.cursor != old && mj_free_tile(&a.mj_game, a.cursor));
    mj_input(&a, "k u 218");
    assert(a.selected == a.cursor);
    tile(&a, 61);
    assert(a.blocked);
    struct mj_game saved = a.mj_game;
    tap(&a, 80, 293);
    assert(a.hint >= 0);
    assert(tile(&a, a.hint) && mj_remaining(&a.mj_game) == 62);
    assert(tap(&a, 175, 293) && !memcmp(&a.mj_game, &saved, sizeof saved));
    mj_input(&a, "k u 170");
    assert(a.mj_mode == MJ_MENU);
    draw(&a, 0);
    tap(&a, 150, 225);
    assert(a.mj_mode == MJ_CONFIRM);
    draw(&a, 0);
    tap(&a, 150, 150);
    assert(a.mj_mode == MJ_MENU);
    mj_input(&a, "k u 170");
    assert(a.mj_mode == MJ_EXIT);
    a.mj_mode = MJ_PLAY;
    for (int round = 0; round < 500; round++) {
        mj_deal(&a, 1);
        for (int n = 64; n; n -= 2) {
            assert(mj_valid(&a.mj_game) && mj_remaining(&a.mj_game) == n);
            int i, j;
            if (!mj_pair(&a.mj_game, &i, &j) || n == 46) {
                mj_deal(&a, 0);
                assert(mj_pair(&a.mj_game, &i, &j));
            }
            tap(&a, 90, 292);
            assert(a.selected == i && a.hint == j);
            assert(mj_input(&a, "k u 218"));
        }
        assert(mj_remaining(&a.mj_game) == 0);
    }
    draw(&a, 0);
    assert(mj_input(&a, "k u 218") && mj_remaining(&a.mj_game) == 64);
    a.mj_game.tile[0] = 255;
    assert(!mj_valid(&a.mj_game));
    puts("500 rounds and Q2 control checks passed");
}
