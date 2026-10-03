p1_dbg report: src/debug/entitymgr.cpp (tu 517). 9/12 MATCH (harness evidence only).
Files: src/debug/entitymgr.cpp, harness/debug/entitymgr.drv.cpp, harness/debug/entitymgr.standins.cpp, include/debug/entitymgr.h (additions).

va | size | status | attempts | note
0x001A98D0 | 0x1c | MATCH | 1 | SVehicleFlags::Func_1A98D0 (slot 5 of the vehicle vtables, this=ECX, int return)
0x001AAEE0 | 0x1d | MATCH | 1 | CompareByFloat4 cdecl sort callback (descending by float at +4)
0x001A98F0 | 0x31 | MATCH | 1 | EntityMgr_SetName(mgr=EAX, src=ECX): 15-wchar copy into mgr+0x1984
0x001AE2F0 | 0x48 | MATCH | 3 | CEntityMgr::BeginReplayFrame; callee 0x1AE340 stand-in needs flag=EBX (int param + inline asm xor esi/edi)
0x001AE2A0 | 0x49 | NONMATCHING | 8 | flag from [g_graphicsManager+0x50]!=0: we emit setne/movzx and hoist the stored 1 into dl; original branches (xor ebx/mov ebx,1) and stores imm 1
0x001AB5F0 | 0x56 | MATCH | 1 | EntityMgr_ClearBuffers(buf=EDX); two memsets of 0x2A0 dwords; returns true
0x001AA920 | 0x68 | MATCH | 2 | EntityMgr_Clock(mgr=ESI); CRaceClock::Update stand-in must be PIN_METHOD (this=ECX)
0x001AD4A0 | 0x6b | MATCH | 4 | WorldSectionAt; needs `int i = first` copy of the loop var and `int slot` declared outside the do-while (gives i=EDI, slot=ESI); BlockContains stand-in = copy of real body
0x001AB560 | 0x83 | MATCH | 2 | EntityMgr_RetireLate(mgr=EDI): `float limit = 1800; if (g_fe_5A3759) limit = 2400;` (ternary gives inverted branch); CRacer::Retire stand-in needs CONV_STACK(reason)
0x001AE200 | 0x91 | NONMATCHING | 7 | only `lea edi` vs `push 0x7397b0` order before CMeshGroupList::Render differs (2 lines); all else equal
0x001AAE30 | 0xa2 | MATCH | 3 | EntityMgr_SetTrack (stdcall, CgsID by value); `bool v; if (Find<0) v=true; else v=tbl[Find+0x80]!=0; store v` (ternary / early-return / || variants all differ)
0x001A9930 | 0xb6 | NONMATCHING | 7 | SEntityLayout ctor (this=ESI, returns this). Layout struct with CEntTypeE (ctor calls 0x1A99F0, p=EBX), A, B x2, C x5, D x5 matches calling shape and the E call; differs: original stores each vptr imm (we CSE the B vtable into eax) and unrolls the C/D array chains differently (original has a trailing add after the 4th C store and a 4th add before the 5th D store)

New matching rules
- Initialiser-only constructor of a big object (several `mov [esi+off], imm_vtable`): model as a layout struct with real vptr-bearing member types (padded to the stride) and a ctor; placement new on raw storage adds null checks and CSEs nothing like the original (not usable); a non-inline member ctor stand-in keeps thiscall ECX, so call the EBX-convention callee from an inline member ctor via a free function stand-in.
- A byte/bool param on a callee-pop stand-in stays on the stack (R2); declare it `int` and add `__asm xor esi,esi / xor edi,edi` in the stand-in so the param lands in EBX.
- A member stand-in whose `this` must be EDI (CMeshGroupList::Render): include the real matched body (src/world/world_005.cpp) instead of a stand-in, with RenderGroup stand-in clobbering ESI/EDI.
- Loop var copy: `int i = first;` (do-while over i, slot declared before the loop) flips the ESI/EDI assignment vs using `first` directly.
- `bool v; if (c) v = true; else v = expr != 0; store v;` gives `mov al,1; store al` / `setne al; store al` duplicated tails; the ternary form gives `mov eax,1` + xor/setne.
- `float x = 1800; if (flag) x = 2400;` vs `flag ? 2400 : 1800` give inverted branches (je vs jne).

Split corrections: none. (0x1AE340 is not in this batch; callee conv: mgr on stack ret 4, flag=EBX; 0x1A99F0: ctor of a member at mgr+0x3C910, this=EBX; 0x38D10/0x39140 are void() render begin/end, 0x39140 tail-called.)

Merge items (include/debug/entitymgr.h, additions only): SVehicleFlags, EntityMgr_* free-function declarations, CompareByFloat4, CEntTypeA..E and SEntityLayout, `#include "core/defs.h"`. WorldSectionAt is declared in include/vehicle/vehiclesim.h as `char __stdcall`; the original returns a full int (-1 or slot): vehiclesim.h should say `int` (the driver declares int locally). g_numLocalRacers (0x73A1C0, int) and g_meshRenderer (0x7397B0 = g_flowRecords[2]) are declared locally in the .cpp; g_numLocalRacers is only referenced in racers.h comments.

Proposed config/symbols.csv rows
0x001A98D0,SVehicleFlags::Func_1A98D0,function,thiscall,medium,p1_dbg,slot 5 of the vehicle vtables; (m_216 != -1 && m_1352) ? 0 : 1
0x001AAEE0,CompareByFloat4,function,cdecl,medium,p1_dbg,sort callback descending by float at +4
0x001A98F0,EntityMgr_SetName,function,custom(eax=mgr ecx=src),medium,p1_dbg,15-wchar name copy into mgr+0x1984
0x001AB5F0,EntityMgr_ClearBuffers,function,custom(edx=buf),medium,p1_dbg,clears 0x24DC-byte buffer; returns true
0x001AA920,EntityMgr_Clock,function,custom(esi=mgr),medium,p1_dbg,starts/stops the race clock from the two stream Follow() results
0x001AB560,EntityMgr_RetireLate,function,custom(edi=mgr),medium,p1_dbg,retires unfinished racers after 1800s (2400s with g_fe_5A3759)
0x001AE200,EntityMgr_RenderStream,function,custom(esi=task),medium,p1_dbg,renders the static mesh group list of the current view
0x001AAE30,EntityMgr_SetTrack,function,stdcall,medium,p1_dbg,stores track id and its enabled/M-region/unlocked flags in the manager
0x001A9930,SEntityLayout::SEntityLayout,function,custom(esi=this),medium,p1_dbg,entity manager ctor (vtable stores); called from XCU wrapper 0x2CB2E0
0x001AE340,EntityMgr_Prepare,function,custom(stack=mgr ebx=flag ret 4),low,p1_dbg,callee of BeginFrame/BeginReplayFrame (not decompiled)
0x001A99F0,CEntTypeE::CEntTypeE,function,custom(ebx=this),low,p1_dbg,ctor of the member at mgr+0x3C910 (not decompiled)

Context pack gaps
- CEntityMgr has no fields; offsets were reached by raw Field<T>(this,off); pack could list the (offset -> use) summary across functions of the TU.
- The pack listed the 0x1AE340 flag convention only as regs[ebx]; the width (byte vs int) decides the stand-in; byte params stay on the stack in stand-ins.
- vehiclesim.h declares WorldSectionAt as returning char; the pack's "already declared" did not flag the return mismatch.
- g_numLocalRacers and the 0x7397B0 renderer were reported "no decl"; both needed local externs.
