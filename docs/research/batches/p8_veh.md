REPORT p8_veh (Sonnet): 12 assigned, 12 attempted, 6 MATCH

Files: src/vehicle/vehicle_005.cpp, src/vehicle/vehicle_012.cpp, include/vehicle/playercar.h (NEW header, mine),
harness/vehicle/vehicle_005.{drv,standins}.cpp, harness/vehicle/vehicle_012.{drv,standins}.cpp.
progress.py: vehicle_005 6/11, vehicle_012 0/1. No shared header changed.

va | size | status | attempts | note
0x0010EDF0 | 0x2d | MATCH | 1 | virtual slot 6 (SetInput)
0x0010EE20 | 0xcd | MATCH | 3 | gear = uchar&7; MaxF(wheels[2].m_0C, wheels[3].m_0C); stand-in SetVelocityRatios uses ECX as shift count
0x0010EEF0 | 0x90 | NONMATCHING | 8 | only diff: orig sets "lea ecx,[esp]" before "mov edx,esi"; ours the reverse; tried CMatrix rows/assign, SMat4 copy, pinned fastcall stand-in, real SetMasterMatrix signature (copy of the 0xFFBF0 body as stand-in)
0x0010EF80 | 0x29 | MATCH | 1 |
0x0010EFB0 | 0xc1 | NONMATCHING | 7 | orig lays the "return false" block FIRST (fallthrough of the first test, later failures jump back to it) and keeps edi=m_matrix; ours puts it last and uses edi=&row[3]; tried nested ifs, early returns, direct/ref/local matrix, ternary bool
0x0010F080 | 0x7f | MATCH | 4 | needs `CMatrix r; r = *m * in->m_1A50;` (reads rows via EAX), pos as `CVec4 pos; pos = ...` (movaps copy), newPos computed before the 3 row copies, then row[3] = newPos
0x0010F100 | 0xf5 | MATCH | 5 | stack-this static __stdcall; CONV_STACK both; dead CVec4 local gives the `and esp,-16` frame; FFDD0 declared (n, dst, a, out, src) so the arg evaluation order matches
0x0010F670 | 0xf7 | MATCH | 2 | virtual slot 9; stand-in 0x11ECF0 needs ECX = this via shift-count trick
0x0010F770 | 0x66 | NONMATCHING | 5 | only diff: our call of 0x104840 sets ECX (dummy fastcall arg, xor ecx,ecx); orig leaves ECX alone. Everything else (esi=this, load/or/store flags, edx=this) matches once the stand-in clobbers EDX
0x0010F7E0 | 0xbf | NONMATCHING | 3 | vptr load (mov edx,[ecx]) is hoisted above the 5 zero stores in the orig, not in ours; xorps xmm0 / [1524] store order also differs
0x0010F8A0 | 0x2b | NONMATCHING | 8 | same vptr-hoist difference (orig: mov eax,[ecx]; xorps; 5x movaps; jmp [eax+0x1c]); tried base-pointer call, zero var, memset, loop, member-pointer call, fields in a non-polymorphic aligned base class
0x0018EE10 | 0xfc | NONMATCHING | 7 | only prologue/epilogue: orig pushes ebx/ebp/esi/edi before the first branch (single epilogue); ours shrink-wraps (pushes after the je, duplicate epilogue). Body, call order and arg set-up all identical

