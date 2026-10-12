esc60_entry report (esc58 group 1: a draft's own entry convention is wrong, so its neighbour loses its MATCH when the draft becomes visible)
Baseline: build/esc60_before.json (copy of build/progress.json at start: 2597 matched / 4245 attempted).
Outcome: 2 pairs solved (both drafts now real source, harness-visible and MATCH, neighbours kept). 3 more
were diagnosed to a cause and left as drafts with the finding in their notes. No MATCH lost in the touched
TUs. The whole-tree check is the final progress run (see "Verification").

va | size | status | attempts | note
0xF96F0 DrawFeQuad / 0xF9650, 0xF96A0 | 0x160 | MATCH (draft out of B3_MVP), both neighbours MATCH | 5 | Cause: the corners were float scalar locals. With CVec2 struct copies (pts[0]=q->pos; pts[3]=q->size+q->pos; member-wise pts[1]/pts[2], uvs the same) LTCG gives quad=EAX/ctx=ECX as the game does. Bisected: the corner form alone flips the registers (v_corner.cpp: 0/3). Scale vectors as block-scoped CVec4 temporaries, separate s.x/s.y/s.z stores and colours stored [0],[2],[1],[3] fixed the rest of the body. render_008 2/3 -> 3/3. Driver: the DrawFeQuad stand-in is replaced by a Draw2DColouredVerts stand-in (pts=EAX, 4 stack args, ALIGN_NEED).
0x19F1C0 CTrafficCar::Advance / UpdateLaneLink 0x1A0B00 | 0x1E5 | MATCH (draft out of B3_MVP), 0x1A0B00 MATCH | 7 | Cause: R11/esc44 hiding in group 1. Advance's aligned body re-homed UpdateLaneLink's EDX/ESI and Attach's EBX this on the stack; then, by R3f, Advance's own `this` arrived directly in ESI. Fix: static __forceinline CallUpdateLaneLink / CallAttach wrappers; then `this` arrives in EAX and is copied to ESI, as in the game. The body also had an off-by-one segment index (the game reads e[i]-e[i-1] and e[i].m_04 after i++; the draft read one entry back: a behaviour fix for the MVP). VC7.1 compiled `(f-1)*prevLen/len` divide-first; `f = (f-1)*prevLen; f /= len;` gives the game's order. trafficmodels 31 -> 32/66, no other status changed. The harness stand-in in trafficmodels.update.cpp is removed.
0x1662A0 / Update 0x165940 (race_001) | 0x23D | NONMATCHING, kept B3_MVP | 2 | Cause found, not fixed. The game holds p (EBX) and cur = p+0x10 (EDI) apart and reuses ESI for the flow owner, so `this` arrives in EAX and is copied to ESI. Ours folds p into cur (`add ebx,0x10`), leaving EDI free, so `this` arrives directly in EDI. 0x165FA0 then copies its `this` (R3f) and Update loses `mov edi,esi`. A struct view of p (snapshots as members) did not stop the folding. Reproduced at 18/41 visible. Note added to the guard comment.
0x16E5E0 AddBox / CheckTraffic 0x16EA40 (ai_014) | 0x45B | NONMATCHING, kept B3_MVP | 2 | Cause: AddBox's own body takes this=EDI (game ESI), which moves CheckTraffic's loop counter. The game keeps m in EBX and &m->row[3] in EDI and calls 0x2C0D0 x2 and 0x13C60 out of line. Ours cached `car` in EBX (R3b) and put m in ESI. Re-reading m_racer->m_car moved car to scratch registers as in the game but not `this` (frame 0x38 vs 0x58, 239 diff lines). The body needs matching work. Note added.
0x10DD20 / Func_10DCA0 (crashprops) | 0x7DF | NONMATCHING, kept B3_MVP | 1 | Reproduced visible (12/21; it needed Is390, CRandomGen::Next, NormaliseLook and g_playerFlows stand-ins: build/agent_esc60/cp/crashprops.lab.cpp). Ours spills `this` (stack param, reloaded) with rec in EBX; the game keeps `this` in EBX all its life and rec in EDI. Body differences: one shared CMatrix slot for both inverses; 0x13CA0/0x116A0 called where ours inlines TransformPoint; frame 0xC8 vs 0x124. Note added.
0x1989A0 SlamImpl, 0x187E40 (corona: p570's file), 0x41480 FeViewPassA (the draft is a loop form; the game is fully unrolled with the one-quad variant), 0x1659A0, 0x118E60, 0x44170, 0xEF600, 0xC3E90, 0xD2020, 0x18C940, 0x52AB0 | - | not attempted | 0 | Budget. Apply the esc60 checklist: (a) a register-param callee of the draft lost its convention -> esc44 wrapper; (b) compare callee-saved writes between the game and ours.

New rules (docs/research/final-link.md "esc60"; one line in docs/RULES.md)
1. A draft's entry registers come from its body's register allocation, so treat an entry diff as a body diff.
2. Check first whether the draft's direct register-parameter callees changed convention in the visible build.
   An aligned draft body re-homes them (R11). The draft's forwarded `this` then follows by R3f (EAX copied
   vs direct). The esc44 forceinline wrapper fixes both (Advance 0x19F1C0 / 0x1A0B00, Attach 0x1A09F0).
3. Integer versus float copies pick the scratch registers. CVec2 struct copies (GPR dword moves) instead of
   float scalar locals gave DrawFeQuad the game's quad=EAX/ctx=ECX (bisected; lab build/agent_esc60/q).
4. A callee-saved parameter arrives directly only if no other value in the body uses that register. Compare
   `mov/lea esi|edi|ebx,` writes in the game's disassembly with our --dump. A free register in ours (0x1662A0:
   two related pointers folded into one) makes the parameter arrive directly there.
