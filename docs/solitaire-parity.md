# Solitaire 1.9.4 rendering port

The card and tableau paint functions are derived from DiamondBond/q2-pod 1.9.4
patch/games.c, preserving geometry, colours, adaptive stacks and suit codepoints.
The canvas adapter renders to Arcade's rotated framebuffer, not AWTK. It uses
the full 375x320 surface rather than firmware-owned page chrome.

Build prerequisite: Python Pillow (pip install Pillow==11.3.0). Original TeX
Gyre Heros Bold and Liberation Sans Bold assets are pinned to 1.9.4 Git blobs;
their licenses accompany the package. Stock's default face is unavailable in
the source repository: Liberation is a temporary substitute for non-Classic
ranks and all suits. Classic ranks use Heros; the 83% fallback size adjustment
is retained for suits. Glyph masks are built ahead of time, with no runtime
font dependencies.

This phase changes Solitaire rendering and touch coordinates. Original modal
dialogs, page chrome, saves, remaining game renderers and device performance
parity remain to be tested or implemented. No firmware modification required.
