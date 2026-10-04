p91_ai report
=============
va | size | status | attempts | note
0x00171D90 | 0x92 | MATCH | 2 | CB3AIDriver::UpdateBoostGrant (name placeholder; this=EDI). amount loaded via `char *car`, `((CBoostBar*)(car+0x119C))->Add(amount)`; the form `bar->Add(bar->m_size)` gave ESI=racer
0x00174EE0 | 0x8e | NONMATCHING | 3 | CRoadSeg::AdvanceNode(node, delta) = member twin of RoadAdvanceNode 0x174F70. Depends on RoadNextOnLink 0x174FE0 convention (link=EAX seg=ECX node=EDI) which we cannot reproduce; ours this=EDI/node=ESI. Link-0 step expanded by hand (original inlines it, calls out of line for link 1)
0x00175020 | 0x96 | NONMATCHING | 3 | CRoadSeg::StepLink: body identical (ClearAhead(next,1) is expanded in the original: hand-write the loop), only this/link arrive EAX/ECX instead of ECX/EAX + push order. Untried: free (link, seg, node) form with inline member forwarder
0x00178520 | 0x9a | NONMATCHING | 5 | CRoadSeg::LaneState(pl, node) (this=ECX, pl=EDX, node on stack). Same ops; original keeps nodes array in ESI (push esi at entry, index in ECX), ours uses ECX/EAX
0x001727C0 | 0xa6 | NONMATCHING | 4 | CB3AIDriver::CalcDifficultyIndex: ESI/EDI swapped only (original numRacers=EDI, pickup ptr=ESI). Re-reading g_raceState.numRacers after qsort was required to match the post-call reload
0x00171100 | 0xa1 | NONMATCHING | 2 | C_vt_003B1204::Slot7, returns bool (aidriver.h said void: changed). Same voice-claim loop problem as 0x18C3D0
0x00171D90 aside: 17/31 matched in ai_016 (16 before), C_vt_003B1204 4/5.

Counts: 1 matched / 6 attempted / 6 assigned.

New matching rules
- A member that inlines a small helper only with a constant argument (StepLink: ClearAhead(next,1); AdvanceNode: RoadNextOnLink(0,...)) must have that helper hand-expanded; calling it (non-inline, /Ob1) gives an out-of-line call.
- Re-read a global the original reloads after an opaque call (numRacers after qsort) by naming the global in the loop condition, not via a local.
- A CBoostBar::Add call set up as (eax=racer, ecx=[eax+0x11d0], esi=eax+0x119c): load the amount through the racer pointer into a local first, then call on the casted bar.

Split corrections: none.

Merge items (header owners)
- include/ai/airoad.h: added `struct CAIPlanner;` forward decl before CRoadSeg, and members CRoadSeg::AdvanceNode (0x174EE0) and CRoadSeg::LaneState (0x178520).
- include/ai/b3aidriver.h: NEW header, CB3AIDriver view struct (m_racer +0x7A0, m_difficulty +0xA11, m_a17..a19, m_a2c; CalcDifficultyIndex, UpdateBoostGrant).
- include/ai/aidriver.h: C_vt_003B1204::Slot7 changed `virtual void` -> `virtual bool` (stand-ins updated in harness/ai/ai_014.drv.cpp, harness/vehicle/vehiclemodel.drv.cpp, harness/ai/C_vt_003B1204.drv.cpp).
- src/ai/ai_016.cpp now includes <stdlib.h> (qsort) and game/racers.h; harness ai_016.drv.cpp defines g_raceState, g_worldTime, qsort and CBoostBar::Add stand-ins and the CRoadSeg::StepLink stand-in was removed (real body in src).
- NOTE: progress.py vehiclemodel shows DRIFT for 0x18C2C0, 0x18DD20, 0x18E2F0 (annotated matching, harness differs); I only touched the Slot7 stand-in there, probably p90_veh's concurrent edits.

symbols.csv rows (new addresses only)
0x00174EE0,CRoadSeg::AdvanceNode,function,custom(this=ecx node=eax delta=stack ret 4),low,p91_ai,member twin of RoadAdvanceNode 0x174F70; link-0 RoadNextOnLink inlined
0x00171D90,CB3AIDriver::UpdateBoostGrant,function,custom(this=edi),medium,p91_ai,grants boost via CBoostBar::Add(m_size) when m_a2c elapsed; called from Update 0x171A10
0x00178520,CRoadSeg::LaneState,function,custom(this=ecx pl=edx node=stack ret 4),low,p91_ai,returns 4 blocked/1 free/planner side flags
0x00171100,C_vt_003B1204::Slot7,function,thiscall,medium,p91_ai,virtual slot 7 returns bool; claims an AI engine voice (twin of 0x18C3D0)

Context pack issues
- tryfn.py prints the diffs of every NONMATCHING neighbour when a target symbol is not found; annotations need the mangled symbol (`?StepLink@CRoadSeg@@QAEPAU1@HPAG@Z`) for members, plain names are "symbol not found". harness.py --only did not filter the --show output.
- Pack said CB3AIDriver exists; no header/struct existed (created include/ai/b3aidriver.h). Pack did not mention 0x171100 is the override of the already-decompiled 0x18C3D0.
- Pack listed no stand-in for CBoostBar::Add usable by ai_016 (only other drivers'); the CRoadSeg::StepLink stand-in in ai_016.drv.cpp was not flagged as conflicting with the new real body.
