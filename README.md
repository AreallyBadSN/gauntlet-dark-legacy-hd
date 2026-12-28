# Gauntlet: Dark Legacy HD

A free fan upgrade for Gauntlet: Dark Legacy on the GameCube. It's sharper, smoother and easier to play together. You play it on a Windows PC with the [Dolphin](https://dolphin-emu.org) emulator and your own copy of the game.

**[Download for Windows](https://gauntlet.areallybadsn.fyi/#get)** | **[More pictures](https://gauntlet.areallybadsn.fyi/#features)** | **[Join the Discord](https://discord.gg/KUNpmUxbtj)**

| | Before | After |
|---|---|---|
| **Videos** | ![A dwarf in the original video: blocky and blurry](https://gauntlet.areallybadsn.fyi/img/dwarf_0.jpg) | ![The same dwarf in the new video: clean edges and fine detail](https://gauntlet.areallybadsn.fyi/img/dwarf_1.jpg) |
| **Levels** | ![A bookshelf in the original level: too blurry to see the books](https://gauntlet.areallybadsn.fyi/img/wall_0.jpg) | ![The same bookshelf now: every book is clear](https://gauntlet.areallybadsn.fyi/img/wall_1.jpg) |

## What's better

- **60 FPS** instead of 30, with the right timing for traps and monsters
- **True widescreen** from the first screen
- **Sharper picture:** upscaled videos, clearer levels, rounder heroes and monsters
- **Better sound:** surround, no crackling, and both sides of the music
- **Easier together:** join in the middle of a level, and come back after you fall
- **Saves for you:** after your first save, each time you return to the tower
- **Thirteen old bugs fixed:** [see the list](docs/bugs.md)

## How to play

1. Get [Dolphin](https://dolphin-emu.org/download/).
2. Have a disc image of your own copy ready: GameCube, USA version, revision 1 (game ID GUNE5D). Other versions don't work.
3. Run the [installer](https://gauntlet.areallybadsn.fyi/#get). It looks for Dolphin and your game by itself, and it never changes your original game.

This project holds only the source code. It has no game files, no videos and no textures.

## Found a bug or have an idea?

[Tell me here](https://github.com/AreallyBadSN/gauntlet-dark-legacy-hd/issues/new/choose) or on [Discord](https://discord.gg/KUNpmUxbtj). For a bug, please say which level and hero, how many players, and which version of Dolphin.

## For developers

### What is where

| Folder | What it holds | Written in |
|---|---|---|
| `mods` | The changes to the game | C, PowerPC assembly, Python |
| `installer` | The Windows installer, and the finished `GUNE5D.ini` | C |
| `tools` | Tools for the models, pictures, videos and sound | Python, C |
| `test` | An addition to Dolphin for automatic tests | C++ |
| `website` | The page and the download program | HTML, JavaScript |
| `docs` | The bug list and technical notes | |

### Build the game changes

You need Linux with `clang`, `lld`, `llvm`, `binutils-powerpc-linux-gnu`, `curl` and Python 3 with `capstone`. You also need `main.dol` from your own disc.

```
./build.sh path/to/main.dol
```

The result is `build/GUNE5D.ini`. The script downloads the list of function names from the decompilation project (see Credits).

The tools in `tools` were written for one computer and still have placeholders for their folders (`@ROOT@`, `@WORK@`). They are here to show how it was done, and need some work before they run elsewhere.

## Credits

- HD textures and title art: [Danny Khan](https://ko-fi.com/dannykhan419) (not included here)
- Names of the game's functions: [the decompilation project by sabishii-bit](https://github.com/sabishii-bit/Gauntlet-Dark-Legacy-Decompilation)
- Emulator and widescreen code: the [Dolphin](https://dolphin-emu.org) team
- The code was written with a lot of help from AI (Claude)

## Not official

This is a free fan project. It is not made, approved or supported by the owners of Gauntlet: Dark Legacy. The game and everything in it belong to their owners.
