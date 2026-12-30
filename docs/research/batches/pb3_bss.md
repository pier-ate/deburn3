# pb3: names and objects of the game's own `.bss`

Follows `pb2_bss.md`. Scratch: `build/agent_pb3/`. Rules: `final-link.md` "pb3". One private link, h1 (`full.sh`, `fl.sh`, copies of pb2's), compared with i90.
It was not made with `fullbuild.py`: **the SHA-1 of a full build is not checked.**

## Result

| block | in place, i90 | h1 | runs, i90 | h1 |
|---|---|---|---|---|
| library .bss | 77 of 77 | 77 of 77 | 1 | 1 |
| D plain | 22 of 202, 141,085 bytes; 123 in order | **6 of 201, 428 bytes**; 147 in order | 161 | 116 |
| E `= 0` | 0 of 110 | 0 of 113 | 7 | 3 |
| F constructor, zeros | 1 of 34, 352 bytes | 16 of 31, 1,232 bytes | 13 | 8 |
| G start-up | 0 of 601 | 0 of 618 | 501 | 520 |
| H in functions | 0 of 24 | 0 of 23 | 23 | 22 |
| I COMMON | 0 of 85 | 0 of 85 | 45 | 45 |
| .data A, B, library | all | all | 1 each | 1 each |

**Fewer bytes of D are in place than before.** In i90 the distance was 0 again from 0x47A140 on by chance: 4 bytes too many in front (`s_loadingProgress`, 0x45BB20) and 0x10 too few further on
cancelled each other. Both are wrong things; the one that is known is mended. The order of D is better: 116 runs of equal distance instead of 161, and 147 objects in order instead of 123.

## Names (batch 5 of config/name_renames.csv)

| what | evidence besides the order |
|---|---|
| `_grBoostLoopVol`, `_grBoostOutVol`, `_grBoostReadyVol`, `_grBoostVol`, `_grBoostChainVol`, `_grBoostInVol`, `_grAIBoost{Loop,Out,In}Vol` | the text under which the code registers each one with the ValueDB |
| `_gRaceCarAttributes` | size 0x150 |
| `_grPatternDelay`, `_grSpikeGen`, `_gnRepeatCount`, `_gRandom`, `_gnPatternIndex` | use in AI's engine speed pattern; the one CRandom |
| `_gacNetReliableMsgBuffer`, `_gacNetAdapterMessageBuffer` | use and size 0x2000 / 0x8000 |
| `_grXOffset`, `_grYOffset` | two floats read as a pair; **which is X and which is Y only by the order** |
| `CB3SoundDoppler::garPointScalar`, `garBasePitch`, `garPointDistances` | ValueDB texts "Point Scalar", "Base Pitch", "Point Distances" |
| `gau8NextTrafficParam`, `gauTrafficSegmentLock8` | sizes 0x3E80 and 0xFA0 |
| `_gnDebugMaxNumPoints`, `_gnDebugNumPoints`, `_gau8SceneBuffer1/2` | use |
| 12 statics of `CB3HUDComponent` | the file name of each texture ("boostbits", "hud_boost_stars", ..) and the array sizes 20, 30, 41, 17; then 12 of 12 in order |
| `CB3SunRenderer`: mnScreenSizeX/Y, mrBlobRadius, mpCoronaTexture, mbBehind, mrCoronaRadius, mrAspectRatio, mrFOVScale | use |

Our own names, no evidence for the original's: `mpBlobTexture` (likely), `mpSkyTexture`, `mnGhostAlpha`, `mnReadQuery`, `mnWriteQuery`, `mrVisibility`, `mpEnvmapSunTexture`, `mbSeenThisFrame`. That is why
CB3SunRenderer is still in pieces.

`CTexture` is `class CGtTexture` now (the PS2 signatures' name; `class`, because only the V in the decorated names gives the HUD's order). `mapIconTextures`, `mpCoronaTexture`, the medals of
CTimeWidget and the parameter of CAwardIcon::Setup are pointers to it instead of int. The private statics of the HUD have accessors (`CB3HUDComponent::IconTextures()`); that the original read them
through such functions is likely (they are inline and leave no trace), not proven.

**Only the order speaks for these; not renamed:** `CB3PlayerCameraManager::mgCameraEditor` (179), `mbLoadedReplay` (319), `mbLoadedIntro` (677), `mgpCameraBuffer`; the type of `meLoadState` and
one bool's name are not known. `mpEnvmapCoronaTexture` (411) would fit 0x45D164 (our mpSkyTexture), but the code there is the second texture of the visibility test. Profile: `gCalculatedData`, `gDefaultData` at 0x44CFC8 / 0x44D240.

## Objects

| address | change | evidence |
|---|---|---|
| 0x4A3830 `g_carVecZero` | was a vector of carbody.cpp; is contactimpulse.cpp's own `kZeroVector` (worldaxes.h) under a second name | `g_vecUp` is the same file's `kYAxis`; 12 files' vectors from there to 0x4A38F0 (partfit) fit exactly, and in h1 the two have one distance |
| 0x4A1DDC, DF4, E0C | three CBlendWave, not an array of three | an object of 0x48 bytes stands on a multiple of 8; the game reads three addresses |
| 0x4A1DD4 | 8 unknown bytes instead of 4 at 0x4A1DD8 | the gap |
| 0x4A1EDC | 12 unknown bytes, `= 0` | the gap |
| 0x4A1BD0, 0x4A1C68 | unknown bytes of audioengine.cpp (the first was in soundbank.cpp) | they stand among that file's variables |
| 0x467738 `g_feBoardBars` | ten `CFeSpriteDef *` instead of char[16] | use; fills the space to the next object |
| 0x4686AC | gone; was a second definition of the end of g_feBoardWorkText | overlap |
| 0x75479C `s_loadingProgress` | a static of RenderLoadingFrame, not of the file | it lies in block H |
| 0x4A2578 | an unknown zero vector of letterbox.cpp between its two positions | the gap |
| hudscore.cpp (18), rewardsmenu.cpp (6), lapboard.cpp, newsandterms.cpp (1 each) | zero vectors removed | the game has no room for them. No function needed them |

The removed vectors stood for gaps in the compiler's numbers, so inside those files the order of the start-up values (G) is less like the game's than before (520 runs instead of 501).
Nothing that takes numbers and leaves no trace was found but a function that is never called (`exp4.py`, `exp5.py`), and that would be an invention.

`tools/datadefs.py`: a stand-in without an address (g_trafficLights) stands behind the game's data like the others; it was 4 bytes in the middle of D.

## What is left

- **D**: distance by file (`fdelta.py`): lensflare +8, streaks +0x10, trails +8, glowsprites -0x10, debugvertexformat -0x14, hudcomponent -0x10, timewidget -0x18, fefade -0x20, .. -0x24 at vehicle/debugdisplay,
  -0x10 from ai/aiplanner on, -0x18 at the end. **`s_trailCrashing` (0x45D192) and `s_trailView` (0x45D198) stand between the variables of render/streaks.cpp**: DrawLightTrails (0x367C0) and BeginTrailParticles
  (0x38200) with g_trailZeroVec and g_trailCamHist belong there, not in lensflare.cpp. Not moved (330 lines and the constants of both files). The trails file needs 0x18 bytes more.
- **E** has the constant distance of D's end.
- **F**, ours less the game's: -0x10 at 0x4A1F70 (rounding behind E), 0 at 0x4A2C60, then one unit of 16 missing before each of 0x4A3140, 0x4A3210 and 0x4A3250; 8 before 0x4A4240 (`g_zeroVec4`), 4 before 0x4A42C0
  (`g_2dZero`); 9 too many behind it. Perhaps the last two, like g_carVecZero, are the `kZeroVector` of files further on; counting the files gives about cg1/render2d/viewfrustum and cg1/audio, but nothing else says so.
- **G**: cannot be in place before D, E and F have the right length.

## Checks

- `progress.py --no-map`, whole tree, after the last change: 4,254 of 4,254 attempted and matched, EA 433 of 433, no ERROR, no DRIFT.
- `datacheck.py --report` against `build/coord/ex_datacheck.log`: the same rows; the four WRONG rows of lensflare.cpp (0x367C0, 0x38200) name another object in front of the two file statics (names only).
- h1: 4,255 of 4,257 functions in the whole-program link. The two, 0x2AEA0 and 0x5C380, are load-order ties (`config/ties.csv`): the number of symbols has changed, so
  the old pads do not fit. `tiepads.py auto` (the search that fullbuild.py makes by itself) on h1: the pads `15@app/feloadtask,57@gamemodes/onlinemode,43@game/eventrecords` settle all ties, no function lost.
  Not written to config/. The final link and the table above are h1's with the old pads; a final link with the new pads was not made.
- Tests: test_datadefs, test_applynames OK.
- PC version: not built. Only comments in port/ have old names: render/interp.cpp 1432, 1458, 1466-1469, 1803; xd3d/draw.cpp 1355, 1403, 1404. `g_carVecZero` is an `/alternatename` now, like g_vecUp (tools/portdata.py reads those).
