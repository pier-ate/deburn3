# pb4: the sparks' file, alignments and the camera director's statics in the game's own `.bss`

Follows `pb3_bss.md`. Scratch: `build/agent_pb4/`. Rules: `final-link.md` "pb4". One private link, l1 (`full.sh`, `fl.sh`, copies of pb3's), compared with i91.
It was not made with `fullbuild.py`: **the SHA-1 of a full build is not checked.**

## Result

| block | in place, i91 | l2 | runs, i91 | l2 |
|---|---|---|---|---|
| library .bss | 77 of 77 | 77 of 77 | 1 | 1 |
| D plain | 6 of 201, 428 bytes; 147 in order | **58 of 200, 67,881 bytes**; 147 in order | 116 | 115 |
| E `= 0` | 0 of 113 | **111 of 112, 759 bytes** | 3 | 2 |
| F constructor, zeros | 16 of 31, 1,232 bytes | 4 of 31, 2,496 bytes | 8 | 8 |
| G start-up | 0 of 616 | 1 of 613 | 518 | 515 |
| H in functions | 0 of 23 | 0 of 23 | 22 | 22 |
| I COMMON | 0 of 85 | 0 of 85 | 45 | 45 |
| .data A, B, library | all | all | 1 each | 1 each |

In block D the distance is 0 from g_fxListParticles (0x45D4C0) on through the HUD and the front end, but for debugvertexformat, uploadresultsstart and debugdisplay, up to the camera director (0x47A0D0). From there it
is +4, then +8 to the end of the block. Block E is in place although D ends with a wrong length: an alignment absorbs it. So E can fall out of place again when D is mended.

## Which file each part of 0x32930-0x389E0 belongs to

The work order said streaks.cpp for DrawLightTrails, BeginTrailParticles and their data. **The evidence says trails.cpp.** Rows are those of `config/xcu/header_profiles.csv`, one per file of the game.

| row | K constants | file now | what shows it |
|---|---|---|---|
| 66 | up to 0x386C58 | lensflare.cpp | 0x32930-0x33F20, the CB3SunRenderer statics (PS2: B3SunRendererPS2) |
| 67 | 0x386C58-0x386C70 | headerconstants.cpp (new) | only mathconsts.h and unitscale.h, no start-up code; its functions are not known |
| 68 | 0x386C90 on | particlestyles.cpp (was unreadconstants.cpp) | see "By analogy" |
| 69 | 0x386CAC-0x386D8C | streaks.cpp | block G: the file's start-up constants 0x4D9414-0x4D942C and 0x549230-0x54925C enclose g_streakVerts (0x4D9430-0x549230) |
| 70 | 0x386D8C-0x386E2C | trailstyles.cpp (was gravityconstants.cpp) | the start-up function 0x261360, which fills g_trailSparkDefs (0x418EA0), is the only reader of its -29.4 (0x386DC0) and 0.0491667 (0x386DC8) |
| 71 | 0x386E2C-0x386F0C | trails.cpp | below |

For row 71 (PS2: B3TrailSystem, CB3TrailRenderer), block by block:

- **G**: its start-up constants 0x549260-0x5492A4 and 0x549DF0-0x549E44 enclose g_trailZeroVec (0x549280) and g_trailCamHist (0x5492B0-0x549DF0).
- **K**: BeginTrailParticles is the only reader of 1/96 at 0x386EF8; CTrailSparkPool::Init and AllocTrailMemory read 2/3 at 0x386EF4.
- **D**: g_trailsCrashing and g_trailsLookingBack (0x45D190, 0x45D191) close row 69; s_trailCrashing 0x45D192, g_trailBuffer 0x45D194, s_trailView 0x45D198 and g_trailRng 0x45D1A0 are row 71. The sizes add up to 0x45D1A8.
- **.text**: 0x36250-0x389E0 in one piece behind row 69's 0x34130-0x36220.
- Strings and the float pool say nothing: neither function has a text of its own.

So 0x36250, 0x363C0, 0x36450, 0x365D0, 0x380D0 (from streaks.cpp), 0x367C0, 0x38200 (from lensflare.cpp) and 0x389E0 (from trailend.cpp) are in trails.cpp now.

**By analogy, not proven:** g_particleDefs (0x4182A0) in row 68. Its seven constants (0.5, 1, 1, 0.8, 0.8, 0.6, 0.6) are the numbers of the last three columns of the table, 1, 0.8 and 0.6 as pairs in
nearly every row; row 70 is built the same way (constants, then the table made of them), and it stands before its user as row 70 does. No code reads the seven constants, so no reader can confirm it.

## Causes of the steps in block D (distance to the game in i91)

| step in i91 | cause | what was done |
|---|---|---|
| lensflare +8 | `g_unknown45D13C[10]`: an array of 40 bytes gets a multiple of 8, and 0x45D13C is not one | two objects, `[7]` and `[3]`; where the border is, is not known |
| streaks +8, trails -8 | the wrong files, above | moved |
| glowsprites -0x18 | 24 bytes that nothing reads stand before 0x45D4C0; with an alignment of 16 it would be 8 | `__declspec(align(32))` on g_fxListParticles; an inference from the gap alone |
| debugvertexformat -4 | 4 bytes at 0x460760 before g_debugVertexShader; no reader | **listed, not filled** |
| timewidget -8 | the two scene buffers 0x460950 and 0x4621D0 stand on multiples of 16 | `__declspec(align(16))` |
| fefade -8 | the sprite view's memory 0x464730 stands on a multiple of 16 | `__declspec(align(16))` |
| uploadresultsstart, recordlist, debugdisplay, vehicletuning (+4, -4, -4, +4) | order by names, padding; the sum is 0 | listed |
| playerflow +0xC, aiplanner +4 | our names and types of the camera director's statics gave another order, with 0x74 bytes instead of 0x68 | class statics, below |
| filedevice, raceclock | order of g_driveNames and s_rwFileFunctions; the sum is 0 | listed |
| batch2d -0xC | in the game g_2dScratch is the file's first object, and it stands on a multiple of 16; the name that would put it there is not known | listed |
| skydome +8 | the order of single numbers before the arrays of 0xA80 bytes | listed; the alignment at 0x45D4C0 absorbs it |

`CB3PlayerCameraManager` (race/playerflow.h) has its shared data as static members now, with the PS2 map's names: mgCameraEditor (public, bucket 70), mbLoadedReplay (319), mbLoadedIntro (677), mgpCameraBuffer
(`char *`, 701), all but the first private. mbLoadedAftermath (204) is our name. These five come out in the game's order. CB3CameraEditor had to become a `class`: as a `struct` its bucket is 941.
**One is still out of order:** g_cameraLoadStep (0x47A12C) stands behind mbLoadedReplay in ours (bucket 381; the game's lies between 70 and 204), which breaks up the three bools and costs 4 bytes.
On the PS2 it is meLoadState, but no enum type was found with which that name fits; one picked for its bucket would prove nothing, so the old name stays.

## Block F

Nothing was changed. `build/agent_pb4/slots.py` counts the headers' `kZeroVector`s (16 bytes per file with worldaxes.h): 540 in the game's rows and 540 in ours, row by row the same. So no header and no
file is missing, and what is missing are objects of the files themselves, zeros that nothing reads:

| place | bytes | between |
|---|---|---|
| 0x4A3130 | 16 | signin.cpp's pivots (0x4A30F8) and g_uploadResultsPanelPivot (0x4A3140) |
| 0x4A3150-0x4A3210 | 16 | g_uploadResultsPanelPivot and g_carouselUpArrowUv0 (rows 276 to 287) |
| 0x4A3220-0x4A3250 | 16 | g_carouselUpArrowUv0 and kPicturePivot (carstatbars, carview) |
| behind 0x4A3630 | -16 | one too many in ours between iconwindows.cpp and contactimpulse.cpp. net/voicemode.cpp has a kZeroVector, and no row of the game stands behind it; its second group of vectors at 0x40A3D0 is real, though |
| before 0x4A4240 | 0x80 | crashpickups.cpp (477) and intersection.cpp (524) |
| 0x4A4280 | 0x40 | intersection.cpp and sprites.cpp (560) |

**g_zeroVec4 (0x4A4240) and g_2dZero (0x4A42C0) are not a header's kZeroVector under a second name:** row 524 has its slot besides g_zeroVec4, and rows 528 to 560 have no worldaxes.h, so there is no slot that g_2dZero could be.

## Checks

| check | result |
|---|---|
| `progress.py --no-map --jobs 3`, whole tree | 4254 of 4254 attempted and matched, EA 433 of 433, no ERROR or DRIFT line. Run before the last edit (the alignment also on the first declaration), after which only timewidget.cpp (6/6) and fefade.cpp (6/6) were run again |
| `datacheck.py --report` against `build/coord/ey_datacheck.log` | the rows of the moved functions are listed under trails.cpp now, and WRONG has two fewer (s_trailView is LOW); no other row changed. Run before the last edit, too |
| private link l2 | 4257 of 4257 annotated functions match, with i91's symbol pads |
| SHA-1 | **not reached.** The image of l2 differs from the original in 539 bytes of .text, all in start-up code at 0x2C01C5-0x2C05B6 (`build/agent_pb4/textdiff.py`), which the count of annotated functions does not include |

The 539 bytes are the same in l1 and in pb3's h1, whose changes are part of the proven build i91. So this looks like the load-order tie of the start-up function that pb2 describes (0x2BF270, rule 6 there), which
other symbol pads mend. That was not tried: the pads for this source have to be looked for with `tools/tiepads.py` before a full build can have the SHA-1.

l1 is the same link without the alignment on the first declarations. pk1's unfinished edits (AI, sound, core/rdataconst.h, core/consts/movetime.h) were in the tree during both, so the K, S and P rows of these links are not this batch's.

## For others

- `src/fx/effectsmanager.cpp` line 3 still says that the flying sparks are in render/lensflare.cpp; it is render/trails.cpp (the file was claimed by pk1).
- port/: no file is built or overridden by a moved name. Addresses are unchanged. Comments that name old places: port/render/interp.cpp 1429 (the range 0x45D120-0x45D1A0 now covers objects of three files) and 1446.
- `tools/gentables.py` names streakdefs.inc and traildefs.inc, which did not move.
