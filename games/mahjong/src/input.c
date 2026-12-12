#include "screen.h"
enum { Q2_RETURN = 170, Q2_CENTRE = 218 };

static void mj_mode(struct mj_app *a, enum mj_mode m)
{
    a->mj_mode = m;
    a->choice = a->wheel = a->touching = 0;
}

static int action(struct mj_app *a, int choice)
{
    enum mj_mode m = a->mj_mode;
    mj_mode(a, MJ_PLAY);
    if (m == MJ_CONFIRM) {
        if (!choice) {
            mj_mode(a, MJ_MENU);
            return 0;
        }
        mj_deal(a, 1);
        return 1;
    }
    switch (choice) {
    case 1:
        mj_reset_focus(a);
        if (mj_pair(&a->mj_game, &a->selected, &a->hint))
            a->cursor = a->hint;
        break;
    case 2:
        if (a->undo) {
            a->mj_game = a->backup;
            a->undo = 0;
            mj_reset_focus(a);
            return 1;
        }
        break;
    case 3:
        if (mj_remaining(&a->mj_game)) {
            mj_deal(a, 0);
            return 1;
        }
        break;
    case 4:
        if (!mj_remaining(&a->mj_game)) {
            mj_deal(a, 1);
            return 1;
        }
        mj_mode(a, MJ_CONFIRM);
        break;
    case 5:
        mj_mode(a, MJ_EXIT);
        break;
    }
    return 0;
}

static int pick(struct mj_app *a, int i)
{
    struct mj_game *g = &a->mj_game;
    if (!mj_free_tile(g, i)) {
        a->blocked = 1;
        return 0;
    }
    a->blocked = 0;
    a->cursor = i;
    a->hint = -1;
    int j = a->selected;
    if (i == j)
        a->selected = -1;
    else if (j < 0 || g->tile[i] != g->tile[j])
        a->selected = i;
    else {
        a->backup = *g;
        a->undo = 1;
        g->tile[i] = g->tile[j] = 0;
        mj_reset_focus(a);
        return 1;
    }
    return 0;
}

static int inside(struct mj_rect r, int x, int y)
{
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

static int tap(struct mj_app *a, int x, int y)
{
    if (a->mj_mode != MJ_PLAY) {
        for (int i = 0; i < mj_options(a->mj_mode); i++)
            if (inside(mj_option_rect(a->mj_mode, i), x, y))
                return action(a, i);
    } else if (y >= 274) {
        if (x < 128)
            return action(a, 1);
        if (x < 247)
            return action(a, 2);
        mj_mode(a, MJ_MENU);
    } else if (!mj_remaining(&a->mj_game))
        return action(a, 4);
    else
        for (int i = MJ_N - 1; i >= 0; i--)
            if (a->mj_game.tile[i] && inside(mj_tile_rect(i), x, y))
                return pick(a, i);
    return 0;
}
static int number(const char **cursor)
{
    const char *p = *cursor;
    while (*p == ' ')
        ++p;
    int negative = *p == '-';
    if (negative)
        ++p;
    if (*p < '0' || *p > '9')
        return 10000;
    int value = 0;
    while (*p >= '0' && *p <= '9') {
        if (value > 999)
            return 10000;
        value = value * 10 + *p++ - '0';
    }
    *cursor = p;
    return negative ? -value : value;
}

int mj_input(struct mj_app *a, const char *s)
{
    if (!s[0] || s[1] != ' ')
        return 0;
    if (*s == 'w') {
        const char *p = s + 2;
        int v = number(&p);
        if (v > 2000 || v < -2000)
            return 0;
        int pct = a->wheel_percent;
        if (pct < 10 || pct > 200) pct = 50;
        int units = 28 * 16 * 50 / pct;
        int travel = -v * 16;
        if ((travel > 0 && a->wheel < 0) || (travel < 0 && a->wheel > 0))
            a->wheel = 0;
        a->wheel += travel;
        int steps = a->wheel / units;
        a->wheel %= units;
        int dir = steps < 0 ? -1 : 1;
        for (; steps; steps -= dir) {
            if (a->mj_mode != MJ_PLAY) {
                int n = mj_options(a->mj_mode);
                a->choice = (a->choice + n + dir) % n;
            } else if (a->cursor >= 0) {
                a->blocked = 0;
                do
                    a->cursor = (a->cursor + MJ_N + dir) % MJ_N;
                while (!mj_free_tile(&a->mj_game, a->cursor));
            }
        }
        return 0;
    }
    if (!s[2] || s[3] != ' ')
        return 0;
    const char *p = s + 4;
    int x = number(&p);
    if (*s == 't') {
        int y = number(&p);
        if (x < 0 || x >= MJ_WIDTH || y < 0 || y >= MJ_HEIGHT) {
            a->touching = 0;
            return 0;
        }
        if (s[2] == 'd') {
            a->tx = x;
            a->ty = y;
            a->touching = 1;
        }
        if (s[2] == 'u' && a->touching) {
            a->touching = 0;
            int dx = x - a->tx, dy = y - a->ty;
            if (dx * dx + dy * dy < 400)
                return tap(a, a->tx, a->ty);
        }
    } else if (*s == 'k' && s[2] == 'u') {
        if (x == Q2_RETURN)
            mj_mode(a, a->mj_mode == MJ_PLAY ? MJ_MENU : a->mj_mode == MJ_MENU ? MJ_EXIT : MJ_MENU);
        if (x == Q2_CENTRE) {
            if (a->mj_mode != MJ_PLAY)
                return action(a, a->choice);
            if (a->cursor < 0)
                return action(a, 4);
            return pick(a, a->cursor);
        }
    }
    return 0;
}
