# Matching notes: src/ai/aiarbitrator.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0016AA50 CAIPlanner::InitSteering

esc65: UpdateSteering holds a CVec4 (and esp); called directly from it, CB3AIAvoidance::Update 0x16C450 took
EBX away from AddSpan 0x16F400 three levels down in the final link (esc57). A wrapper with no aligned object.

esc502: the risk query is written in an inline function (esc500: a call written in an inline candidate carries
no aligned context), so CalcRiskOfPosition 0x16FB50 keeps lane in EBX under this aligned caller as in the game.
(direct calls with the real 0x16FB50 body in the driver: lane pushed, ret 0x14, 0x16AAC0 402; through RiskAt
lane=EBX, ret 0x10, 385.)

h6a: the risk along the racer's path. The game pushes &c, &b, &a, then calls GetDirection (whose result slot becomes
the pos argument) and loads seg / lane after it, so the whole query is written in the inline function.

## 0x0016AAC0 CAIPlanner::UpdateSteering

FUNCTION: 0x0016aac0
(history: m10s 1 -> MATCH: a BLOCK_BORDER at the end of each side's CruiseSteering tail keeps VC from merging the total test's
tail into them; then one shared tail with TargetSteering behind it (two `goto target`; without the borders 88, all three
needed: 1-52; the ternary form 26; `<=` in place of `!(>)` 34). Before: NONMATCHING 1; i3a unchanged, 623 generated forms (final test, side tests, per-arm subtraction); h7a 22 -> 1: x subtracted per arm of `corner` like the total (22 -> 5, x takes XMM5) and
x halved before y (5 -> 1). Left: one branch target, the corner total test's `ja` goes to the last of the equal CruiseSteering tails
in the game, to the third side's in ours; about 60 forms of the final test keep it or are worse (an else-if, `return CruiseSteering();`,
two separate ifs 1; one shared tail 58; an inline predicate 58-155).
h6a 221 -> 22, 219 of 219 instructions: RiskAlong; one x test per side as a ternary on
`corner`, the total subtracted per arm (`y = corner ? y - m : y - m`; a plain `y -= m` 205) and one total test after the
sides with the non-corner arm first (corner first 168-175); separate variables for the channel's risk (the slot order
of a/b/c; one set for all four queries 31); the matrix pointer in a local (102 without). Left: x and y in swapped registers (game x XMM5,
y XMM6) and the two loads after RiskAlong; ~3000 climbed forms (declaration order, x - m in a local, a separate total,
compare direction, halving order) keep it.
Before: w50a 274 -> 221: the real GetChannelRisk body in the driver (harness/ai/aiarbitrator.drv.cpp; the opaque
stand-in made CalcRiskOfPosition take seg in EAX: conv line now SAME, regs[ebx esi edi]); no `racer` local (the game re-reads
this->m_racer after the first query: frame 0x24 as the game, the racer spill slot gone); the path direction a by-value temporary
bound to a `const CVec4Raw &` of the RiskAt wrapper (game: GetDirection's result slot is the pos argument); left: the game calls
GetDirection AFTER pushing &c, &b, &a and loads seg/lane after it (a direct call does that but takes lane on the stack, ret 0x14,
321; RiskAt temporaries hoist the call), the game keeps ONE Cruise tail per side shared by the corner and non-corner x tests and one
shared y test after the sides (ours merges the second arm's tails of all three sides at the end; tried w50a: x and y tests as
`corner ? x > Tc : x > T` 257 (VC joins the compares), y test after the sides nested 238 / ternary 254, x ternary + y nested 268-274,
non-corner arm first 244, switch (m_side) 280, if/else with TargetSteering in the else 251), slot order of a/b/c (game c < b < a at
+0x14/+0x18/+0x1C, ours b < a < c). Earlier w27b 385 -> 274:the early-return test is ONE block (`corner ? c > cornerThr : c > thr`) as the game
shares it (`je +0x186` / `ja +0x18f`); the same ternary conditions in the six side/corner tests, or one test after
the side switch (x and y both subtracted first), were worse (312 / 352). Left: CalcRiskOfPosition's seg arrives in
EAX (game EDI): the driver's copy of the real body is `and esp`-aligned with seg in EAX because only this caller
cluster exists in the harness (XmmBusy3/1 in AILaneLength/AILanePoint as in aiavoidance.drv: no change).
esc502 439 -> 385:the driver's CalcRiskOfPosition 0x16FB50 is now the real body (src/ai/aiavoidance.cpp) and the three calls go through the inline RiskAt (esc500), so lane is EBX and ret 0x10 as in the game; left: seg arrives in EAX (game EDI) and this ESI is set up differently, frame 0x34 vs 0x24; tried: XmmBusy3 in the AILaneLength stand-in (no change). Earlier: the hand-made stand-in took this/lane/seg on the stack; tried: CONV_STACK_THIS on UpdateSteering only, one 8-attempt-free pass)
Updates the target, the avoidance map and the heading, then decides between steering at the target and
cruising: the risk at the car's road position (or, for a racer with +0x1B61 set, along its path direction;
else at the planner's own point +0x200) is compared with the tuned thresholds, less what the planner already
accounts for (+0x740..+0x74C, or the map's per-channel risk).

Each side subtracts what the planner already accounts for. Both are subtracted per arm of `corner`: for y that
lets VC resolve the shared corner test below at each side (h6a), for x the extra uses give it XMM5 (h7a).
The borders keep each side's CruiseSteering tail apart from the total test's (only form found, m10s).

## 0x0016AF10 CAIPlanner::UpdateAttack

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
