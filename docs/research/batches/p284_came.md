p284_came report (src/camera/cameratuning.cpp)

va         | size  | status       | attempts | note
0x0015E060 | 0x4e9 | NONMATCHING  | 3        | C_vt_003A9C28::Fill (vtable slot 2). 4 diff lines: GetQuat call set-up order (game: lea eax,&b then mov ecx,esi; ours reversed), same symptom as 0x15DCB0. Everything else (frame 0x188, all conventions, hoisted zero, matrix copies) matches.
0x00162440 | 0x551 | NONMATCHING  | 8        | Func_162440 (point-near-any-car box test). Instructions/branches/inlining pattern match; 89 diff lines are all stack-slot numbers (lensq 0x18/b 0x50/TransformPoint slot 0x28/point 0x38 in game).
TU progress cameratuning: 15/34 matched (was 15/32). race_001: 16/30 (unchanged expected).

New matching rules
- Inline-asm helper (TransformPoint) param that the game keeps on [ebp+8] and re-reads (`mov edi,[ebp+8]` inside the asm, slot restored afterwards): the function's own param must be a REFERENCE (`const CVec4 &pos`) so the asm's `p` is the stack param itself. A pointer param copied into a stack slot (`mov [esp+0x4c],edi`) and edi held for the whole function is the pointer-form symptom. Changing void*/ptr to `const CVec4 &` fixed prologue + register homes of 0x162440.
- A repeated 6-compare box test written inline x3 gave 317 diff lines; the same test in a `static __forceinline bool InBox(lp,a,b)` helper gave 89 (hoisting of the 1.5 constant / xmm assignment now identical). Wrap repeated compare chains in a forceinline helper.
- Inline-asm Sqrt/ATan2 (maths.h) kill store forwarding: `m_18 = 0; pitch = ATan2(..)` makes the zero be reloaded; write the pitch computation first, then `m_18 = 0.0f; m_1c = pitch;` (stores after the fpatan, as the game) and `Rotation(axis, 0.0f - pitch)`.
- `q = &out->quat; GetQuat(*q); q[1] = b.row[3];` reproduces the game's `[esi+0x10]` pos store (quat/pos accessed through one pointer) where `out->pos` gave `[esi+0x30]` with edi/esi swapped.
- `CMatrix r = b * rot; b = r;` + `CMatrix rot; rot = CMatrix::Rotation(..)` (assignment from the returned EAX) reproduces the game's rotation temp copies (0x60/0x100 slots) exactly.
- Open: GetQuat arg order. The game sets matrix (EAX) before quat (ECX); with `m.GetQuat(q)` we set q first. Suggests the original is declared with the quat as the call's primary/`this` object and the matrix as an argument; fixing the declaration of 0x11B10 would likely fix 0x15DCB0 and 0x15E060 (and 0x15F270).

Split corrections: none.

Merge items (header owners)
- include/race/flowrecord.h: changed existing decl `void Func_162440(void *p, int v)` to `bool Func_162440(const CVec4 &p, int v)` (return was bool in the original, callers test al; reference param needed to match). Updated: src/race/race_001.cpp:196 (call casts `*(const CVec4 *)p`), harness/race/race_001.standins.cpp stand-in (returns bool), harness/camera/cameratuning.drv.cpp. (Needs `core/vec4.h` visible through flowrecord.h: it compiles today.)
- New header include/camera/C_vt_003A9C28.h (class C_vt_003A9C28 with Fill, extern g_camRight 0x414AD0 and g_camMountFov 0x3F7214). Please define g_camRight / g_camMountFov in the proper TU (currently only in harness/camera/cameratuning.drv.cpp).
- include/camera/C_vt_003A9C28.h: CGameMode base suggested by the pack for this vtable was NOT used (slots 3 and 4 are NopArg 0x249B0 and 0x15E550); revisit when more slots are decompiled.
- harness/camera/cameratuning.drv.cpp now defines g_flowCars, g_numFlowCars, g_trafficWorld, g_trafficDrivers, g_camRight, g_camMountFov, NormaliseLook stand-in, C_vt_003A9C28 slot stubs.
- src/camera/cameratuning.cpp new local views: CMountCar (+0x204 matrix ptr), CBoxCar (pose +0x70, radius +0x1CC, box +0x1D0/+0x1E0, live +0x204, flag +0x210, slot +0x218), CBoxBody (radius +0x14, box +0xE80/+0xE90). CBoxCar is the type g_slotCars[].car and g_flowCars[] share; CFlowCar in flowrecord.h only names +0x218 and +0x13F4.

Proposed config/symbols.csv rows
0x0015E060,C_vt_003A9C28::Fill,function,thiscall,medium,p284_came,"vtable 0x3A9C28 slot 2: mount camera on racer car; yaw m_18/pitch m_1c, ret 4; fills CCamOut"
0x00162440,Func_162440,function,cdecl,medium,p284_came,"bool(const CVec4 &pos,int slot): pos inside 1.5-margin box of a flow car / racer / near traffic car of slot"
0x00414AD0,g_camRight,data,CVec4,medium,p284_came,"(1,0,0,0) axis passed to CMatrix::Rotation"
0x003F7214,g_camMountFov,data,float,medium,p284_came,"90.0 stored to CCamOut +0x10 by C_vt_003A9C28::Fill"

Pack gaps / errors
- Pack's field list for 0x162440 had no type for the g_slotCars car beyond +0x210/+0x218; I defined views from the asm.
- Pack said 0x13CA0 call needs inline_depth(0); not needed: with the plain header inline the compiler already emitted 1 out-of-line + 2 inline copies for 0x162440 only after the pos-reference and InBox changes.
- tryfn.py prints every function's diff in the TU, with each diff block placed BEFORE its header line (I wrote build/agent_p284_came/blk.py to extract one function's block); a --only filter in tryfn would save tokens.
- ctxpack declared 0x162440's param as void*/v (existing header decl); the real shape is bool(const CVec4&, int).
