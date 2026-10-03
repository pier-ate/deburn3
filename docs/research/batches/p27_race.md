Batch p27_race report (Sonnet 5.5). Matched 5 / attempted 10 / assigned 10.

va | size | status | attempts | note
0x00168260 | 0x40 | MATCH | 3 | C_vt_003A94F8::OnMessage; switch with cases written LEAVE, UPDATE, ENTER (return in each); if-chains differ
0x00164200 | 0x193 | NONMATCHING | 9 | FlowEntryScore; original keeps score in XMM4 across calls, entry in ESI + e->m_car reloads, 16-aligned frame; ours takes e in ECX and spills score
0x001649E0 | 0x73 | MATCH | 1 | FlowResetWeights(rec) this=EDX
0x00163DF0 | 0x77 | MATCH | 2 | FlowMoveLeaf(pos=EAX, tree=EDI, node=ESI); explicit 4-line list insert (SListLink::InsertAfter writes [ecx+4] instead of [esi+0x18])
0x00164830 | 0x90 | NONMATCHING | 9 | FlowFastestEntry; original walks a pointer based at entry+0x40 (best = esi-0x40) and reloads car->kind for the 2nd test; rec in EDX
0x001654F0 | 0xb0 | NONMATCHING | 10 | CFlowEntryShot::StartShot; prologue/Select/NormaliseLook/13-dword call match; pos copy scheduling + 0x159E80 stand-in (pos arrives on stack, not EDX)
0x00164920 | 0xb4 | MATCH | 4 | CFlowRecord::Func_164920; `int best` (a pointer makes the compiler use cmov); real body replaces the stand-in in race_001.standins.cpp
0x001653A0 | 0xb7 | NONMATCHING | 8 | FlowScanEntries; only the first 4 lines differ (original loads g_raceFrameTime before the entry count)
0x00166C90 | 0xc4 | NONMATCHING | 8 | CFlowPartState::Func_166C90; inlined BlendKeys has a / b-a in XMM1/XMM0 swapped (same open issue as 0x163440), index-pair base, true/false tail layout
0x001673E0 | 0xc4 | MATCH | 1 | CPlayerFlow::Setup(index) this=ECX index=EAX: Init + part Init + ChangeState(0xBA38E6DC828A38A1)

New matching rules
- Switch with an empty case: write the labels in the order the blocks appear AND give every case its own return (0x168260): LEAVE: return; UPDATE: ...return; ENTER: ...return gives `sub eax,2/je end; dec; je; dec; jne`. The if-chain forms (3 tried) never produce the `sub eax,2` first test.
- cmov avoidance: "max over a counted loop with best pointer + best count" compiles to cmov when `best` is a pointer; keeping best as `int` (assigned `(int)this + off + i*stride`) gives the original branches (0x164920).
- A stand-in that must not clobber XMM: integer-only body, no g_fp() call, so LTCG keeps the caller's XMM values live across the call (0x1653A0: xmm5 zero shared across the 0x17E150 call). To get state=EAX, car=ECX: use state first, then `g_x <<= car` (shift count busies ECX).
- A local struct "view" (CFlowCarV/CFlowEntryV) in the .cpp reaches fields past the pad arrays of shared structs without editing headers.
- `#pragma inline_depth(0)` must come BEFORE the `// FUNCTION:` line (the harness reads the symbol name from the line after the annotation; a pragma in between gives "?0x194400@@: symbol not found").
- ChangeState(this, id, 0) (header inline) from a CPlayerFlow member reproduces `cmp [ebx+4],esi ... call [edx+0x10] ... call [edx+0x14]` exactly.
- `CVec4 pos; pos = x;` (assignment) = movaps; `CVec4 pos = x;` = four integer moves (confirmed 0x1654F0).
- A member's `this` arrives in ESI only if it is forwarded to a callee that takes it in ESI: the Select stand-in needs the matched body plus an Emit stand-in (this in ESI), not a bare g_fp() stand-in.

Split corrections
- 0x164200: function extends 0x164200-0x164393 (jump table at 0x164394, 7 entries); the start list has a false start at 0x164270 inside it (config/function_starts_vtable_agent.csv: remove 0x164270). The harness window stops there, so a MATCH there would be partial.

