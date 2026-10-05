Batch p214_cam report

va | size | status | attempts | note
0x0015D170 | 0x1c5 | MATCH | 1 | CFlowTimer::Apply(const CCamOut*) (slot 2 of vtable 0x3AA0C4; plain thiscall member + PIN_METHOD in the driver, never made virtual because CFlowTimer is embedded in CPlayerFlow). Copies the pose fields to the four records at this+0x10/0x60/0xB0/0x100, hands #2..#4 to owner->m_states[i174/i178/i17c]->Enter, sets their m_04. TU C_vt_003AA0C4 now 4/4.
0x0015BD10 | 0x1df | NONMATCHING | 8+ | C_vt_003A9514::Setup. Logic decoded (distance, yaw, pitch of the car pos in the camera basis; m_50/m_54/m_5c). LTCG leaves this AND out on the stack (ret 8) instead of this=EDI; body diff follows (rep movsd for CMatrix copy, x87 tail). Tried: inline_depth(255) region, forceinline wrappers, hand-spelled sqrtss/fpatan under inline_depth(0), CONV_STACK(out), V04 as second caller (plain / aligned local), Begin without CONV_ALIGN_NEED. The old driver stand-in is replaced by CamLookAt / NormaliseLook stand-ins.
0x00163A90 | 0x1f8 | NONMATCHING | 3 | static SmoothTangents(CCamPathObj*): convention (this=ESI), loop structure match; the game loads neighbour vectors up front (XMM0/XMM7), keeps 4 hoisted splats XMM4..6 + a spilled 0.5 splat; ours lazier, frame 0x40 vs 0x30. Tried Vec4Sub/DivSplat chains and an __m128 by-value helper (worse).
0x00163870 | 0x21d | NONMATCHING | 3 | CCamPathObj::BuildTangents (this=EAX). Prologue, interior-key loop (normalised neighbour directions) and 3 calls to SmoothTangents match; only the two end-key tangents differ (same cause as CKey::Tangent 0x163D60: game loads vectors first and spills 3.0 before dt).
Counts: 1 MATCH / 4 attempted / 4 assigned.

New rules
- A non-virtual member that only the vtable reaches (slot of a class embedded in an aggregate): define it as a plain member and PIN_METHOD it in the driver; it matched first try with this=ECX/ret 4 (0x15D170).
- Slot copies of a CCamOut-like record are field-wise (dword moves for floats/ints, movaps for CVec4 members, byte move), i.e. member-by-member assignment, in declaration order.
- Using the helper's inline asm (fpatan/sqrtss) in-body (HAND-ASM) works for the instruction sequence but putting inline asm in a function seems to make LTCG keep all its params on the stack; same result without asm though (tested with #if 0), so cause is elsewhere (see Setup).
- Open: end-key tangents "vectors up front, 3.0 spilled first" pattern (0x163D60, 0x163870 tail, 0x163A90) is common; by-value __m128 helper loads vectors first but changes the splat spill order.

Split corrections: none.

Merge items (shared headers, all additions / padding replaced by named fields with identical offsets)
- include/camera/C_vt_003A93D0.h: CCamOut pad14 -> m_14 (float) + pad18; added m_44, m_48, m_4c after m_40; added CheckSize_CCamOut == 0x50.
- include/race/playerflow.h: CFlowTimer pad178[0xC] -> i178, i17c, i180; added b188, b189 after mode (sizeof grows, CPlayerFlow's pad is computed from sizeof so m_ab8 stays at 0xAB8); added CFlowTimer::Apply decl; CFlowState got `bool m_04` (+0x04).
- include/camera/players.h: C_vt_003A9514 pad50[0x10] -> m_50, m_54, m_58, m_5c floats (m_60 stays at 0x60).
- include/camera/C_vt_003A93BC.h: CCamPathObj::BuildTangents() declared.
- src/camera/players.cpp now includes core/maths.h, camera/C_vt_003A93BC.h, render/water.h.
- harness: camera/players.drv.cpp (Setup stand-in removed; CamLookAt, NormaliseLook stand-ins, g_camUp, V04 calls Setup), camera/cameratuning.drv.cpp (CallBuild helper), camera/C_vt_003AA0C4.drv.cpp (PIN_METHOD Apply).

Proposed symbols.csv rows
0x0015D170,CFlowTimer::Apply,func,this=ecx stack=out ret4,matched,p214_cam,vtable 0x3AA0C4 slot 2; copies pose to 4 records + Enter on owner states
0x00163870,CCamPathObj::BuildTangents,func,this=eax,low,p214_cam,NONMATCHING end-key tangents; interior keys normalised neighbour dirs; calls 0x163A90 x3
0x00163A90,SmoothTangents,func,this=esi,low,p214_cam,NONMATCHING one smoothing pass over key tangents

Context pack issues
- Pack said Setup callee conventions fine but did not mention that the driver already held a Setup stand-in (had to be removed to put the real body in).
- Pack did not identify C_vt_003AA0C4 as CFlowTimer (playerflow.h) nor that the pose copies are CCamOut fields; found by grep.
- tryfn prints every non-matching function of the TU; I used a small filter (build/agent_p214_cam/t.py).
- 0x163870 / 0x163A90 had no driver caller; CallBuild helper added (tools said "symbol not found").
