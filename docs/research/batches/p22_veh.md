Batch p22_veh report

va | size | status | attempts | note
0x00104840 | 0x50 | NONMATCHING | 10 | CPlayerCar_ResetState (Func_104840): instruction order only (original stores the 0x1353 flag after `lea esi` and m_212=0 after the xorps; ours stores flag before lea / m_212 before edi setup). Closest = 5 differing lines. Tried flag/m_212/memset/zero-store orderings, int loop, named zero CVec4
0x00104790 | 0x68 | MATCH | 3 | CNetComms::ForEachTalker: VoipRemote result must be narrowed `(unsigned char)` before `>>1 &1` (else sar/shr eax)
0x00104CA0 | 0x89 | MATCH | 1 | CPlayerCar::Func_104CA0(float v) (new member decl in playercar.h; +0x1570 timer via local view)
0x0018CB60 | 0x56 | MATCH | 1 | SetModelOut(C_vt_003B1204*, bool) free fn, self=EAX on=ECX; tail-jmps CAIPlanner::Reset
0x0018E6B0 | 0x60 | MATCH | 4 | C_vt_003B11C8::Slot8(bool); needs the 0x104840 stand-in to be the real body (rep stosd keeps EAX/ECX busy so car=EDX, no `xor ecx`), noinline-by-trailing g_fp()
0x0018CAF0 | 0x6d | MATCH | 4 | RacerSection: `slot = cond ? &arr[i] : 0; return slot->m_216;` (null deref kept as phi, tail-duplicated)
0x0018E050 | 0x86 | MATCH | 1 | CRacer::Retire
0x0018C470 | 0x94 | MATCH | 5 | C_vt_003B11A0::Slot0: MATCH only with return type bool (see merge items); fx sub-object must be a named local pointer (lives in EDI)
0x0018C3D0 | 0x91 | NONMATCHING | 8 | C_vt_003B11C8::Slot7 voice-claim loop shape (see annotation in src)
0x0018D020 | 0xb2 | NONMATCHING | 8 | ResetModelState: only `mov edx,1` is hoisted to the top by us instead of just before the +0x19AA store; stores otherwise identical (0x394 stored before 0x390 = two int stores, high first)
0x0018E6B0 note: vehiclemodel 12/15 matched, vehicle_001 5/6 matched (progress.py).

Counts: assigned 10, MATCH 7, NONMATCHING 3.

New matching rules
- A narrowing cast on an external call result before a shift (`(unsigned char)VoipRemote(..) >> 1`) gives `shr al,1`; without it `sar/shr eax,1`.
- `p = cond ? &arr[i] : 0; return p->field;` reproduces a tail-duplicated null-deref return (`xor eax,eax; movsx eax,[eax+0x216]`) and `cmp eax,[global]` memory compare; two separate returns fold the null deref to an absolute address.
- A pointer to a sub-object kept in EDI across a call needs a named local pointer (`CModelFx *fx = &v->m_fx;`), plain `v->m_fx.field` chains are re-based on ESI each time.
- Stand-in for a callee that the original reaches with a custom EDX (no `xor ecx,ecx` at call sites): copy the real body (rep stosd => EAX/ECX busy) and add a trailing g_fp(); do NOT PIN_FUNC it (a pinned __fastcall dummy param makes the caller emit `xor ecx,ecx`) and a bare body gets inlined by LTCG.
- 64-bit constant stored as two int members (high first) reproduces `mov [x+394],hi; mov [x+390],lo`; an __int64 member stores low first.
- A class whose first member is not 16-aligned has no 0x10 vptr padding: pad from offset 4 (the C_vt_003B11A0/1204 headers pad from 0x10 only because of the CVec4 member).

Split corrections
- none.

