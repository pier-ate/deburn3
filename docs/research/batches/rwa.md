# rwa: second reading of RenderWare's core and Xbox driver (rv16)

33 files read whole: **30 HOLDS, 3 FIXED, 0 OPEN** (evidence in `build/coord/second_rwa.json`). Comments only; `tools/commentcheck.py` shows no row for `renderware`, and
all credits are unchanged. No false statement was found in what rv16 added or corrected, except the default formats below.

## FIXED

| File | Was | Is, and the proof |
|---|---|---|
| driver/xbox/xbraster.c:404 | without a format: "the display's, or 8888" | a camera texture gets neither: 565 or 888, by the depth of the display's z buffer (0x1DC49B to 0x1DC4E0). The game's own frame target is such a raster (graphicsmgr.cpp:248, flags 0x85) |
| src/baframe.c:175 | the children's root "still points to this hierarchy's" | their root is always the destroyed frame itself: RwFrameRemoveChild (baframe.c:162) makes it the root of its own tree first, and RwFrameDestroy then frees it |
| driver/xbox/xbdevice.c:735 | "what the 8 means is not known" | probably asks for the platform, 8 being the Xbox: a 16 bit number, as in RenderWare's streams of textures (general knowledge, not proven here). Nothing in the game makes the request |

## HOLDS

All others: badevice, batypehf, babbox, basync, baraster, baimras, bacamera; the 14 of `plcore/`; osintf; xbcache, xbrendst; the six headers. Points where a mistake was likely:

- bafsys.c, "the game **then** puts its own in their place": the order in time is right. The engine starts in CB3Game::Init (0x15C4C), the functions go in at the first LoadStep (0x21801).
- baerr.c, "nobody reads it": the module's offset 0x41AC64 is named only in _rwErrorOpen and RwErrorSet. bavector.c: 0x41AAD0 only in RwV3dTransformPoints and _rwVectorOpen.
- rwstream.h, "nobody calls": every caller of read, write and skip ends in a callback that is only registered, or in the table of standard functions.
- batypehf.c, ReleaseFrame "for an object that is being destroyed": true for all four callers; the evidence had left out the lights.

## Possible mistakes of the original, checked in the disassembly

| Address | Verdict | Proof; can the game get there? |
|---|---|---|
| 0x1DE190 getStandards | CONFIRMED | 0x1DE3A1 compares the number of functions with the constant 1 (the first entry's number) for every entry. No: the only call (0x1DE611) passes on 29, and all 27 numbers are below that |
| 0x1DC3C0 _rwXbRasterSetFormat | CONFIRMED | z buffer 0x1DC640, camera 0x1DC5D6: error 0x8000000D, then the common end 0x1DC663 returns 1. No: the game's four calls of RwRasterCreate give no format (flags 0x85, 1, 2, 1) |
| 0x1F56C0 audio's GraphicsStart | CONFIRMED | 0x1F56E7 stores 1 in the local whose address goes to RwEngineOpen; openDevice (0x1DD4F0) takes it for a pointer to a display mode and would read address 1. No: the game opens the audio with "graphics started" (b3xboxfx.cpp:30), so 0x1F56C8 jumps over it |

New, not in original-bugs.md, read in the code:

| Address | What happens |
|---|---|
| 0x1DC700 releaseTexture | takes the textures of all four stages from D3D, but tells neither the flush's list (0x41AA34) nor the state cache (0x41AA9C). If another raster was set in stage 0, setting it again does nothing and it is missing; a new texture at the same address can count as set already. The game does not get there: it makes no textures through RenderWare |

## Rename wishes

| Old | New | Verdict |
|---|---|---|
| RwEngineFunc_1DD310, _1ED200, _1DADC0, _1DAE20 | RwFrameSetStaticPluginsSize, RpWorldPluginAttach, RwEngineClose, RwEngineTerm | AGREE. With them: symbols.csv 4439-4444 (its guesses for the last two are wrong), harness/render/graphicsmgr.rw.nogl.cpp, and four `/alternatename` lines in port/rw/names.cpp become superfluous |
| CACHEDADDRESS (xbmemory.c) | PROGRAMADDRESS | better VIRTUALADDRESS: the usual opposite of PHYSICALADDRESS, the macro beside it |
