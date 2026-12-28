# How it works

Technical notes for people who want to change something. Addresses are for the USA version, revision 1 (GUNE5D). Paths like `v13/hdm.c` are in `mods/`, `mon/` is `tools/monsters`, `v16/` is `tools/heroes`, `tx/` is `tools/pictures`, `vid/hd` is `tools/videos`. Some test scripts that are mentioned are not part of this project.

## What the game file changes

Everything only works with the USA version, Rev. 1 (game ID GUNE5D). Each part is a section in `GUNE5D.ini` and can be switched off in Dolphin under Properties, AR Codes.

| Section | What it does | Source | Memory |
|---|---|---|---|
| 16/9 Widescreen | wide picture | from Dolphin | 2 lines |
| Smooth 60 FPS v3 | 60 pictures a second with the right timing for traps and monsters | `dol/build60.py`, `v7/mk7.py` | 0x80002880–0x80002BD0 |
| Smoother Animations | monsters, items, effects and water move on every picture | `v9/an.c` | 0x800DFA98–0x800E1C44 |
| Save Without Pausing, Auto-Save in the Tower | saving runs in the background, and heroes are saved after each level | `v8/bg.c` | 0x80001800–0x80002B14, switch at 0x80002F3C |
| HD Videos | loads the HD video player, sharp first screen, 16:9 | `v13/hdm.c`, player in `vid/hd` | 0x800E1E80–0x800E220C |
| Hide Item Titles in Scenes | no item names during lever scenes | `v11/hide.S` | 0x80008800 |
| Boss Coins Stay on the Stage | coins land where heroes can walk | `v11/coins.c` | 0x80008900–0x80009AC4 |
| Stack Items to Three | up to three of the same item | `v11/stack.c` | 0x80009C00–0x8000A638 |
| Shop Button Pictures | A buys, X sells | `v11/shop.c` | 0x8000B000–0x8000B470 |
| Items in the Right Place | 15 special items (Mikey and others) moved to where they belong | `v12/place.py` | table at 0x8012028C |
| Costume Scene in the Tower | old look, magic, new look every ten levels | `v12/scene.c` | 0x800054E0–0x80006608, data at 0x80008700 |
| Save Menu on the Inventory Page | Save, Change, Load, Quit, Back, Done on the last shop page; B goes back from the results, the inventory and while waiting for others; saves before Quit, Load and the credits | `v17/menu17.c` (before: `v13/menu.c`) | 0x8000B780–0x8000C778, data at 0x80008740. Old code at 0x80007400–0x80007DD0: keep it free, save states of version 13 to 15 still use it |
| Clean Surround Sound | surround, no crackling, brighter effects, voices over music (see "The sound") | `v14/snd.c`, `v14/dsp.c`, `v14/pos.c` | 0x80102F0C–0x801039B8 (in place of `sndVoiceUpdateAll`), 0x80006A00–0x80006F9C, 0x8000B480–0x8000B778, data at 0x80341730 |
| Both Sides of the Music | the right half of the music plays again | `v14/mk14.py` | 1 line at 0x800D6E74 |
| Faster Drawing | prepares and sends the corner points of all models with much less work | `v15/fast.c`, `v15/faststub.S` | 0x8010C91C–0x8010D310, one word at 0x8010D3D0. Since version 17 only for mirror-like surfaces, lamps and 32-bit places |
| Load New Clothes While Music Plays | a second file can be read while the tower music plays (this was the crash); left and right half of the videos' sound in step | `v17/file2.c`, `v17/filestub.S` | 0x80006608–0x80006854, hooks at 0x800BFAD8 and 0x800D64A8 |
| Teleporter Pads Always Answer | every hero gets through, also with the other pad off screen or occupied | `v17/tele.c`, `v17/telestub.S` | 0x8000A638–0x8000AD44, hooks at 0x800873C4, 0x80087414, 0x800824E0 |
| Traps Hurt Monsters | traps hurt monsters like heroes, and monsters no longer stop in front of them | `v17/trap.c` | 0x80008000–0x80008318, times at 0x80008680–0x800086E4, hook at 0x8005B9A8, 1 line at 0x8005D570 |
| One Side for All Strips | the main drawing loop, two numbers at a time, half as many draw commands | `v17/fd.S`, `v17/fd.c` | 0x800DE928–0x800DF9CC, 0x800E22AC–0x800E2600, hooks at 0x800C4D14 and 0x800C3F58 |
| Faster Small Routines | matrices, no dummy points | `v17/ps.S` | 0x800E1C44–0x800E1D8C, 3 hooks |
| Clean Change of Heroes and Clothes | a hero's old model gives its colour places back before the new one is loaded (see "Version 18") | `v18/reuse.S` | 0x80007060-0x80007077, hook at 0x800B7BD0 |
| Color Rings Under the Heroes | a ring in the player's colour that hangs on the hero's shadow | `v19/ring.c`, `ring.py` | 0x80007078-0x80007270, models at 0x80007300-0x80007400, points at 0x80008318 |
| A Little More Room Between the Heroes | the camera goes back a little farther: 13 % more distance | `v19/pieces.py` | 1 number at 0x80343CE4 (0.9375 to 1.0625) |
| Join at Any Time | START on a free controller opens a choice of heroes in the player's box, in the middle of a level | `v20/join.c` | 0x800A7400-0x800A81A0, data at 0x800A8740 (version 19: 0x800A5A00) |
| Fallen Heroes Can Come Back | START after ten seconds, with the health the hero had at the start of the level | `v20/join.c` | switch at 0x800A8780 |
| Voices of New Heroes While Music Plays | reads the voice file beside the music, with a small second buffer | `v19/bank.c` | 0x800A5740-0x800A5A00, 4 hooks |
| Leave Out the Makers' Test Menu | takes the hidden test menu out, its space holds the new routines | `v19/pieces.py` | 3 lines |
| Rounder Monsters | draws models in the compact form of `mon/idx.py` | `v20/idx.S`, `v20/idx.c` | 0x800A6780-0x800A7364, hooks at 0x800C4968 and 0x800E07DC |
| Safe Way Out of a Double Attack | the two heroes let go of each other before the model of one is taken away (see "Version 20") | `v20/safe.c` | 0x800A8200-0x800A82B0, hooks at 0x80079088, 0x8007942C, 0x800796D0 |
| Pointers to the New Routines, Run the Lines Above Only Once | see "Version 17" | `v17/pieces.py` | mark at 0x80117868 |
| Safe Death Prompt | two seconds before the buttons work after a death | `v7/mk7.py` | 0x80002A60 |
| Shop Sell Fix, Full Block | the shop sells the right item, blocking stops all damage | `dol/mkini.py` | 1 line each |
| Item Fixes, Keep Shop Upgrades, Better Item Names, Inventory Fix | more bugs of the original game | only as code lines in the file | single lines |
| Unlock All Characters | all secret heroes | only as code lines in the file | 8 lines |