Merge items for header owners
- include/vehicle/vehiclemodel.h: C_vt_003B11A0::Slot0 changed from `virtual void` to `virtual bool` (CHANGE of an existing declaration, needed: 0x18C470 returns its flag in AL and only matches as bool). Also added class C_vt_003B11C8 (slots 0-8, fields m_179c/m_voice/m_1970/m_1974/m_slot), SetModelOut, ResetModelState. Only vehiclemodel.cpp and its driver include this header.
- include/ai/aidriver.h: C_vt_003B1204::Slot0 (0x1706A0) should return bool (AL flag used by 0x18C470). vehiclemodel.cpp works around it with a local struct CAIDriverSlot0 { bool Func_1706A0(); } (non-virtual alias of the same address); replace once aidriver.h is changed, and in the driver replace the CAIDriverSlot0 stand-in.
- include/vehicle/playercar.h: added CPlayerCar::Func_104CA0(float).
- include/vehicle/vehiclesim.h:80 declares `char __stdcall WorldSectionAt(...)` but src/debug/entitymgr.cpp defines it returning int (and 0x18CAF0 returns it unconverted); vehiclemodel.cpp re-declares it as int locally.
- include/vehicle/netsnapshot.h: g_session (0x4D5370) is the current CRaceStage (g_race task); its +0x1B8 member is the CB3StageLogic whose slot 31 (+0x7C) is called as OnRetire(CRacer*, int) by 0x18E050 (racetask.h's CB3StageLogic::V31 has no args).
- 0x1986A0 is a CRaceProgress member (this=ESI, reason on the stack, ret 4); currently an unnamed CProgressRetire view in vehiclemodel.cpp.
- 0x10A960 (this=EAX = slot car/CPlayerCar, leaf zeroing +0xB0..+0x11x forces, copying matrix row +0x20 to +0xC0), 0x17A8B0 (fx=EAX), 0x179760 are callees; stand-ins live in harness/vehicle/vehiclemodel.drv.cpp.
- harness: vehiclemodel.drv.cpp now defines g_session, g_64B30C, g_slotCars, g_streamPool, g_localCountA, g_worldStreams, storage for g_localSlotA/g_tracker/g_feLoader/g_vehicleAudioMgr; vehicle_001.drv.cpp defines g_worldTime.

Proposed config/symbols.csv rows (addresses not yet in file)
0x00104CA0,CPlayerCar::Func_104CA0,func,this=ecx v=stack ret 4,likely,src/vehicle/vehicle_001.cpp,sets m_1400/m_1404/m_1414 by gear (-1/0/other) and clears timer at +0x1570 when expired
0x0018CB60,SetModelOut,func,self=eax on=ecx,likely,src/vehicle/vehiclemodel.cpp,out flag +0x27D8: on => zero +0x19D0 and CAIPlanner::Reset; off => car+0x1534=1 and car+0x1524 4->0
0x0018D020,ResetModelState,func,self=eax,likely,src/vehicle/vehiclemodel.cpp,clears per-race fields of the vehicle model (NONMATCHING: mov edx hoist)
0x0018C3D0,C_vt_003B11C8::Slot7,func,this=ecx,likely,src/vehicle/vehiclemodel.cpp,claims a free AI engine voice (g_vehicleAudioMgr.m_set.m_ai flag +0xC5) and calls its Init(id,slot)
0x0018E6B0,C_vt_003B11C8::Slot8,func,this=ecx restart=stack ret 4,likely,src/vehicle/vehiclemodel.cpp,reset slot car forces; state m_179c = 1 or 3
0x0018E050,CRacer::Retire,func,this=eax reason=stack ret 4,likely,src/vehicle/vehiclemodel.cpp,notifies g_session mode slot 31 then copies CRaceProgress to +0x16D0
0x0018C470,C_vt_003B11A0::Slot0,func,this=ecx,likely,src/vehicle/vehiclemodel.cpp,resets model flags +0x2474.. and returns the AI Slot0 flag
0x0010A960,Func_10A960,func,car=eax,guess,src/vehicle/C_vt_003B1108.cpp,leaf: zeroes force accumulators of the slot car
0x0017A8B0,Func_17A8B0,func,fx=eax,guess,src/fx/fx_001.cpp,model fx sub-object (+0x2480) reset
0x001986A0,CRaceProgress::Func_1986A0,func,this=esi reason=stack ret 4,guess,src/score/score.cpp,retire step on racer progress

Context pack corrections / gaps
- pack listed 0x18C3D0/0x18E6B0 as "virtual: slot 7/8 of C_vt_003B11C8" but no such class existed anywhere: had to create it (and fix padding: no vptr 0x10 padding without a 16-aligned member).
- pack assumed 0x104840's caller convention `__fastcall(int,car)` with PIN: that makes callers add `xor ecx,ecx`; the original has EDX-only.
- pack's struct match for 0x104840 (CVtCar) was right but CPlayerCar (playercar.h) lacks +0x160..+0x198; used CVtCar view.
- pack didn't give return types of VoipRemote (needs unsigned char narrowing) or of 0x1706A0 (returns bool in AL).
- ctxpack's "stand-in: none" for 0x10A960/0x17A8B0/0x1986A0 -- all three needed new stand-ins.
- tools/variants.py replaces from `// FUNCTION: va` up to the NEXT `// FUNCTION:`, silently swallowing any helper struct/extern declared between functions: keep helper types above the function (or at file top).