NEW MATCHING RULES
- A class with a vptr AND align(16) members (CVec4/CMatrix by value) gets its vptr padded to 16 bytes and every field shifts +0x10. The original layout (vptr at 0, CCarEntity-style CMatrix at +0x10) is reproduced by putting the data in a non-polymorphic aligned base `struct CCarFields { CMatrix m_world; ... }` and deriving the polymorphic class from it (vptr at 0, base at +0x10). Absolute offsets then just need the first pad to be (abs - 0x10).
- Pinning a virtual member through PIN_METHOD pins a vcall thunk, not the function ("symbol not found"). Keep the function alive with a qualified direct call in the driver (`car->CPlayerCar::Slot7();` under a never-true `if (n > 5)`).
- A stand-in that must keep `this` in ESI at the caller (and the original's edx arg set-up) has to clobber EDX: add `g_clob(1)` even when the real callee never writes EDX (0x104840: caller then keeps this in esi and emits load/or/store of the flags byte exactly as the original).
- A callee whose only register arg is EDX (0x104840): pinned `void __fastcall F(int, T *)` + PIN_FUNC works for the callee but the caller must pass a dummy ECX (extra `xor ecx,ecx`); an uninitialised dummy produces push/mov through the stack. No clean stand-in found.
- `CMatrix r; r = *a * b;` reads the product through EAX (also for a local that is later copied row by row); copying only rows 0..2 gives xmm loads of [eax],[eax+10],[eax+20] only.
- Arg evaluation order at a call is the REVERSE declaration order, including params that land in registers: to reproduce "mov edi,[car+204]; lea ecx(out); lea edx(a); lea esi(dst); mov eax,[..](n)" declare the callee (n, dst, a, out, src) with src=EDI, dst=ESI.
- Abs checks through a CVec4 pointer (`const CVec4 *v = &in->m_1A30; Abs(v->x)... Abs(v->z)`) give `[ecx+4]/[ecx+8]` addressing, vs `[ecx+0x1a34]` when each field is named through the owner.
- WorldSectionAt is tested as `test eax,eax; jge` at 0x10EFCE (int-wide) while vehiclesim.h declares it `char` (test al,al): declare `int __stdcall WorldSectionAt(CWorldStream*, const CVec4*)` locally in vehicle_005.cpp (different mangled name from the char one).
- An inlined Set2DState8F(false) (render2d_007.cpp, `static bool s_2dState8F` at 0x4A1B98 + inlined RwXbSetRenderState(0x8F,0)) appears in vehicle_012; write it as a static __forceinline helper.

SPLIT CORRECTIONS
- none. 0x18EF10 (0x144 bytes, regs eax=index esi=car, 4 stack args, ret 0x10) is a separate function in vehicle_012, called from 0x18EE10, not yet decompiled.
- 0x104840 (vehicle_001, 0x50 bytes, EDX = car), 0x11A8F0 (ret 4, this=ECX) and 0x11ECF0 (this=ECX) are callees of this batch, still undone.

MERGE ITEMS FOR HEADER OWNERS
- include/vehicle/playercar.h is NEW (CPlayerCar/CCarFields/CPlayerInput/CPlayerWheel/CRacerPosSource view). It overlaps CVehicle (vehiclesim.h) and CCarEntity (carentity.h): same object (vtable C_vt_003B1138); when headers are consolidate, merge using the base-class layout above. It also defines `struct SMat4 { CVec4 r[4]; }` identical to the local one in src/net/C_vt_003AC6E8.cpp (only a problem if both end up in one TU).
- include/vehicle/vehiclesim.h:80: WorldSectionAt is declared `char`; 0x10EFB0 needs an int-wide test (see rule). Check the real return type before ltcgfull (a mangling mismatch would show there).
- src/cg1/render2d/render2d_007.cpp: `static bool s_2dState8F` (0x4A1B98) is also read/written by vehicle_012 (extern bool s_2dState8F in my TU): make it a non-static global when ltcgfull links.
- Set2DMode (0x1C82E0) has no header declaration (declared locally in render2d_006.cpp and vehicle_012.cpp); HudBeginBatch/HudEndBatch declared locally in vehicle_012.cpp (also in app/racetask.h).
- g_racers (0x73A1D0) is racerPool[0]; its vptr slot 5 returns the position (CRacerPosSource in playercar.h): CRacer needs a vtable (g_raceState is an aggregate global, so keep the virtual view as a cast, never a member).

PROPOSED symbols.csv ROWS
0x0010EDF0,CPlayerCar::SetInput,func,"thiscall this=ecx in=stack ret 4 (vtable C_vt_003B1138 slot 6)",matched,vehicle/vehicle_005,
0x0010EE20,CPlayerCar::ApplyInputGear,func,"this=esi (custom)",matched,vehicle/vehicle_005,"placeholder name"
0x0010EEF0,CPlayerCar::ResetFromMatrix,func,"m=eax this=esi",nonmatching,vehicle/vehicle_005,"placeholder name; SetMasterMatrix + wheel copy + zero forces"
0x0010EF80,CPlayerCar::ApplyInputFlags,func,"this=ecx",matched,vehicle/vehicle_005,"placeholder name"
0x0010EFB0,CPlayerCar::IsNearPlayerAndActive,func,"this=esi ret al",nonmatching,vehicle/vehicle_005,"placeholder name; distance^2 to g_racers[0] < 19600 / 15625"
0x0010F080,CPlayerCar::ApplyReplayMatrix,func,"this=eax",matched,vehicle/vehicle_005,"placeholder name; CMatrix::operator* with input+0x1A50"
0x0010F100,CPlayerCar::StepReplayMatrix,func,"stdcall car,out stack ret 8",matched,vehicle/vehicle_005,"placeholder name; calls 0xFFDD0"
0x0010F670,CPlayerCar::DecodeInput,func,"thiscall this=ecx tail-jmp 0x11ECF0 (vtable slot 9)",matched,vehicle/vehicle_005,"placeholder name; throttle/steer/flags from input bytes 0x1A20-0x1A22"
0x0010F770,CPlayerCar::Slot7,func,"thiscall this=ecx (vtable slot 7)",nonmatching,vehicle/vehicle_005,"placeholder name; calls 0x104840 (edx=car) up to twice"
0x0010F7E0,CPlayerCar::Reset,func,"this=ecx tail-jmp slot 7",nonmatching,vehicle/vehicle_005,"placeholder name"
0x0010F8A0,CPlayerCar::ResetForces,func,"this=ecx tail-jmp slot 7",nonmatching,vehicle/vehicle_005,"placeholder name; zero m_impulse..m_130"
0x0018EE10,DrawHudCarTags,func,"stdcall arg stack ret 4",nonmatching,vehicle/vehicle_012,"placeholder name; loops 0x731E90[0x731F9C], BreakerId + 0x18EF10"
0x0018EF10,CHudCar::DrawTag,func,"this=esi idx=eax 4 stack args ret 0x10",unmatched,vehicle/vehicle_012,"placeholder name; not decompiled"
0x00104840,CPlayerCar_ResetState,func,"car=edx",unmatched,vehicle/vehicle_001,"placeholder; flags1353|=4, zeroes +0x160..0x1C0, +0x190 word, +0x194 float, +0x198, +0x212"
0x0011A8F0,CPlayerCar_SetInputHelper,func,"thiscall this=ecx arg stack ret 4",unmatched,vehicle/playercarrumble,"placeholder; called by SetInput"
0x0011ECF0,CPlayerCar_Update1,func,"this=ecx",unmatched,vehicle/playercarrumble,"placeholder; tail-called by slot 9"
0x000FFDD0,StepToMatrix,func,"src=edi dst=esi stack n,a,out ret caller",unmatched,net/C_vt_003AC6E8,"placeholder; aligned frame; uses 0x40AE0, CMatrix::operator*, divides pos delta by n"
0x00731F9C,g_hudCarCount,data,int,high,vehicle/vehicle_012,
0x00731E90,g_hudCars,data,"CHudCar*[]",high,vehicle/vehicle_012,

CONTEXT PACK CORRECTIONS / GAPS
- Pack said 0x10F100 is "this=ECX member"; it is a stack-this __stdcall (first stack arg = car; `push ecx` is the Abs temp slot).
- Pack's struct guesses (CCollisionPair, CCarEntity, CVehicle) did not fit these functions; layout is vptr at 0 + aligned base at +0x10. The pack could hint "CCarEntity-like (m_world at +0x10) with a vtable: expect a non-polymorphic aligned base".
- Pack did not say that 0x73A1D0 g_racers is a polymorphic racer (slot 5 returns a position pointer) nor that WorldSectionAt is tested int-wide here.
- Pack listed 0x104840 as "regs[edx]" without noting there is no ECX input (stand-in problem, see rules).
- No entry for the 0xFFDD0 callee's implicit esi/edi roles; taken from its disassembly (esi=dst matrix written at [esi], edi=src matrix read).
- vehicle_012: 0x1C82E0 is Set2DMode(esi); the pack showed it as "?". 0x75DDBC/0x75DB60/0x75DE20/0x75D6DC are g_rwXbRenderState dirty/numDirty/list/value[0x8F] (rwcore.h), shown as "?".
