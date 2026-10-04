p151_cam report
===============
va | size | status | attempts | note
0x001632E0 | 0x103 | NONMATCHING | 6 | KeyApply. Convention, frame, out-of-line Normalise and projection tail match (needs HARNESS-LINK /d2:-inlT50); front lerps differ as in BlendKeys 0x163440 (base ESI-first, table reload per pair, idx*4 kept in a register)
0x00159D60 | 0x120 | NONMATCHING | 5 | CCamRig::Start (this on stack, ret 0x18). Registers, stack args, callees match; game keeps &m_a0 in EBX and takes &row[3] into ESI only after TransformPoint, ours hoists the row[3] pointer
0x0015B540 | 0x12E | MATCH | 1 | C_vt_003A93D0::V04(CCamOut *out, float dt) (virtual slot 4; dt in stack, CamReseed 0x15B320 takes this=EAX, dt=XMM5)
0x00162D70 | 0x171 | NONMATCHING | 2 | SubjectEye. Shares the KeyApply body (inlined ProjectOnKeyLine); same front-lerp difference
0x0015EF20 | 0x176 | NONMATCHING | 8 | CChaseState::Setup (this=EBX, slot=EAX, mode=EDX). Registers and branches match; compiler computes idx*5 after table loads (game before) and uses different temp registers in the seg tests
Counts: matched 1 / attempted 5 / assigned 5.
TU progress: cameratuning 13/23 (was 13/20, no regression), C_vt_003A93D0 7/10 (was 6/8).

New matching rules
- A function that holds no vector local but is called from a HarnessEntry that does (CVec4 pa = ...PosAt) gets its EBX/this re-homed on the stack: move the vector-holding call into a noinline helper (R7d again; 0x15EF20: this arrives in EBX only after CallPosAt was split out).
- Reloading a pointer field after unrelated stores (the game reloaded [edi+0x84] before the Select call) is reproduced by a volatile member in a view struct; it also puts the register param that feeds it back in the original register (0x159D60 mode=EAX).
- Stand-in with ESI=seg(ushort), EDI=lane (0x1754B0): give seg the same load/store count as lane but never use it in arithmetic (word-width arithmetic pushes it to the stack); use the larger count on lane's partner to flip ESI/EDI.
- KeyApply/SubjectEye/BlendKeys share one lerp helper: BlendKeys is expanded inline in both (not called). A plain BlendKeys is not inlined by LTCG here; a static __forceinline copy of its body is.
- With the key-line helper in play CVec4::Normalise is inlined at default budget and out-lined at /d2:-inlT50 (needed for 0x1632E0/0x162D70; KeyUpdate 0x1633F0 also matches at T50, not at default).

Split corrections: none.

Merge items (shared headers, additions/changes)
- include/camera/cameratuning.h: KeyApply return type void -> unsigned (returns the hidden CVec4* slot, as KeyUpdate does); added struct CChaseState + CChaseState::Setup (0x15EF20).
- include/camera/C_vt_003A93D0.h: C_vt_003A93D0::V04() -> V04(CCamOut *out, float dt) (0x15B540, ret 8); added CamReseed(C_vt_003A93D0*, float) decl (0x15B320, this=EAX, dt=XMM5), CCamRig::Start (0x159D60), CCamRig::Resume (0x15A030, this=EDI, ret 4), forward decl CRigOwner. Any other TU that overrides slot 4 with the old signature must be checked (none found in src/harness).
- harness/camera/cameratuning.drv.cpp: HARNESS-LINK /d2:-inlT50 added; HarnessEntry gained a trailing CChaseState *cs parameter; CallPosAt/CallChase helpers; stand-ins for CRaceObj::IsShowingReplay, g_race, AILaneOffset; KeyApply and SubjectEye stand-ins removed (now real in src).
- harness/camera/C_vt_003A93D0.drv.cpp: stand-ins for CCamCtl::Select, KeyUpdate, SnapToGround, CCamRig::Resume, CamReseed; g_vec*, g_flowRecords defined; V04 stand-in removed.
- src/camera/cameratuning.cpp now includes game/raceobj.h and ai/aiavoidance.h; BlendKeys (0x163440) text moved above its first user (annotation unchanged).

Proposed symbols.csv rows
0x0015EF20,CChaseState::Setup,function,custom(this=EBX slot=EAX mode=EDX),medium,p151_cam,sets chase camera yaw/side from lane corner; placeholder name
0x00159D60,CCamRig::Start,function,thiscall-stack-this ret 0x18 (mode=ECX? see src; owner/mode in EAX/ECX pos=EDX),medium,p151_cam,starts the rig on a subject; placeholder name
0x0015B540,C_vt_003A93D0::V04,function,thiscall ret 8,high,p151_cam,per-frame update; vtable 0x3A93D0 slot 4
0x0015B320,CamReseed,function,custom(cam=EAX dt=XMM5),medium,p151_cam,called by V04 when m_dc==0 (not decompiled)
0x0015A030,CCamRig::Resume,function,custom(this=EDI) ret 4,low,p151_cam,called at end of Start (not decompiled)
0x001632E0,KeyApply,function,custom(h=EAX f=XMM3 stack out ctx idx),medium,p151_cam,projects ctx onto the key line; returns out slot
0x00162D70,SubjectEye,function,custom(s=EAX; out on stack),medium,p151_cam,shot eye position (live pos or projected on key line)

Context pack errors / gaps
- 0x15B320/0x15A030 show as "not yet decompiled" with no stand-in names; fine, but the pack did not say Start (0x159D60) has `this` on the stack (ret 0x18 = this + 5 args); I had to infer from [ebp+8] being edi.
- KeyApply (0x1632E0): pack lists the stack params but not that [ebp+8] is the hidden CVec4 return slot and eax returns it; the existing KeyUpdate "arg" is that slot.
- Pack showed pose of tryfn output order as unclear: tryfn prints each function's diff block BEFORE its header line in some runs (confusing when a TU has many mismatches).
- inlsweep prints "build failed" for every T when the TU does not compile, with no error text.
