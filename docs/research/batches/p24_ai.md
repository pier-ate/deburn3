Batch p24_ai report (Sonnet). 10 assigned, 10 attempted, 5 MATCH (harness evidence only), 5 NONMATCHING.

va         | size  | status      | attempts | note
0x0016C450 | 0x54  | MATCH       | 1 | CB3AIAvoidance::Update (src/ai/ai_014.cpp)
0x0016C3B0 | 0x9c  | MATCH       | 1 | CB3AIAvoidance::Prepare
0x001705F0 | 0xa6  | NONMATCHING | 8 | ResetAIDriver(C_vt_003B1204*): body matches except `mov eax,esi` (ResetModelState arg) is scheduled after 4 stores instead of before all 9
0x0016D200 | 0xe1  | MATCH       | 2 | CB3AIAvoidanceMap::Prepare (needed `scaled = clamp*32767; (short)(scaled*0.002f)` as two statements, else the constants fold)
0x00169390 | 0x100 | MATCH       | 6 | EnterCrash(flow=EAX, state=EDI) free function (src/ai/C_vt_003A94F4.cpp)
0x0016EB60 | 0x104 | NONMATCHING | 8+ | AddTrafficCars: slot hoisting (&m_racer->m_slot) and lead->m_route CSE differ
0x0016EA40 | 0x11d | MATCH       | 4 | CB3AIAvoidanceMap::CheckTraffic
0x0016D2F0 | 0x12a | NONMATCHING | 6 | Update(bool): everything matches except the racer back-pointer register (game: ECX plus a dead add eax,0x10d0; ours: EAX). Calls, the stack flag, EBX this for the callee all reproduce
0x00170100 | 0x159 | NONMATCHING | 8+ | CalculateCarCoverage: multiply chains scheduled interleaved, scale reloaded instead of kept in XMM2; convention (this=ESI) reproduced
0x0016FB50 | 0x180 | NONMATCHING | 8 | CalcRiskOfPosition: seg arrives in EAX (copied to EDI) in ours, directly in EDI in the game; rest of the structure (xmm4 zero, out-of-line Normalise/Max/Min, inline Abs/Dot) reproduced

Counts: 5 MATCH / 10 attempted / 10 assigned (MATCH: 0x16C450, 0x16C3B0, 0x16D200, 0x169390, 0x16EA40).
progress.py ai_014: 4/9; progress.py C_vt_003A94F4: 1/1.
Retry budget note: 0x16EB60 and 0x170100 went somewhat past 8 compile/compare runs because variants.py batches counted as one tool call each; no further work was done after annotating.

