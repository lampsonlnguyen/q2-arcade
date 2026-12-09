# Q2 Arcade — development roadmap

## Long-term objective

Make Arcade the single native collection of lightweight games for Shanling Q2, eventually covering every simple native Rockbox game and the full Simon Tatham puzzle collection available in Rockbox, while preserving Arcade's original games. This is a roadmap, not an announcement of implemented ports.

Use the upstream [Rockbox plugin catalog](https://github.com/Rockbox/rockbox/blob/master/apps/plugins/CATEGORIES) and [plugin sources](https://github.com/Rockbox/rockbox/tree/master/apps/plugins) as the inventory. Reconcile the inventory against a pinned upstream revision before implementation and refresh it as new simple games appear. No ROMs or emulators are required for the planned native games.

## Existing collection — preserve

The README documents Sudoku, circular Bricks, Solitaire, Snake, Pong, Tetris, Breakout, Battleship, Minesweeper, 8-Ball Pool and Orbit. Preserve these eleven games, settings, input behavior and existing saves. A documented game is not necessarily equivalent to every Rockbox variant; compare rules and features before declaring an upstream entry covered.

## Milestone A — common native C foundation

- [ ] Expand the existing `core/game_framework.c/.h` lifecycle and registry to support many games without growing a monolithic dispatcher; retain portable rules in `core/`, Q2 integration in `src/app.c`, drawing in `src/render.c` and platform services in `src/platform_q2.c`.
- [ ] Reuse native Q2SPOT/1 launcher, Q2_URI, theme, wheel sensitivity, touch, pause/restart and exit behavior. Add categories (Arcade, Puzzle, Cards & Board) and scalable navigation; keep all games inside the single Arcade app.
- [ ] Provide shared C helpers for graphics, input, timing, RNG and versioned SD-card saves/high scores; add a narrow source-level compatibility adapter only where useful. No full Rockbox runtime, binary .rock loading, Go runtime, or per-game external executable required.
- [ ] Baseline executable/package size, peak memory and frame pacing on the target. Keep assets compact and allocate only the active game's working state. Preserve Music in Games and require a wheel/Centre/touch control path even when side buttons are reserved for music.
- [ ] Review provenance and license compatibility for each imported source and asset; record upstream revision, copyright and notices. Preserve applicable GPL/MIT terms; do not import incompatible code into the GPL-3.0-or-later collection or distribute proprietary assets.

## Milestone B — classic action games

- [ ] Bubbles (`bubbles`)
- [ ] Space Rocks (`spacerocks`)
- [ ] Chopper (`chopper`)
- [ ] Invadrox (`invadrox`)
- [ ] Xobox (`xobox`)
- [ ] Boomshine (`boomshine`)
- [ ] Wormlet (`wormlet`)
- [ ] Snake 2 (`snake2`), including distinct modes not covered by Snake
- [ ] Rockblox 1D (`rockblox1d`), distinct from Tetris
- [ ] BrickMania (`brickmania`): compare existing Breakout and add missing modes/features rather than needlessly duplicating the game
- [ ] Rockblox (`rockblox`): compare existing Tetris and cover missing gameplay
- [ ] Pong (`pong`) and Snake (`snake`): verify existing equivalents and close gaps

Suggested first ports: Bubbles, Space Rocks, Chopper and Invadrox; use actual upstream code where compatible, adapting controls to Q2 rather than inventing unrelated clones.

## Milestone C — classic puzzles

- [ ] Jewels (`jewels`)
- [ ] Clix (`clix`)
- [ ] Flipit (`flipit`)
- [ ] Sokoban (`sokoban`)
- [ ] Picross (`picross`)
- [ ] Pegbox (`pegbox`)
- [ ] Star (`star`)
- [ ] Maze (`maze`)
- [ ] Amaze (`amaze`)
- [ ] MazezaM (`mazezam`)
- [ ] Sliding Puzzle (`sliding_puzzle`)
- [ ] Codebuster (`codebuster`)
- [ ] 2048 (`2048`): integrate an in-Arcade implementation; keep the separate Q2 2048 app unaffected
- [ ] Sudoku (`sudoku`) and Minesweeper (`minesweeper`): verify existing equivalents and close gaps

## Milestone D — cards, board and miscellaneous games

- [ ] Blackjack (`blackjack`)
- [ ] Chessbox (`chessbox`): preserve practical AI strength and response time
- [ ] Reversi (`reversi`)
- [ ] Goban (`goban`): preserve supported Go board/record functionality; do not promise an AI opponent unless implemented
- [ ] Nim (`nim`)
- [ ] Jackpot (`jackpot`): offline virtual play only
- [ ] Dice (`dice`)
- [ ] Robot Finds Kitten (`robotfindskitten`)
- [ ] Pixel Painter (`pixel-painter`): assess as a creative mini-game; preserve its distinct features if suitable
- [ ] Solitaire (`solitaire`): verify existing equivalent and close gaps

## Milestone E — Simon Tatham's Portable Puzzle Collection

Port the common puzzle frontend and engine integration once, then add all 44 individual entries listed in the current Rockbox catalog. The `sgt-puzzles` launcher is infrastructure, not an extra game. Use the [Rockbox puzzle sources](https://github.com/Rockbox/rockbox/tree/master/apps/plugins/puzzles) and [original collection](https://www.chiark.greenend.org.uk/~sgtatham/puzzles/) as references. Preserve generation, undo/redo, difficulty and save/resume where upstream supports them. Use existing Arcade equivalents only if they preserve the distinct puzzle variants.

### E1 — frontend and first games
- [ ] Shared frontend: drawing, clipping, fonts, mouse/touch and wheel cursor, timers, seed generation and saved games
- [ ] Bridges, Net, Light Up, Tents, Galaxies, Untangle, Flood, Same Game, Pattern, Dominosa

### E2 — grid and logic
- [ ] Black Box, Cube, Filling, Flip, Guess, Keen, Loopy, Magnets, Map, Mosaic, Palisade, Pearl, Range, Rectangles, Separate, Singles, Slant, Towers, Tracks, Undead, Unequal, Unruly

### E3 — movement, remaining games and overlap review
- [ ] Fifteen, Group, Inertia, Mines, Netslide, Pegs, Signpost, Sixteen, Slide, Sokoban, Solo, Twiddle

Track each individual puzzle's completion separately when implementing these batches (including overlap with Sudoku, Minesweeper and sliding puzzles).

## Milestone F — catalog completeness and polish

- [ ] Check every game-category entry upstream against a maintained manifest: native port, verified existing equivalent, deferred with reason, or explicit out-of-scope entry. No untracked simple native games.
- [ ] For overlapping variants (e.g. Snake/Snake 2, Sudoku/Solo, Breakout/BrickMania), preserve distinct mechanics while avoiding redundant menu entries where practical.
- [ ] Verify readable layouts and usable touch targets on the rounded display, all themes, wheel sensitivity, pause/resume/exit, music mode, score/save persistence, malformed save handling and clean upgrade from the current release.
- [ ] Measure package and binary size, RAM, CPU, frame pacing and battery impact. Keep regressions explicit; optimize or defer a problematic port rather than shipping an unusable game.
- [ ] Update README, credits, instructions and CI coverage. Release in tested batches, not one giant release.

## Scope boundaries

The following are excluded from the simple-game milestone: Doom, Duke Nukem 3D, Quake, Wolfenstein 3D, xRick and xWorld (larger engine/data-driven ports), and Pacbox, Rockboy, ZXBox and other emulators. These may live in dedicated game apps, q2-games or EmuHub. Non-game Rockbox applications, demos and viewers are not required. No games are to be removed from Arcade because they are not in Rockbox. Revisit exclusions only as separate roadmap decisions.

## Definition of done per game

1. Native C source integrated into the existing single Arcade executable; licensed assets and attribution recorded.
2. Original rules and meaningful modes retained; controls adapted for the Q2 and documented.
3. Portable unit/regression tests, `make check`, MIPS cross-build (`make`) and package validation pass.
4. Physical Q2 smoke test covers launch, gameplay, pause, exit, touch, wheel, music mode and persistence where applicable. Until physical validation, mark as implemented but not device-verified.
5. Native menu and documentation updated, with no regression in existing games or save formats.

Milestone ordering is an initial implementation proposal; exact effort and hardware feasibility remain to be validated. This document does not authorize a release or imply completed implementation.
