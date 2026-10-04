Batch p48_hot report

va | size | status | attempts | note
0x001B23F0 | 0xAE | MATCH | 1 | FrustumTest: naked __asm copy (hand-written SSE in the original, non-LTCG); math_001.cpp; declared in include/cg1/math_001.h (same signature as entitymgr.cpp's local decl)
0x00197750 | 0xE2 | MATCH | 5 | SetRaceResult (declared __stdcall(result=EAX,progress) in racestats.h); key: 16-byte struct assign *rec = *(const CResultRecord*)result gives the ecx/edx/esi copy; clear path writes progress fields directly (0x309,0x30C..); load total/takedowns/effect into locals before the stores, store 0x9C before 0x33C
0x0017ACE0 | 0xEA | MATCH | 2 | Func_17ACE0: tally of flow cars/slot cars sharing the owner's slot; needed driver globals (g_flowCars, g_numFlowCars, g_raceState, g_slotCars) escaped
0x001C9C80 | 0x15C | NONMATCHING | 8 | CSoundBankList::Load: same instruction mix; differs in block layout (game places found block, fail call 9d95 and link tail 9dac before the alloc path; ours inlines link), `mov edx,[eax+0x3ac]; test ecx,edx; lea esi,[eax+8]` vs ours test mem,ecx without hoisted lea. tried: strlen count loop (size_t, len!=0 matches), head local (fixed tail), state local, if(!bank) first, link variants. Permuter candidate.
0x000AB9C0 | 0x140 | MATCH | 3 | COnlineScreen3AC0F0::Slot0 (virtual); !owner must be written `IsGameOwner() ? false : true` inline in the Poll argument (neg/sbb/inc); cases written in table-block order 0,1,2,3,5,7,4

New matching rules
- A `!f()` bool argument gives test/sete; `f() ? false : true` as the direct call argument gives the neg/sbb/inc form (0xAB9C0). Storing it in a local first spills it to the stack.
- strlen-then-slash-fix loop: `size_t len = strlen(p); for (c = p; len != 0; c++, len--)` reproduces the inline strlen + `je` guard (signed `len > 0` adds test/jle).
- 16-byte struct assignment from a pointer param (`*rec = *(const S*)src`, S = {char,char,int,int,int}) gives the mov ecx,src / mov edx,dst / esi-temp dword copy; a 4-statement int copy helper does not.
- Switch jump table blocks follow the order of the table's targets, not case value: write cases in block order (0,1,2,3,5,7,4 in Slot0; 6 goes before the switch as an if).
- Inline asm hand-written game functions: `__declspec(naked)` + full `__asm` body (including push ebp prologue) matched byte-for-byte, labels free.

Split corrections
- 0x1B23F0 FrustumTest: size 0xAE as listed. 0xAB9C0 Slot0 is 0x140 bytes (batch said 0x160; jump table at 0xABB00 follows it).

Merge items for header owners (all additions)
- include/cg1/math_001.h: added `int FrustumTest(void *frustum, const void *corners);` (entitymgr.cpp has its own identical local declaration).
- include/frontend/online/screens_C_vt_003AC0F0.h: added member decls Func_AC170, Func_AC440, Func_ABB90 (this=ESI), Func_AC9A0, Func_AC760 (this on stack, ret 4).
- src-local declarations (not in headers; move to a header when those callees get decompiled): score.cpp: `void __stdcall UpdateTakeDownStats(CRaceProgress*, CRaceResult*)` (0x197430, progress=ESI, record on stack) and `void FxBeginResult(const CRaceResult*, void*)` (0x17ABB0, result=EDI, effect=ESI); audioengine.cpp: `bool __stdcall BankRead(int slot, void *owner, const char *name, SBankRaw*, int size)` (0x1C9660, slot=ECX, owner=EBX, name=EDI, bank=ESI, size on stack) and SBankRaw view struct.
- Driver changes (mine, not shared): harness/cg1/math/math_001.drv.cpp case 4; harness/score/score.drv.cpp (stand-ins + case 31); harness/fx/fx_001.drv.cpp (globals + call); harness/cg1/audio/audioengine.drv.cpp (_stricmp naked stand-in, BankRead, case 33); harness/frontend/online/C_vt_003AC0F0.drv.cpp (Slot0 removed from stand-ins, five callee stand-ins, IsGameOwner, g_netSession storage).

Proposed config/symbols.csv rows (only addresses not already present; check before adding)
0x001B23F0,FrustumTest,func,cdecl,high,decomp,hand-written SSE: frustum planes vs 8 corners; 0 outside / 1 partial / 2 inside
0x00197750,SetRaceResult,func,stdcall(result=EAX),high,decomp,CRaceProgress::SetResult; this on stack ret 4
0x0017ACE0,Func_17ACE0,func,custom(eax),high,decomp,per-slot tally of flow/slot cars on the effect object
0x001C9C80,CSoundBankList::Load,func,thiscall(stack),medium,decomp,NONMATCHING; bank list lookup/alloc
0x001C9660,BankRead,func,custom(ecx;ebx;esi;edi;stack size ret 4),low,decomp,callee of Load; not decompiled
0x000AB9C0,COnlineScreen3AC0F0::Slot0,func,thiscall,high,decomp,virtual slot 0 state dispatcher
0x000AC170,COnlineScreen3AC0F0::Func_AC170,func,custom(eax),low,decomp,state 0 handler
0x000AC440,COnlineScreen3AC0F0::Func_AC440,func,custom(eax),low,decomp,state 1 handler
0x000ABB90,COnlineScreen3AC0F0::Func_ABB90,func,custom(esi),low,decomp,state 3 handler
0x000AC9A0,COnlineScreen3AC0F0::Func_AC9A0,func,custom(eax),low,decomp,state 5 handler
0x000AC760,COnlineScreen3AC0F0::Func_AC760,func,thiscall(stack) ret 4,low,decomp,state 7 handler

Context pack issues
- Pack named 0x197750 "CRaceProgress::SetResult" but the repo defines/declares it as free __stdcall SetRaceResult (racestats.h); callers in gamemodes use that name.
- 0x17ABB0 shown as "?" with a TU but its caller needs edi=result AND esi=effect: pack did not say which callers pass edi (only that regs[esi edi]).
- Pack's field list for 0x1C9C80 does not say the bank-state at node+0x3AC is bank+0x3A4 (CSoundBank::m_state); I first mislabelled it.
- Pack gave no hint that Slot0's callee list lacked stand-ins for five callees (none existed: all had to be created).
