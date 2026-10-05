p332_phys report

va | size | status | attempts | note
0x00131F60 | 0x9e8 | NONMATCHING | 6 | CPhysicsBody::DrawOverlay(CPhysicsDebug *dbg, const CMatrix *matrix), this=ECX, ret 8. Stack params, PartAnchor/DrawRect/Set/ToMatrix calls and loop shapes line up. Differs only through the inliner: the game calls CVec4::operator-(0x11570) out of line in the 8 loop-1 arrows and CVec4::Normalise(0x11640) in the two tick blocks, but inlines operator- in the loop-2 arrows; flagless harness inlines all of them (regs of the 0.2/0.3 splats then live in xmm4-7 instead of memory). Good permuter/inliner-threshold candidate.
TU physics_003: 3/4 matched after (Set, DrawBoxes, DrawRect still MATCH; flagless).

Attempts: (1) first source; (2) stack-param context fix in driver (aligned noinline helper with escaping CVec4 local -> dbg/matrix arrive on stack like the game); (3) HARNESS-LINK -inlT56 (operator- becomes out-of-line, stack params OK, but DrawRect/DrawBoxes lose the inlined SetDebugUntextured and regress, so removed); (4) -inlT62 -inlfcsw30 (same output as 56); (5) for(n<2) tick loop -> two __forceinline DrawSuspensionTick calls (unrolled like game); (6) #pragma inline_depth(0) before the function (everything out of line, much worse).

New matching rules
- A big LTCG function whose header inlines are split (operator- out of line in one loop, inlined in another) cannot be reproduced by a flagless harness; /d2 -inlT56 gets the out-of-line half but un-inlines SetDebugUntextured in sibling functions of the same TU (DrawRect 0x131E30, DrawBoxes 0x131A80), so the flag cannot be used for a TU holding both. Needs per-function thresholds or the permuter.
- Calling a stack-param (and esp,-16 provider) target from a noinline driver helper with an escaping CVec4 local (`CVec4 loc = g_v[7]; g_alignSink = &loc;`) puts dbg/matrix on the stack (R7d), as in the game.
- Two identical blocks differing in constants (offsets 0xE0/0x1A0 vs 0x120/0x1E0) unroll to straight-line code only through a __forceinline helper with constant args; a `for (n<2)` with `n ? a : b` rolls into a loop.

Split corrections: none (0x131F60-0x132948 inside tu 385, 0x1319C0-0x132950; real size 0x9e8 per pack, old src comment said 0x9DF).

Merge items for header owners
- include/physics/physicsdebug.h: ADDED struct CPhysicsBody { void DrawOverlay(CPhysicsDebug *dbg, const CMatrix *matrix); } (0x131F60). Caller app/boottask 0x134D0 passes ecx=owner, push esi+0x300 (the CPhysicsDebug), push edi (matrix); boottask should call body->DrawOverlay(&body->m_debug, m). CPhysicsDebug::m_owner/m_model are still void*; DrawOverlay reads them with byte-offset views (VecAt/FloatAt/MatAt in physics_003.cpp).
- src/physics/physics_003.cpp now includes physics/partfx.h, cg1/viewcamera.h, app/racetask.h.
- New harness file harness/physics/physics_003.partfx.cpp (stand-in for CPartFxEnd::PartAnchor + real vec4.cpp copies under inline_depth(0) + real app_001 ToMatrix). harness/physics/physics_003.drv.cpp: defines g_currentView, HarnessEntry2/CallOverlay; the old HarnessEntry no longer calls DrawBoxes (DrawOverlay does).
- Model-block fields used (m_model): ent b-vectors at +0xE0,+0x120,+0x160,+0x1A0,+0x1E0, floats +0xA4/+0x164/+0x224/+0x264, scale[] +0xA70.., anchors a=+0xE80 b=+0xE90 (CVec4 each, SPartAnchors), +0xAC0 flag. Owner block: wheel vectors +0x700/0x720/0x730 stride 0x40 x8, +0x7C0/0x7E0/0x7F0 vectors, matrices +0x180 (stride 0x40) and +0xC00 (j*0x40), floats +0xF30 (j*4).

Proposed symbols.csv rows
0x00131F60,CPhysicsBody::DrawOverlay,function,thiscall(ecx=this; stack dbg,matrix; ret 8),medium,p332_phys,draws wheel/suspension arrows + rects + DrawBoxes (NONMATCHING)

Pack gaps (tools/ctxpack.py)
- Pack did not say tryfn prints the diff BEFORE each status line and prints diffs of non-target mismatching functions too.
- No mention that the caller context (aligned noinline helper) decides stack vs EBX params for a provider like this; found by trial.
- Globals 0x75DA20/0x75D940/0x75DA60/0x75D800/0x75D840 are the inlined SetDebugUntextured/BindShadowTexture state (already in physicsdebug.h), unlabeled in the pack.
