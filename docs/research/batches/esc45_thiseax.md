esc45_thiseax: `this` arrives in EAX (copied) in the game, direct in EDI/ESI in our harness
==========================================================================================

Counts (progress.py --no-map <tu>, foreground, TU filter):
  TU                                    before   after
  traffic\traffic_003.cpp                3/8      3/8
  world\trafficmodels.cpp               29/66    31/66   (+RefreshTimes 0x1A5790, +UpdateModelLoad 0x1A4260)
  frontend\online\C_vt_003ABF94.cpp     20/30    20/30   (untouched)
Per-function status compared before/after in trafficmodels (tryfn header lists): only the two additions; no match lost.
traffic_003 driver probe (single call instead of loop) was reverted; the file matches its backup.

Table
va | size | status | attempts | note
0x1A13F0 | 0x9F3 | NONMATCHING (boundary fixed) | 6 | CTrafficWorld::UpdateLoad. this now `push esi; mov esi,eax` like the game (was EDI direct); 737 -> 721 diff lines. Left: frame sub esp,0x14 vs push ecx, owner==2 lock pick layout, list/mask loop homes.
0x1A5790 | 0xE2 | MATCH | 1 | CRoadNode::RefreshTimes. Was this on the stack (ret 0xC): one `float *cell` for all three arms was a 5th value live across RandomTime. Cell pointer now a local of the onlyDue arm only.
0x1A5680 | 0x10F | NONMATCHING (boundary fixed) | 3 | CRoadNode::Init. Now this=EAX copied to EDI, links=EDX as in the game (was ECX/ESI): 68 -> 36 lines. Left: branchy m_scripted store, +0x94 pair zero through a pointer with ECX=0, loop base +0x50. Three body forms tried gave identical output; reverted to the original body.
0x1A4260 | - | MATCH | 1 | CTrafficWorld::UpdateModelLoad. &g_localOwnerId escaped in harness/world/trafficmodels.btv.cpp (game reloads the owner id after CLock::TryAcquire; ours kept it in EDX).
0x1A6B40 | 0x6C9 | NONMATCHING (boundary already right) | 1 probe | CTrafficDriver::Update. Already `push edi; mov edi,eax` at start of round: it changed when p504 made Drive 0x1A7910 (this=EDI direct) real source. The p495 driver hypothesis is wrong: a single-call driver gives the same EAX copy. Note updated (stale). First diff now xmm homes of the near-racer test.
0x95430 | - | NONMATCHING (boundary already right) | 0 | EnterBrowse: this=EAX since esc29; left the entry pad (push ecx). 0x94F90 LobbyPromptCb7 MATCH. PROGRESS.md escalation-queue item is stale.

Cause (new rule, R3f in docs/RULES.md; ltcg-matching.md "esc45_thiseax"; lab research/phase4/conventions/e45_thiscopy.cpp)
- A parameter the function uses AND passes to a callee that takes it DIRECTLY in a callee-saved register R is
  allocated to R and arrives in EAX with a copy (`push R; mov R,eax`), even if nothing else writes R. Pure forwarding stays
  direct (R3a). The caller's call shape doesn't matter (dedicated entry, loop caller and aligned-provider caller
  all left UpdateLoad at EDI direct; R7 holds).
- Lab: G() this=ESI direct; F0 without the G call = EDI direct; F1..F4 with a G call (before/after/inside a
  wrapper) = EAX copied to ESI; F5 pure forward = ESI direct.
- Game evidence: 0x1A6B40 -> Drive 0x1A7910 (EDI), 0x1A5680 -> RefreshTimes 0x1A5790 (EDI), 0x1A13F0 ->
  SetLanesFromData 0x1A2770 (ESI).
- Diagnosis: if ours is direct where the game copies, the callee that takes the value in R has the wrong
  convention in OUR build (or a wrong-convention callee claims R: here CRoadNode::Init's links=ESI). Fix the callee;
  the caller follows. A probe that deletes the suspect call (UpdateLoad without the Init call gave the right
  boundary at once) confirms it in one run.
- Side finding (R6c/R6d family): g_localOwnerId 0x3FA644 must be escaped in harnesses whose functions call
  CLock::TryAcquire; the game reloads it after the call.

Changed files
- src/world/trafficmodels.cpp: RefreshTimes body (arm-local cell pointer) + note; CRoadNode::Init note (body
  unchanged); UpdateLoad note; UpdateModelLoad note (now matching, NONMATCHING removed).
- src/traffic/traffic_003.cpp: Update 0x1A6B40 note (stale cause replaced).
- harness/world/trafficmodels.btv.cpp: `void *volatile g_btvOwnerEscape = &g_localOwnerId;`
- harness/world/trafficmodels.drv.cpp: experiments reverted (it ends as it started).
- harness/traffic/traffic_003.drv.cpp: probe reverted (identical to the backup).
- docs/research/ltcg-matching.md: new section "esc45_thiseax" (the file already had an "esc45: frontend register
  homes" section from another round; this one is named esc45_thiseax).
- docs/research/ltcg-conventions.md: R3 "writes that count" bullet + experiment-table row for e45_thiscopy.
- docs/RULES.md: R3f line after R3.
- research/phase4/conventions/e45_thiscopy.cpp: new lab (tracked evidence).

Split corrections: none.
Merge items for header owners: none (no declaration changed).
Proposed symbols.csv rows: none (all addresses already present).

Follow-ups for batch agents
- Scan for the pattern tree-wide: game functions whose prologue copies EAX/ECX into ESI/EDI/EBX and that call
  a callee with that register as a direct param (convprobe), where our build takes the param directly. Then
  check that callee's convention in our harness first.
- CRoadNode::Init 0x1A5680 (36 lines) and UpdateLoad 0x1A13F0 (frame) are now ordinary body near-misses.
- PROGRESS.md: drop the EnterBrowse `this` queue item (fixed in esc29) and the 0x1A6B40 "cause not found" note.
