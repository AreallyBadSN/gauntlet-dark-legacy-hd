# Bugs of the original game that are fixed

All of these are in the original GameCube version (USA, revision 1). The section names are the ones in `GUNE5D.ini`.

| Bug | Before | Now | Section |
|---|---|---|---|
| Boss coins | With two players, two of the spider boss's eight coins fell off her web. | Every boss coin lands where heroes can walk. | Boss Coins Stay on the Stage |
| Lever scenes | Item names stayed on the screen during the scene. | They go away and come back. | Hide Item Titles in Scenes |
| Half the music | 80 of 111 music tracks are stereo, but the right side never played. | Both sides play, in the videos too. | Both Sides of the Music |
| Crackling | Loud fights were cut off, up to 164 times in 40 seconds. | Loud moments are turned down smoothly. | Clean Surround Sound |
| Teleporter pads | With someone on the other pad, the next hero stayed behind and the pad stopped working. | Everyone gets through. | Teleporter Pads Always Answer |
| Out of reach | 15 special items, like Mikey, were in the wrong spot or level. | They can be picked up. | Items in the Right Place |
| Blocking | Half of a strong hit went through the block. | Blocking from the front stops all damage. | Full Block |
| Upgrades | Changing to a brand new character wiped the bought upgrades of all others. | Everyone keeps them. | Keep Shop Upgrades |
| Shop | With a gap in the item list, the shop could sell the wrong item. | It sells the one you picked. | Shop Sell Fix |
| Saved items | Items could already be running after loading a character. | They stay off until you switch them on. | Item Fixes |
| New items | An item picked up right after the old one ran out lasted half as long. | It lasts the full time. | Item Fixes |
| Item list | You could carry 11 items but only select 10. | All 11 can be selected. | Inventory Fix |
| Item names | All four amulets were called "Weapon". | Fire, Lightning, Light and Acid Amulet. | Better Item Names |

## Why the right side of the music is silent

`AdsSetVolumeDirect` hands over the volume of the right side in the wrong register, so the right voice never gets one. One changed instruction at `0x800D6E74` fixes it. The videos play their sound the same way.

## A crash in a double attack

This one is rare and not in the list above. In a double attack, one hero hangs on the other one's hand. If the holding hero's model is taken away at that moment, the parts of a hero can end up hanging on themselves, and `UnparentMatrix` calls itself until the memory is full. The section "Safe Way Out of a Double Attack" lets the two heroes let go of each other first.

More details are in [how-it-works.md](how-it-works.md).
