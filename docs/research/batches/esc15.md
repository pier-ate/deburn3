esc15: callee stand-ins whose LTCG register convention the harness couldn't reproduce
=====================================================================================

Baseline: build/progress.json (2026-10-04 18:44), compared per TU with filtered progress.py runs at the end.
No match lost in any touched TU (trafficmodels, vehicle_009, crashprops, gamemodes_007, C_vt_003ABE6C,
cg1/movie/*, widgets_006, C_vt_003AB500).

TARGETS
va        | TU                                   | status         | attempts | note
0x1C8DA0  | cg1/movie/movie_003                  | MATCH          | 2 | the real d3d8ltcg.lib linked into the harness gives BlockUntilNotBusy/IsBusy the resource in ECX. The body also had to drop the WaitForResource(res) helper: the game re-reads m_surfaces[i] for each call
0x1C9200  | cg1/movie/moviectl                   | MATCH          | 2 | real d3d8ltcg + xgraphicsltcg + xmv libs; 0x34FA80 takes its parent in EDI as in the game. moviectl.d3d.cpp stand-ins are now under #if 0
0x1C8E20  | cg1/movie/movie_004 (bonus)          | MATCH          | 1 | real d3d8ltcg.lib (D3DResource_Register inlines as in the game)
0x1C92C0  | cg1/movie/moviectl (bonus)           | NONMATCHING    | 1 | this now arrives in EDI as in the game; left: the game keeps the constant 2 in EBX
0x1A3970  | world/trafficmodels                  | MATCH          | 2 | RestartDriver 0x111680 stand-in uses the EBX recipe (mgr=EAX, car=EBX direct); the if/else branch order was also swapped (game: if (frozen) QueueRemoved else QueuePending)
0x10DCA0  | vehicle/crashprops                   | MATCH          | 6 | 0x10DD20 stand-in uses the EBX recipe. HarnessEntry's CVec4 temporaries moved into a noinline helper. CONV_STACK(car) added. Register params reordered: (table, car, slot, zeroB, zeroA) [include/gamemodes/modes007.h + gamemodes_007 call sites + the stand-in in its driver changed too; gamemodes_007 still 38/44 with the same set]
0x18BF70  | vehicle/vehicle_009                  | NONMATCHING    | 5 | the Fx1/Fx2 stand-ins were INLINED into the target (they are now noinline). The Fx1 EBX recipe gives EBX, but this function holds CVec4 locals, and a 16-class caller re-homes the callee's EBX param on the stack (e43). The game does not do that here; unexplained
0x6B5B0   | frontend/flow/flow_014               | not-attempted  | 0 | not a stand-in problem. LoadStage 0x2D5B0 is the real src body: the game computes `g_race.current + 8` once (`add ecx,8`) and indexes from it, which frees EDX for this. A body (folding) issue in gamedata.cpp
0x2D510   | track/gamedata                       | not-attempted  | 0 | same LoadStage body issue
0x503E0   | hud/hud_004                          | NONMATCHING    | 1 | the IntToWStr stand-in (hud_standins.h) is already convention-shaped; the remaining diff is body allocation/scheduling in the distance computation, not a convention
0xE2A60   | frontend/widgets/widgets_006         | NONMATCHING    | 1 | conventions now right (fe_setimage.h fixed SetImage earlier; `which` in ESI). Left: XMM scheduling of the pos/size stores. Annotation refreshed
0xE2880   | frontend/widgets/widgets_006         | NONMATCHING    | 1 | SetImage convention right; left: the game passes `list` in EAX, the build loads it from the stack (probably R7d caller context). Annotation refreshed
0xE6C40   | frontend/widgets/C_vt_003AB500       | NONMATCHING    | 1 | the annotation's register facts were wrong. Corrected: 0xE3F20 this=EDI/index=EDX; 0xE41A0 this=EDX/index=ECX/scale XMM2; 0xE4340 this=EDX/index=ECX/spr=EBX/XMM2; the target takes this=ECX, type=EAX, index=ESI, spr=EBX. The stand-ins are inlined into the target; with noinline + fastcall-first they went to the stack. Reverted, open
0xE5B10   | frontend/widgets/C_vt_003AB500       | NONMATCHING    | 0 | as 0xE6C40
0xB8690   | frontend/widgets/widgets_002         | not-attempted  | 0 | budget
0x4D8B0   | render/C_vt_003AB368                 | not-attempted  | 0 | budget (MoveSprite 0x487A0 is this=stack spr=EAX to=ECX from=EDX: pins + first-use order)
0x4D940   | render/C_vt_003AB368                 | not-attempted  | 0 | budget
0x19D360  | world/worldstream                    | not-attempted  | 0 | budget
0x1AE340  | debug/entitymgr (stretch)            | not-attempted  | 0 | budget; the ESI/EDI-direct recipes below (e42 B1-B4) are what its callee stubs need

Counts: 4 assigned targets matched (0x1C8DA0, 0x1C9200, 0x1A3970, 0x10DCA0), plus 0x1C8E20 as a bonus = 5 new
MATCHes. Assigned: 17 (+1 stretch); attempted: 11.

NEW RULES / RECIPES (docs/research/ltcg-conventions.md stand-in table + target recipes + open questions; RULES.md 5, 16-18)
1. Lone pointer/`this` in EBX directly (e42 A5/A6/E2, research/phase4/conventions/e42_forcereg.cpp): use it after an
   opaque call and twice after a loop, NEVER inside the loop; the loop holds two int locals (pointer + counter, int
   stores; a byte store `*p=(char)n` puts the counter in EBX/BL). Using `this` inside the loop gives it EDI (A1).
   `__asm xor esi/edi` doesn't work (asm sends params to the stack).
2. 16-class callers re-home EBX parameters (e43_ebxaligned.cpp P0-P8): when the direct caller holds a __m128/CVec4
   (live or dead), the callee's would-be-EBX parameter goes to the stack (`push ebx; mov ebx,[esp+N]`). This holds
   whether or not the callee is NEED, has its own and esp,-16, or is called in a loop. EDI params are unaffected,
   and an 8-class (double) caller leaves EBX alone. Counter-example in the game: 0x18BF70 -> 0x17CBB0, open.
3. ESI direct: lone param used twice after a call (e42 B1). EDI direct: add a loop local (takes ESI, B2) or a
   later-declared long-lived param (B3).
4. this=EDX / index=ECX: first statement `FSink(index, (int)this)` with an address-taken __fastcall (e42 C1/C2).
   Reused later, both move to ESI/EDI and are copied (C3).
5. EAX for a non-first param: CONV_STACK the earlier ones, then use it first (e42 D2). A shift-count or fastcall-ECX
   first use of the earlier param is not enough: the later param went to the stack (D1, D3).
6. Register parameters may sit anywhere in the declaration (the callers' pushes fix only the order of the stack
   ones); reorder them to fix swapped callee-saved homes (R3 reverse-declaration order). This resolves the
   "tie between homes" open question for 0x10DCA0. FindSound 0x1C9E50 is probably the same.
7. CIL XDK libraries: link the real lib instead of stand-ins. In the driver:
   `// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xmv.lib xboxkrnl.lib /FORCE:UNRESOLVED`
   (no harness.py change needed: HARNESS-LINK already passes linker args, and LIB is set by tools/xdk.py).
   /FORCE:UNRESOLVED covers XMemAlloc, XMemFree, sprintf and _vsnprintf. The real non-LTCG xmv.lib is also better
   than its stand-ins.
8. Stand-ins for out-of-line game callees need `__declspec(noinline)`: vehicle_009's Fx1/Fx2 and AB500's
   SetRow* were silently inlined into the target (no symbol in case.map).

FILES CHANGED
src: cg1/movie/movie_003.cpp, cg1/movie/moviectl.cpp (annotations), cg1/movie/movie_004.cpp (annotation),
     world/trafficmodels.cpp (branch order, annotation), vehicle/crashprops.cpp (param order, CONV_STACK(car),
     #include core/conv.h), gamemodes/gamemodes_007.cpp (2 call sites), vehicle/vehicle_009.cpp,
     frontend/widgets/widgets_006.cpp and C_vt_003AB500.cpp (annotations only)
include: gamemodes/modes007.h (Func_10DCA0 parameter order; includers re-run: gamemodes_007 38/44, C_vt_003ABE6C 2/3,
     crashprops 5/5, all unchanged or better)
harness: cg1/movie/movie_003.drv.cpp, movie_004.drv.cpp, moviectl.drv.cpp (HARNESS-LINK), moviectl.d3d.cpp (#if 0),
     world/trafficmodels.drv.cpp, vehicle/crashprops.drv.cpp, vehicle/vehicle_009.drv.cpp, gamemodes/gamemodes_007.drv.cpp
research: research/phase4/conventions/e42_forcereg.cpp, e43_ebxaligned.cpp
docs: docs/research/ltcg-conventions.md, docs/RULES.md

SPLIT CORRECTIONS: none.

MERGE ITEMS
- harness/cg1/movie/d3dstub.h / d3drelease.h: candidates for retirement. movie_003/004/moviectl no longer use them;
  movie_006 still does (it matches, so it was left alone).
- RULES.md item 12 (forceinline d3d stand-ins) is superseded by item 17 wherever the real lib links cleanly.

SYMBOLS (updates to existing rows, not new addresses)
0x0010DCA0,Func_10DCA0,function,custom(table/car/slot stack; zeroB=EDI zeroA=ESI; ret 0xC),medium,esc15,"src/vehicle/crashprops.cpp; declared (table, car, slot, zeroB, zeroA)"
0x00111680,RestartDriver,function,custom(mgr=EAX car=EBX),low,esc15,"traffic driver restart (stand-in in harness/world/trafficmodels.drv.cpp)"
