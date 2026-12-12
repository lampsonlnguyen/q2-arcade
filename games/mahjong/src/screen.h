#pragma once
#include "game.h"
enum { MJ_WIDTH = 375, MJ_HEIGHT = 320, MJ_TW = 34, MJ_TH = 38 };
struct mj_rect {
    int x, y, w, h;
};
static inline struct mj_rect mj_tile_rect(int i)
{
    int top = i >= MJ_BASE;
    int col = top ? 2 + i % 6 : i % 10, row = top ? 2 + (i - MJ_BASE) / 6 : i / 10;
    return (struct mj_rect){17 + MJ_TW * col - 5 * top, 42 + MJ_TH * row - 6 * top, MJ_TW, MJ_TH};
}
static inline int mj_options(enum mj_mode m) { return m == MJ_MENU ? 6 : 2; }
static inline struct mj_rect mj_option_rect(enum mj_mode m, int i)
{
    return (struct mj_rect){90, (m == MJ_MENU ? 58 : 134) + i * 39, 195, 36};
}
int mj_input(struct mj_app *, const char *);
void mj_render(const struct mj_app *, mj_u32 *, unsigned);
