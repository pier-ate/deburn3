# xa5: RenderWare's last flagged lines, and the globals named by address

Round 10, 2026-12-30. RenderWare: 8 files, 64 lines. Globals: 22 files, 40 lines, 32 globals. Checks: `rwmatch.py` 1376 of 1376 functions, 222,962 of 222,962
bytes. No full link. Nothing outside `src/renderware` was changed.

## Closed (8 lines)

| File | What | Proof |
|---|---|---|
| `audio/core/rwaendian.c`, 3 lines | `case sizeof(RwUInt8)`, `sizeof(RwUInt16)`, `sizeof(RwUInt32)` | the type that each case reads; every caller passes a `sizeof` |
| `driver/xbox/xbrendst.c`, 5 lines | `CACHEDSTAGE` (0) for the texture stage | in all five places it is the branch that reads or writes the cache; the other branch never does |

Both files have no finding left; records in build/coord/second_xa5.json.

## Proposed member names

None: RenderWare has no field named by offset.

## Proposed names of globals (13 globals, 15 lines; build/coord/xa5_globals.csv)

Most come from the link maps of the PS2 prototype ([ps2-map.md](../ps2-map.md)), which earlier rounds had not asked about data: they name also the variables that the linker
dropped because nothing read them, which is what ours are.

| Address | Name | Sure? | Proof in short |
|---|---|---|---|
| 0x3A0A64, 0x3A0A68 | `g_numSectionsCrashSilverLake1`, `g_numSectionsCrashSplines` | sure | 46 numbers of curve sections of the crash junctions; 39 of 46 are the size of the prototype's curve / 40 bytes, in the same order |
| 0x3A0B5C, 0x3A0B60 | `g_numSectionsLakeside`, `g_numSectionsRaceSplines` | sure | the same for the race tracks, 18 of 18 |
| 0x3EC2F8 | `g_rpmModulationTimeVariance` | sure | the fourth of the engine modulation's numbers, dropped there as unread |
| 0x3C83D0 | `g_showCrashText` | sure | behind the four tables of praise texts, dropped with them |
| 0x4093F0 | `g_optionArrowSize` | sure | 9 by 5 texels, the size of the file's own icon window |
| 0x3EBDC4 | `g_clampToWorld` | likely | the unread switch of the file in front of the crash action director |
| 0x499E48 | `g_gameFrequency` | likely | stands beside the performance monitor's callback, as there |
| 0x413CC0, 0x413CD0, 0x4142C0, 0x4142D0 | `g_carViewSingleAimPt`, `..EyePts`, `g_followSingleAimPt`, `..EyePts` | medium | one aim point and one row of eye points, equal to entries of the tables behind them |

**Order in memory** ([final-link.md](../final-link.md) "q29x" 1): only .bss blocks D and G and .data block C follow the names. Of all 32 that is `g_499E48` and `g_45D124` (block D).
The others are constants, values, constructors or `= 0`: there the order of the definitions decides. The final link must still be run.

The 46 and the 18 numbers were single constants, not two objects each. That answers the comment in `camera/trackdata.cpp` and `audio/enginecurves.cpp` about the multiple of 8.

## Open

| File | Lines | What is known, what was tried |
|---|---|---|
| `driver/xbox/xbconvrt.c` 278-666 | 20 | bit depths of images and rasters: 4 and 8 with palette or brightness, 16, 24, 32. The number is its meaning; RenderWare has names for formats, none for depths |
| `src/baimage.c` 208-627 | 12 | the same |
| `driver/common/palquant.c` 243-751 | 9 | the same |
| `driver/xbox/xbsprite.c` 363-380 | 5 | the same |
| `world/bameshop.c` 483-489 | 3 | steps of the tries. `side = test < FINALTRY - 1 ? (start + test) % 3 : bestSide` gives other code (2092 bytes for 2094) |
| `world/bameshop.c` 497-505 | 3 | the sides of a triangle. `edges[(side + 1) % 3]` and `edges[side]` give other code (2054 bytes) |
| `audio/xbox/rwavoice.c` 659-666 | 4 | numbers of channels; the names of the mix bins beside them say the rest |
| 19 globals in 15 files | 25 | one row each in the CSV with what is known; searched: the bytes and the address in the whole XBE, the neighbours, the prototype's maps |

## For the rename at the end, beyond the check

- `g_crashSoundTuning[14]` (0x3EC3CC) is 14 single numbers; the prototype dropped 14 of its crash sound file in a row that fit the values: volume, fade time and knee speed of the
  atmosphere (1, 7, 15), volume, fade time and linear speed of the creak (0.8, 7, 35), then largest and smallest turning speed, range and least volume (2, 0.01, 0.99, 0.01) and the
  same for the pitch (15, 0.01, 0.3, 0.5).
- `g_appCallback` (0x499E4C) -> `g_perfMonDisplayCallback`: its signature and its neighbour. In .bss block D: the name decides its place.
- `iconwindows.cpp` holds the constants of the option arrow of the menus (the prototype's B3OptionArrow2dObject.cpp): `kIconWindow` and `kIconWindowFlipped` are its two arrows, `g_iconCycle`
  probably where the lower one starts.

Possible mistakes of the original: none found.
