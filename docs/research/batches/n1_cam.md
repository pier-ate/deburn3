Report n1_cam (camera: cameratuning.cpp + C_vt_003A93D0.cpp). Harness: 5 MATCH / 12 attempted / 12 assigned.

va | size | status | attempts | note
0x001633F0 | 0x4d | NONMATCHING | 8 | KeyUpdate. Call chain right; game takes obj in EAX and ctx directly in ESI (never written); ours takes ctx in EAX then mov esi,eax. Stand-ins 0x175570 (__fastcall-ish, EDX id, ret 8), 0x173790 (this=ECX, idx=EAX, ret 4), 0x1632E0 (EAX, XMM3, 3 stack) are approximations
0x0015DC60 | 0x4e | MATCH | 1 | C_vt_003A975C::Prepare (virtual slot 2)
0x0015B100 | 0x58 | NONMATCHING | 7 | CCamRig::Export. Aligned frame reproduced by a dead CVec4 local; remaining: ESI/EDI/EBX assignment around the out-of-line GetQuat
0x00163440 | 0x58 | NONMATCHING | 9 | BlendKeys. Same instructions; g_pickupState[4] base loaded after the indices into ESI (we hoist it into EDI), xmm0/xmm1 for a/b swapped, frame 8 vs 0xC
0x00162A30 | 0x5a | NONMATCHING | 3 | Place. Game calls the out-of-line CQuatPos::ToMatrix (0x13E50) and keeps p in ESI; we inline ToMatrix (inline_depth(0) also out-lines the vector operators)
0x00162EF0 | 0x6b | NONMATCHING | 5 | CCamCtl::Select. Shape right (two branches, movaps vs 4 int moves), game has ctl direct in ESI and subject in EAX; we take ctl in ECX and copy
0x00160710 | 0x71 | MATCH | 3 | ReleaseSlot(unsigned __int64 id)
0x00160690 | 0x77 | MATCH | 5 | AcquireSlot(unsigned __int64 id)
0x0015A710 | 0x78 | NONMATCHING | 8 | CCamRig::UpdateLookPoint. Body OK; differs only in 0x159C90 stand-in conv (game: dir in ECX, angle in XMM1) and matrix-copy scheduling
0x00159C10 | 0x7b | MATCH | 2 | SlopeAngle(float rise, float run): __stdcall, ATan * RAD_TO_DEG, ClampF between two data floats
0x00163040 | 0x84 | MATCH | 1 | ShotAllowed(CShotPick*, float *range) (no direct callers: PIN_FUNC in driver)
0x00163D60 | 0x88 | NONMATCHING | 9 | CKey::Tangent (this on stack, i in ECX, ret 4). Same ops; game loads three vectors up front and spills the 3.0 splat first

New matching rules
- A 64-bit id compared/stored as `unsigned __int64` (field and by-value stack param) reproduces the "mov lo; cmp; jne; mov hi; cmp" shape and the two-dword zero store; a struct {lo,hi} copy with locals does NOT (0x160690/0x160710 MATCH only with __int64).
- convprobe `regs[...]` can list a callee-saved register that the callee merely PUSHES to save (0x160840 "regs[eax ebx]": ebx is not an input; the callee does push ebx first). Check the callee's first reads before building a stand-in with that register (cost me ~6 attempts).
- Same for convprobe on 0x159C90: eax is not an input; the real inputs were ECX=dir, XMM1=angle, stack out and g.
- Dead `CVec4 x; (void)x;` local in a function reproduces `push ebp / and esp,-16` frames (confirmed on 0x15B100).
- A callee-saved-register param that arrives directly in the original (ESI in 0x1633F0, 0x162EF0, 0x162A30, all passed straight to a callee) was never reproduced with a plain param: ours arrives in EAX/ECX and is copied. Open problem for the LTCG conv rules (member/free, 6 declaration orders tried).
- To get a stand-in param into ESI/EDI/EBX "directly" the param must be a `this`-like pointer used >=2 times after a call; an `unsigned`/value param always came from the stack even with locals taking ESI/EDI.
- Header inline out-of-line copies (CQuatPos::ToMatrix 0x13E50, TransformPoint 0x13CA0, GetQuat 0x11B10) are called (not inlined) by these functions: `#pragma inline_depth(0)` around the function forces that but also out-lines CVec4::operator=/operators; use `v.v = ...` raw copies to avoid operator= calls under it.
- A stand-in whose float param is first used as a memory operand (`x * g_global`) puts it on the stack; use a literal constant (`f * 0.0174f`) to keep it in XMM.

