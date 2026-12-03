/* SPDX-License-Identifier: GPL-3.0-or-later
 * Q2 Pod's look: every theme, accent and Light Mode, the card theme, the pop-up, malformed files.
 */
#include "../src/theme.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define AUBERGINE "q2theme 1\nname Aubergine\naccent #c04a8a\ncolor bg #1e1226\nbattery inside\nend\n"
static const char dark_popup[] = "modern 1c1c1c 3a3a3a ffffff aaaaaa 2a6ad8 ffffff";
static const char light_popup[] = "modern dcdcdc c2c2c2 161616 606060 2a6ad8 ffffff";

static ArcadeTheme look(const char *config, const char *card, const char *popup) {
    ArcadeTheme t;
    arcade_theme_read(&t, config, config ? (unsigned)strlen(config) : 0,
                      card, card ? (unsigned)strlen(card) : 0, popup);
    return t;
}
static ArcadeTheme parse(const char *config) { return look(config, 0, 0); }
static ArcadeTheme stored(int theme, int light, const char *key, int accent) {
    char config[120];
    snprintf(config, sizeof config, "[IPOD]\nTHEME=%d\nLIGHT=%d\n%s=%d\n", theme, light, key, accent);
    return parse(config);
}

static void accents(void) {
    static const unsigned tops[] = { 0x424242, 0xe8123f, 0x13838d, 0x8c732c, 0x2a6ad8, 0xc45400,
                                     0x903868, 0xeeeeec, 0x647f34, 0x0081de, 0xffbbdd };
    static const char *const keys[] = { "MINIMAL_ACCENT", "CLASSIC_LIGHT_ACCENT", "ACCENT", "CLASSIC_LIGHT_ACCENT" };
    for (int theme = 0; theme < 4; ++theme)
        for (int v = 0; v < 13; ++v) {
            ArcadeTheme t = stored(theme, 0, keys[theme], v);
            int classic = theme == 1 || theme == 3, other = classic ? 9 : 0;
            int offered = v <= 10 && (v != 7 || theme == 0) && (v != 9 || classic);
            assert(t.style == theme && t.accent == (offered ? v : other));
            assert(t.pick == tops[t.accent]);
            assert(t.pick_ink == (t.accent == 10 || t.accent == 7 ? 0x171717 : 0xffffff));
        }
    /* a theme reads its own key alone; with none, its default */
    ArcadeTheme t = parse("[IPOD]\nTHEME=3\nACCENT=2\nMINIMAL_ACCENT=1\n");
    assert(t.accent == 9 && t.pick == 0x0081de && t.lit == 0x0081de);
    assert(parse("[IPOD]\nTHEME=2\nMINIMAL_ACCENT=1\n").accent == 0);
    /* a grey accent turns with the half under Minimal and Modern, and stays under Classic */
    t = stored(0, 1, "MINIMAL_ACCENT", 0);
    assert(t.pick == 0xbbbbbb && t.pick_ink == 0x161616 && t.lit == 0x161616);
    t = stored(0, 1, "MINIMAL_ACCENT", 7);
    assert(t.pick == 0x252527 && t.pick_ink == 0xe0e0e0);
    /* the pieces you play stand out from the board: an accent about as bright gives way to the ink */
    t = stored(2, 1, "ACCENT", 10);
    assert(t.pick == 0xffbbdd && t.lit == 0x161616);
    assert(stored(2, 0, "ACCENT", 10).lit == 0xffbbdd && stored(2, 1, "ACCENT", 6).lit == 0x903868);
    assert(look("[IPOD]\n", "q2theme 1\naccent #101040\nend\n", 0).lit == 0xffffff);
    t = stored(1, 1, "CLASSIC_LIGHT_ACCENT", 0);
    assert(t.pick == 0x424242 && t.pick_ink == 0xffffff);
}
static void halves(void) {
    ArcadeTheme t = stored(0, 0, "MINIMAL_ACCENT", 0);
    assert(!t.light && t.page == 0 && t.bar == 0 && t.ink == 0xffffff);
    t = stored(2, 1, "ACCENT", 4);
    assert(t.light && t.page == 0xf4f4f4 && t.bar == 0xdedede && t.ink == 0x161616);
    assert(t.rest == 0xdcdcdc && t.popup.box == 0xdcdcdc && t.popup.text == 0x606060);
    t = stored(0, 1, "MINIMAL_ACCENT", 0);
    assert(t.page == 0xf4f4f4 && t.bar == t.page && t.popup.box == t.page);
    for (int theme = 1; theme < 4; theme += 2) {
        t = stored(theme, 1, "CLASSIC_LIGHT_ACCENT", 9);
        assert(t.page == 0xffffff && t.ink == 0 && t.bar == 0xcecbce && arcade_bar_h(&t) == 26);
        assert(t.popup.style == ARCADE_CLASSIC);
        t = stored(theme, 0, "CLASSIC_LIGHT_ACCENT", 9);
        assert(t.page == 0 && t.bar == 0x1c1c1c && t.bar_line == 0x333333);
    }
    /* Auto is the half of the pop-up the firmware hands the run; other values aren't light */
    assert(look("[IPOD]\nLIGHT=2\n", 0, light_popup).light);
    assert(!look("[IPOD]\nLIGHT=2\n", 0, dark_popup).light);
    assert(!look("[IPOD]\nLIGHT=2\n", 0, 0).light);
    assert(!look("[IPOD]\nLIGHT=0\n", 0, light_popup).light);
    assert(!look("[IPOD]\nLIGHT=3\n", 0, light_popup).light);
}
static void card(void) {
    for (int theme = 0; theme < 4; ++theme) {
        char config[60];
        snprintf(config, sizeof config, "[IPOD]\nTHEME=%d\nLIGHT=1\n", theme);
        ArcadeTheme t = look(config, AUBERGINE, 0), plain = parse(config);
        if (theme & 1) { assert(!memcmp(&t, &plain, sizeof t)); continue; } /* Classic's own look */
        assert(!t.light && t.page == 0x1e1226 && t.bar == 0x1e1226 && t.ink == 0xffffff);
        assert(t.pick == 0xc04a8a && t.pick_ink == 0xffffff && t.lit == 0xc04a8a);
        assert(t.rest == 0x362c3d);
    }
    ArcadeTheme t = look("[IPOD]\nTHEME=2\nACCENT=4\n", "\xef\xbb\xbfq2theme 1\r\ncolor bg #F4E9D8\r\nend\r\n\r\n", 0);
    assert(t.light && t.page == 0xf4e9d8 && t.ink == 0x161616 && t.pick == 0x2a6ad8);
    t = look("[IPOD]\nTHEME=2\n", "q2theme 1\naccent #ffff00\nend\n", 0);
    assert(t.page == 0 && t.pick == 0x8c8c00); /* darkened until white reads on it */
    static const char *const refused[] = { "", "q2theme 2\naccent #c04a8a\nend\n", "q2theme 1\naccent #c04a8a\n",
        "accent #c04a8a\nend\n", "q2theme 1\naccent #c04a8a\nend\nmore\n", "q2theme 1 \naccent #c04a8a\nend\n",
        "q2theme 1\naccent #c04a8\nend\n", "q2theme 1\naccent #c04a8a0\nend\n", "q2theme 1\naccent c04a8a\nend\n",
        "q2theme 1\n accent #c04a8a\nend\n", "q2theme 1\naccent #c04a8a with more after it\nend\n" };
    for (unsigned i = 0; i < sizeof refused / sizeof *refused; ++i)
        assert(look("[IPOD]\nTHEME=2\nACCENT=4\n", refused[i], 0).pick == 0x2a6ad8);
    static char nul[] = AUBERGINE, big[16386];
    nul[20] = 0;
    arcade_theme_read(&t, 0, 0, nul, sizeof nul - 1, 0);
    assert(t.page == 0);
    memset(big, '\n', sizeof big);
    memcpy(big, AUBERGINE, sizeof AUBERGINE - 1);
    arcade_theme_read(&t, 0, 0, big, sizeof big, 0);
    assert(t.page == 0);
    arcade_theme_read(&t, 0, 0, big, 16384, 0);
    assert(t.page == 0x1e1226);
}
static void popups(void) {
    ArcadeTheme t = look("[IPOD]\nTHEME=2\n", 0, light_popup);
    assert(t.popup.style == ARCADE_MODERN && t.popup.box == 0xdcdcdc && t.popup.frame == 0xc2c2c2);
    assert(t.popup.title == 0x161616 && t.popup.text == 0x606060 && t.popup.pick == 0x2a6ad8 && t.popup.pick_text == 0xffffff);
    t = look(0, 0, "classic ffffff 5a595a 000000 000000 0081de ffffff fcfcfc f9f9f9"); /* the gradients aren't read */
    assert(t.popup.style == ARCADE_CLASSIC && t.popup.frame == 0x5a595a && t.popup.pick_text == 0xffffff);
    t = look(0, 0, "minimal 000000 4a4a4a ffffff 8c8c8c ffffff ffffff");
    assert(t.popup.style == ARCADE_MINIMAL && t.popup.text == 0x8c8c8c);
    /* anything short of a whole value: the theme's own */
    ArcadeTheme own = parse("[IPOD]\nTHEME=2\nACCENT=4\n");
    assert(own.popup.box == 0x1c1c1c && own.popup.frame == 0x3a3a3a && own.popup.pick == 0x2a6ad8);
    static const char *const bad[] = { "", "modern", "modern 000000", "modern 000000 4a4a4a ffffff 8c8c8c ffffff fffff",
        "modern 000000 4a4a4a ffffff 8c8c8c ffffff ffffff0", "modern  000000 4a4a4a ffffff 8c8c8c ffffff ffffff",
        "gothic 000000 4a4a4a ffffff 8c8c8c ffffff ffffff", "modernist 000000 4a4a4a ffffff 8c8c8c ffffff ffffff",
        "modern 00000g 4a4a4a ffffff 8c8c8c ffffff ffffff" };
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
        t = look("[IPOD]\nTHEME=2\nACCENT=4\n", 0, bad[i]);
        assert(!memcmp(&t, &own, sizeof t));
    }
}
static void malformed(void) {
    ArcadeTheme none = look(0, 0, 0);
    assert(none.style == ARCADE_MINIMAL && none.accent == 0 && !none.light && none.page == 0 && none.wheel_percent == 50);
    static const char *const bad[] = { "", "THEME=2\n", "[OTHER]\nTHEME=2\n", "[IPOD]\nTHEME=4\n", "[IPOD]\nTHEME=42\n",
        "[IPOD]\nTHEME=-1\n", "[IPOD]\nTHEME=2x\n", "[IPOD]\nTHEME=0002\n", "[IPOD]\nTHEME\n", "[IPOD]\nTHEME=\n",
        "[IPOD]\nLIGHT=on\nMINIMAL_ACCENT=red\n", "[IPOD]\n;THEME=2\n#LIGHT=1\n", "[IPOD\nTHEME=2\n" };
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
        ArcadeTheme t = parse(bad[i]);
        assert(!memcmp(&t, &none, sizeof t));
    }
    ArcadeTheme t = parse("[OTHER]\nTHEME=2\n [ipod] \r\n THEME = 1 \r\n CLASSIC_LIGHT_ACCENT = 1 \r\n");
    assert(t.style == ARCADE_CLASSIC && t.accent == 1);
    t = parse("[Q2POD]\nWHEELSENSITIVITY=10\n[IPOD]\nTHEME=2\n");
    assert(t.wheel_percent == 10 && t.style == ARCADE_MODERN);
    assert(parse("[Q2POD]\nWHEELSENSITIVITY=200\n").wheel_percent == 200);
    assert(parse("[IPOD]\nWHEELSENSITIVITY=100\n").wheel_percent == 50);
    static const char *const wheel[] = { "0", "9", "201", "55", "010", "oops" };
    for (unsigned i = 0; i < sizeof wheel / sizeof *wheel; ++i) {
        char config[80];
        snprintf(config, sizeof config, "[Q2POD]\nWHEELSENSITIVITY=%s\n", wheel[i]);
        assert(parse(config).wheel_percent == 50);
    }
}
int main(void) {
    accents();
    halves();
    card();
    popups();
    malformed();
    puts("theme: all tests passed");
    return 0;
}
