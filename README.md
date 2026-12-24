# Q2 Arcade — downloadable game collection for Shanling Q2

Q2 Arcade brings **Sudoku**, **Bricks**, **Solitaire**, **Snake**, **Pong**, **Tetris**, **Breakout**, **Asteroids**, **Minesweeper**, **8-Ball Pool**, **Orbit**, **Diamond Says**, **Diamond Bonded**, **Tempest**, **Mahjong**, and **Oni Out** to Q2 Pod as one optional SD-card application.

The original Pong/Blocks/Breakout gameplay cores and the portable framework are migrated from [`q2-pod/new-builtin-games`](https://github.com/lampsonlnguyen/q2-pod/tree/new-builtin-games). Unlike the original firmware version, these games are self-contained in one MIPS card executable with a launcher, Q2 framebuffer renderer and input-socket client.

<!-- arcade-screenshots -->
## Screenshots

Actual 375 × 320 gameplay frames from the native Arcade renderer (host capture).

<p align="center">
  <img src="docs/screenshots/asteroids.png" width="240" alt="Asteroids gameplay">
  <img src="docs/screenshots/breakout.png" width="240" alt="Breakout gameplay">
  <img src="docs/screenshots/bricks.png" width="240" alt="Bricks gameplay">
</p>

<p align="center">
  <img src="docs/screenshots/oni-out.png" width="240" alt="Oni Out gameplay">
  <img src="docs/screenshots/diamond-crush.png" width="240" alt="Diamond Crush gameplay">
  <img src="docs/screenshots/diamond-says.png" width="240" alt="Diamond Says gameplay">
  <img src="docs/screenshots/minesweeper.png" width="240" alt="Minesweeper gameplay">
</p>

<p align="center">
  <img src="docs/screenshots/orbit.png" width="240" alt="Orbit gameplay">
  <img src="docs/screenshots/pong.png" width="240" alt="Pong gameplay">
  <img src="docs/screenshots/pool.png" width="240" alt="Pool gameplay">
</p>

<p align="center">
  <img src="docs/screenshots/snake.png" width="240" alt="Snake gameplay">
  <img src="docs/screenshots/solitaire.png" width="240" alt="Solitaire gameplay">
  <img src="docs/screenshots/sudoku.png" width="240" alt="Sudoku gameplay">
</p>

<p align="center">
  <img src="docs/screenshots/tempest.png" width="240" alt="Tempest gameplay">
  <img src="docs/screenshots/tetris.png" width="240" alt="Tetris gameplay">
</p>

<!-- /arcade-screenshots -->

## Development roadmap

Arcade's long-term goal is to include lightweight native Rockbox games and distinct Simon Tatham puzzles not already available in the Q2 native game catalog, alongside its existing games. Games covered by other Q2 apps are excluded from new development. See the [development roadmap](docs/roadmap.md) for the phased game inventory, native C integration plan and release acceptance criteria.

## Install

1. From [the successful GitHub Actions build](https://github.com/lampsonlnguyen/q2-arcade/actions), download the artifact called **`q2-arcade-card-app`**. GitHub gives you a ZIP containing **another ZIP**, `q2-arcade.zip`.
2. **Extract the first ZIP**, then **extract `q2-arcade.zip` directly to the microSD card root**. Do **not** copy just the inner ZIP or leave an extra directory such as `q2-arcade/` around the hidden app folder.
3. Verify these paths exist on the microSD card (replace `E:` with your card's drive letter):
   - `E:\.arcade\q2app` (plain text containing `name=Arcade` and `row=games`)
   - `E:\.arcade\q2-arcade` (the MIPS executable, not a `.zip` file)
4. Safely eject the SD card, insert it in the Q2, then **leave and reopen Library → Games → Q2 Arcade** so Q2 Pod scans the card again.

**Windows tip:** In File Explorer choose **View → Show → Hidden items** if `.arcade` is not visible.

**If Q2 Arcade still does not appear:** Confirm you are running Q2 Pod firmware with SD-card games support (stock Shanling firmware does not provide this custom Games discovery). The firmware scans hidden folders directly beneath the card root, requires a `q2app` file containing `row=games`, and only lists an app if its `q2-arcade` binary is present. If you installed other card games, verify the Arcade folder sits alongside them, not inside their folders.

The package contains `.arcade/q2app` (`name=Arcade`, `row=games`) and `.arcade/q2-arcade`, a freestanding MIPS32 little-endian program.

If you installed an older build, rename the SD-card folder `.q2-arcade` to `.arcade`; keep `q2-arcade` and `q2app` inside it. This also preserves `highscores`. The folder ID is `arcade`, so Q2 Pod looks for `.arcade/q2-arcade` and sends input to `/tmp/q2-arcade.input.sock`.

### Game covers

The 17 editable JPEGs are checked in under `assets/covers/`, named by game URI. Replace a cover with a 128 x 128 RGB JPEG to customize it. The build validates the complete inventory and copies the exact JPEG bytes to the native FNV-1a artwork filename. There is no cover generation or font dependency in the normal build.

### Languages

Arcade shows the language Q2 Pod is set to, in 33 languages, and carries its own translations. See [lang/README.md](lang/README.md) to correct one.

### Controls

The native Q2 Pod launcher contains sixteen games. On firmware advertising `covers`, Arcade opens straight into Cover Flow: every game is a cover with its own illustration (128 x 128 JPEG) from [assets/covers](assets/covers), and **Music in Games** is the last cover, its caption showing on or off. Turn the wheel or swipe, press Centre or tap the centred cover to launch a game (or flip Music in Games), and press Return to leave Arcade. The firmware draws Cover Flow, so no on-device renderer or image decoder is needed. Older firmware shows the same games as an ordinary list, with Music in Games as the last row; turn the wheel to scroll and press Centre or tap to open a game.

| Game | Controls | Goal |
| --- | --- | --- |
| Sudoku | Wheel selects cells/digits, Centre edits/confirms | Solve the puzzle |
| Bricks | Wheel turns paddle, Centre launches | Clear circular brick rings |
| Solitaire | Wheel selects piles, Centre draws/picks/drops, Play asks for a new game | Build foundations |
| Snake | Left/Right turns | Eat food and avoid collisions |
| Pong | Wheel or Left/Right moves paddle | Outscore the CPU |
| Tetris | Wheel rotates, Left/Right moves, Play soft-drops, Centre hard-drops | Clear rows |
| Breakout | Wheel or Left/Right moves paddle, Centre launches | Break all bricks |
| Asteroids | Wheel turns the ship, hold Centre to fire, hold a finger on the screen to thrust, tap Warp for hyperspace (with the buttons: hold Right to thrust, Left warps, Play pauses) | Clear each wave of rocks and saucers without losing your ships |
| Minesweeper | Wheel moves along the rows, Left/Right move up/down a row, or tap a cell; Centre uncovers (or chords a number), Play cycles flag/?; tap the face for a new game | Clear Beginner (9×9, 10), Intermediate (16×16, 40) or Expert (30×16, 99) |
| Orbit | Wheel selects mode / steers, Centre starts, Left/Right steps | Dodge shrinking rings |
| Diamond Says | Centre starts and selects, wheel changes pads, or tap a pad | Repeat the growing sequence |
| Diamond Bonded | Wheel and Centre or touch/swipe | Match three or more, chain combos |
| Tempest | Wheel around the rim, Centre to fire, touch to aim/fire | Survive escalating waves of tunnel enemies |
| Mahjong | Wheel and Centre or tap free tiles; menu for hint, undo, shuffle | Clear all 32 matching pairs |
| Oni Out | Wheel turns the daruma (an eighth of a turn each), or swipe; Centre, or a tap on the daruma, leaves a ward behind (with the buttons: Left/Right turn, Play pauses) | Eat every bean in the garden and keep away from the oni |

[Mahjong](https://github.com/lampsonlnguyen/q2-majhong/tree/8e237c43364d7d717b2353667dafde778f2b6ce3) is game 15, retaining the original two-layer 64-tile solitaire board, artwork, hints, undo, shuffle and new-game confirmation. Arcade uses firmware wheel sensitivity, saves progress atomically in `.arcade/mahjong.state`, and can migrate a valid standalone `.mahjong/state` save. The original source, tests and notices are in `games/mahjong`.

[Diamond Says](https://github.com/lampsonlnguyen/q2-simon-says/tree/f6071c8) joins Arcade as game 12. This tribute to DiamondBond keeps the four Q2 colours, thinking cat, themed pop-ups and optional MCU clicks from v1.2.1. Back pauses during play. Choose Continue, Sound or Quit, or press Back again to return to Arcade. On the title or results screen, Back returns directly to Arcade.

Arcade imports a higher standalone best from `.diamond-says/best` and saves it to `.arcade/diamond-says.best`. Keep the standalone folder through the first launch to transfer your score. The game runs entirely inside Arcade.

Asteroids replaces Battleship from 2.4. It follows Atari's 1979 arcade rules in glowing vector lines: large rocks split into two medium and medium into two small (20, 50 and 100 points), at most four of your shots fly at once, the ship keeps its momentum with a little drag and wraps round the edges, and hyperspace drops you somewhere random. A large saucer (200) fires at random and a small one (1,000) aims at you, more accurately as your score grows. You start with three ships, earn another every 10,000 points, and each wave adds a rock. A lost ship returns to the centre once it is clear. The best score is saved in `.arcade/asteroids.best`.

Minesweeper is styled after the Windows XP game: grey bevelled window, red LED mine counter and timer, a face button (cool on a win, crossed out on a mine), classic number colours, flags and question marks. Choose a level when it opens (it is remembered). The first click always opens an area. Centre on an uncovered number whose flags are all placed uncovers its other neighbours (chording). Flags may outnumber mines, so the counter can go negative. A lost board shows every mine, the one you hit in red and wrong flags crossed out; it stays on screen until you press Centre or tap it. Expert scrolls sideways around the cursor. The fastest time for each level is saved.

[Diamond Bonded](https://github.com/lampsonlnguyen/q2-diamond-crush/tree/f7ce262e1680af897fc19edb28a6d20ebcacdedd) is game 13, imported from the preserved original game, not the iPod remake. Its original 8×5 board, six sprites, swap animation, cascading scoring, touch controls and four WAV sounds are retained. Back pauses, Centre resumes, and Back again returns to the games list. The original audio worker runs only with Music in Games off. Best score is stored separately from Diamond Says. The source is under `games/diamond-crush`; the Q2 build additionally requires Pillow and the V1.36 ALSA sysroot (prepared by CI).

Tempest is game 14, an original C vector-style tunnel shooter with twelve lanes, two enemy types, progressively faster waves, three lives, and a saved best score. Centre starts, then press or hold it to fire; the wheel steers around the rim using the firmware sensitivity setting. Touch a lane to aim and shoot, or the centre of the tunnel to fire in place. Back pauses with Arcade's standard Resume, Restart, Games and Exit menu. The first build uses original vector graphics and no dedicated sound effects. Music in Games remains available.

Oni Out is game 16, an original maze chase set on Setsubun, the night when roasted beans are thrown to drive oni from the house. A golden daruma eats the beans scattered in a temple garden while oni hunt it: three at first, four from the third night, each with its own way of hunting. The wheel sets the turn the daruma will take at the next opening, shown by a small arrow; turning on to the opposite way reverses it at once. Centre leaves a paper ward behind, which no oni passes for six seconds, though the daruma can tear through it. You start with one ward and earn another every 45 beans, up to three. A full box of beans puts the oni to flight for a few seconds: catch them for 150, 300, 600 and 1,200 points. A stick of dango appears twice each night. There are four gardens, then they come round again faster, and an extra life at every 10,000 points. The best score is saved in `.arcade/oni-out.best`. Its mazes, characters and rules (`core/oni_core.c`) were made for Arcade.

Orbit is an original circular survival game with four modes: Orbit (classic), Hexagon, Chaos (faster and narrower gaps), and Zen (collision-free practice). Choose a mode with the wheel, then press Centre to start. Rotate clockwise or counterclockwise to stay inside the gaps. Sweep, Zigzag, Twin Gates, Spiral and Rush sequences vary the pace and steering challenge. In competitive modes a new pattern unlocks every 8 seconds, and play switches between them in short runs of 2–4 rings in a random order. Later on, Twin Gates and Spiral rings rotate in alternating directions and Sweep gaps drift back against you. Gaps narrow and speed keeps rising throughout. A streak counter and pulse reward successful dodges. Zen removes collisions and Rush sequences. Return pauses; Restart immediately retries the selected mode. Best survival times are saved for the three competitive modes. Existing Blocks and Breakout scores are preserved when upgrading. Orbit uses Arcade's existing Music in Games option; no dedicated soundtrack is included.

In the other games, press Return/Back while playing to open the common pause menu. The games
use compact, original C graphics and game rules; no proprietary handheld
LCD game ROMs or artwork are included.

Within the pause menu, use the wheel or physical Left/Right buttons to select **Resume**, **Restart**, **Games**, or **Exit**, then press Centre. Return from the pause menu goes back to the arcade's game list. Touch taps on the game picker are supported.

**Music in Games (on by default from 2.0):** your music keeps playing in every game, and the Play/Pause, Previous and Next buttons control it as they do everywhere else on Q2 Pod: play or pause, skip back, skip forward. Diamond Bonded plays its original WAV effects only when Music in Games is off; the other games retain their existing audio behavior.

The **Music in Games** switch at the bottom of the Arcade list stays as you set it. Turn it off to give the games the buttons instead: each game then asks Q2 Pod for the sound when it starts (the manifest sets `audio=2`), so Left, Right and Play/Pause reach the game, the music pauses while a game is open, and it plays on from where it was when you leave. With the switch on, every game plays with the wheel, Centre and the touch screen:

- **Tetris:** drag a finger left or right to move the piece a column at a time, and down to drop it faster. Taps work as before.
- **Snake:** tap the left or right half of the screen to turn.
- **Minesweeper:** press and hold a cell to flag it.
- **Pool:** tap the power bar to set the power.

The other games need no change. With Music in Games on, Q2 Pod ends a game after 2 minutes without input, as it does for any game without the sound, unless Smart Awake is on. The wheel rotates Blocks one step per roughly quarter turn, with large flicks limited to one rotation per input packet.

High scores for Tetris and Breakout are saved to `.arcade/highscores` on the SD card.

## Matching the Q2 Pod display theme

The game list is Q2 Pod's own page. The games' pages follow the same look, read
when a game starts (`src/theme.c`):

- **Theme:** Minimal, Classic, Modern or Classic Modern: the page, the title bar,
  the face and the pop-ups (Paused, Game Over, New Game?).
- **Accent:** the theme's own, for the chosen row and the pieces you play.
- **Light Mode:** off, on, or Auto, which is the half Q2 Pod is in.
- **Card theme:** its accent and page color, under Minimal and Modern.

The boards keep their own colors. Open the game again after changing the look.

## Build from source

On Ubuntu or WSL, install `clang`, `lld`, `make`, `zip`, `python3-pil`, `fonts-dejavu-core`, and a native C compiler. Then:

```sh
make check
make
```

The distributable file is **`dist/q2-arcade.zip`**. There is no requirement for stock Shanling firmware or a full firmware build. Build validation runs in GitHub Actions; physical Q2 input and framebuffer testing is still required before release.

## Design

- `core/arcade_core.c/.h` — portable Pong and Blocks logic.
- `core/breakout_core.c/.h` — portable Breakout logic.
- `core/mini_games.c/.h` — Minesweeper rules.
- `core/asteroids_core.c/.h` — Asteroids rules and physics.
- `core/oni_core.c/.h` — Oni Out's gardens, daruma and oni.
- `core/game_framework.c/.h` — shared lifecycle, input, update callback infrastructure.
- `src/app.c/.h` — arcade launcher and input/update adapters.
- `src/theme.c/.h` — Q2 Pod's look: the theme, accent, Light Mode, card theme and pop-up colors.
- `src/render.c` — lightweight frame drawing without AWTK dependencies.
- `src/platform_q2.c` — MIPS Linux framebuffer, input datagram socket, timekeeping and SD-card persistence.
- `tests/` — portable rules, framework and application-input regression tests.

The four original Q2 Pod games use the shared callback runner; other games use the card-level adapter.

For migration notes, implementation boundaries and contributor guidance, see [docs/architecture.md](docs/architecture.md). For the open-source algorithm references and new rendering details, see [docs/mini-games.md](docs/mini-games.md).

## Credits and license

Portable games and framework were developed for the `new-builtin-games` branch of Q2 Pod. Q2 card startup, input and frame-buffer integration follow the approach used in [DiamondBond's Q2 Fidget/Buddy](https://github.com/DiamondBond/q2-fidget), [Q2 2048](https://github.com/lampsonlnguyen/q2-2048) and [Q2 Dino Runner](https://github.com/lampsonlnguyen/q2-dino-runner). Text is drawn in Liberation Sans (SIL OFL 1.1) and, under Classic, TeX Gyre Heros Bold (GUST Font License), as bitmaps made by `tools/font.py`. Original source remains GPL-3.0-or-later; see [LICENSE](LICENSE). No stock firmware or proprietary game binaries are distributed.

## Automatic builds and releases

GitHub Actions tests and builds each push to `main` and every pull request. Download the **q2-arcade-card-app** artifact from a successful run, or start a build with **Actions → q2-arcade → Run workflow**.

Push an unused version tag to publish a release automatically:

```sh
git pull --ff-only
git tag v1.0.1
git push origin v1.0.1
```

Once the build and package checks pass, Actions creates the release and attaches **q2-arcade.zip** directly. Re-running the tag build replaces that release's ZIP. Branch pushes and manual branch builds only save Actions artifacts.

### Wheel sensitivity

Arcade reads **System Settings → Controls → Wheel Sensitivity** (`[Q2POD] WHEELSENSITIVITY`) when opened. Menu and grid navigation use the firmware's tick threshold; paddle movement and Blocks rotation scale with the same percentage. Reopen Arcade after changing the setting. Missing or invalid values use Q2 Pod's default 50%.


## Q2 Pod 1.9.6 artwork

The installation ZIP includes a matching purple arcade cabinet icon at 128, 52 and 40 pixels, and a 96-pixel white-on-transparent Home Shortcut pane. Q2 Pod automatically uses `icon.png` (52 px), `icon-40.png` (40 px) and, in 1.9.6 or later, `pane.png` for a card app selected as Home's Shortcut. The 128-pixel `icon-128.png` is supplemental artwork, not a firmware row-icon filename. The pane is tinted by the active firmware theme. The images are generated during `make` by `tools/icons.py` using Python 3 without external libraries; run `python3 tools/icons.py --output dist/.arcade` to regenerate them. CI checks the actual packaged images. Older firmware can ignore the pane without affecting the game executable.

## Native game selection

Arcade follows Mixtape and Utilities using Q2SPOT/1 on /tmp/q2-arcade.browse.sock. Its manifest uses row=games rather than game=1 so firmware opens a native list. Each screen row launches the existing executable with Q2_URI; selecting Games, Exit or Back from pause returns to the native page. The menu process runs from RAM and never opens the framebuffer. Direct execution without Q2_URI retains the legacy launcher for diagnostics. The audio=2 flag lets each game take the physical side buttons, or leave them to the music (Music in Games). Requires firmware supporting screen rows and row=games, including Q2 Pod 1.9.6.

## 8-Ball Pool

Play against the computer with a fixed-step integer physics simulation. Wheel aims; Left/Right fine-tune; hold Centre to charge and release to shoot; Play cycles power; tap the table to aim or place the cue after a foul. Return pauses. The game tracks solids/stripes, first contact, scratches, rail contact and legal eight-ball wins. This initial version uses simplified rules (no special break rerack or called pockets), a basic geometric CPU and no audio. Native launcher lists Pool last.

### Publish from GitHub Actions

Open Actions → Build and release q2-arcade → Run workflow, choose main and enter a new version such as `v1.6.0`. The workflow tests, builds and verifies the package, then creates a release and tag at the exact tested commit. Leave version empty to build without publishing. Existing tags/releases are rejected for manual runs. The existing tag-triggered workflow remains supported.
