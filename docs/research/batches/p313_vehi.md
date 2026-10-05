p313_vehi report (matched 0 / attempted 3 / assigned 4)

va | size | status | attempts | note
0x00116520 | 0x4aa (batch said 0x4e8) | not-attempted | 0 | out of tool budget (jump-table switch + CRGBA::Set/SetVertexShaderConstant4 debug draw; no source written)
0x0010D490 | 0x546 | NONMATCHING | 3 | Func_10D490(CFlowCarView *car=EAX, CFlowMark *mark=EDI, CRandom *rng(stack), float dt) __stdcall in crashprops.cpp; structure, constants, callees complete. Differs: car in ECX not EAX, Dot/SignedAngleAbout operand order, x87 Float scheduling
0x001073E0 | 0x55a | NONMATCHING | 6 | Func_1073E0 in C_vt_003B1108.cpp (stack car via CONV_STACK, convention matches). Differs in allocation: game car=EBX, list=ESI, entry zero in XMM0/EDX (not hoisted); ours hoists float zero to XMM7 across the whole function, car in EDI, list on stack
0x0010E690 | 0x572 | NONMATCHING | 1 | Func_10E690(CRandom *rng=ESI, SCrashHit *hit) first draft; four inlined RNG steps, x87/SSE scheduling not compared

Side change: 0x106720 now returns float (the signed quotient (0-num)/denom stays in XMM0 at the epilogue; out = n*|j|); caller 0x1073E0 branches on it. Still NONMATCHING as before; harness drv call updated.

REGRESSION (harness-only): 0x10EC10 (SCrashCar::Func_10EC10) was MATCH, progress.py crashprops now reports DRIFT. Cause: the new in-TU caller Func_10E690 (aligned frame, and esp,-16) makes the harness build 0x10EC10's `this` (EBX) re-home to the stack (R7d). A noinline helper around the call did not restore it. In the real link the callers are the real ones; suggested fix: give the HarnessEntry2 call/10EC10 stand-in context an ALIGN_UNTRUSTED_CALL, or drive 0x10E690 from a separate harness TU. Coordinator decision needed (or revert Func_10E690 to a stub).

New rules / observations
- A callee-returned float left in XMM0 (not clobbered before ret) is an unreported return value: 0x106720 returns j (pre-abs) while also writing *out.
- Zero constant hoisting differs by call-free stretch: game used XMM0 for 7 entry zero stores then fresh xorps per later stretch; ours picks one XMM7 for the whole function once later 0.0f uses exist (0x1073E0). Unsolved.
- Chained `a.x = a.y = a.z = 0.0f` stores z,y,x; separate statements store x,y,z (matches orig order).
- CVec4 `operator+/-` do not exist; use Vec4Add/Vec4Sub. Division by splat: _mm_div_ps(v, _mm_set1_ps(s)).

Split corrections: none (0x116520 function really ends 0x1169CA; jump table at 0x1169CC/0x1169E4 follows).

Merge items (headers, additions only)
- include/vehicle/crashprops.h: added #include <stddef.h>; structs CFlowWheel, CFlowCarView (offset-checked), extern float g_flowTune[4] (0x41A4B0 = 40,1,0.5,10), Func_10D490, SCrashPartRef, SCrashHit, Func_10E690.
- harness/vehicle/crashprops.drv.cpp defines g_flowTune and g_trafficCarIds (0x647B70, CgsID[]); src/vehicle/crashprops.cpp has an extern for g_trafficCarIds; owners must define both in the final link (g_flowTune is .data 0x41A4B0..0x41A4BF).
- include/vehicle/vtcar.h comment for Func_1073E0 still says "not decompiled" (not edited). Stand-in for Func_1073E0 was removed from harness/vehicle/C_vt_003B1108.standins.cpp (real body now in src) and a TriangleBoxTest stand-in (ECX/EDX/EDI + 2 stack, caller-pop) added there; new harness/vehicle/C_vt_003B1108.carentity.cpp includes src/vehicle/vehicle_002.cpp (ApplyForce/TorqueAt real callees); new harness/vehicle/crashprops.p313.cpp (CVehicle::SetVelocity stand-in, 0xFFC80, this=ESI v=EAX).

symbols.csv rows
0x0010D490,Func_10D490,function,stdcall(eax=car;edi=mark),low,p313_vehi,flow-car steering/horn trigger; rng+dt on stack ret 8
0x0010E690,Func_10E690,function,stdcall(esi=rng),low,p313_vehi,crash hit -> part break roll; hit on stack ret 4
0x0041A4B0,g_flowTune,data,-,medium,p313_vehi,float[4] 40/1/0.5/10 flow-car tuning
0x00647B70,g_trafficCarIds,data,-,medium,p313_vehi,CgsID per traffic index (compared with 0x77042838671E0800)

Context pack gaps
- 0x1073E0's args: pack showed no call-arg detail for TriangleBoxTest box/out; had to read the asm. Pseudo-C of 0x106720 hid its float return.
- tryfn.py/harness --only print the whole TU diff when the target has no map-symbol match for stdcall free functions; had to filter by status line.
- Pack lists CFlowMark (include/vehicle/crashprops.h) as b8/b9 bools but names struct CFlowCar clashes with race/flowrecord.h CFlowCar (I used CFlowCarView).
