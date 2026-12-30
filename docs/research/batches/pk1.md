# pk1: why block K stands at the wrong address without placerun.py (2026-12-30)

Block K (the named constants, 0x3830E0-0x3A8304) against the proven build i91, whose own link (before placerun.py) has it 8 bytes too late.
Private links only; nothing here is proven by a full link with the original's SHA-1.

## The sum, from the start of .rdata (0x36B7C0) to K (0x3830E0)

| game address | bytes in i91 | cause | now |
|---|---|---|---|
| 0x36C0DC / 0x36C17C | +0x10 / -0xA0, net 0 | dsapi.obj: vtable and constants in the other order. Order only | the same |
| 0x36F850 | +8 | text "unknown" (buddyapi.obj); the game has it in block S, 0x3B167C | gap |
| 0x370128 | +4 | text "F" (lobbyapi.obj); game 0x3AC3EC | mended, but the 4 bytes come back as padding at 0x370205 |
| 0x370174 | +4 | text "l*" (lobbyapi.obj); game 0x3B1454 | gap |
| 0x370390 | +8 | text "CPAT" (lobbysession.obj); game 0x3B1500 | gap |
| 0x37054C | +8 | text "DUPL" (buddyclient.obj); game 0x3B1644 | gap |
| 0x371124 | -4 | 500.0 of vfntcreatefont.obj folded into a constant of ours | gap, understood (below) |
| 0x371150 | -4 | padding in front of _Kaiwin0, follows from the row above | the same |
| 0x372B18 | -4 | 1.15 of decvcfry.obj folded into our kVelMost (0x186E70) | right in links f1 and f2, by accident (below) |
| 0x372B28 | -4 | padding in front of _CpfPitchTable, follows | the same |
| 0x3830E0 | -8 | the "" of the whole program (4 bytes and 4 of padding) stands in front of K in the game, in S in ours | gap |
| **sum** | **+32 - 8 - 8 - 8 = +8** | | **+32 - 8 - 8 = +16 (0x10)** |

The +16 is measured with the sources as they are now (relink pk1c, link f2). The "8 bytes of padding not traced" are the "".

**If only the texts were left** (500, 1.15 and "" right), K would stand 32 bytes (0x20) too late. Without the texts too: 0. "F" alone does not change the 32.
K is further from its place than in i91 (16 instead of 8): the 8 was three errors that cancelled each other in part.

## 500.0: understood, not mended

Nobody but the library reads 0x371124 in the game, and every reader of the game reads 0x3A2808, aiavoidance.cpp's copy of `krFiveHundred` (core/consts/movetime.h). So the game had no COMDAT of 500.
Ours was `g_k3A2808`, a `selectany` object in aituning.cpp that stood for that copy. It is gone, but neither form tried gives the game's address:

| form | 500 is read from | functions | K |
|---|---|---|---|
| krFiveHundred in all seven files (pk1b, f1) | trafficaudio.cpp's copy, 0x39C8DC; no COMDAT, the library keeps its own | 4256 of 4257: 0x16D420 has two loads the other way round | +0x18 |
| krFiveHundred in aiavoidance.cpp except AIAddSweptBox, the literal elsewhere (pk1c, f2; **in the sources now**) | a COMDAT `__real@43fa0000`, folded with the library's | 4257 of 4257 | +0x10 |

The harness shows neither the lost function (it matches there at all 64 symbol pads) nor the address. Next to try: the name also in vehiclesoundset.cpp, in intersection.cpp, in one file at a time.

## Mended

1. The `selectany` objects g_k3A2808, g_k3A2928 and g_k3A292C in aituning.cpp, and the macros `k500` and `k200`: gone. They were not the game's.
2. **100.0** (0x3A2928) is a constant of b3aicar.cpp itself, not a `selectany` of aituning.cpp.
3. **"F".** accountdetails.cpp wrote the gender letter as a 2-byte store of 'F'. It is `strcpy(gender, "F")`: the same code, and the text stays this file's. In the game "F" stands between two texts
   of this file (the TOSAC address, read at 0x90BF5, and "%4d%02d%02d", read at 0x8F729). In the link it leaves the library part.