Merge items (shared headers; additions only)
- include/race/playerflow.h: CPlayerFlow::Setup(int index); // 0x1673E0 (this=ECX, index=EAX)
- include/race/flowrecord.h: CFlowPartState::Func_166C90(CKeyCtx *ctx); // 0x166C90 (this=EAX, ctx=ESI)
- include/race/flowrecord.h (end): struct CMatrix; struct CFlowEntryShot : CFlowEntry { void StartShot(CFlowPartState *part, CMatrix *out); }; // 0x1654F0 (this=EDI, ret 8)
- Free functions defined in src/race/race_001.cpp without header decls (declared in the harness driver): FlowResetWeights, FlowFastestEntry, FlowMoveLeaf, FlowScanEntries, FlowEntryScore (__stdcall).
- Field findings for the owners: CFlowEntry has floats +0x50,+0x54,+0x58,+0x5C and bytes +0x69,+0x6A (CFlowEntryV in race_001.cpp); CFlowRecord +0x1000 car*, +0x1008 float[10], +0x1040 float timer, +0x1048 bool. CFlowCar +0xBC speed, +0x210 bool, +0x215 signed char kind, +0x13F4 CRacer*, +0x2428 bool.
- Harness files: harness/race/race_001.standins.cpp lost the CFlowRecord::Func_164920 stand-in (now real) and gained BreakerAddHit, RacerAhead, CCamCtl::Select (copy of the matched body + Emit stand-in), NormaliseLook, FlowShotSetup and a pinned KeyLookup. harness/race/race_003.drv.cpp gained a FindState stand-in, a C_vt_003A94F8 dummy instance, the state table and counters.

Proposed config/symbols.csv rows
0x00163DF0,FlowMoveLeaf,func,"pos=EAX tree=EDI node=ESI caller-pop",matched,src/race/race_001.cpp,"sphere-tree leaf moved; detach+requeue when out of slack; placeholder name"
0x00164200,FlowEntryScore,func,"__stdcall float(e, rec stack) ret 4",nonmatching,src/race/race_001.cpp,"flow camera entry score; 0x164200-0x164393 (jump table 0x164394); placeholder name"
0x00164830,FlowFastestEntry,func,"rec=EDX caller-pop",nonmatching,src/race/race_001.cpp,"fastest eligible entry; placeholder name"
0x001649E0,FlowResetWeights,func,"rec=EDX caller-pop",matched,src/race/race_001.cpp,"zero ten weights and re-sum roots; placeholder name"
0x001653A0,FlowScanEntries,func,"rec=EDI t0=XMM0 dt=XMM1 returns count",nonmatching,src/race/race_001.cpp,"advance record timer, flag nearest entry, BreakerAddHit; placeholder name"
0x001654F0,CFlowEntryShot::StartShot,func,"this=EDI part+out stack ret 8",nonmatching,src/race/race_001.cpp,"Select, normalise look, 0x159E80 shot setup; placeholder name"
0x00164920,CFlowRecord::Func_164920,func,"this=ECX caller-pop",matched,src/race/race_001.cpp,"node with most children of ten at +0x60 stride 0x40"
0x00166C90,CFlowPartState::Func_166C90,func,"this=EAX ctx=ESI",nonmatching,src/race/race_001.cpp,"true while car is not >3 above key point; placeholder name"
0x001673E0,CPlayerFlow::Setup,func,"this=ECX index=EAX",matched,src/race/race_003.cpp,"state machine init + part init + default state; placeholder name"
0x00168260,C_vt_003A94F8::OnMessage,func,thiscall,matched,src/race/race_003.cpp,"slot 0; ENTER stores prev id at +0x18; UPDATE runs flow camera when g_47A100 is 2 or 3"
0x0017E150,BreakerAddHit,func,"state=EAX car=ECX",guess,,"callee of 0x1653A0 (src/fx/fx_002.cpp, not decompiled)"
0x001942F0,RacerAhead,func,"b=EDI a=ESI returns AL",guess,,"CRaceProgress comparison used by 0x164200; placeholder name"
0x00159E80,FlowShotSetup,func,"ECX=1 EDX=pos XMM0=fov + 13 stack dwords ret 0x34",guess,,"flow camera shot setup; placeholder name"
0x0047A100,g_47A100,data,,guess,src/race/race_003.cpp,"camera mode: 2/3 = flow camera runs"

Context pack corrections / gaps
- Callees 0x159E80 and 0x1942F0 had no decl/stand-in and no parameter meaning; the 13 stack dwords + ECX/EDX/XMM0 had to be read from the call site by hand.
- The pack's struct guess for 0x163df0 named CFlowPartState/CPlacement; the real types are SSphereNode (esi) and a CVec4 (eax).
- CFlowEntry/CFlowCar fields (+0x50..+0x5C, +0x69/+0x6A, car +0xBC/+0x215/+0x13F4/+0x2428) are behind pad arrays in the shared header; the pack showed offsets but no names.
- harness/score/lapdistance.standins.h does not pin this=ECX, so the LapProgress COMDAT took this in EDX; the score.drv shift-pin LapDistance stand-in gives ECX (the pack does not say which to use).
- The pack gave no XMM liveness for callees (0x17310, 0x1942F0, 0x194400): needed to know the original keeps XMM4/XMM5 across them.
