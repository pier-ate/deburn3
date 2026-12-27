# Matching notes: src/debug/debug_r519.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

CB3World, the object at 0x0060EA00: construction, loading, the race's start and update (0x1A98F0-0x1AB5F0; B3World.cpp on the PS2).
Part of entitymgr.cpp until q22x (row 519 of config/xcu/row_functions.csv).

## 0x001A9930 SEntityLayout::SEntityLayout

q30x: the cars' virtual functions, written out (vehicle/cartables.h says why).

## 0x001A9C50 CB3World::Construct

FUNCTION: 0x001a9c50 ?Construct@CB3World@@QAEXXZ (h13v 203 -> 0: the harness links the real d3d8ltcg.lib (203 -> 81); `late`, `track` and `snap` are named sub-object pointers, which keeps their stores in source order; ResetAIDriver takes the car's index and ignores it, which keeps the loop counters the game counts up although nothing reads them (17 -> 0). Before:frame 0x24 vs ours 0x14 and zero-register homes: the game keeps two zero registers (ESI before the ResetAll call, EDI after it, the loop counters on the stack) where ours reuses ESI/EDI and keeps the counters in registers; ours also schedules the 0x12b258/0x12b25c zero stores before the 0x12b164/0x12b250 stores; the game inlines D3DDevice_CreateVertexBuffer2 (XMemAlloc at 0x1A9F98) where the harness stands it in as a call; tried: 1 compile only, written from the disassembly)

## 0x001AA100 EntityMgr_LoadStep

FUNCTION: 0x001aa100 ?EntityMgr_LoadStep@@YG_NPAVCB3World@@@Z (h18v 6 -> MATCH)
h15v: the player count and table are g_netSession's members (0x1AA1C0, 0x1AA1D2); as globals of their own they scored 103 in the
whole-program link, where a store through a player pointer could not change the count. Now 6 there too.
h13v 368 -> 6: the track test (0x12B790) written out at each use, not a bool local; Start(true) / Start(false) in
two arms; the five -1 -> 0 fields one by one; SetViewName expanded; the peak and busy fields of the 0x3C8E8 counter
through pointers. Left: the last-value store (0x3C8F0) one row early (41 orders tried) and address-only rows.
Callee stand-ins: harness/debug/entitymgr.prepare.cpp. esc163: entry pushes now as the game's (all four before the
g_feFlag test) with both alignment halves: CONV_ALIGN_NEED() here AND the aligned driver caller FrameStepAligned
(game caller 0x165F0 is ALIGNED); either alone stays 377. EntityMgr_ComputeBounds is realign16, not W, so it does
not make this NEED. The two 0x12B790 tests as one CgsID (64-bit) compare give the game's `mov [790]; or [794]`
order: 377 -> 368.

h18v: the last value is stored in each arm; the game's one store sits between the compare and the branch

## 0x001AA720 CB3World::Update

FUNCTION: 0x001aa720 ?Update@CB3World@@ (h13v 181 -> MATCH: `bool paused = a || b; if (paused) .. else ..` lays the paused block first, where `if (a || b)` and its inverse both lay it second; TouchPads expanded twice; the callee stand-ins have the game's conventions (entitymgr.updcallees.cpp), CEnvironment::Update this=EBX. History: p561 promoted draft from the disassembly; esc163: CONV_ALIGN_NEED() here + the aligned driver caller UpdateCurrentAligned (game caller 0x17060 pads) = the game's entry pushes (235 -> 224; either half alone 235); GetPads / CEnvironment::Update / CTexAnimator::Update stand-ins (harness/debug/entitymgr.update.cpp, were undefined externals) 224 -> 203; pointer-walk pad loop 183; 64-bit `!Field<__int64>(0x12B790)` test gives the game's `mov edx,[790]; or edx,[794]` (an int `a | b` loads 794 first in either order) 181. Left: this in EBX (game EBP) because the CEnvironment::Update stand-in takes ESI (game EBX: two live volatiles did not move it); the game unrolls the 2-player pad loop (AL = 0 then 1; an inline helper called twice gives that shape but scores 191) and lays the paused block first (an inverted `if` compiles the same); best score 181)

## 0x001AA990 EntityMgr_Release

The effects let go of the track's textures: 0x5B93A4.. are fields of g_effectsManager, not ten numbers of their own (q34x).

## 0x001AABD0 EntityMgr_ResetEffects

`for (int i = 0; i < 6; i++) {`
(p8x)

`#pragma inline_depth(0)`
the game calls the library's function here (0x1AABD0 159 -> 0 with d3d8ltcg.lib linked)

## 0x001AB560 EntityMgr_RetireLate

q17x: the file's start-up entry 0x2CB2E0: `mov esi, &g_world; call 0x1A9930`. g_world's class has no constructor here, so
it is run in place. (The PC port runs it in port/platform/xcu.cpp.)
