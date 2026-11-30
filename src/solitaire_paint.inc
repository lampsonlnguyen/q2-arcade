/* SPDX-License-Identifier: GPL-3.0-or-later
 * From DiamondBond/q2-pod 1.9.4 patch/games.c; framebuffer canvas adapter.
 */
#define CARD_W 45
#define CARD_H 46
#define PITCH 49   /* 7 columns, 4 px apart */
#define SOL_X 18   /* the first column's left: the top row clears the glass's corners */
#define SOL_Y 6    /* the top row's top */
#define SOL_LOW 35 /* the outer columns end this far above the bottom, clear of the corners */
#define FAN 20     /* a face-up card's label showing under the next */
#define FAN_DOWN 6
#define LABEL_PX 20       /* the rank and suit in a whole strip */
#define SOL_HAND 0xffd23c /* the theme's own table: the cursor's and a held run's frame */
#define SOL_FELT 0x2b7437 /* its felt, one green */

/* A rounded card: face down in the tone, darker inside a border when nothing covers it, or its rank
 * on the left and suit on the right of the top strip in red or black, its suit large below when
 * nothing covers it. A strip under FAN (a closed-up column's) takes smaller text, whole in what
 * shows. The theme's own (final colours): white with a shadow under an uncovered one, its back
 * blue in a white border, dotted when nothing covers it. */
static void card_paint(canvas_t *canvas, int x, int y, int c, int whole, int strip, unsigned tone) {
    static const unsigned short suit[] = { 0x2660, 0x2665, 0x2666, 0x2663 }; /* ♠♥♦♣ */
    unsigned text[3], n = 0;
    int own = canvas->own;
    if (own && whole) {
        scrub_row(canvas, 0x50000000u, x + 3, y + CARD_H, CARD_W - 6);
        scrub_row(canvas, 0x24000000u, x + 5, y + CARD_H + 1, CARD_W - 10);
    }
    round_box(canvas, x, y, CARD_W, CARD_H, own ? 0x8d8d8d : 0x777777, 5);
    round_box(canvas, x + 1, y + 1, CARD_W - 2, CARD_H - 2,
              own      ? 0xffffff
              : c & UP ? 0xf2f2f2
                       : blend(tone, 0, 1, 2),
              4);
    if (!(c & UP)) {
        rect_t in = { x + 3, y + 3, CARD_W - 6, CARD_H - 6 };
        if (!own) {
            if (whole)
                round_box(canvas, x + 4, y + 4, CARD_W - 8, CARD_H - 8, blend(tone, 0, 3, 4), 3);
            return;
        }
        for (int i = 0; i < (whole ? in.h : FAN_DOWN); ++i) /* a covered one shows FAN_DOWN rows */
            round_row(canvas, &in, 3, i, 0xff000000u | blend(0x3f7fe0, 0x1f4fb0, (unsigned)i, (unsigned)(in.h - 1)));
        for (int j = 3; whole && j < in.h - 2; j += 4)
            for (int i = j & 4 ? 5 : 3; i < in.w - 3; i += 4)
                scrub_row(canvas, 0x48ffffffu, in.x + i, in.y + j, 2);
        return;
    }
    c &= ~UP;
    unsigned ink = (0xff000000u | (c / 13 % 3 ? 0xd01818u : 0x101010u));
    if (c % 13 == 9) text[n++] = '1';
    text[n++] = (unsigned char)"A234567890JQK"[c % 13];
    text[n++] = suit[c / 13];
    int rank[4] = { x + 1, y + 1, 24, strip - 1 }, pip[4] = { x + 24, y + 1, 20, strip - 1 };
    int big[4] = { x, y + FAN - 2, CARD_W, CARD_H - FAN + 2 };
    unsigned px = strip < FAN ? (unsigned)strip + 3 : LABEL_PX;
    draw_centred(canvas, text, n - 1, rank, px, ink);
    draw_centred(canvas, &text[n - 1], 1, pip, px, ink);
    if (whole) draw_centred(canvas, &text[n - 1], 1, big, 26, ink);
}

/* The top row's piles show their top card, a column all of it, its face-up fan closed up to fit
 * the sheet. The cursor's pile is framed round its top card, white over a held run framed in the
 * tone. The theme's own table is solid green felt, an empty pile a darker well in it, and the
 * frames SOL_HAND. */
static void solitaire_paint(canvas_t *canvas, const OriginalGame *g, unsigned tone) {
    static const unsigned char col[PILES] = {0,1,3,4,5,6,0,1,2,3,4,5,6};
    const struct solitaire *s = &g->state.sol;
    int own = canvas->own;
    if (own) {
        box(canvas, 0, 0, 375, SCREEN_H, SOL_FELT);
        tone = SOL_HAND;
    }
    for (int p = 0; p < PILES; ++p) {
        int n = s->len[p], i = p >= TABLEAU || !n ? 0 : n - 1, down = 0, fan = FAN;
        int x = SOL_X + col[p] * PITCH, y = p < TABLEAU ? SOL_Y : SOL_Y + CARD_H + 8, first = -1;
        int room = (col[p] % 6 ? SCREEN_H - 4 : SCREEN_H - SOL_LOW) - y; /* the column's height */
        while (down < n && !(s->card[p][down] & UP)) ++down;
        if (n - down > 1 && down * FAN_DOWN + (n - down - 1) * FAN + CARD_H > room)
            fan = (room - CARD_H - down * FAN_DOWN) / (n - down - 1);
        if (!n && own) {
            rect_t well = { x, y, CARD_W, CARD_H };
            for (int k = 0; k < CARD_H; ++k) round_row(canvas, &well, 5, k, 0x38000000u);
        } else if (!n)
            frame_rect(canvas, x, y, CARD_W, CARD_H, 0x333333, 5);
        if (fan < 1) fan = 1;
        for (; i < n; y += s->card[p][i++] & UP ? fan : FAN_DOWN) {
            if (s->card[p][i] & UP && first < 0) first = y;
            card_paint(canvas, x, y, s->card[p][i], i == n - 1, i == n - 1 ? FAN : fan, tone);
            if (i == n - 1) break;
        }
        if (g->picking && p == g->pick && first >= 0)
            frame_rect(canvas, x - 2, first - 2, CARD_W + 4, y - first + CARD_H + 4, tone, 7);
        if (p == s->cur)
            frame_rect(canvas, x - 2, y - 2, CARD_W + 4, CARD_H + 4, g->picking ? 0xffffff : tone,
                       7);
    }
}
