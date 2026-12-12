# Mahjong for Q2 Pod

A single-player Mahjong Solitaire game for the Shanling Q2. Clear 32 pairs on a compact two-layer board.

![Mahjong on the 375 × 320 display](preview.png)

## Install

Download the card build from [Actions](https://github.com/lampsonlnguyen/q2-majhong/actions/workflows/build.yml). Unpack the artifact, then extract the enclosed `q2-mahjong.zip` at the SD card root. Check for `.mahjong/q2app` and `.mahjong/q2-mahjong`. Open **Library → Games → Mahjong** in Q2 Pod.

## Play

Match identical tiles. A tile is free when nothing covers it and at least one side (left or right) is open. Bright tiles are free. A turquoise border marks the cursor and gold marks your selection. The counter shows how many pairs remain.

| Control | Action |
| --- | --- |
| Turn the wheel | Cycle through free tiles or menu items |
| Centre or tap | Select, deselect or match a tile |
| Hint | Select a free tile and focus its match. Press Centre to remove them. |
| Undo | Restore the last pair once |
| Return | Pause. Press again from the pause menu to exit. |
| Menu → Shuffle | Rearrange remaining tiles and clear undo history |

Every deal and shuffle has a solution. A hint finds a legal pair, which can still lead to a dead end. If you run out of pairs, undo or shuffle. Progress saves to `.mahjong/state` after each board change. A completed board starts a new round next time.

## Build

With Make, a host C compiler, Clang with MIPS support, LLD and zip installed, run `make check` and `make`. The package is written to `dist/q2-mahjong.zip`. Tests also render `build/preview.ppm` at native resolution.

The rules, deals and tile drawings are original. Q2 startup, framebuffer, input parsing, font and build support are adapted from [q2-2048](https://github.com/lampsonlnguyen/q2-2048), including Diamond Bond's Buddy startup code. See [LICENSE.txt](LICENSE.txt) for third-party notices.
