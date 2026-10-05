p189_phys report

va | size | status | attempts | note
0x00188600 | 0x112 | NONMATCHING | 5 | FxSub188600 in src/physics/corona.cpp. Body/flow match; vel2 arrives EDX (game ECX), vel1 then loaded into ECX (game EDX); arg=ESI, tbl=EAX match. Declaration reordered to (arg, vel2, tbl, p, vel1, h, f, flag) (header, src, FxImpact call updated); driver stand-in replaced by FxSpawnImpact (0x182920) stand-in.
0x00186C20 | 0x130 | NONMATCHING | 9 | FxTrailSparks in src/physics/corona.cpp. Convention (car=EAX->ESI, fx=EDI), constants, calls, push order match; schedule differs (dt load/k spill order, m_vecs ptr in EAX vs ECX, lea edx for &uv vs reused ECX).
0x00129640 | 0x124 | not-attempted | 0 | budget
0x0012C3F0 | 0x136 | NONMATCHING (body disabled with #if 0) | 6 | Body written (loop over parts, TransformPoint of box centre, nearest by LengthSq); close, but real body gives this on stack/ret 8 and is inlined into Func_12C5F0; inline_depth(0) around caller turns operator= into a call and regresses 0x12C5F0. Stand-in kept in harness.
0x00129770 | 0x13c | not-attempted | 0 | budget

New matching rules
- A real callee defined in the same src file as its single caller gets inlined by LTCG even when the game called it out of line; __declspec(noinline) on the definition also drops the custom convention (this on stack).
- A harness stand-in for a leaf whose caller spills a float across the call must clobber ALL XMM regs (8 xorps in a noinline helper); XmmBusy1..7 only moves the live float to a higher XMM.
- Under #pragma inline_depth(0) use _mm_* intrinsics directly (operator*, operator=, Vec4Sub become calls); only the wanted call (CVec4::Length 0x13C10) stays out of line.
- FxPoints180650 (0x180650) writes an 8-byte CVec2 uv (used as uv of SpawnSparksAlongLine), not only SFxPoints.
- "// FUNCTION:" must be followed (after comment lines) directly by the definition; a struct in between makes tryfn read a bogus symbol.

Split corrections: none.

Merge items
- include/physics/corona.h: FxSub188600 parameter order changed to (arg, vel2, tbl, p, vel1, h, f, flag) (register params first); added SFxTrailOwner, SFxTrailCar, FxTrailSparks (0x186C20). Existing caller FxImpact updated.
- src/physics/corona.cpp now includes ai/airoad.h (g_vecUp); the driver defines g_vecUp.
- New decl in src/physics/corona.cpp: FxSpawnImpact (0x182920, flag=AL, 7 stack dwords, ret 0x1C) -- not in a header.

Proposed symbols.csv rows
0x00182920,FxSpawnImpact,function,custom(eax=flag),medium,p189_phys,effect spawner called by FxSub188600; flag in AL + 7 stack dwords ret 0x1C
0x00186C20,FxTrailSparks,function,custom(eax=car edi=fx),medium,p189_phys,spark trail while car+0x2B4 timer in (0,1.5)
0x00188600,FxSub188600,function,custom(eax=tbl ecx=vel2 esi=fx),medium,p189_phys,speed table lookup then FxSpawnImpact

Context pack gaps
- Pack did not say 0x180650 writes a CVec2 that is passed as uv; found from the call-site disassembly.
- For 0x188600 the pack's declaration names (tbl/vel2/arg) were right but arg is the CCoronaFx* (offset 0x6457C = frame dt).
- No warning that a harness stand-in being replaced by the real body enables LTCG inlining into the same-TU caller.