Settings in the same file: exact sound chip mode (`DSPHLE = False`) with Dolphin's 5.1 decoder (`DPL2Decoder = True`, `DPL2Quality = 1`) and `DSPThread = False`, Dual Core off, faster disc on, CPU clock 400 %, Direct3D 11, always 16:9, MSAA off because ReShade smooths the edges.

**Why Dual Core is off:** save states made with it can freeze the game when they are loaded. Turning it off didn't cost any speed in my test. With Dual Core the game also needs `SyncGPU`, and that eats up the gain. If Dual Core ever has to come back, build with `GUARD=1`. That adds `v13/guard.c`, which prevents the freeze. Measured again for version 17: with Dual Core one picture took longer, not shorter, because the two threads wait for each other all the time (15.4 ms for the processor thread alone against 13.7 ms for everything on one). `DSPThread` doesn't help either, for the same reason.

## Rules for new code

1. A code line `04xxxxxx value` writes one word at every picture, and that costs time. The game file has 14,514 lines, so since version 17 lines that change the program run only once (see "Version 17"). Only 525 lines still run at every picture.
2. Never use the address 0x800018A8. Dolphin reserves it for its own cheat handler: running it throws away all translated code and writes over 0x80001800. That caused the freeze at every auto-save up to version 12. 0x80002FFC is reserved too.
3. Put changed routines at a new address, never over an older one. Otherwise save states made with the older version can crash.
4. 0x80006A00–0x80007048 held the menu of version 12. Version 14 uses it for the sound.
5. The videos may use memory from 0x81500000 to 0x817A8000 while they play.
6. Beating the final boss (Garm, level H4) never leads back to the tower. The order is: video, final stats, Save/Done, credits, title.
7. Keep the look of the original game.
8. Never change a routine in the start area (0x80003100–0x800054E0, for example `memcpy`). The game runs it while it loads itself again after a reset, before the new routines are back.
9. Free places left for code (version 20): 0x800A5A00-0x800A6780 (held `join` of version 19, so only for things that can't be running when an old save state is loaded), 0x800A81A0-0x800A8200, 0x800A8300-0x800A8700, 0x80006854-0x80006A00, 0x80006F9C-0x80007060, 0x80007270-0x80007300, 0x80007E80-0x80008000, 0x800085E8-0x80008680, 0x80008838-0x80008900, 0x80009AC4-0x80009C00, 0x8000AD44-0x8000B000, 0x800E2600-0x800E27D4, 0x800E28F4-0x800E2EE0, 0x800E2F10-0x800E304C. **Don't use** 0x800E27D4-0x800E28F4, 0x800E2EE0-0x800E2F10 (the game does run code there) and 0x80007400-0x80007DD0 (menu of version 13, old save states still hold it).

## Version 17

**The crash in the costume scene.** The game can keep only one file open. In the tower that one is the music. The new clothes could not be loaded, the game went on with the old model and set it up a second time, and that destroyed its addresses ("Invalid read ... PC = 0x800b8668"). My earlier test copy had no music files, so it never showed up. **Always test with a copy that has all music files** (`run/game7`, or a full copy).


**Teleporter pads.** In the original a pad only works if the other pad is on the screen, and only for one hero: the next one fades and stays where he is, and the pad is dead until all have stepped off. Now the other pad only has to be visible if another hero is far away (28 units), and whoever arrives on an occupied pad is put beside it.

**Traps.** Monsters used to treat traps as walls. Now they walk over them and get hurt once per cycle, like heroes. Nobody gets experience for it. Bosses, Death and "It" are left out.

**Back.** Only after a level, not in the tower's shop and not after the last boss.

**Speed.** Measured on my machine without a picture, version 15 against 17, milliseconds per picture with three heroes in crowded places: A3 19.4 to 13.5, A1 19.0 to 13.6, D1 19.9 to 14.7, B1 10.9 to 8.1 (26 to 30 % less). About 8 % of what is left only exists in my test (reading the finished picture back). Draw commands per picture: 1,971 to 910, 1,797 to 1,027, 1,900 to 1,125, 921 to 418. The pictures are the same except for one to three pixels at edges. How it works:

- `fd.S` prepares points with paired singles (two numbers per instruction, graphics quantizer registers 3 to 7, which the game doesn't use).
- The game switches the visible side for nearly every strip, and Dolphin has to start a new draw command each time. The new loop turns all strips to the same side by doubling the first point where needed.
- Program lines run only once. Each section first asks for a mark (`D4117868 value`), and the last section sets it. The mark is a constant of the unused debugger. At a reset the game loads itself again and overwrites it after all program parts, so the lines run again. The value depends on all lines, so a new version always gets installed, also into an old save state.

Dolphin's own source is worth having for this kind of work. `hook/counters-2612.patch` adds counters to it (test command `stats`): you see at once how many draw commands a picture needs and what caused each one.

What takes the time now (level A3): the game's own program 46 %, of which the drawing loop is 12 %; the rest is Dolphin itself. No single part stands out any more.


|---|---|
| `scene3.py`, `scenepic.py` | costume scene with music, one to three heroes |
| `avsync.py` | left against right in the music, sound against picture |
| `tele3.py` to `tele6.py` | all 18 teleporter pads with one to three heroes |
| `trapt.py <tag> <levels> <seconds>` | what traps do to monsters |
| `shopt.py <tag> <heroes>` | every way back in the menu after a level |
| `exact.py`, `bench.py`, `st.py` | same picture as before, time per picture, number of draw commands |
| `all17.py <heroes> <levels> <tag>`, `rst.py`, `rst3.py` | all code lines in memory in every part of the game, and after a reset |
| `run/soak19.py <seed> <minutes>` | random levels with saves, going back and quitting |
| `bossend17.py`, `quit17.py`, `allmov17.py`, `old15.py` | bosses, every menu choice, all films, save states of version 15 |

## Version 18

**The crash.** The game keeps 47 colour tables ready and remembers for each one which picture of which model it was made for (`fn_800C6BB4`, list at 0x802C7438 + 0x320). When a hero's model is replaced while the game runs (costume scene, or another hero for the same player), the old entries stay. If the new model has fewer pictures than the old one, the game later writes behind the end of the new list. It hit the yellow Knight on the way from level 10 to 20: a point count became 65,535, my drawing routine wrote over the list of sounds, and Dolphin itself crashed. It is a bug of the original game, but only the costume scene makes it likely: 58 of the 288 costume changes go to fewer pictures.

**The fix.** Before the new model is loaded, the old one gives its places back with the game's own routine (`fn_800C70C8`). Six instructions, one hook in `MBOX_LoadModelFixed`.

**Traps, once more.** Golems, gargoyles and generals count as bosses in the game, so traps don't hurt them either.

## Version 19

**Joining.** START on a free controller opens a small choice in that player's box while the others play on: left and right go through the heroes of the memory card that nobody plays, then a new hero (GUEST) of each of the eight classes. A or START: play, B: back. A guest is as strong as the level asks for. It isn't possible in the tower (there the game has its own way) and in the secret stages. `Join at Any Time` takes the place of the call of `do_players` while a level runs. In Dolphin all four controllers are set up now (XInput 0 to 3).


**Voices.** The game can hold only one sound file open, and that is the music. The voices of the new hero are read through a small second buffer (32 KB at the top of the free memory). If there isn't room for it, the game stops the music for a moment, as it always did.

**The ring** is a model with 64 triangles and hangs on the hero's shadow, so it moves, hides and goes away with it.

**More room.** Only the largest distance of the camera changes. Boss fights and places with a distance of their own stay as they are.

**Results (test copy):** two long random tests with players coming, falling and coming back: 14 levels, 28 joined, 33 fallen, 19 came back, 34 saves right. Ten save states of version 15 and three resets fine. 60 pictures a second with four players. All secret stages, costume scene with eight heroes.

## Version 20 and the rounder monsters

**Why a new form.** A monster is stored as up to 3,200 finished poses. Each pose holds its own strips, normals and texture places. With twice as many triangles the files would no longer fit into the game's memory. In the new form all poses of a kind share one list of strips, and a pose only holds its points (x, y, z and the normal as six shorts, 12 bytes). So the files get smaller although the models have almost three times as many triangles (135 to 362 on average): 130.8 MB to 103 MB for all 87 files, bosses included.

- Format (`mon/idx.py`): the first block of a model says "GDLP" (0x47444C50) in its second word; the fourth word leads to the shared strips. `v20/idx.S` mixes, turns and lights every point once, then the strips only copy. Old models are drawn as before. Without version 20 the new models are invisible, so the tool checks the game file first.
- At most 460 points per model (the game's own list for turned points).
- The rounding (`mon/mons.py`) works like the one for the heroes, for all poses at once: old points stay, edges that bend get a point in the middle, the light stays as the artists made it. Blades stay straight, effects and shadows stay as they are. What lies on the body stays visible: `limits()` tells clothes and badges (they never get far from the body) from weapons, wings and ears, and `covered()` looks at twelve poses from 26 sides. Where a rounder leg would hide more than 4 % of a kilt from any side, or would come through it, the leg stays flatter there. That costs some roundness (small spiders most of all), but the clothes look right.
- Order: `all.py 2` with `OUT=.../final/` (20 minutes on two cores), `check.py` (reads every file with the game's rules and compares), `cracks.py` (looks for gaps from 18 sides), `sheet.py` and `one.py` (pictures), `pkmon.py ship/data` (packs), then `ship/`.
- Parts that belong to the scenery must keep their shape. The slime in the tub of the boss in K5 (`POOL_...`) got a rounder rim at first, and it came through the planks. `boss2.py` with `OLD=1` takes the same pictures with the original models, so such things show up. All bosses were compared that way.
- With `IDENT=1` the converter writes the old shape in the new form. That is how the drawing was compared with the old one: the same in 34 levels.

**A crash of the original game.** In a double attack (Z next to another hero, turbo at least half full) one hero hangs on the other one's hand. When the model of the holding hero was taken away in that moment, the other one's place in the tree of parts was given back too, got used again, and the parts of a hero could end up hanging on themselves: `UnparentMatrix` called itself until the memory was full. Nobody can be hurt during a double attack, so in the original it takes somebody who quits the game in that moment. A long random test found it. Now the two let go first.

**Coming back.** The ten seconds of a fallen hero no longer start again when a menu was open in between.

**Results (test copy, a disc image made with the tool, Dolphin 2612):** every level and every boss drawn without a wrong memory access, 60 pictures a second everywhere. The computing time per picture is about the same as with the old monsters, and most levels have 1 to 2 MB more free memory (J3: 2.3 to 5.1 MB). Five long random tests with version 20 (seeds 31, 32, 41, 51, 61): 86 levels, 147 players joined, 197 heroes fell, 126 came back, 216 saves checked, no fault. Nine secret stages, the costume scene, ten save states of version 15, three of version 19 and resets fine. The double attack was broken off at 68 moments. Later the same day: old and new monsters compared at up to five places in every level (`deep.py`, `dpsheet.py`), and two more random tests (30 levels), no fault. At the normal distance of the camera the difference is small. It shows up close, on big monsters and on bosses.

|---|---|
| `soakj.py <seed> <minutes>` | random levels, players join, fall, come back, pause, leave; saves are compared. H4 is left out: after the last boss the game always ends |
| `msall.py <tag> <levels>`, `boss2.py <tag> <levels>` | pictures of every level and of every boss in a fight |
| `mbench2.py <levels>` | computing time and free memory with the old and the new monsters in the same scene |
| `ba.py <levels> <seconds>` | the same scene with old and new monsters: writes the old entries into the file table in memory |
| `dbl3.py`, `dbl.py look` | double attack: one hero is taken away at every moment |
| `old19.py <states>` | save states of version 19 |
| `lampt.py` | lamps and mirror-like surfaces |
| `secret.py`, `scene19.py`, `chk19.sh` | secret stages, costume scene, old save states and resets |
| `pauset.py` | the countdown and the choice across a pause |
| `mon/vfy.py <image>` | every file of a disc image against the original, the heroes and the monsters |

## The sound

What the original game does wrong, all measured on December 25:

- **Half of the music is missing.** `AdsSetVolumeDirect` hands the right side's volume over in the wrong register, so the right voice stays silent. 80 of the 111 music files are stereo. The videos use the same way to play their sound, so they were affected too.
- **It crackles in fights.** All sounds are added up in 16 bit and cut off when they are too loud: 1 to 164 times in 40 seconds, depending on the level.
- **Surround is prepared but switched off** (`__AXClMode` at 0x8034541C). Switching it on isn't enough: everything behind is one single channel, and the music gets lopsided.
- The effects are stored at 12,000 to 18,000 samples a second, which makes them dull. 38 recordings (elevators, gates, falling runes, the flying carpet) have only 2,000 to 8,000.
- **No effect plays too slow.** All 2,228 sounds have the length the game's own table expects, the speed is the same at 30 and 60 FPS, and Dolphin's two sound modes give the same result.

How version 14 works:

1. `snd.c` runs every 5 ms instead of `sndVoiceUpdateAll`. It sends the 12 effect channels and the music to six separate channels: front left and right, behind left and right, music left and right. The audio library offers two unused effect buses (AUX A and B) for that.
2. `pos.c` works out where a sound is, seen from the point between the heroes. Close sounds stay mostly in front, so a hero's own sounds don't jump behind him.
3. `dsp.c` makes the finished sound: a treble lift that leaves quiet hiss alone, music that steps back while someone speaks, Dolby Pro Logic II encoding for what is behind (its bass stays in front), and a limiter that looks 2 ms ahead.
4. Dolphin's own decoder turns that into 5.1. If Windows is set to stereo, the sound library (cubeb) mixes it down to two speakers by itself. So one setting fits both.

Spoken lines are easy to recognize: the game marks them with a "duck" value (`ch_info`, 0x802F5F6C, offset 4; the sum is at 0x8034520C).

The values to tune are at the top of `dsp.c`: `G_MUS` music volume, `G_DUCK` music while someone speaks, `G_ROOM` music behind, `G_BACK` effects behind, `T_FX` and `T_MU` treble, `G_ALL` and `LEV0` loudness. `v14/run.py` runs the same code on a recording without the game, which makes trying values quick.

| Test | What it does |
|---|---|

`SURROUND=0 python3 mk14.py <file>` builds the version for Dolphin's fast sound mode (HLE), without the 5.1 decoder.

**Results for version 14 (in the test copy, with Dolphin 2612):** no cut-off spot in eight levels, the narrator is about 6 dB clearer, both sides equally loud, each of the eight directions comes out of the right speaker. It is up to 2 dB quieter than before. Cold start with all code lines, 60 FPS, menu after a level, 6 bosses, 35 random levels with every save on the card, 24 loads of new save states, all 33 videos with the same length as before: all passed. The sound code itself costs almost nothing. The exact sound chip mode costs about a fifth more computing time.

If the game ever runs slower than full speed because of that, set `DSPHLE = True` in `GUNE5D.ini` and remove the `DPL2Decoder` line. Everything else in the new sound stays, only the real 5.1 output is gone.

## The smoother heroes

- A hero of the original game has about 600 triangles in 20 to 30 stiff parts. The new models have about 2,000 on average, at most 2,840. All 412 are done: 16 heroes, all colours, all costumes, and the special looks. Spells and effects (`SFX` folders) and the hero screen are unchanged.
- `v16/smooth.py` keeps every original corner point and bends the surface between them (curved subdivision). Hands, armour and round weapons get smooth, blades and hammers stay straight, square openings stay square. The bend is limited, so thin shafts keep their width.
- The first set (folder `v15`) had two mistakes: the rounder bodies covered small flat pieces that lie on them (the strip on the Unicorn's chest, a badge of the Knight, spikes on the Dwarf's hammer), and long straight swords of the Valkyrie and the Falconess got bent. `v16/cover.py` looks at every part from 26 sides, finds covered pieces and keeps the faces below them flat. `blades()` in `v16/smooth.py` leaves long swords as they were.
- The new files are written in fewer, longer strips. That is why each one still fits into the 47,104 bytes the game reserves for a hero (`conv.py` makes a model a little coarser until it fits). So nothing in the game had to change, and older save states keep working. They show the old heroes until the game is started again.
- Save states remember where each model is on the disc. `v16/pkheroes.py` therefore keeps every model at the place it had in the first set. The 15 that got bigger are at the end, and their first version stays where it was. Do the same for any later set.
- `v16/check.py` reads every new model with the game's own rules: old points still there, no new gaps, right side out, small enough.
- To make them again, all `PLAYERS/*/*/objects.ngc` files from the disc files are needed at the path in `conv.py`.
- Dolphin can also load changed files from a folder next to the disc image (a .json file with a Riivolution patch). I tried that. It works, but it moves all files on the disc, so save states from the normal image would stop the game. Don't use it.
- Monsters are stored as hundreds of finished poses, so they needed another way. See "Version 20 and the rounder monsters".

## Sharper pictures


- What was done: 183 pictures of the shop (8 times), 82 of the menus, 609 parts of the loading screens and maps (6 times, whole pictures put together first), 2,256 level pictures (8 or 16 times, only where a wall or floor shows fewer than about 19 points per step of the game's own size), and 947 more pictures four times as large in case the pack doesn't have them. 3.4 GB unpacked, 2.5 GB packed.
- Folders in `User\Load\Textures\GUNE5D`: `!Sharper shop`, `!Sharper menus`, `!Sharper levels`, `!Sharper loading screens` win against the pack, because Dolphin takes the first file with a name and sorts by path. `~More sharp pictures` only fills gaps. To go back, take the folder out.
- Format: .dds with BC7 and all smaller sizes, so far away floors don't flicker. That takes a quarter of the memory of a .png of the same size.
- Everything starts from the original pictures on the disc, not from the pack. The colours are pulled back to the original after each step (`true()` in `make.py`), and `limit()` lets new detail only be as strong as the detail that is already there: stone gets rough, clouds stay soft. Skies, mist and water have their own gentle way (`up_soft`), small item pictures too (`icon`).
- Order, all in `tx`: `cat.py` (list of all pictures on the disc, with Dolphin's names), `dens.py` (how large each one is on the walls), `plan.py`, `run.py shop|levels|rest <part> <parts>`, `maps.py <part> <parts>`, `menus.py`, `pack.py <folder>`. All of it can be stopped and started again. It needs the disc files at `run/game8` and the enlargement networks (upscayl and its custom models, Python packages `openvino`, `etcpak`, `texture2ddecoder`). On two processor cores it takes about three hours.
- `plan.json`, `dens.json` and `cat.json` are not in the package. The scripts make them again.

## HD videos

- 36 videos, 512x384 to 1280x960, made with AI upscaling. Tools and settings are in `vid/up`, the video format and the player in `vid/hd`.
- Each HD file starts with its own small player. The code in the game loads it when it finds one, otherwise it plays the original video.
- The builder on the PC checks the original game first and never changes it.