Split corrections
- config/tu_split.csv: none needed. Note 0x159C90 (called by 0x15A710) spans 0x159C90-0x159D5F (a ~0xD0 byte function ending before 0x159D60), not decompiled.

Merge items for header owners
- New headers (mine, added): include/camera/C_vt_003A93D0.h, include/camera/cameratuning.h. No existing header changed.
- src/camera/C_vt_003A93D0.cpp defines g_camSlopeMin/g_camSlopeMax as externs only; the driver defines them (0x3F7128 = 25.0, 0x3F712C = 90.0). config/symbols.csv mapped these to g_skidTypes+0xf560/+0xf564 which is outside the 5-entry g_skidTypes array; the real owner is a camera tuning data table (floats 25, 90, 0.2, 25, 45, 1, 0, 0.5 at 0x3F7128..).
- cameratuning.cpp uses `extern int g_replayCameraBase` (matches src/ai/ai_001.cpp decl) and `extern int g_pickupState[10]` (include/world/worldenv.h); the real types are pointer-to-CReplayCam and CVec4* at g_pickupState[4] (0x73A174).
- The ctxpack's struct matches for CCountdownWidget/CVehicleAudioCfg/CHudPlayer/CAITuning/CXNetLink/C_vt_003AB4E8 were all wrong guesses (offset collisions); none were used.

Proposed config/symbols.csv rows
0x00159C10,SlopeAngle,func,"__stdcall float(rise=xmm0? stack,run stack) ret 4",matched,camera/C_vt_003A93D0,"atan(rise/run) deg clamped to [g_camSlopeMin,g_camSlopeMax]; placeholder name"
0x0015A710,CCamRig::UpdateLookPoint,func,"this=esi",nonmatching,camera/C_vt_003A93D0,"placeholder name"
0x0015B100,CCamRig::Export,func,"this=eax arg stack ret 4",nonmatching,camera/C_vt_003A93D0,"placeholder name"
0x0015DC60,C_vt_003A975C::Prepare,func,"thiscall virtual slot2 ret 4",matched,camera/cameratuning,"sets fov 60 (slot 5-7) or 90; copies car+0x204; placeholder name"
0x00160690,AcquireSlot,func,"__int64 id on stack; caller-pop",matched,camera/cameratuning,"replay camera slot lookup/allocate (g_replayCameraBase+0x28D0/+0x2A80, key at +0xA0); placeholder name"
0x00160710,ReleaseSlot,func,"__int64 id on stack; caller-pop",matched,camera/cameratuning,"replay camera slot release (tail-jumps 0x160AD0); placeholder name"
0x00162A30,Place,func,"p=esi; stack a,s,b; caller-pop",nonmatching,camera/cameratuning,"placeholder name"
0x00162EF0,CCamCtl::Select,func,"ctl=esi subject=eax",nonmatching,camera/cameratuning,"placeholder name"
0x00163040,ShotAllowed,func,"stack p,range; caller-pop",matched,camera/cameratuning,"no direct callers; placeholder name"
0x001633F0,KeyUpdate,func,"obj=eax ctx=esi arg stack; caller-pop",nonmatching,camera/cameratuning,"placeholder name"
0x00163440,BlendKeys,func,"ret slot eax i=ecx t=xmm2 stack tbl,base",nonmatching,camera/cameratuning,"lerp between two g_pickupState[4] points; placeholder name"
0x00163D60,CKey::Tangent,func,"this on stack i=ecx ret slot eax ret 4",nonmatching,camera/cameratuning,"Hermite tangent ((p1-p0)*3/dt - t1)*0.5; placeholder name"

Context pack corrections
- convprobe `regs[...]` includes callee-saved registers that are merely saved/pushed (0x160840 ebx, 0x159C90 eax, 0x1633F0's esi is a genuine input only because it is passed through): the pack should flag a register as an input only if read before written.
- Pack mapped 0x3F7128/0x3F712C to g_skidTypes+0xf560/0xf564 (outside the array) and attached unrelated struct names (CHudPlayer, CAITuning, CCountdownWidget, CXNetLink, C_vt_003AB4E8) to offsets by coincidence; field-offset matching against structs should be dropped or restricted to the same TU.
- The pack listed callee 0x175570/0x173790 as "ai/ai_016.cpp" without conv for the register-only inputs (EDX for 0x175570); needed to disassemble them.
- Missing from pack: whether a callee's `ecx/eax` are real inputs (read-before-write check) and where the xmm index comes from (f in XMM1/XMM2/XMM3 for several callees; rule not understood).
