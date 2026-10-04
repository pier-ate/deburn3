p74_phys report
va | size | status | attempts | note
0x0012E3A0 | 0xa8 | NONMATCHING | 8 | body matches except an extra `xor ecx,ecx` from the stand-in's dummy ECX arg (real 0x1293D0 reads only EDX). Needs HARNESS-LINK /d2:-inlT60 (added to physics_002.drv.cpp) so Normalise 0x11640 is out of line.
0x0017E7F0 | 0xac | MATCH | 1 | FxPlacePos(car=EDI, pos=ESI) free function, caller-pop return slot
0x001270D0 | 0xb0 | NONMATCHING | 9 | frame 0x4c vs 0x3c: game shares TransformPoint/TransformDirection return slot with local d, and loads *a first; damage lands in ECX not EDI. inlT65 in physics_001.drv.cpp
0x001280C0 | 0xb3 | NONMATCHING | 10 | convention matches (this=EDI, a=ECX, b=EDX, c,d stack, ret 8) by declaring register params LAST: (c, d, b, a) with CONV_STACK(c),(d); remaining: xmm2/xmm3 roles of cross copy and v2 swapped, one load earlier. Good permuter candidate.
0x0012F820 | 0xb3 | NONMATCHING | 4 | body and loop match; this arrives in EAX and is copied to ESI (slot ptr EDI) where game has this=EDI direct, slot ptr ESI
0x0017E490 | 0xb8 | NONMATCHING | 6 | PlacementDirection: z/w loaded to xmm0/xmm3 swapped (game w=xmm0, reloads w from memory for r.w); scale constant is 1.4142135f (the old harness stand-in used 1.0f)

Counts: 1 MATCH / 6 attempted / 6 assigned.

New rules
- Register params of a member can be forced into ECX/EDX (leaving stack params) by declaring them last and CONV_STACK-ing the others (0x1280C0: (c,d,b,a) gave a=ECX,b=EDX; (a,b,c,d) put `a` on the stack).
- `if (t >= 0.0f) return true; return false;` gave `mov al,1`; `return t >= 0.0f` gave `mov eax,1` (bool return).
- Out-of-line TransformPoint 0x13CA0 appeared with no HARNESS-LINK for 0x17E7F0 (small TU); for 0x1270D0 / 0x12E3A0 inlsweep gave inlT65 / inlT60.
- A stand-in with an unread ECX (__fastcall dummy arg) costs `xor ecx,ecx` at the call; passing an uninitialised local costs a `mov ecx,[..]` instead. Unsolved; a dummy that is free would fix 0x12E3A0.

Split corrections: none.

Merge items
- include/physics/partfx.h: added CPartFx::Func_12E3A0, g_partPairTable[] (0x3EBF8C), Func_1293D0 (__fastcall dummy form), SPointArray/CPartHull::Func_1280C0, CPartDyn::Func_12F820/Func_12E4D0 (all additions).
- include/physics/corona.h: added SFxPlaceCar and FxPlacePos (0x17E7F0). PlacementDirection's existing declaration stays in src/physics/corona.cpp.
- CCarView (include/traffic/carview.h) lacks fields +0x1D0 / +0x1E0 (two CVec4 corner points); 0x1270D0 reaches them by casts. SpawnDebrisPiece (0x12FA40, __stdcall, damage=EAX, c=ECX, 11 stack dwords, ret 0x2C) is declared in src/physics/physics_001.cpp; to be moved to a header when 0x12FA40 is decompiled.
- CPartDyn has m_150 as float[3] but 0x12F820 copies a CVec4 there (+0x17C float, +0x180 float); accessed by casts.
- harness/physics/corona.drv.cpp: removed the old PlacementDirection stand-in (now in src); added raw g_playerFlows storage + FxPlacePos call.

Symbols (proposed)
0x0017E490,PlacementDirection,function,free(eax=slot;edx=CQuatPos*),medium,p74_phys,third column of rotation from quaternion scaled by sqrt2
0x0017E7F0,FxPlacePos,function,free(edi=car;esi=pos;slot on stack),high,p74_phys,pos moved back along matrix row2 when flow flag 0x20 and local z>0
0x001280C0,CPartHull::Func_1280C0,function,member(edi=this;ecx=a;edx=b;ret 8),medium,p74_phys,triple-product sign test
0x0012E3A0,CPartFx::Func_12E3A0,function,member(ebx=this;esi=part),medium,p74_phys,removes component along normalised row0 from paired part pos then calls 0x1293D0
0x0012F820,CPartDyn::Func_12F820,function,member(edi=this),medium,p74_phys,ages the four hit slots
0x00127080 already present (CarOwnerId).

Pack issues
- 0x12F820 pack guessed struct CVehicleTuning; it is CPartDyn (hit slots at +0x80 stride 0x30).
- 0x17E490 pack missed that the old harness stand-in in corona.drv.cpp already existed (duplicate definition had to be removed) and that its 1.0f scale was wrong.
- 0x12FA40 callee had no decl/stand-in and 11 stack args; the pack could suggest a stdcall-style free decl.
