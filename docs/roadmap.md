# Q2 Arcade — development roadmap

## Long-term objective

Make Arcade a native collection of lightweight games for Shanling Q2, eventually covering every simple native Rockbox game and Simon Tatham puzzle that is not already represented by a Q2 native game. Preserve Arcade's original games; do not reimplement games available elsewhere in the Q2 ecosystem. This is a roadmap, not an announcement of implemented ports.

Use the upstream [Rockbox plugin catalog](https://github.com/Rockbox/rockbox/blob/master/apps/plugins/CATEGORIES) and [plugin sources](https://github.com/Rockbox/rockbox/tree/master/apps/plugins) as the inventory. Reconcile the inventory against a pinned upstream revision and the current Q2 catalog before each implementation batch; refresh it as new simple games or Q2 ports appear. No ROMs or emulators are required for the planned native games.

## Existing collection — preserve

The README documents Sudoku, circular Bricks, Solitaire, Snake, Pong, Tetris, Breakout, Battleship, Minesweeper, 8-Ball Pool, Orbit and Diamond Says. Diamond Says is an integrated port of the standalone game. Preserve these twelve games, settings, input behavior and existing saves. A documented game is not necessarily equivalent to every Rockbox variant; compare rules and features before declaring an upstream entry covered.

## Catalog deduplication — excluded from new development

Check the [official Q2 Pod games list](https://github.com/DiamondBond/q2-pod/blob/main/docs/apps.md#games), [iPod Classic Collection](https://github.com/Carbon-66/Q2-iPodGames), [Q2 Games](https://github.com/lampsonlnguyen/q2-games#status), and other existing native Q2 repositories before adding a game. A documented native implementation counts as existing even if it is not yet hardware-verified or in the official App Store. Do not treat every emulated ROM as a native game.

| Excluded game or equivalent | Existing coverage |
| --- | --- |
| Jewels / Bejeweled-style match-three | [Diamond Crush](https://github.com/lampsonlnguyen/q2-diamond-crush) |
| 2048 | [Q2 2048](https://github.com/lampsonlnguyen/q2-2048), Q2 Games |
| Rockblox / Tetris | Arcade Tetris |
| BrickMania / Breakout | Arcade Breakout, Q2 Games BrickMania |
| Pong, Snake, Minesweeper | Arcade, Q2 Games |
| Sudoku, Solitaire | Arcade |
| Space Rocks, Sliding Puzzle, Reversi, Flipit, Maze, Codebuster, Dice, Jackpot, Robot Finds Kitten | Q2 Games |
| Chessbox / Chess | [Chess & Checkers](https://github.com/Carbon-66/Q2-ChessCheckers) |
| Simon Tatham Fifteen, Flip, Guess, Mines, Solo | Existing sliding puzzle, Flipit, Codebuster, Minesweeper, Sudoku respectively; do not add overlapping variants in this roadmap |

Do not add redundant menu entries or duplicate games solely to achieve Rockbox feature parity. Distinct mechanics such as Rockblox 1D, Snake 2 (only if materially different), Same Game and Bubbles remain candidates; compare against existing native games first. If a new Q2 native implementation appears, move the corresponding backlog item to this exclusion table. Existing installed Arcade games, source, and saves are not removed by this policy. Hardware validation of existing games remains separate from the new-game backlog.

## Milestone A — common native C foundation

- [ ] Expand the existing `core/game_framework.c/.h` lifecycle and registry to support many games without growing a monolithic dispatcher; retain portable rules in `core/`, Q2 integration in `src/app.c`, drawing in `src/render.c` and platform services in `src/platform_q2.c`.
- [ ] Reuse native Q2SPOT/1 launcher, Q2_URI, theme, wheel sensitivity, touch, pause/restart and exit behavior. Add categories (Arcade, Puzzle, Cards & Board) and scalable navigation; keep all games inside the single Arcade app.
- [ ] Provide shared C helpers for graphics, input, timing, RNG and versioned SD-card saves/high scores; add a narrow source-level compatibility adapter only where useful. No full Rockbox runtime, binary .rock loading, Go runtime, or per-game external executable required.
- [ ] Baseline executable/package size, peak memory and frame pacing on the target. Keep assets compact and allocate only the active game's working state. Preserve Music in Games and require a wheel/Centre/touch control path even when side buttons are reserved for music.
- [ ] Review provenance and license compatibility for each imported source and asset; record upstream revision, copyright and notices. Preserve applicable GPL/MIT terms; do not import incompatible code into the GPL-3.0-or-later collection or distribute proprietary assets.

## Milestone B — classic action games

- [ ] Bubbles (`bubbles`)
- [ ] Chopper (`chopper`)
- [ ] Invadrox (`invadrox`)
- [ ] Xobox (`xobox`)
- [ ] Boomshine (`boomshine`)
- [ ] Wormlet (`wormlet`)
- [ ] Snake 2 (`snake2`), only if source review confirms materially distinct gameplay from existing Snake
- [ ] Rockblox 1D (`rockblox1d`), distinct from Tetris

Suggested first ports: Bubbles, Chopper, Invadrox and Boomshine; use actual upstream code where compatible, adapting controls to Q2 rather than inventing unrelated clones.

## Milestone C — classic puzzles

- [ ] Clix (`clix`)
- [ ] Sokoban (`sokoban`)
- [ ] Picross (`picross`)
- [ ] Pegbox (`pegbox`)
- [ ] Star (`star`)
- [ ] Amaze (`amaze`)
- [ ] MazezaM (`mazezam`)

## Milestone D — cards, board and miscellaneous games

- [ ] Blackjack (`blackjack`)
- [ ] Goban (`goban`): preserve supported Go board/record functionality; do not promise an AI opponent unless implemented
- [ ] Nim (`nim`)
- [ ] Pixel Painter (`pixel-painter`): assess as a creative mini-game; preserve its distinct features if suitable

## Milestone E — Simon Tatham's Portable Puzzle Collection

Port the common puzzle frontend and engine integration once, then add the distinct puzzles from the 44 individual entries listed in the current Rockbox catalog, excluding five overlapping entries recorded above (39 candidates before further review). The `sgt-puzzles` launcher is infrastructure, not an extra game. Use the [Rockbox puzzle sources](https://github.com/Rockbox/rockbox/tree/master/apps/plugins/puzzles) and [original collection](https://www.chiark.greenend.org.uk/~sgtatham/puzzles/) as references. Preserve generation, undo/redo, difficulty and save/resume where upstream supports them. Avoid duplicate games across Arcade, other Q2 apps and the standalone puzzle batches.

### E1 — frontend and first games
- [ ] Shared frontend: drawing, clipping, fonts, mouse/touch and wheel cursor, timers, seed generation and saved games
- [ ] Bridges, Net, Light Up, Tents, Galaxies, Untangle, Flood, Same Game, Pattern, Dominosa

### E2 — grid and logic
- [ ] Black Box, Cube, Filling, Keen, Loopy, Magnets, Map, Mosaic, Palisade, Pearl, Range, Rectangles, Separate, Singles, Slant, Towers, Tracks, Undead, Unequal, Unruly

### E3 — movement, remaining games and overlap review
- [ ] Group, Inertia, Netslide, Pegs, Signpost, Sixteen, Slide, Sokoban, Twiddle

Track each individual puzzle's completion separately. Sokoban appears in both upstream families: implement it only once, using whichever compatible source best fits Arcade. Review the remaining puzzle variants for equivalent mechanics before starting work.

## Milestone F — catalog completeness and polish

- [ ] Check every game-category entry upstream against a maintained manifest: native port, existing Q2 equivalent, deferred with reason, or explicit out-of-scope entry. No untracked simple native games.
- [ ] Recheck the Q2 catalog and existing repositories before each batch; skip overlapping variants and document only genuinely distinct new games.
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
