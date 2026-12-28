# Gauntlet: Dark Legacy HD

A free fan upgrade for the GameCube version of Gauntlet: Dark Legacy, played in the [Dolphin](https://dolphin-emu.org) emulator.

**Pictures, before and after, and the download: [gauntlet.areallybadsn.fyi](https://gauntlet.areallybadsn.fyi)**

This project holds the source code. It has no game files, no videos and no textures.

## What it does

- 60 pictures a second with the right timing for traps and monsters
- True widescreen from the first screen
- Sharper videos and levels, rounder heroes and monsters
- Surround sound without crackling, and both sides of the music
- Join in the middle of a level, and come back after you fall
- Saving in the background
- Thirteen old bugs fixed: see [docs/bugs.md](docs/bugs.md)

It only works with the USA version, revision 1 (game ID GUNE5D).

## Just want to play?

Use the installer from the [website](https://gauntlet.areallybadsn.fyi). You need Dolphin and a disc image of your own copy of the game.

## What is where

| Folder | What it holds | Written in |
|---|---|---|
| `mods` | The changes to the game | C, PowerPC assembly, Python |
| `installer` | The Windows installer, and the finished `GUNE5D.ini` | C |
| `tools` | Tools for the models, pictures, videos and sound | Python, C |
| `test` | An addition to Dolphin for automatic tests | C++ |
| `website` | The page and the download program | HTML, JavaScript |
| `docs` | The bug list and technical notes | |

## Build the game changes

You need Linux with `clang`, `lld`, `llvm`, `binutils-powerpc-linux-gnu`, `curl` and Python 3 with `capstone`. You also need `main.dol` from your own disc.

```
./build.sh path/to/main.dol
```

The result is `build/GUNE5D.ini`. The script downloads the list of function names from the decompilation project (see Credits).

The tools in `tools` were written for one computer and still have placeholders for their folders (`@ROOT@`, `@WORK@`). They are here to show how it was done, and need some work before they run elsewhere.

## Found a bug?

Open an issue. Please say which level and hero, how many players, and which version of Dolphin.

## Credits

- HD textures and title art: [Danny Khan](https://ko-fi.com/dannykhan419) (not included here)
- Names of the game's functions: [the decompilation project by sabishii-bit](https://github.com/sabishii-bit/Gauntlet-Dark-Legacy-Decompilation)
- Emulator and widescreen code: the [Dolphin](https://dolphin-emu.org) team
- The code was written with a lot of help from AI (Claude)

## Not official

This is a free fan project. It is not made, approved or supported by the owners of Gauntlet: Dark Legacy. The game and everything in it belong to their owners.
