/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "theme.h"
enum { MAX_FILE = 16384, SET = 1 << 24 };
static int whitespace(char c) { return c == ' ' || c == '\t' || c == '\r'; }
static char upper(char c) { return c >= 'a' && c <= 'z' ? (char)(c - 32) : c; }
static int key_is(const char *key, unsigned n, const char *expected) {
    unsigned i = 0;
    for (; i < n && expected[i]; ++i)
        if (upper(key[i]) != upper(expected[i])) return 0;
    return i == n && !expected[i];
}
static int decimal(const char *s, unsigned n) {
    if (!n || n > 3) return -1;
    int v = 0;
    for (unsigned i = 0; i < n; ++i) {
        if (s[i] < '0' || s[i] > '9') return -1;
        v = v * 10 + s[i] - '0';
    }
    return v;
}
/* s past prefix, or 0 */
static const char *after(const char *s, const char *prefix) {
    while (*prefix)
        if (*s++ != *prefix++) return 0;
    return s;
}
/* s past six hex digits, into *rgb, or 0 */
static const char *hex_colour(const char *s, unsigned *rgb) {
    unsigned v = 0;
    for (int i = 0; i < 6; ++i, ++s) {
        char c = upper(*s);
        if (c >= '0' && c <= '9') v = v << 4 | (unsigned)(c - '0');
        else if (c >= 'A' && c <= 'F') v = v << 4 | (unsigned)(c - 'A' + 10);
        else return 0;
    }
    *rgb = v;
    return s;
}

/* The stored settings: theme, light and an accent for each theme, -1 when missing or malformed. */
struct settings { int theme, light, minimal, classic, modern, wheel; };
static void read_config(struct settings *s, const char *config, unsigned size) {
    unsigned at = 0;
    int section = 0;
    while (at < size && config[at]) {
        unsigned from = at;
        while (at < size && config[at] != '\n' && config[at]) ++at;
        unsigned end = at;
        if (at < size && config[at] == '\n') ++at;
        while (from < end && whitespace(config[from])) ++from;
        while (end > from && whitespace(config[end - 1])) --end;
        if (from == end || config[from] == '#' || config[from] == ';') continue;
        if (config[from] == '[' && config[end - 1] == ']') {
            section = key_is(config + from + 1, end - from - 2, "IPOD") ? 1
                    : key_is(config + from + 1, end - from - 2, "Q2POD") ? 2 : 0;
            continue;
        }
        unsigned eq = from;
        while (eq < end && config[eq] != '=') ++eq;
        if (!section || eq == end) continue;
        unsigned key_end = eq, value_at = eq + 1;
        while (key_end > from && whitespace(config[key_end - 1])) --key_end;
        while (value_at < end && whitespace(config[value_at])) ++value_at;
        const char *key = config + from;
        unsigned n = key_end - from;
        int value = decimal(config + value_at, end - value_at);
        if (section == 2) {
            if (key_is(key, n, "WHEELSENSITIVITY") && value >= 10 && value <= 200 &&
                value % 10 == 0 && config[value_at] != '0')
                s->wheel = value;
        }
        else if (key_is(key, n, "THEME")) s->theme = value;
        else if (key_is(key, n, "LIGHT")) s->light = value;
        else if (key_is(key, n, "MINIMAL_ACCENT")) s->minimal = value;
        else if (key_is(key, n, "CLASSIC_LIGHT_ACCENT")) s->classic = value;
        else if (key_is(key, n, "ACCENT")) s->modern = value;
    }
}

/* A card theme's accent and page (SET | RRGGBB, else left alone), as the firmware takes the copy:
 * whole, from its "q2theme 1" line to its "end", or not at all. */
static void read_card(const char *s, unsigned size, unsigned *accent, unsigned *page) {
    unsigned at = 0, rgb, found[2] = { 0, 0 };
    int first = 1, ended = 0;
    if (size >= 3 && after(s, "\xef\xbb\xbf")) at = 3;
    while (at < size) {
        char line[24];
        unsigned n = 0;
        for (; at < size && s[at] != '\n'; ++at, ++n) {
            if (!s[at]) return;
            if (n < sizeof line) line[n] = s[at];
        }
        ++at;
        if (n >= sizeof line) n = sizeof line - 1; /* longer than any line read here */
        if (n && line[n - 1] == '\r') --n;
        line[n] = 0;
        const char *p = after(line, "q2theme 1");
        if (first && (!p || *p)) return;
        first = 0;
        if ((p = after(line, "accent #")) && (p = hex_colour(p, &rgb)) && !*p) found[0] = SET | rgb;
        if ((p = after(line, "color bg #")) && (p = hex_colour(p, &rgb)) && !*p) found[1] = SET | rgb;
        if (n) ended = (p = after(line, "end")) && !*p;
    }
    if (ended) *accent = found[0], *page = found[1];
}

/* "<style> <box> <frame> <title> <text> <pick> <pick_text>" (q2-pod's docs/librespot.md). The
 * fields after those, Classic's gradients among them, aren't read: the pop-up is drawn flat. */
static int read_popup(ArcadePopup *p, const char *s) {
    static const char *const names[] = { "minimal", "classic", "modern" };
    unsigned *c[] = { &p->box, &p->frame, &p->title, &p->text, &p->pick, &p->pick_text };
    const char *at = 0;
    for (int i = 0; s && !at && i < 3; ++i)
        if ((at = after(s, names[i]))) p->style = i;
    for (int i = 0; at && i < 6; ++i) at = *at == ' ' ? hex_colour(at + 1, c[i]) : 0;
    return at && (!*at || *at == ' ');
}