## Not mended, and why

- **1.15.** 0x4A0C3, 0xF12B9 and 0x186FE0 of the game read the library's copy, so the game had one that was folded with it. Which of the two stays follows from an unstable sort of all .rdata COMDATs, dropped ones
  included. In a simulation the library's stayed in 2 to 20 of 40 runs, depending on the number of rows. Right in f1 and f2 without a reason we could name; it can go wrong again with any change.
- **"".** It needs a user in the program's first file (vectorconstructor.cpp), below its constants. An unused pointer (`static const char *s = "";`, like the PS2 version's kpcStatusMessage) puts it there but is **not** the
  game's form: four functions then load the first byte of `char b[N] = ""` instead of writing 0 (0x1B5EE0, 0x90BC0, 0xA6E50, 0xA5800; relink pk1a). Small programs (`build/agent_pk1/empt2.py`): only a function gives
  the place without that. The game's first file had one that is not in the game any more. Nothing says what it was, so none was written.
- **The four other texts.** Known gap by decision.
- Constants that 0x122500 keeps out of place: g_k3A69B4 (0.2) and g_k3A3408 (5000) stay because of its volatile reads; 25 other forms failed. g_k3B1B54, g_k3B16A4, g_k3B174C are in block P, without effect on K.

## Evidence for the other texts

Each one stands among the texts of one file of ours, so that file had it, in a function that was dropped or whose reading of it was expanded. No code of the game has one of them as an immediate.

| text | neighbours in S | what could have used it |
|---|---|---|
| "DUPL" 0x3B1644 | "%02d/%02d/%04d" (0x1BE2D5) and "SECS" (0x1BDDBC), buddyclient.cpp | BuddyAdminMessage 0x1BDDB0 reads SECS and TYPE and does nothing with them; EA's buddyclient.cpp compares TYPE with "DUPL" at 0x21FAD2. The strongest lead, but what followed is unknown |
| "CPAT" 0x3B1500 | "GTAG" (0x1BA875) and "BUDDY_SERVER" (0x1BA7A4), lobbyclient.cpp | a function between LogInToServer 0x1BA7E0 and GetBuddyServer 0x1BA780 |
| "l*" 0x3B1454 | "TEXT" (0x1BBA8A) and "ASYNC" (0x1BB2C1), lobbyclient.cpp | a function between 0x1BB1E0 and 0x1BB9F0 |
| "unknown" 0x3B167C | last of S, behind "%s%s%s" (0x1CC2A4) of audioengine.cpp | a file behind it in the link order; no candidate |

Dropped functions in the PS2 maps of these files: GtLobbyDirtySock.cpp SendGameResult, BuildGameFlags, SortGames, ConvertToString, LoadFromString; GtBuddiesPS2DirtySock.cpp AdminMessage, ChatMessage, FilterBuddies.

## Block S

Not accounted for. 1,562 of 1,820 objects are in order in f2 (1,560 in i91).

## Checks

- progress.py per file: aiavoidance 20/20, aituning 1/1, b3aicar 13/13, trafficaudio 16/16, vehiclesoundset 11/11, flowrecord 19/19, intersection 27/27, fe3d 8/8, carstatbars 7/7, accountdetails 10/10.
- Whole-program relink pk1c on i91's snapshot: 4257 of 4257, no function lost.
- fe3d.cpp needed a harness file, `harness/frontend/render/fe3d.tie.cpp`: 0xF31E0 is a load-order tie (config/ties.csv); the whole link has it right without the file.
- datacheck.py --report against ey_datacheck.log, with the final sources: the only other WRONG, WRONG? and ORDER rows are in pb4's render files (lensflare, streaks, trails).
- Not run: tools/fullbuild.py, so no SHA-1; placerun.py's placing of the new COMDAT of 500 at 0x3A2808 is untested.

