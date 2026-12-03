/* SPDX-License-Identifier: GPL-3.0-or-later
 * Q2 Pod's look, read once at launch: the theme, its accent, Light Mode and the card theme
 * (q2-pod's patch/theme_engine.c and patch/card_theme.c), and the pop-up a run is handed.
 */
#ifndef Q2_ARCADE_THEME_H
#define Q2_ARCADE_THEME_H
enum { ARCADE_MINIMAL, ARCADE_CLASSIC, ARCADE_MODERN, ARCADE_CLASSIC_MODERN, ARCADE_THEMES };
typedef struct {
    int style;                    /* how a chosen row is drawn; Classic Modern's is Classic's */
    unsigned box, frame, title, text, pick, pick_text;
} ArcadePopup;
typedef struct {
    int style;                    /* THEME */
    int accent;                   /* the theme's own accent, 0 Graphite to 10 Pink */
    int light;                    /* the light half is on */
    int wheel_percent;            /* Q2POD/WHEELSENSITIVITY: 10-200 in tens, default 50 */
    /* Colours as the screen shows them. rest: a field or a cell at rest; quiet: captions;
     * line: hairlines; pick: the chosen row; lit: a game piece, in the accent, or in ink where the
     * accent is too near rest. */
    unsigned page, bar, bar_line, ink, quiet, rest, line, pick, pick_ink, lit;
    ArcadePopup popup;
} ArcadeTheme;
/* config: /mnt/data/config.ini. card: the card theme's copy, /mnt/data/q2pod-theme. popup: the
 * run's Q2_POPUP. Any of them may be 0; a missing or malformed one is the firmware's default. */
void arcade_theme_read(ArcadeTheme *t, const char *config, unsigned size, const char *card,
                       unsigned card_size, const char *popup);
static inline int arcade_classic(const ArcadeTheme *t) {
    return t->style == ARCADE_CLASSIC || t->style == ARCADE_CLASSIC_MODERN;
}
/* The firmware's bar and text row heights. */
static inline int arcade_bar_h(const ArcadeTheme *t) { return arcade_classic(t) ? 26 : 30; }
static inline int arcade_row_h(const ArcadeTheme *t) { return arcade_classic(t) ? 32 : 48; }
#endif
