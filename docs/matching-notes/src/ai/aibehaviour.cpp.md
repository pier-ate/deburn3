# Matching notes: src/ai/aibehaviour.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

m9s: the volatile read is the only form found that loads the start first and adds the wait to it here.

`case 5:`
esc526: laid out last in the game (jump table 0x169BB0: 0,1,2,3,4,6,7,5)

## 0x00169540 CAIBehaviour::Update

m9s 39 -> MATCH (22 builds): case 2's end time stored in both arms, the start read back through volatile. Either half alone 39 / 144.
FUNCTION: 0x00169540 ?Update@CAIBehaviour@@QAEXXZ (older notes: k1a unchanged, 25 more forms of case 2's end time (helpers returning it,
by value / reference, start first, one variable, ternaries): 39 or 144-416; i9a 424 -> 39, block layout and instruction count as in the game: the switch is
an inlined bool function, m_23/m_24 set by an inlined SetRunning, the timer at +0x2C a sub-object with an inlined Set, the owner read
before the timer is set; left: one add in case 2's cool-down, `movss xmm1,[esi+0x30]; addss xmm1,xmm0` at 0x1697E3 (ours adds in xmm0
and copies; the other rows are the jumps this shifts); operand order, timer forms and duration variables do not move it. Older: 424; i1a unchanged: the state switch in an inlined member that
returns whether the car is flagged 440, the local-racer test as an inlined bool helper 573-680 (8 forms); h9a, ~2200 climbed forms, nothing kept: an inlined
SetState(b, state, dur) everywhere, a HitByLocalRacer helper and block-local `dur`s give the game's XMM0 for dur and 417 with
one shared `waitAgain` block, but ~70 of its rows are the post-switch block, which the game lays behind case 2's StartPass
call; only a second copy of that block puts it there (411, rejected as a duplicated block). w60d 511 -> 424 (insns 405 of 406, frame 0x84 = the game's): the function-wide inline_depth(0) is gone; the steer-out step is the file-local `static __forceinline` SteerOutGoesToSlam called in case 1's `if (m_40)` and both m_40 arms of case 2 (VC merges the three expansions as the game does at 0x169687) and the cool-down chunk is BeginCoolDown(b, dur) called in cases 2, 4 and 6 (the game's copies at 0x1697BF / 0x169988 tail-merge at 0x1697EC; the top-of-function copy stays inline: its operand order differs); cases 3 and 6 write the offset as `(row[0] * dist) * sign` (two operator* calls, no named CVec4 B: frame 0xA4 -> 0x84), case 3 reads the rows through `CVec4 *row = ow->m_row` (the game's EBX = owner / EDI = &m_row[0]; the same in case 6 scored 464 against 444, so case 6 keeps ow->m_row); left: the post-switch numLocal block follows case 2's StartPass call in the game (0x169715), ours lays it after the last arm; `dur` in XMM0 in the game's cool-down compare (ours XMM1); the game stores `sign` to [esp+0xc] again after m_34 (the shared sign slot: MATCH_VOLATILE union in the siblings 0x169E80 / 0x16A4E0); previously w49x 561 -> 511: case 2 as `if (!flag) {..} else {..}` (the game's jne to the flag arm); w49x reached 482 with one source copy of the steer-out step as a `static __forceinline` helper (SteerOutGoesToSlam) called in case 1's `if (m_40)` and both m_40 arms of case 2, VC merging the three expansions as the game does at 0x169687, but only with `#pragma inline_depth(1)` / `(0)` around each call (the function-wide inline_depth(0) blocks __forceinline; lifting it lets another callee inline, 516): not kept, a per-call-site inlining switch (coordinator); the variant is saved in build/coord/ai_003_w49x.cpp; next: a form that lets the helper expand without per-call pragmas, or the per-arm SetTimer lead (the game duplicates the cool-down chunk in cases 2 and 4); older: w49b reached 482 by writing the steer-out block out three times (case 1's `if (m_40)` and both m_40 arms of case 2, the dur load after the `m_38 > 2.5f` compare) so VC tail-merges the copies the way the game's 0x169687 is reached from 0x16970A and 0x16977C, plus case 2 as `if (!flag) {..} else {..}`; rejected by the coordinator (identical duplicated blocks only to steer merging; docs/research/batches/w49b.md): find a single-copy form (a per-arm forceinline helper) that gets the merge; w22b 561, no change (reviewed only): frame 0x84 vs 0x64 and 406 vs 368 insns; the game inlines the steer-out block into case 1's `if (m_40)` and puts the numLocal post-switch block right after case 2's StartPass (its other arms jump back to it), ours lays the post-switch block after the last arm; the case 1/2 `m_40` tests are the first diff rows; prologue, early-out, expiry test, target clear block and the switch dispatch match; the per-case code follows the original's structure but the callees' conventions differ because their real bodies in this TU are themselves NONMATCHING (PickTarget arrives with this on the stack instead of EDI, StartPass/Steer/AimAtTarget likewise), and the case layout/shared tails (state 5 reset block, setTimer) then differ; tried: owner cached local (wrong: game keeps zero in EDI and re-reads +0x44), per-use owner reads, g_worldTime escaped in the driver, one shared goto-label per tail; permuter candidate once the sibling bodies match; esc526 616 -> 561: case 5 written last (jump table 0x169BB0 lays the arms out 0,1,2,3,4,6,7,5; the conv "DIFF" on 0x169E80 was a call-pairing artefact of the arm order), cool-down resets in the game's m_20-first order; tried and reverted: case 2's own cool-down copy (the game's 0x1697BF, 588) and steerOut inside case 1's `if (m_40)` (the game's 0x169687, 576): ours then lays out the if-true blocks out of line; left: the post-switch code follows case 2's StartPass call in the game (0x169715))
The behaviour's per-frame update (this=EAX; caller 0x17607E, CB3AITarget::Update): runs the attack/block state
machine (0 idle, 1 pick, 2 wait, 3/4 steer out and slam, 5 cooling down, 6 steer in, 7 line up) on the owner racer
and sets m_23 (task running) / m_24.

## 0x00169BD0 AIBehaviour_PickTarget

esc548: the game calls CVec4::Dot (0x13C60) out of line here; only this forwarding wrapper sits under
inline_depth(0), so AbsInt (core/maths.h) expands normally in the function below.

## 0x00169D70 AIBehaviour_Check169D70

FUNCTION: 0x00169d70 (MATCH l1a 10 -> 0: the first speed's car behind a ternary with equal arms. Before: h5a 10 unchanged: target / owner / slot read twice or through locals (13 forms, 10 or 12). Regalloc only: the original keeps the slot-car pointer in EAX (ours ECX), the owner in ECX (ours EDX) and the second speed's scaled index in EDX; tried: helper forceinline (not inlined under inline_depth(0)), arm order, tail form, target copy local vs none, one reused car local, dv folded into the flag compare; fixed: negative arm written `0.0f - gap < m_2448 * 0.5f` (19 -> 10); suspect: the hand-asm AbsInt's EAX/EDX use or the real field types of m_owner/m_target; esc241's ddc rewrite dropped the AbsInt flag (10 -> 70), esc345 restored the score-10 body; esc345 also tried the literal 2.2369363f, an (int) slot cast, an early owner local (all 10); esc548: out of the function-wide inline_depth(0) (Dot wrapper, maths.h AbsInt instead of the hand-asm copy): identical code, 10; esc574: permuter 600 s mix 10 (the game re-uses the index register for the car load, `mov eax,[eax+g_slotCars+0xC]`, ours takes ECX: a scratch-register tie); esc664: now that the function is out of inline_depth(0), forceinline helpers were tried for both speeds or one (SpeedMph(racer), CarOfSlot(int), CarOfRacer(racer), SpeedOfCar(CarOfRacer(..))), plus an `ov` float local and an owner-slot int local: all 10, identical code. The game's two blocks differ from each other (target: slot, index and car all in EAX; owner: ECX, EAX, EDX, EAX), ours are alike (EAX, EAX, ECX), so the two speeds are probably not the same source expression; best score 10)
f7a: five more forms, all 10 with identical code: owner view + car locals for the second speed, a `const CVec4 *`
to the target car's velocity, a pointer to the g_slotCars entry for the owner or for both, the slot index scaled
by hand (`slot *= 3`).
f38d: 15 more forms, all 10 with identical code: TU-local member accessors on a racer view (Slot() / Car() /
SpeedMph() for the owner, the target or both: an inlined member's ECX `this` preference does not show here), one
`int slot` / `signed char slot` / racer pointer / car pointer local reused for both speeds, two slot locals with
named ov and dv, `(*(g_slotCars + slot)).car`. The source form does not reach this allocation. Reading of the
game's registers: block one keeps target, index, scaled index and car all in EAX; block two takes owner ECX,
index EAX, scaled index EDX, car EAX, and the later owner reload ECX again; ours cycles EAX, ECX, EDX per new
temp (car ECX, owner EDX, index EAX, car ECX, owner EDX).
Is the target a fast enough car at a similar speed that is close ahead/behind and lined up (this=ESI,
result AL)? Caller 0x16A7F9 (UpdateGaps).

l1a: the ternary decides nothing (equal arms, m_target is not null here) and leaves no instruction; it only turns the
compiler's EAX / ECX / EDX rotation, which gives both speeds the game's registers.

The game takes AbsInt (core/maths.h) of the 0/1 speed-difference flag; esc241's plain `if (diff > max)`
dropped that and cost 10 -> 70 (esc345 restored it).

## 0x00169E80 AIBehaviour_Steer

FUNCTION: 0x00169e80
(history: m7s 29 -> MATCH, the clearing in both end-time arms (rule 2) with a BLOCK_BORDER. Before: 29, i3a unchanged, 1,655 generated forms; i1a unchanged: 462 climbed forms (inlined helpers for the cool-down, wait and timer,
car / target / owner by expression or local, arm orders); h1a unchanged: `t` instead of b->m_target in the wait test 44, the aim rows through b->m_target 44, car re-read at its use 98, t exposed 56; f38z 31 -> 29: the offset through the by-value Vec4Sub (also as one expression `Vec4Sub(..).Dot(..)`) loads t+0x40, o+0x40, then the Dot operand o+0x10 as the game; an _mm_sub_ps into `d.v` loads o+0x10 before o+0x40. Left: only the car EBX / target EDI / zero EDX homes (ours car EDI, zero EBX, target EDX) and the late `push edi` that follows from them. f38z same code (29): t / car / dur declared first, between or after the others (8 orders), a slot local; worse: Dot with the operands swapped 49 / 32, a copy of o+0x10 102; a reference local for o+0x10 or t+0x40: no change. Older: regalloc only after esc345 (71 -> 31: both unit signs through ONE MATCH_VOLATILE union, the game's shared [esp+8] slot): the game keeps the slot car in EBX, the target in EDI and the zero byte constant in EDX; ours car EDI, zero EBX, target EDX (a colouring tie: the zero needs a byte register), plus o+0x40/o+0x10 load order swapped; tried: != arm order, dur assigned per arm, dur loaded at top, dead arg = owner or 0 (same), non-volatile shared union (75), target position in a local (same); f9b: `b->m_target` re-read instead of t for the m_1920 test (same code); AIBehaviour_CanOvertake takes b in EDX, so EDX must be free at the end: the game's zero dies before that block, our target is still read in it; best score 31)
The attack's steering decision (this=ESI, no result; caller 0x1699BF): flips to the cool-down state 6
when flagged, otherwise chases (aim vector) / backs off (state 2) / ends the task (state 5).

`CVec4 d = Vec4Sub(*(CVec4 *)((char *) o + 0x40), *(CVec4 *)((char *) t + 0x40));`
by-value Vec4Sub: both positions load before the Dot operand (f38z)

`MATCH_VOLATILE union { float f; unsigned int u; } s;`
MATCH_VOLATILE: one shared sign slot for both signs (esc345: 71 -> 31; as in 0x16A4E0)

matching (m7s): the clearing stands behind both end times: the compiler joins the copies but counts the zero's uses twice, which
gives it EDX. The border keeps the first of the joined stores from moving above the branch (swapped stores: 6).

## 0x0016A0A0 AIBehaviour_StartPass

FUNCTION: 0x0016a0a0
(esc271: matches with CanOvertake unpinned in the driver, so LTCG drops its dead ECX argument as in
the game; AimAtTarget then needs its m_target read inline instead of a named local passed as the dummy.)
Starts a pass on the target (this=ESI, result AL; callers 0x1696AC, 0x169710): gives up (state 5) if
the target is too slow, otherwise aims beside it and records the side.

## 0x0016A360 AIBehaviour_CanOvertake

FUNCTION: 0x0016a360
(ddc: matches with the `if (!flag) return false; else {...}` arms (was score 31). History: the game emits the shared `return false` block right after the m_1550 test, this build at the end or after the float test; tried: nested ifs, early returns, single && condition, negated && condition, goto label in the m_1550 arm, inline bool helpers for the car test and the float test, bool `active` ternary local, forceinline helper for the segment test, ternary vs ! for the last return; suspect: source-different return-false copies merged late per esc33; best score 31)
Behaviour in EDX; result in AL. Callers 0x169AE2, 0x16A089, 0x16A2B6, 0x16A60D.

MATCH_VOLATILE: only form found that scales the index before the segment is loaded, as in the game (9 -> 0)

## 0x0016A3E0 AIBehaviour_SimilarProgress

FUNCTION: 0x0016a3e0 (MATCH l1a 9 -> 0: a MATCH_VOLATILE read of the node index in JustBehind, the only form found.
i1a 73 -> 9: the speed as an inline taking the car POINTER (61), no owner local after the speed
test and the rest in an inlined helper (41), the last test nested (9). It left: the game multiplies the node index (`lea edx,[eax+eax*4]`)
before it loads the segment into EAX, ours after two loads (the segment in EDX); ~60 forms of that access (helpers, index
locals, record pointer, byte arithmetic) all give 9, and no other function of the game has that order. Older, all from the
form with owner / target locals: h8a unchanged: 57 forms (speed / progress inlines, pointers re-read after Abs) 101-109;
h6a unchanged: 9 re-read forms 109-110 (this=ECX, and 0x16A4E0 / 0x16A7D0 lose their match),
OnEnd(b->m_owner) 78. h5a 73 unchanged: 11 more forms, every reload after the Abs moves the parameter to ECX (109-111). h2a 73 unchanged: the speed test and the distance test as inline predicates, taking the two racers or the behaviour, 80-107 (18 forms). h1a 73 unchanged: target / owner re-read after the speed test 109-111, nested ifs with one exit 94; register allocation: the game keeps the behaviour in ESI (mov esi,eax at entry) and the owner in EDI, reloading both pointers after the Abs asm block, with the segment test inlined taking the owner in ESI; this build keeps the pointers in ECX/ESI and does not reload; tried: cached locals, uncached b->m_* reads, forceinline OnEnd helper, separate lap-distance local, if/return true vs return compare; esc345: re-reading m_target/m_owner after the Abs (also with the fld/fabs/fstp spelled in the function) flips our convention to this=ECX (111-116) and costs 0x16A4E0/0x16A7D0 their MATCH; best score 73; f42b (11 variants, all 111-112 with this=ECX kept across the asm block): second locals t2/o2 loaded after the Abs, the tail through b->m_owner, the parameter variable reused for the tail (`b = o2`: the game's `mov esi,edi` is not that), an int slot local + early owner local, the speed terms as named floats, forceinline RacerSpeed / SimilarSpeed helpers. The game has EAX, ECX and EDX all busy in the speed term (slot, car, owner loaded BEFORE the first car load) which is what sends b to ESI; ours loads the owner late into EAX)
Is the target at a similar speed and just behind or level (this=EAX, result AL)? Callers
0x1696B7, 0x16A4ED, 0x16A803.

## 0x0016A4E0 AIBehaviour_AimAtTarget

FUNCTION: 0x0016a4e0
(ddc: matches in this harness. History, best score 10: the game spills the target position to [esp+0x20] and loads the sign into XMM4 right after the and/or trick, with all scalar temporaries (Dot r, sign, u) sharing [esp+0xc]; ours keeps the position in XMM4; Vec4Add for the first m_10 step took 72 -> 45; tried: t/o order, tp local vs reloaded field, Vec4Sub/operator-=, +=/Vec4Add second step, union/pointer-cast/param-cast/plain-inline sign helpers, block-scoped sign, one-expression u; esc175: 30 with the NormaliseLength stand-in as a COMDAT; esc180: 10 with the sign through a MATCH_VOLATILE union (only form giving the shared slot))
Sets the aim point for an overtaking behaviour: a point ahead of the target (scaled by the lap
distance gap), pushed sideways away from the target's side of the owner, then checks if overtaking is possible.

## 0x0016A7D0 CAIBehaviour::UpdateGaps

---- ai_004.cpp before the merge (tools/filemerge.py) ----
Flash patterns (one bit per 0.05 s), handed out in turn.

## 0x0016A8C0 CAIBehaviour::UpdateFlash

FUNCTION: 0x0016a8c0
esc144: the rotate is three statements (bit local, `>>= 1`, `|= bit << 31`); one expression folds the `and 1`.
Caller 0x169582. Steps the pattern; when the flashing ends, waits 25 s before the next.

## 0x0016A950 CAIBehaviour::TryAttack

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
