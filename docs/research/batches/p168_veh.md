p168_veh report

va | size | status | attempts | note
0x00105AA0 | 0x129 | MATCH | 3 | CPlayerCar::Func_105AA0 (vehicle_001.cpp). `CVec4 dir; dir = ...` (assignment, movaps) not copy-construct; Normalise/SetVelocityRatios came out of line at default inline budget
0x00106370 | 0x135 | NONMATCHING | 8 | CPlayerCar::Func_106370. Only register roles: game racer record in ECX / zero const EAX, ours swapped (+ IsAhead arg regs follow). tried: null-default local, slot local, hoisted +27D0 read, store order, int flag, progress local
0x0011A330 | 0x137 | MATCH | 2 | CVehicle::Func_11A330 (playercarrumble.cpp), virtual slot 0 of C_vt_003B1120. `CMatrix saved; saved = *m;` (copy-construct gives rep movsd)
0x001072A0 | 0x139 | MATCH | 2 | CVtCar::Func_1072A0 (slot 4). Needs driver `HARNESS-LINK: /d2:-inlT65` so TransformDirection 0x31330 is called out of line (T=60..65 verified, T<=70 fails)
0x00107E90 | 0x13b | MATCH | 4 | Func_107E90; statement order matters: proj = AbsOf(proj)*half; r = z+y+x; THEN c = centre.Dot(axis) (c first = 69 diff lines)
Bonus: 0x00107FD0 now MATCH (was NONMATCHING): defining the real 0x107E90 in the TU instead of the harness stand-in fixed its frame. NONMATCHING note removed from its annotation.
TU counts: vehicle_001 7/12 (was 6/10), C_vt_003B1108 10/18 (was 7/16), playercarrumble 19/27 (was 18/26). matched 4 of 5 assigned (+1 bonus).

New matching rules
- Calling a header-inline helper (CVec4::Normalise, TransformDirection) out of line: do NOT use `#pragma inline_depth(0)` in src (it also out-lines CVec4 copies/operators and wrecks the function); try the plain default first (Normalise 0x11640 came out of line by itself in 0x105AA0), else the driver `HARNESS-LINK: /d2:-inlT<n>` (inlsweep.py). A trailing `//` comment on the HARNESS-LINK line is parsed as linker args (LNK1181 'the.obj'): put comments on a separate line.
- `CMatrix saved = *m;` = rep movsd (ecx busy, `this` copied to eax); `CMatrix saved; saved = *m;` = four movaps pairs.
- In a box projection (abs of three dots, times half extents) the centre dot must be computed after the extent sum r = z + y + x; the horizontal sum is written z + y + x.

Split corrections: none.

Merge items (additive only)
- include/vehicle/playercar.h: CPlayerCar::Func_105AA0() and Func_106370() declarations added.
- include/vehicle/vehiclesim.h: CVehicle::Func_11A330(int) and Func_109560(int) added.
- include/vehicle/vtcar.h: CVtCar::Func_1072A0(), Func_109EA0() members and `void __stdcall Func_1073E0(CVtCar *)` added.
- Harness: removed the Func_107E90 stand-in from harness/vehicle/C_vt_003B1108.standins.cpp (real body now in src); added Func_1073E0 / CVtCar::Func_109EA0 stand-ins there; new harness/vehicle/vehicle_001.p168.cpp (Func_125D70, CVehicle::SetVelocityRatios, CGearbox::SelectGear, RaceProgressAhead stand-ins); CVehicle::Func_109560 stand-in appended to playercarrumble.standins.cpp.
- C_vt_003B1108.cpp has a local `static __forceinline AbsOf` (HAND-ASM copy of AbsVec 0xFF090 / AbsVec4 in cg1/math/math_001.cpp); a shared header inline would be better (not added: name clash risk with math_001.cpp's inline AbsVec4).

Proposed symbols.csv rows
0x00105AA0,CPlayerCar::Func_105AA0,function,thiscall(this=ESI),medium,p168_veh,re-aims velocity along the car then re-selects the gear (calls 0x125D70 limit 30.0)
0x00106370,CPlayerCar::Func_106370,function,thiscall(this=ESI),medium,p168_veh,follow-racer state and ahead/behind blend (0x1558 = 1/2/3; 0x155C blend)
0x0011A330,CVehicle::Func_11A330,function,thiscall ret 4,medium,p168_veh,virtual slot 0 of C_vt_003B1120: drag impulses then 0x109560 then restore matrix w lanes
0x00109560,CVehicle::Func_109560,function,thiscall ret 4,low,p168_veh,callee of 0x11A330 / 0x106D00; not decompiled
0x001072A0,CVtCar::Func_1072A0,function,thiscall,medium,p168_veh,virtual slot 4 of C_vt_003B1108: offset move + CollectSurfaces
0x001073E0,Func_1073E0,function,stdcall(car) ret 4,low,p168_veh,not decompiled; called from 0x1072A0
0x00109EA0,CVtCar::Func_109EA0,function,thiscall,low,p168_veh,not decompiled; called from 0x1072A0
0x00107E90,Func_107E90,function,eax=box ecx=axis stack lo hi,medium,p168_veh,projects an oriented box onto an axis (centre -/+ extent)

Context pack gaps
- 0x105AA0 / 0x106370 caller 0x104A90 is not in src (not annotated); pack gave no decl for CVec4::Normalise out-of-line need beyond "inline_depth(0)" which is the wrong advice here (see rules).
- 0x11A330's callee 0x109560 listed with no class; this=ECX, same object as the caller's this (CVehicle).
- Pack did not mention that Func_107E90 had an existing harness stand-in that must be removed when the real body is added.
- 0x1072A0 callee 0x31330 inlining needed the /d2:-inlT sweep; pack only says to use inline_depth(0).
