# Q2 Arcade architecture and migration

## Scope

Q2 Arcade packages Pong, Tetris and Breakout, the original Q2 Pod Sudoku, circular Bricks, Solitaire and Snake, and two handheld-style games: Battleship and Minesweeper. The original game rules are adapted in `core/original_games.c`.

This repository **does not** merge or remove firmware changes on the original `new-builtin-games` branch. Firmware-specific code such as `arcade_draw.inc`, `arcade_gameplay.inc`, `games.c`, and `peq.h` references internal firmware APIs and is replaced here by the card's own runtime, menu, drawing and inputs.

## Source-to-card migration

| Original firmware branch | Standalone card app |
| --- | --- |
| `patch/arcade_core.c/.h` | `core/arcade_core.c/.h` |
| `patch/breakout_core.c/.h` | `core/breakout_core.c/.h` |
| `patch/game_framework.c/.h` | `core/game_framework.c/.h` |
| `patch/arcade_gameplay.inc` | `src/app.c` |
| `patch/arcade_draw.inc` | `src/render.c` |
| Games list and timers inside `patch/games.c` | `src/app.c` and `src/platform_q2.c` |
| Firmware blob persistence | `.arcade/highscores` on SD |
| Firmware builder `tools/peq.py` | Standalone `Makefile` and ZIP |

Existing portable game modules retain their original state layout and algorithms. The new rules module uses fixed-size arrays, deterministic pseudo-randomness, integer-only updates and no dynamic allocation. Card input is received via the Q2 input datagram protocol. The `q2app` manifest declares `audio=2`: Q2 Pod's `addon_game_input()` reserves the physical Left, Right, and Play/Pause keys for music until a game writes `game` to `/tmp/q2-arcade.audio`, which `src/platform_q2.c` does at start unless `.arcade/music` exists (Music in Games, the menu's switch row). Taking the sound pauses the music until the game ends; Arcade itself does not currently produce sound. Blocks wheel rotation uses a quarter-turn threshold (approximately 50 raw units) and caps each wheel packet at one rotation. The framebuffer is the same rotated 375×320 display exposed to other Q2 card programs.

## Q2 Pod's look

`src/theme.c/.h` is the one reader of Q2 Pod's look, taken once at launch:

- `/mnt/data/config.ini`, `[IPOD]`: `THEME` (0 Minimal, 1 Classic, 2 Modern, 3 Classic Modern), `LIGHT`
  (0 off, 1 on, 2 Auto) and the theme's accent (`MINIMAL_ACCENT`, `CLASSIC_LIGHT_ACCENT` for both Classic
  themes, `ACCENT` for Modern). The stored accent is a row of `ACCENTS` in q2-pod's `patch/offsets.inc`; one
  the theme doesn't offer reads as its default.
- `/mnt/data/q2pod-theme`, the card theme: its accent and page color, under Minimal and Modern only. A file
  that isn't whole is refused whole.
- `Q2_POPUP`, which Q2 Pod hands every run of a game: the pop-up's colors. They also say which half Auto is
  in: Auto goes by the local time, and the app has no time zones. Without the variable the pop-up takes the
  theme's own colors, and Auto is dark.

`src/render.c` paints with those colors: a title bar of the firmware's height, the page, the chosen row and
the pop-up, all flat (Classic's bar and band are one color each, with no gradient). `app_popup()` in
`src/app.c` is the pop-up's place, for the painter and for touch. Text is `src/font.h`, the firmware's faces
at its sizes, made by `tools/font.py`: the stock face, which is Arial, as Liberation Sans, its bold in
Modern's bar, and Classic's own.

## Shared rounded-screen safe area

The Q2 display is physically rounded, even though the framebuffer is 375×320.
Titles, captions and pop-ups are laid out inside the glass, whose corners have
a radius of 80 px: text is never cut to fit. The title bar is centred, the line
of captions under it starts 27 px in, and nothing is drawn in the bottom
corners. `q2_game_ui_safe_point(width, height, x, y)` in `core/game_framework.h`
is the stricter region that cards and other touch targets keep to: it excludes
a narrow band at the very top and bottom, a margin down each side, and wider
corners within the upper and lower eighth of the display.

**Do not clip game physics or the full framebuffer to the text-safe area.**
Backgrounds, borders and the playfield can still occupy the available screen.
Keep game-important text and touch targets inside the glass.

### Adding another arcade game

Implement a new portable core in `core/`, add its launcher registration in `src/app.c`, and draw it in `src/render.c`. This avoids modifying Q2 Pod firmware, but the current card still requires some per-game integration. The separate `game_framework` module is available for a later callback/registry refactor.

### Testing

`make check` runs native C tests without Q2 hardware. `make` cross-compiles a MIPS32 ELF and creates an installable ZIP. GitHub Actions performs both. A physical Shanling Q2 remains necessary to verify wheel direction, touch, frame-rate and persistent scores.

### Card app limitations

A card app is a userspace program and cannot simply reuse firmware-specific AWTK windows or internal `games.c` hooks. The four original games use portable adapters. This is a native collection of nine games, not an app-store service or a dynamic downloader for arbitrary third-party game code.