NEW MATCHING RULES / FINDINGS
- A stand-in's `this` arrives directly in EBX only if two longer-lived locals (used more than `this` after calls) take ESI/EDI: `int a=g_x,b=g_sh; g_fp(); m_a=(float)a; g_s=b; g_fp(); m_b=(float)(a+b); g_s=a; g_s=b;` (0x170260 stand-in). Inline __asm xor esi/edi did NOT do it (this stayed ECX, then copied to EBX).
- A stand-in's `this` in EDI: a local with more uses than `this` takes ESI (0x16EC70 stand-in), as RULES recipe 5.
- A stand-in that calls g_fp() makes its callers lose every XMM register (zero constants get rematerialised); to keep xmm4 live across LTCG stand-ins use harness/common/xmmparam.h XmmBusy4() instead of g_fp() in the float-returning lane stand-ins (original 0x1742F0/0x175390/0x174880 clobber xmm0-3 only).
- An LTCG-visible naked `_ftol2` stand-in that does not touch ECX makes callers keep `this` in ECX across the call; add `xor ecx,ecx` so callers use a callee-saved register (0x170100: this=ESI).
- `#pragma inline_depth(0)` also stops __forceinline helpers and Vec4Sub: to keep Abs/Dot inline but call Normalise/Min/Max out of line (0x16FB50), hand-expand Abs (asm fld/fabs/fstp on a local) and Dot (intrinsics) inside the region. Write Min(Max(x,0),255) (two calls); Clamp(int,int,int) is a third out-of-line function (0x13B80).
- ClampF(500,-500,500)*32767 then *0.002 must be two statements (else the constants fold); the table-clear loop matches as a __forceinline helper shared by Prepare and Update. A local `bool blind=false` that is only conditionally set stays in a stack slot in Update (matches the game's [esp+0xf]) with no extra effort.
- A bool passed to a callee stack param straight from a member load (`o->m_18fa`, no local) is pushed as `push ecx` without zero-extension; a local `bool human = ...` made the compiler spill it to the stack.
- A `const CVec4 &` stack param bound to a temporary `CVec4(src.v)` makes the movaps store land after the first argument push (0x16EA40); a named local passed by pointer stores it early (0x16EB60).
- Using `m_racer` directly in the comparisons (no local `me`) fixes which of the two racer pointers lands in EAX vs ECX (CheckTraffic).
- Seeding a local CRandom then `Int() % 12` (0x169390): write `rnd.a=~lo; rnd.b=lo;` BEFORE the unrelated store `self->m_racer=...` and call `rnd.Int()` after it. A harness caller must pass a non-constant state pointer for it to arrive in EDI. `__declspec(align(8)) LARGE_INTEGER` gives the original `and esp,-8` frame.
- A __fastcall member declaration + PIN_METHOD reproduces `this=ECX, int channel=EDX, three stack args, ret 0xC` (GetChannelRisk 0x16FCD0).

STRUCTURE FINDINGS
- CB3AIAvoidance (embedded at CAIPlanner+0x2B0; aiplanner.h calls it CAILanePicker) derives from CB3AIAvoidanceMap (base at offset 0, size 0x460, 16-byte aligned); the map's +0x454 is the racer, the avoidance's own +0x4A4 is the same racer pointer.
- Racer objects are car objects: world matrix at +0x10 (row 3 = position, so +0x44 = y), collision body pointer at +0x50 (box at body+0xE80), progress at +0x10D0.
- CPlayerFlow+0xA80 is a pointer to another CPlayerFlow; +0xA84..+0xAA4 is an inlined CFlowTimer::Start (f164, f168, i170, i174, i180, mode) at m_timer+0x164..+0x184.
- 0x1705F0 is called with this=ESI as a reset of a C_vt_003B1204 (AI driver); it sets pointer links driver/planner (+0x1A04/+0x1A08, +0x2150..+0x2158, +0x2160/+0x2164, +0x21A0).
- 0x16FB50 params (from the PS2 sig): this=ESI, lane=EBX (CAISegHolder*), seg=EDI (unsigned short), pos on the stack (const CVec4*), three float* out params; returns m_a[idx] (movsx).

SPLIT CORRECTIONS
- 0x00169390 is in the TU 0x168FC0-0x169490 as listed (C_vt_003A94F4); 0x168FC0 is a CState::OnMessage switch (ret 0x10), not in this batch.
- 0x1705F0 (0xa6 bytes) is the AI driver reset (C_vt_003B1204 family); it sits at the end of ai_014 per tu_split (0x16C370-0x1706A0) but is probably a function of the driver TU that starts at 0x1706A0 (address 0x1705F0 is a plain function, not a vtable slot). Consider moving the boundary to 0x1705F0.

MERGE ITEMS (header owners)
- NEW headers (mine, add-only): include/ai/aiavoidance.h (CB3AIAvoidanceMap, CB3AIAvoidance, CAIAvoidRacer, CAIAvoidProgress, AILaneLength/AILanePoint/AILaneRight, g_aiRiskScale, g_aiNearCarIds/g_aiNearCarCount, ResetAIDriver), include/ai/C_vt_003A94F4.h.
- include/ai/aiplanner.h: CAILanePicker (+0x2B0) is really CB3AIAvoidance (aiavoidance.h). Replace CAILanePicker by CB3AIAvoidance (Init() is Prepare(), this=ECX; Update(), this=EAX) so ai_005's m_lanes uses the real class; the ai_005 driver stand-in CAILanePicker::Init then moves to CB3AIAvoidance::Prepare.
- game/racers.h CRacer / ai/aigaps.h CAIRacerView / ai/aibehaviour.h CAIOwner / my CAIAvoidRacer overlap: unify (fields at +0x10 matrix, +0x50 body, +0x10DC time, +0x1198, +0x134C, +0x15DC, +0x1654, +0x18C4, +0x18C8, +0x18FA, +0x1920, +0x19BC, +0x1AF0, +0x1B00, +0x1BB8, +0x2440, +0x2444, +0x2448, +0x27D8).
- include/race/playerflow.h: CPlayerFlow +0x408/0x448/0x488 (bytes), +0xA80 (CPlayerFlow* partner), +0xA84..+0xAA4 (timer start block) are unnamed there.
- include/ai/aidriver.h: C_vt_003B1204 could take ResetAIDriver (0x1705F0) as a member; it is a free function in aiavoidance.h for now.
- Globals to be declared by their owners: g_ai3F72C4/C8/CC/D0/D4 (ints starting at -1; declared extern only in src/ai/ai_014.cpp, defined in harness/ai/ai_014.drv.cpp), g_aiNearCarIds, g_aiNearCarCount, g_aiRiskScale (declared in aiavoidance.h).
- When the full ltcgfull link includes ai_005 and ai_014 both: CAILanePicker::Init/Update vs CB3AIAvoidance::Prepare/Update are the same functions; ai_005 still references CAILanePicker::Init (undefined in src), resolved by the aiplanner.h change above.

PROPOSED config/symbols.csv ROWS
0x0016EB60,CB3AIAvoidanceMap::AddTrafficCars,func,custom(eax),low,p24_ai,adds near traffic cars as boxes (kind 4) via AddBox; placeholder name
0x0016E5E0,CB3AIAvoidanceMap::AddBox,func,custom(esi stack6) ret 0x18,low,p24_ai,"(matrix,vel,flag,1/0,kind,box); not decompiled; placeholder"
0x001705F0,ResetAIDriver,func,custom(esi),medium,p24_ai,resets AI driver links and calls AIResetShared/ResetModelState; callers 0x1A9EC0 0x1A9F00
0x00169390,EnterCrash,func,custom(flow=eax state=edi),medium,p24_ai,C_vt_003A94F4 state 0 helper; picks random camera variant and starts partner flow substate 10
0x001742F0,AILaneLength,func,custom(from=eax lane+to stack) ret 8,low,p24_ai,float result XMM0; not decompiled; placeholder
0x00175390,AILanePoint,func,custom(seg=eax lane=ecx side+out stack) ret 8,low,p24_ai,not decompiled; placeholder
0x00174880,AILaneRight,func,custom(lane=ecx seg+out stack) ret 8,low,p24_ai,cross(up; tangent) via 0x174740; placeholder
0x005A96EC,g_aiRiskScale,data,,low,p24_ai,.data float used by CalculateCarCoverage and CalcRiskOfPosition (0 in the file; set at runtime)
0x006499F8,g_aiNearCarIds,data,,low,p24_ai,unsigned char[6][25] near traffic car indices per racer slot
0x00649B36,g_aiNearCarCount,data,,low,p24_ai,unsigned char[6] counts for g_aiNearCarIds
0x003F72C4,g_ai3F72C4,data,,low,p24_ai,int starting at -1; reset to 0 by ResetAIDriver
0x003F72C8,g_ai3F72C8,data,,low,p24_ai,int starting at -1; reset to 0 by ResetAIDriver
0x003F72CC,g_ai3F72CC,data,,low,p24_ai,int starting at -1; reset to 0 by ResetAIDriver
0x003F72D0,g_ai3F72D0,data,,low,p24_ai,int starting at -1; reset to 0 by ResetAIDriver
0x003F72D4,g_ai3F72D4,data,,low,p24_ai,int starting at -1; reset to 0 by ResetAIDriver

CTXPACK GAPS (things I had to search for or that the pack got wrong)
- 0x16FB50: the ushort / lane / this register roles were not derivable from the pack; taken from the PS2 sig in symbols.csv (CalcRiskOfPosition(const CB3AILane*, ushort, CGtV3d, float* x3)).
- ctxpack named 0x1705F0 "ResetModelState" (collision with its callee 0x18D020); its real role is the AI driver reset, and the "already declared" hit (vehiclemodel.h:86) is the callee.
- The pack did not say the racer fields are reached through CAIRacerBack (aigaps.h) and CTrafficBody (trafficcar.h); found by grep. The class hierarchy CB3AIAvoidance : CB3AIAvoidanceMap had to be derived from field offsets and the callers' `mov eax,esi`.
- 0x169390: the caller context (0x168FC0 is a CState::OnMessage switch, ret 0x10, this=ECX copied to EDI) was only visible by disassembling the caller. The pack's "run:" line is fine, but it does not say harness.py reads `// FUNCTION:` lines from src (a first driver without CFlowState method bodies failed with unresolved vtable symbols).
- The "alignment" hint said mode=ALIGNED / `and esp,-16` and named ALIGN_NEED() for callees; in practice no ALIGN_NEED() was needed in any stand-in (natural CVec4 locals reproduced the frames), so that hint can be softened.
- The pack's conventions for 0x16E5E0/0x1742F0/0x175390/0x174880 ("?" names) had no hint that the first arg is a ushort passed both in EAX and again on the stack (0x1742F0 takes (from=EAX, lane, to)).
