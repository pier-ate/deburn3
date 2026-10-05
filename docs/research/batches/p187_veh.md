p187_veh report
va | size | status | attempts | note
0x0010F200 | 0x167 | NONMATCHING | ~9 | CPlayerCar::FUN_10F200 (static __stdcall car,arg,out). Everything identical except two register choices (word 0x1A96 into EAX vs our ECX; 0x1A90 store via EDX vs our EAX). Two variants (n local, cnt local) not completed.
0x0010C3B0 | 0x170 | NONMATCHING | 8 | SignedAngleAbout(a=EAX,b=ECX,axis stack): inlined AngleBetween + cross dot sign. Original loads both vectors before normalising either and loads the axis early; same near-miss as AngleBetween 0xFF160. Good permuter candidate.
0x0010DAC0 | 0x1BA (batch said 0x1D4; code ends 0x10DC7A, jump table follows) | MATCH | ~10 | Func_10DAC0 (stdcall flags=ECX, pts=EDX, obj/car/m stack)
progress: crashprops 10/12 (was 9/10), vehicle_005 6/12 (was 6/11); no regressions.

New rules
- A stdcall free function whose first stack param came out in EAX (and flags on stack) needs CONV_STACK(obj) on the param the original keeps on the stack (0x10DAC0).
- Header-inline callee out of line (Min 0x114E0) needs #pragma inline_depth(0) placed BEFORE the // FUNCTION comment (tools take the next symbol after the comment); under it CVec4::operator= and Abs also become calls: use `p.v = f().v` and hand-expanded `__asm fld v/fabs/fstp v` on a local (name must not be a register: `ax` fails) marked HAND-ASM.
- `p = TransformPoint(m,p)` under inline_depth(0) calls CVec4::operator= out of line; use `.v =`.
- Store order of a vec built from scalars: q.y first, then q.x, q.z matched 0x10DAC0 case 6 (dy computed early in xmm1 stays live).
- Stand-in with this=EDI: local x with 3+ uses after calls (takes ESI) + this used twice after calls.
- A stand-in for a function holding inline asm (ClampedDot 0xFF0E0) must clobber all XMM (g_clob()), else caller keeps xmm3/xmm4 across it.

Split corrections: none. 0x10DAC0 size is 0x1BA (+ 0x18 jump table at 0x10DC7C).

Merge items (headers, additions only)
- include/vehicle/crashprops.h: SignedAngleAbout(), SCrashModeObj, Func_10DAC0 declarations.
- include/traffic/carview.h: CCarView::Func_125490(const CVec4 *q, CVec4 *p, const CVec4 *n).
- include/vehicle/playercar.h: CPlayerCar::Func_11C490(int,int), static FUN_10F200.
- New harness files: harness/vehicle/crashprops.p187.cpp (ClampedDot, CCarView::Func_125380 real body, Func_125490 stand-ins); stand-in Func_11C490 appended to harness/vehicle/vehicle_005.standins.cpp; drivers extended (HarnessEntry3/4 in crashprops.drv.cpp).
- src/vehicle/crashprops.cpp now includes audio/trackaudio.h and core/maths.h.

symbols.csv rows
0x0010C3B0,SignedAngleAbout,function,custom(eax=a;ecx=b;stack axis),medium,p187_veh,angle a->b about axis 0..360 degrees
0x0010DAC0,Func_10DAC0,function,stdcall+ecx/edx,high,p187_veh,mode (1..6) dispatch on crash object: applies float to car view or places point
0x0010F200,CPlayerCar::FUN_10F200,function,stdcall,medium,p187_veh,restore car matrix after reset and step toward saved matrix
0x0011C490,CPlayerCar::Func_11C490,function,custom(edi=this;stack 2),low,p187_veh,playercarrumble; 2 stack args
0x00125490,CCarView::Func_125490,function,custom(eax=this;ecx=q;stack 2),low,p187_veh,takes point and normal row

Context pack gaps
- 0x10C3B0 pack did not say it inlines AngleBetween/NormaliseFast (found by reading C_vt_003AC6E8.cpp).
- Pack listed 0x10DAC0 as 0x1D4 bytes; real code 0x1BA.
- Pack had no hint that 0x114E0 Min out-of-line forces inline_depth(0) to also outline Abs.
