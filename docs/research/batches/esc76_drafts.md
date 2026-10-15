esc76_drafts report

Summary: 2 drafts promoted out of B3_MVP as NONMATCHING real source (0xCA090 SetHelp, 0xC3E90 Func_C3E90);
3 more promoted, measured and reverted with the exact cause written at their #if (0x111BD0, 0x18C940, 0x41480);
the rest triaged from their recorded causes, not attempted (budget). No MATCH lost. 0 new harness MATCH;
final link +1 masked-equal (FeCentreNodes 0xC40C0).

Order: blockers first (nmrank 80 x draft list: 0xD2020 blocks=4, 0xCA090 blocks=3), then smallest.
Baseline: build/esc76_before.json (copy of build/progress.json at start).
Private checker: build/agent_esc76/chk.py (esc75's, private src copy, compares with esc76_before.json).

va | size | status | attempts | note
0xCA090 | 365 | promoted, NONMATCHING (own body) | 4 | C_vt_003AB4C0 6/13 kept (SetHelpOne 0xC9F10 MATCH with SetHelp compiled and called), C_vt_003AB518 4/9 kept. The old reason (R7d re-homing of `help` in SetHelpOne) no longer reproduces; what blocked it was the drv stand-in (removed) and the annotation: no symbol, and the `#if` sat between `// FUNCTION:` and the signature, so harness.py's FUNC_RE dropped the target ("symbol not found"). Entry, frame and the Alloc call match the game. Body left: AddChild store order (parent + first two colour floats block-relative, rest through n after `add eax,8`); the game returns true and `b` is a bool (needs `bool SetHelp(.., bool)` + SetHelpOne(.., bool) and 12 harness stand-ins changed). Tried: FeAddChildInlineC (worse).
0xC3E90 | 560 | promoted, NONMATCHING (own body) | 4 | C_vt_003AB518 4/9 kept. Cause of the old block: C3E90's CVec2 locals make 0xC3D00 aligned at its FeCentreNodes 0xC40C0 call; FeCentreNodes (named CVec2 pa/pb, so W) then lost its `and esp,-8`. Game (alignscan): 0xC40C0 realign8, caller 0xC3D00 at-this-call=A = the esc75 rule. Fix: FeCentreNodes stores temporaries into the members. Control run (named locals back, C3E90 on): 0xC40C0 MATCH -> differs; with temporaries MATCH. Harness: C3E90 stand-in removed; data + SetImage (fe_setimage.h) + Draw2DSprite stand-ins added; the #if around C3E90's callee includes removed.
0x111BD0 | 251 | still B3_MVP | 3 | Promoted then reverted: RestartDriver 0x111680 MATCH -> differs. Cause (R3c): UnlinkSlot's entry registers follow its own body: ours has index in ESI and the base counter in EDI, so RestartDriver passes index in ESI. The game's body keeps a second scan pointer (EBX plus one spilled at [esp+0xc]) and has index in EDI. Tried: a separate pointer for the first scan (same code). Cause written at the #if.
0x18C940 | 286 | still B3_MVP | 3 | Promoted then reverted: IsRacerIdFree 0x18E2A0 MATCH -> differs. Cause: as the second caller of FindFreeRoadNode 0x18E2F0 (the game has two callers too) it changes that NONMATCHING body's allocation: track pointer in EBX in the loop, `sub esp,8` where the game has `push ecx`. FindFreeRoadNode then can't pass IsRacerIdFree's id in EBX, so LTCG moves it to the stack. The fix is in FindFreeRoadNode's body. Cause written at the #if.
0x41480 | 2610 | still B3_MVP | 2 | Promoted then reverted: FeViewDrawPasses 0x42AD0 MATCH -> differs. Cause (R3c): the record arrives in EDI (game EBX) because this loop-form draft is far from the game's body (frame 0x21C vs 0x2D8, unrolled stores, one variant not written). Cause written at the #if.
0xD2020 | 2464 | still B3_MVP, not attempted | 0 | esc75 diagnosis stands: the body itself is far from the game's (R3c).
0x1BCA20 | ~1600 | still B3_MVP, not attempted | 1 | The harness MATCHes it; its pure body lets LTCG hoist stores in LobbyGameCallback 0x1BAF10. Hypothesis, not tested: the game's LTCG treated it as opaque (it is EA lobby/DirtySock-side code, also called from 0xA58C6).
0x1662A0, 0x152800, 0x453F0, 0x5EC40, 0x162A90, 0x80BD0 | - | still B3_MVP, not attempted | 0 | Causes recorded at each block (esc60/p574 fold of p into cur; effects EBX->stack plus the ToFixed asm frame; sparks constant web; PickEventCar lo/hi flip; PlaceAt pos to the stack; Show needs 14 stand-ins).
0xFAE00, 0xEF600, 0x187E40, 0x1659A0, 0x1989A0, 0x10DD20, 0x118E60, 0x44170 | - | still B3_MVP, not attempted | 0 | Out of budget; see esc75's report and the notes at each block.

Per-function compare (build/pfcompare.py build/esc76_before.json after the full progress.py --jobs 4):
  matched 2623 -> 2623; LOST: none. status 0xCA090 symbol not found -> differs.
  (progress.py's own line: 2621 matched / 4247 attempted; the 5 TUs I touched were rebuilt, 516 cached.)

MVP link (python tools/mvplink.py --out build/mvp_esc76): pass 2 rc=0, unresolved=0, duplicates=0, traps=216.

Final link (finallink.py --data-at-orig --data-redirect --blob-libs --out build/finallink_esc76; finaldiff, finalclass):
  before (esc75): identical 922 / masked-equal 1389 / differs 1904; harness-MATCH-differs 308
  after  (esc76): identical 922 / masked-equal 1390 / differs 1903; harness-MATCH-differs 307
  per function vs build/finallink_esc75 (finaldiff.json rows): 1 better, 0 worse: 0xC40C0 differs -> masked-equal.
  finalclass: A 14 fns / 4720 bytes, B 293 fns / 92496 bytes (build/reports/finalclass.tsv).
  (xbe_finalize rc=1 as in earlier final links: the image isn't meant to be identical.)

New rules:
- (esc76, extends esc75) A second validated case of "a callee that realigns itself (realign8) although its caller is aligned at the call (alignscan at-this-call=A) stores CVec2 temporaries into members, not named locals": FeCentreNodes 0xC40C0 under 0xC3D00. It holds in the harness and in the final link (0xC40C0 -> masked-equal).
- (esc76, tooling) `// FUNCTION:` must be followed only by comment/blank lines before the signature, and needs a symbol when the name isn't on the signature line; an `#if` in between makes harness.py drop the target silently ("symbol not found").
- (esc76) When the neighbour a draft costs is a caller that passes the draft's register params, the draft's entry registers follow its own body (R3c). That is body work, not an interface fix (0x111BD0, 0x18C940 via 0x18E2F0, 0x41480).

Split corrections: none.
Merge items: none (no shared header changed).
Proposed symbols.csv rows: none (no new addresses).

Files changed:
src/frontend/widgets/C_vt_003AB4C0.cpp
harness/frontend/widgets/C_vt_003AB4C0.drv.cpp
src/frontend/widgets/C_vt_003AB518.cpp
harness/frontend/widgets/C_vt_003AB518.drv.cpp
src/vehicle/surfaces.cpp (comment at the #if only)
src/vehicle/vehiclemodel.cpp (comment above the #if only)
src/render/water.cpp (comment above the #if only)
docs/research/final-link.md (section "esc76")
docs/RULES.md (esc75 line extended; one esc76 line)
None of these had uncommitted changes from another agent when I edited them. The p595_ebx files weren't touched.
Scratch: build/agent_esc76/ (chk.py, show*.txt, mvplink/progress/finallink/finaldiff/finalclass logs, *.orig backups).
