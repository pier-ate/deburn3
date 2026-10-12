esc58_pairs report: the "draft costs a neighbour's match" cluster.
Outcome: 1 pair solved (UpdateTarget 0x175B10 now harness-visible, UpdateRoadDistance 0x178190 still MATCH);
3 more pairs attempted and reverted (SlamImpl, DrawFeQuad, 0x123000 reproduced only); rest not attempted (budget).
No TU match count dropped.

Cause groups (evidence in docs/research/final-link.md "esc58")
1. Draft is a DIRECT callee, its entry convention is wrong (neighbour diff only at the call to the draft):
   SlamImpl 0x1989A0 -> 0x197BE0; DrawFeQuad 0xF96F0 -> 0xF9650/0xF96A0; 0x10DD20 -> 0x10DCA0; 0x187E40 -> HitSound
   0x186BB0; FeViewPassA 0x41480 -> 0x42AD0; 0x1659A0/0x1662A0 -> Update 0x165940; AddBox 0x16E5E0 -> 0x16EA40.
   The callee's register params come from its own body's register allocation at entry. Pins (CONV_STACK) only
   push params to the stack; they cannot pull a param into EAX that the body homes in a callee-saved register.
2. Draft is an extra ALIGNED caller above a matched register-param function (diff deep in the neighbour,
   push ebx / mov ebx,[esp+8] / ret 4): UpdateTarget 0x175B10 -> 0x178190 (SOLVED); by their notes SpawnOnLink
   0x1A2B20 -> 0x1A3970/0x1A5C70, 0x12E4D0 -> 0x12AC70/0x12ACC0/0x12AD10 (via 0x12BEB0), probably 0xC3E90 -> 0xC40C0.
   Fix = esc44: call the subtree root through a static __forceinline wrapper holding no aligned object.
3. Draft body wrong in a way that changes shared code (inlining/library/XMM numbering/second caller):
   0x123000 -> 0x1202A0, 0x118E60 -> 0x118E30, DrawSparkList 0x44170 -> DrawSparks, SetItem 0xEF600 ->
   0xF0CB0/0xF0CF0, OpenCarShow FeSetScreenHeader call -> FormatOneString 0x72290, PlayAward 0x1407B0 -> Play
   0x141010 (zero register), 0xBE250 -> 0xBCA70.

va | size | status | attempts | note
0x175B10 UpdateTarget / 0x178190 | - | draft NONMATCHING (harness-visible, "differs"), neighbour MATCH: SOLVED | 3 | B3_MVP guard removed; 0x176AF0 called through `static __forceinline CallNextTargetPosition(pl)`. Without the wrapper 45 -> 44/82 (reproduced). Driver: CAIBehaviour::Update stand-in (this=EAX) + HarnessEntry5c calling p->UpdateTarget(). ai_016 45/82 before and after.
0x1989A0 SlamImpl / 0x197BE0 | 0x4B5 | NONMATCHING, kept B3_MVP | 6 | Visible it costs only 0x197BE0 (the p555 note naming ScoreMarkMet 0x1979E0 was wrong). Game: mine=EAX copied to EBX, other/arg/flag stack. Unpinned draft: other in EAX. CONV_STACK(other,arg,flag) or mine declared first: mine in EBX DIRECT. Plus an aligned driver ancestor (CONV_ALIGN16_OBJ helper; esc57): all-stack, TU 46/73. Needs the draft body's allocation (mine scratch at entry, EBX later reused for rM). Reverted; only the guard comment updated. score 49/73 before and after.
0x0F96F0 DrawFeQuad / 0xF9650, 0xF96A0 | 0x160 | NONMATCHING, kept B3_MVP | 2 | Visible (with a Draw2DColouredVerts stand-in pts=EAX): neighbours differ only in `mov ecx/eax` registers of the tail-call loads (ctx loaded first in both). Rewrote corners as CVec2 copies (the game's GPR dword copies of tl/br/uv0/uv1): still quad=ECX ctx=EAX, frame 0xA8 vs 0x90. Reverted fully. render_008 2/3 + 3/3 before and after.
0x123000 Mvp_CrashParts_123000 / 0x1202A0 | 0x783 | not solved, kept B3_MVP | 1 | Reproduced visible (playercarrumble 24 -> 23/58). The draft holds no operator+=; game has the out-of-line copy at 0x13BD0 (app_001). Reverted.
0x12E4D0 / 0x12AC70.. | - | not attempted | 0 | src/physics/physics_002.cpp and its standins had uncommitted changes by another agent; left alone. Group 2 candidate (esc44 lists 0x12BEB0).
others (0x10DD20, 0x187E40, 0xBE250, 0x1A2B20, 0x1659A0, 0x1662A0, 0x16E5E0, 0x118E60, 0x41480, 0xC3E90, 0x1407B0, 0x44170, 0xEF600, OpenCarShow) | - | not attempted | 0 | grouped above from the p551..p566/p558 evidence.

New rules (written to docs/research/final-link.md "esc58" and one line in docs/RULES.md)
- Read where the neighbour's diff starts. At its call to the draft (group 1): the draft's entry is wrong; its body's
  register allocation decides the register params (callee-saved home for the whole life = passed there directly;
  CONV_STACK and declaration order cannot pull a param into EAX). Treat as matching work on the draft (R3c).
- Deep in a matched EBX/register-param function below the draft (group 2): the esc44 wrapper on the draft's call
  into the subtree root; one wrapper covered a callee two levels down (0x175B10 -> 0x176AF0 -> 0x178190).
- A newly visible member draft needs a driver entry calling it (else "symbol not found") and stand-ins for its
  undecompiled callees (here CAIBehaviour::Update 0x169540, this=EAX).

TU counts (python tools/progress.py <tu>, before -> after):
ai/ai_016 45/82 -> 45/82 (0x175B10: symbol not found -> differs)
score/score 49/73 -> 49/73
frontend/render/render_008 2/3 -> 2/3; render/render_008 3/3 -> 3/3
vehicle/playercarrumble 24/58 -> 24/58 (source restored byte-identical to before)
Whole tree per-function comparison against build/esc58_pairs_before.json: no status lost (only 0x175B10 and
0xBEC10 changed, both symbol not found -> differs; 0xBEC10 is another agent's).
No other TU includes src/ai/ai_016.cpp (ai_014.sweep.cpp, C_vt_003B1204.road.cpp and cameratuning.drv.cpp hold
copies; ai_005.drv.cpp has its own UpdateTarget stand-in, unaffected).

Files changed (net):
- src/ai/ai_016.cpp: B3_MVP guard around UpdateTarget removed; CallNextTargetPosition forceinline wrapper added;
  comments updated.
- harness/ai/ai_016.drv.cpp: CAIBehaviour::Update stand-in + HarnessEntry5c.
- src/score/score.cpp: comment on the SlamImpl B3_MVP guard only (esc58 finding).
- docs/research/final-link.md: section "esc58".
- docs/RULES.md: one esc58 line before esc44_parked.
Touched and fully restored: harness/score/score.drv.cpp, include/score/scoreprogress.h, src/frontend/render/render_008.cpp,
harness/frontend/render/render_008.drv.cpp, src/vehicle/playercarrumble.cpp.

Split corrections: none.
Merge items: none (no shared header changed net).
Proposed symbols.csv rows: none.