/* q2-pod's theme_engine.c and card_theme.c, by their names there */
static int neutral(unsigned c) {
    unsigned hi = 0, lo = 255;
    for (int s = 0; s < 24; s += 8) {
        unsigned v = c >> s & 255;
        if (v > hi) hi = v;
        if (v < lo) lo = v;
    }
    return hi - lo <= 16;
}
static int luma(unsigned c) {
    return (int)((c >> 16 & 255) * 299 + (c >> 8 & 255) * 587 + (c & 255) * 114) / 1000;
}
static int bright_tone(unsigned c) { return luma(c) > 160; }
static unsigned mix(unsigned from, unsigned to, int j, int n) {
    unsigned c = 0;
    for (int s = 0; s < 24; s += 8)
        c |= (unsigned)(((int)(from >> s & 255) * (n - j) + (int)(to >> s & 255) * j) / n) << s;
    return c;
}
static unsigned readable(unsigned c, unsigned to, unsigned limit) {
    static const unsigned weight[] = { 722, 7152, 2126 };
    for (;;) {
        unsigned lum = 0;
        for (int k = 0; k < 3; ++k) {
            unsigned v = c >> 8 * k & 255;
            lum += weight[k] * (v * v * (1020 + v) / 1275);
        }
        if (to ? lum >= limit * 255 * 255 : lum <= limit * 255 * 255) return c;
        c = mix(c, to, 1, 16);
    }
}
/* A grey as the firmware draws it on the page: black is the page, white its ink (in the plain dark
 * half, every grey itself). */
static unsigned flip(const ArcadeTheme *t, unsigned c) {
    unsigned out = 0;
    for (int s = 0; s < 24; s += 8) {
        int page = (int)(t->page >> s & 255), ink = (int)(t->ink & 255);
        out |= (unsigned)(page + (int)(c >> s & 255) * (ink - page) / 255) << s;
    }
    return out;
}

void arcade_theme_read(ArcadeTheme *t, const char *config, unsigned size, const char *card,
                       unsigned card_size, const char *popup) {
    /* ACCENTS' tops, by the stored value; Ivory's is Minimal's card, Classic Blue's the middle of
     * its band. Classic has no Ivory, Modern neither Ivory nor Classic Blue. */
    static const unsigned tops[] = { 0x424242, 0xe8123f, 0x13838d, 0x8c732c, 0x2a6ad8, 0xc45400,
                                     0x903868, 0xeeeeec, 0x647f34, 0x0081de, 0xffbbdd };
    static const unsigned offered[ARCADE_THEMES] = { 0x5ff, 0x77f, 0x57f, 0x77f };
    struct settings s = { -1, -1, -1, -1, -1, 50 };
    ArcadePopup given = { 0, 0, 0, 0, 0, 0, 0 };
    int popped = read_popup(&given, popup);
    unsigned accent = 0, page = 0;
    if (config && size <= MAX_FILE) read_config(&s, config, size);
    t->wheel_percent = s.wheel;
    t->style = s.theme >= 0 && s.theme < ARCADE_THEMES ? s.theme : ARCADE_MINIMAL;
    int classic = arcade_classic(t), modern = t->style == ARCADE_MODERN;
    t->accent = classic ? s.classic : modern ? s.modern : s.minimal;
    if (t->accent < 0 || t->accent > 10 || !(offered[t->style] >> t->accent & 1))
        t->accent = classic ? 9 : 0;
    if (!classic && card && card_size <= MAX_FILE) read_card(card, card_size, &accent, &page);

    /* Auto (2) goes by the clock, which needs the time zones' files: the pop-up the firmware hands
     * every run says which half it is in. */
    t->light = s.light == 1 || (s.light == 2 && popped && luma(given.box) > luma(given.title));
    if (page) t->light = luma(page) >= 125;
    t->page = page ? readable(page & 0xffffff, t->light ? 0xffffff : 0, t->light ? 5830 : 700)
            : !t->light ? 0 : classic ? 0xffffff : 0xf4f4f4;
    t->ink = !t->light ? 0xffffff : classic ? 0 : 0x161616;
    t->quiet = t->light ? 0x6e6e73 : 0x98989d;
    t->rest = flip(t, 0x1c1c1c);
    t->line = flip(t, 0x3a3a3a);
    /* Classic's bar is one flat colour, the middle of its light half's gloss */
    t->bar = classic ? t->light ? 0xcecbce : 0x1c1c1c : modern && t->light && !page ? 0xdedede : t->page;
    t->bar_line = !classic ? t->bar : t->light ? 0x5a595a : 0x333333;

    unsigned top = accent ? readable(accent & 0xffffff, 0, 2900) : tops[t->accent];
    int grey = !classic && neutral(top); /* turns with the half, and its ink too */
    t->pick = grey ? flip(t, top) : top;
    t->pick_ink = bright_tone(top) ? grey ? flip(t, 0x171717) : 0x171717 : grey ? t->ink : 0xffffff;
    /* the ink too for an accent about as bright as the board (Pink on a light one) */
    int apart = luma(top) - luma(t->rest);
    t->lit = neutral(top) || (apart < 40 && apart > -40) ? t->ink : top;

    /* patch/games.c popup_env's colours, for a run without it */
    t->popup = popped ? given
             : classic ? (ArcadePopup){ ARCADE_CLASSIC, t->page, t->bar_line, t->ink, t->ink,
                                        t->pick, t->pick_ink }
             : modern ? (ArcadePopup){ ARCADE_MODERN, t->rest, t->line, t->ink,
                                       flip(t, 0xaaaaaa), t->pick, t->pick_ink }
                      : (ArcadePopup){ ARCADE_MINIMAL, t->page, flip(t, 0x4a4a4a), t->ink,
                                       flip(t, 0x8c8c8c), t->ink, t->ink };
}
