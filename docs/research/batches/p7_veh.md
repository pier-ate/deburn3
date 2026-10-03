Report p7_veh: 10/12 MATCH (all 12 attempted)
Files: src/vehicle/crashprops.cpp, src/vehicle/vehiclemodel.cpp, harness/vehicle/{crashprops,vehiclemodel}.drv.cpp,
new headers include/vehicle/crashprops.h, include/vehicle/vehiclemodel.h; one added line in include/net/netsession_min.h.
progress.py: crashprops 4/4, vehiclemodel 6/8, surfaces 6/6, C_vt_003B1204 3/3 (no regression).

va | size | status | attempts | note
0x0010C520 | 0x21 | MATCH | 1 | CVec4 CCrashProp::GetVec() const { return m_c0; } (this=ECX, result ptr EAX; copy-construct = int moves)
0x0010E550 | 0x22 | MATCH | 2 | ClearRecordSpeed(idx, recs): recs->rec[idx].f[0]=-1; Func_114D10(&g_carMgr, idx) (__stdcall stand-in); records base has 0x130 pad then 0x3C-byte records
0x0010C5B0 | 0x33 | MATCH | 1 | CNetSession::Func_10C5B0(unsigned char b), this=EDI b=DL; players' +0x4DA0=5, +0x4D9C=b
0x0010E510 | 0x3b | MATCH | 3 | CCrashState::CopyTo(CCrashState *out) const; this = &obj->+0x160 (NOT the owner); members copied via .v (movaps), short/int/int explicit
0x0018CAC0 | 0x21 | MATCH | 1 | C_vt_003B11A0::Slot6 int
0x0018C6C0 | 0x22 | MATCH | 1 | C_vt_003B11A0::Slot2 (calls C_vt_003B1204::Func_18DD20 via cast)
0x0018DFD0 | 0x24 | NONMATCHING | 4 | C_vt_003B1204::Slot5(int a): original is a CVec4-return (esi temp, edx=eax); declared sig Slot5(int) gives edx-temp copy. Tried int-array, CVec4 placement new (null check emitted), int struct temp. Fix = change aidriver.h to `virtual CVec4 Slot5();`
0x0018E010 | 0x30 | MATCH | 1 | C_vt_003B1204::Slot3(int) via view struct at +0x54/+0x19AB
0x0018E670 | 0x40 | MATCH | 1 | C_vt_003B11A0::SetCar(CgsID id) (this=ESI, ret 8)
0x0018CA70 | 0x43 | MATCH | 1 | CVec4 C_vt_003B11A0::Slot5(): m_27d9 ? g_playerFlows[m_27d0].m_context+0x30 : m_40
0x0018C7D0 | 0x4b | MATCH | 1 | C_vt_003B11A0::Slot3(int); g_hud.players[m_27d0].SetState(2)
0x0018E2A0 | 0x4f | NONMATCHING | 8 | bool __stdcall IsRacerIdFree(CRacer*self,int id,short stamp): very close (self=EDX, flag form `bool free=true; ...break`) but id loads from stack instead of arriving in EBX (ret 8 vs 4, extra push ebx). Tried free fn, __stdcall, 5 param orders, early-return vs flag.

New rules
- A `this` pointing at an embedded sub-object: an accessor can be a method of the sub-struct (0x10E510 this = owner+0x160), check caller's `lea ecx,[ebx+off]`.
- A hidden-result-pointer virtual (`ret 4`, pointer pushed, eax = pointer returned) is a CVec4-returning member; copying via cast to int[4] differs (edx temp, no esi).
- Alignment: a polymorphic class with CVec4 member: the vptr takes 0x10; start pad arrays at 0x10, not 4.
- Stand-in recipe for CHudPlayer::SetState (this=EDI, state=EAX): needs 2 stores to this after g_fp() plus a second g_fp(); with fewer uses LTCG tail-jumps and passes this on the stack.
- Extern const array defined in a driver needs explicit `extern const int x[N];` before the definition (const = internal linkage), and src extern must carry the same [N] for the mangled name.

Split corrections: none.

Merge items
- include/net/netsession_min.h: added `void Func_10C5B0(unsigned char b);` to CNetSession.
- New headers include/vehicle/crashprops.h (CCrashState, CCrashProp, CCrashRecords, ClearRecordSpeed) and include/vehicle/vehiclemodel.h (class C_vt_003B11A0, SetCar, IsRacerIdFree).
- Suggest aidriver.h: C_vt_003B1204::Slot5 -> `virtual CVec4 Slot5();` (0x18DFD0) and fields at +0x40/+0x54..0x60/+0x19AB; harness/ai/C_vt_003B1204.drv.cpp stubs would need the matching change.
- C_vt_003B11A0 and C_vt_003B1204 share offsets; likely the same CRacer-derived family (m_27d0 = CRacer playerIndex +0x27D0).

symbols.csv rows
0x0010C520,CCrashProp::GetVec,func,thiscall_ltcg,medium,p7_veh,returns 16 bytes at this+0xC0 (this=ECX result=EAX)
0x0010C5B0,CNetSession::Func_10C5B0,func,custom(this=EDI b=DL),medium,p7_veh,sets every player +0x4DA0=5 and +0x4D9C=b
0x0010E510,CCrashState::CopyTo,func,custom(this=ECX out=EAX),medium,p7_veh,0x60-byte copy of state at crashobj+0x160
0x0010E550,ClearRecordSpeed,func,custom(index=EAX base=EDX),medium,p7_veh,rec[index].f=-1 then 0x114D10(&g_carMgr index)
0x0018C6C0,C_vt_003B11A0::Slot2,func,thiscall,medium,p7_veh,reset (vtable 0x3B11A0 slot 2)
0x0018C7D0,C_vt_003B11A0::Slot3,func,thiscall ret 4,medium,p7_veh,resets view scales and hud player state 2
0x0018CA70,C_vt_003B11A0::Slot5,func,thiscall ret 4,medium,p7_veh,returns CVec4 (m_40 or playerflow context+0x30)
0x0018CAC0,C_vt_003B11A0::Slot6,func,thiscall,medium,p7_veh,returns +0x18F0 or +0x18D0
0x0018E2A0,IsRacerIdFree,func,custom(self=EDX id=EBX stamp stack ret 4),medium,p7_veh,no other racer has the same +0x18C4/+0x18C8
0x0018E670,C_vt_003B11A0::SetCar,func,custom(this=ESI ret 8),medium,p7_veh,stores car id +0x1970/74 and category +0x1980

Pack gaps: none significant; 0x114D10 callee had no decl (declared locally as __stdcall (CEntityTable*, int)); C_vt_003B11A0 had no header (created); g_netSession needs raw-storage /alternatename in drivers (pack did not mention for CNetSession).