5. A spilled parameter is passed on the stack (0x10DD20 `this`): too much register pressure in our body.
6. VC7.1: `a*b/c` in one expression compiles divide-first. The multiply-first form needs two statements.

Verification
- render_008 (frontend): python tools/progress.py --force frontend/render/render_008 -> 3/3 (was 2/3; 0xF96F0
  symbol not found -> MATCH). The only other driver named render_008 (harness/render/render_008.drv.cpp) is an
  unrelated TU.
- world/trafficmodels: --force -> 32/66 (was 31/66; only 0x19F1C0 changed, differs -> MATCH). Only
  harness/world/trafficmodels.* compile src/world/trafficmodels.cpp.
- race_001, ai_014, crashprops: comment-only edits inside B3_MVP regions (no code change).
- Final full progress run (python tools/progress.py --jobs 4, log build/agent_esc60/progress_final.log),
  compared per function with build/esc60_before.json by build/agent_esc60/cmp.py:
  - Gains: render_008 2->3 and trafficmodels 31->32 (mine). loadscreen, C_vt_003AB500, profile_001 and
    C_vt_003B1188 went up by one each from other agents' commits.
  - gamemodes_007: a C1083 race during the parallel build; rebuilt alone with --force, back to its count.
  - gamemodes_013 61 -> 0: LNK1120, unresolved `bool g_raceOver`. src/gamemodes/gamemodes_013.cpp (and
    gamemodes_007.cpp) carry another agent's uncommitted edits (git status). I did not touch these files and
    no file I changed declares or uses g_raceOver. This is that agent's in-progress state, not an esc60 loss;
    re-check after it lands.
  - No other function lost its MATCH.
  - progress.py regenerated docs/images/progress.svg and docs/progress-history/* (tool output).

Files changed (full list)
- src/frontend/render/render_008.cpp (DrawFeQuad real body, out of B3_MVP; header comment)
- harness/frontend/render/render_008.drv.cpp (DrawFeQuad stand-in -> Draw2DColouredVerts stand-in). Note: this
  file was first overwritten from the lab copy with `cp` by mistake, then rewritten with the Write tool. The
  final content is the intended one.
- src/world/trafficmodels.cpp (Advance out of B3_MVP; CallUpdateLaneLink/CallAttach wrappers; segment index;
  two-statement scale; comments)
- harness/world/trafficmodels.update.cpp (Advance stand-in removed)
- src/race/race_001.cpp (comment on the 0x1662A0 guard only)
- src/ai/ai_014.cpp (comment on the AddBox guard only)
- src/vehicle/crashprops.cpp (comment on 0x10DD20 only)
- docs/research/final-link.md (section "esc60")
- docs/RULES.md (one esc60 line before esc44_parked)
Scratch: build/agent_esc60/ (labs q, tm, r1, ai, cp; st.py unused).

Split corrections: none.
Merge items: none (no shared header changed).
Proposed symbols.csv rows: none (both functions already named).
