#pragma once
typedef unsigned int mj_u32;
enum { MJ_COLS = 10, MJ_BASE = 60, MJ_N = 72, MJ_TYPES = 16 };
struct mj_game {
    unsigned char tile[MJ_N];
};
enum mj_mode { MJ_PLAY, MJ_MENU, MJ_CONFIRM, MJ_EXIT };
struct mj_app {
    struct mj_game mj_game, backup;
    mj_u32 rng;
    enum mj_mode mj_mode;
    int light, wheel_percent, save_failed, undo, cursor, selected, hint, choice, wheel, tx, ty, touching, blocked;
};
int mj_valid(const struct mj_game *);
int mj_free_tile(const struct mj_game *, int);
int mj_pair(const struct mj_game *, int *, int *);
int mj_remaining(const struct mj_game *);
void mj_deal(struct mj_app *, int);
void mj_reset_focus(struct mj_app *);
