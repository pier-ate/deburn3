p162_veh report

va | size | status | attempts | note
0x001204C0 | 0x114 | MATCH | 3 | CVehicle::Func_1204C0 (view of CPlayerCar::Func_1204C0); SetVelocity + inline ratio loop (not SetVelocityRatios), gearbox via CGearbox::SelectGear stand-in (XmmBusy2 puts x in XMM2)
0x0010EC10 | 0x11b | MATCH | 2 | SCrashCar::Func_10EC10(vel, unused, limit, noNet); CONV_STACK(unused) keeps the unused first stack dword (ret 0xC)
0x001068A0 | 0x120 | NONMATCHING | 8 | the two 8-dword zero blocks (+0x270/+0x290): game uses lea-pointer + fresh xor eax/edx, ours ESI + shared EBX zero; rest identical
0x00109BB0 | 0x121 | NONMATCHING | 8 | frame/and esp,-16 (needs a dead CVec4 local), maxss spills and divides match; spill slots y/z swapped (+0x18/+0x14) and mulss scheduling differ
0x001206D0 | 0x127 | NONMATCHING | 5 | ApplyForceCapped(car=EDX, force=ECX, point=ESI): prologue/convention/cross product match; same unsolved layout as 0x1205E0/0x12F8E0 (plain add falls through, slot +0xC shared)

Counts: 2 MATCH / 5 attempted / 5 assigned. TU progress after: playercarrumble 18/26 (was 17/24), crashprops 9/10 (was 8/9), C_vt_003B1108 7/16 (was 7/14); vehicle_001, traffic_001, surfaces unchanged.

New matching rules
- An unused non-trailing stack param of a member function is dropped (ret shrinks) even though not trailing; CONV_STACK(p) inside the body keeps it (0x10EC10).
- A function that calls a realigning (CVec4-holding) callee but has no vector local of its own, whose callers align for it, shows `and esp,-16`: a dead named `CVec4 dead(_mm_setzero_ps());` reproduces it (0x109BB0).
- A stand-in whose float param lands in XMM2: XmmBusy2() (clobbers XMM0/1), not XmmBusy3 (which gives XMM3) (0x121B50 SelectGear).
- Unrolled-looking 8-dword zero blocks with a fresh xor eax/edx and a lea pointer did not come from Clear() member, forceinline helpers, loops or ctor-assignment (0x1068A0); same family as 0x119F40.
- carview.h declares `extern CCarMgr g_carMgr` which clashes with crashprops.cpp's CEntityTable g_carMgr; worked around with `#define g_carMgr g_carMgr_carview` around the include.

Split corrections: none.

Merge items (header owners)
- include/traffic/carview.h: added CGearbox::SelectGear(float a,float b,float x,volatile float y) returning int (same function as Select 0x121B50, which returns the gear index in EAX). Select's real signature is int (and traffic_001.cpp's NONMATCHING Select should be renamed/retyped); then drop SelectGear.
- include/vehicle/vehiclesim.h: added CVehicle::Func_1204C0(float) and CVehicle::Func_109BB0(). Func_1204C0 duplicates include/vehicle/playercar.h CPlayerCar::Func_1204C0 (declared there, stand-in in harness/vehicle/vehicle_001.standins.cpp:114); vehicle_001.cpp calls the CPlayerCar name, so ltcgfull needs a forwarder `void Func_1204C0(float t) { ((CVehicle *)this)->Func_1204C0(t); }` in playercar.h (or retarget the call).
- include/vehicle/crashprops.h: added struct SCrashCar (0x10EC10's view) and SCrashCar::Func_10EC10. Callers 0x10EB18 (this TU, 0x10E690 not decompiled) and 0x101790 are not decompiled.
- 0x1206D0 is a free function ApplyForceCapped(CCarForceView*, ...) defined in playercarrumble.cpp with a TU-local view struct; no header declares it (caller 0x11B3F0 not decompiled).
- 0x1068A0 Func_1068A0(CRumbleSlotB*) and its CRumbleHead/pool externs are declared locally in C_vt_003B1108.cpp (identical CRumbleHead struct also in playercarrumble.cpp/driver); a shared header would be cleaner.
- Harness additions: playercarrumble.drv.cpp (HarnessEntry6/7), playercarrumble.standins.cpp (CGearbox::SelectGear), crashprops.drv.cpp (HarnessEntry2, g_fe_5A3759, g_40ADF0), new harness/vehicle/crashprops.standins.cpp (CarMgrCall, CSlotCar::Func_125100, CCarView::ReleaseTowed, CRaceObj::IsShowingReplay), C_vt_003B1108.drv.cpp (HarnessEntry2/3 + rumble/vec globals), C_vt_003B1108.standins.cpp (Func_109270).

Proposed config/symbols.csv rows
0x001204C0,CVehicle::Func_1204C0,function,thiscall-eax-xmm0,medium,p162_veh,sets velocity along matrix up row (row 2) scaled by t (zeroed when |t|<2^-16); refreshes wheel ratios; gearbox Select
0x0010EC10,SCrashCar::Func_10EC10,function,stdcall-ebx-eax,medium,p162_veh,vel=EAX car=EBX; SetPartTarget at car matrix pos then replay-gated crash slot sounds (CSlotCar::Func_125100) + ReleaseTowed
0x001068A0,Func_1068A0,function,esi,medium,p162_veh,resets one 0x4E0 rumble slot record (unit axes at +0x220)
0x00109BB0,CVehicle::Func_109BB0,function,thiscall-eax,medium,p162_veh,box half-size inertia (1/(0.5*m*(b^2+c^2))) then Func_109190
0x001206D0,ApplyForceCapped,function,edx-ecx-esi,medium,p162_veh,force version of 0x1205E0: adds to m_force (+0x110) unless state not 1/2 and spin sign differs from induced torque; else ApplyForce(0x106500)
0x00121B50,CGearbox::SelectGear,function,thiscall-ecx-xmm2,medium,p162_veh,same function as CGearbox::Select; returns the gear index in EAX

Context pack gaps
- Pack did not say 0x121B50 returns int (EAX consumed by the caller at 0x1205A7); decl is void.
- 0x1206D0 pack gave no name/this-type: argument roles (car=EDX, force=ECX, point=ESI) had to be read from caller 0x11B904 and the 0x1205E0 sibling.
- 0x10EC10: pack did not say the first stack dword is unused and that carview.h conflicts with crashprops.cpp's g_carMgr type.
- tools/variants.py replaces from the FUNCTION line to the next FUNCTION annotation, so structs/helpers between two functions must be inside the block (or above the FUNCTION line).
- tools/tryfn.py prints every function's diff for the TU; no per-target filter (the --only flag of harness.py did not filter either).
