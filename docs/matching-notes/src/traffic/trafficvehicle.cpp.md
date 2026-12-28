# Matching notes: src/traffic/trafficvehicle.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc575: both ReleaseCar calls go through this forceinline helper (esc500: a call written in an inline candidate
carries no aligned context). Written directly, under aligned callers (Update 0x1A6B40), they gave ReleaseCar
0x1A3970 this=EDI/car=ESI and RestartDriver 0x111680 an `and esp` frame with car on the stack in the whole-program
link; with this and surfaces' SlotReleaseCar both keep the game's convention (ltcgfull sublink surfaces +
trafficmodels + traffic/trafficvehicle).

The body of CTrafficCar::Reset (src/world/trafficmodels.cpp), expanded inline by Update's removal path.
esc510: the matched ResetCarFields body verbatim (the flags read into a local first, stored after m_0C), as
esc508 did in entitytable.cpp.

esc687 (esc568 wrapper): Update 0x1A6B40 is an aligned frame (CVec4 d); called straight from it, UpdateLink
0x1A8EE0 -> EnterLink 0x1A9040 handed the aligned context on to CTrafficRoute::Attach 0x1A09F0, which lost
`this` = EBX in the whole-program link (hubscan: this object, depth 3).

## 0x001A6B40 CB3TrafficVehicle::Update

h3d 0x1A6B40, 15 -> MATCH: the trailer removal and the -0.06 / -0.03 brake test each written as two arms with their
own call / store (VC merges the identical tails; the extra 0.0 store is the zero use that gives zero XMM2 and 0.5
XMM3: 15 -> 11 -> 2), and m_blinkTime stepped through a float & (2 -> 0; `+=` on the member loads the global first).
FUNCTION: 0x001a6b40 ?Update@CB3TrafficVehicle@@QAEXPAUCTrafficRacer@@H@Z (history: f15b, still 15: the trailer test through a `static __forceinline bool TrailerGoesToo(v)` helper with a return per arm 53 (setne + cmp al); `float brake = m_brakeTime; if (brake >= 0.0f) { brake += g_frameTime; ..` 48 with the two-arm tail (the add loads g_frameTime first); `!(m_racerAhead[..] <= 0.0f)` 35 with the two-arm tail (comiss with a memory operand); the XMM2/XMM3 tie is as f5a left it. f5a 35 -> 15: the trailer test as `(frozen && trailer) || (!frozen && trailer && !flag)` (15); two arms each calling Remove gave 11 (VC merges the calls into the game's `je end; jmp remove`) but is a duplicated call, not kept; a `?:` condition 55. Left, 10 register rows + the 0.5 load: after Drive() the game keeps zero in XMM2 and 0.5 in XMM3, ours the reverse (-1.0 is XMM4 in both). It is an allocation tie between the zero web (6 uses) and the 0.5 web (3 uses): diagnostics that change behaviour flip it (0.5 with two uses: zero XMM2, -1.0 XMM3, 0.5 XMM4; the `0.0f >= m_18` test written twice, or route->m_18 in a local: zero XMM2 / 0.5 XMM3 as the game but 1-2 extra instructions, 40-45), so the game's IL had one more zero use or one fewer 0.5 use that leaves no code. No change (11): `m_18 <= 0.0f`, `brake < 0.5f`, `m_speed < 0.5f`, a `half` / `zero` const local, m_brakeTime += and re-read, a `lim` local for the -0.06/-0.03 choice, the horn block nested instead of the early return, `float t = m_hornTime + g_frameTime`, `m_blinkTime +=`; worse: `!(0.0f > m_brakeTime)` 50, the brake else-arm first 20. Earlier, w3c 76 -> 35: permuter lead (not applied wholesale: it moved `m_blinkTime += g_frameTime` after the arms and added a `m_blink = 0` store = behaviour change; the game adds before the arms, 0x1A6EFC): no `blink` local, phase as `float t6 = m_blinkTime * k; phase = (m_blinkTime - (((int)t6) * 0.6f)) * k` (the named product makes the game's `movaps xmm5,xmm0` copy; 76 -> 50 without it, 35 with; `float blink` local 68), explicit parentheses, `0 != (...)` test and unbraced-cast-free m_17b ops (76 -> 50), while-loop for the second racer loop (neutral); left: zero/0.5 constants in xmm2/xmm3 swapped (game zero = xmm2), the trailer test order (game: `cmp [g_trafficFrozen]` first, then `cmp ecx` duplicated per arm; `(frozen || !(m_174&2)) && m_trailer` gives another layout, 40); older: esc510 93 -> 76: ResetRouteFields = the matched Reset 0x1A0940 body verbatim (flags local); esc414 184 -> 93: the driver now has the real call-free bodies of Unlink 0x1A06F0 / Clear 0x1A0600 (xmmclobber MORE!: the game keeps the loops' zero in XMM2 across them into the inlined FreeRoute; 128), `int param = (int)route->pathParam` converted before the mode test (the game's cvttss2si sits above the je, 97), the brake step as `float brake = m_brakeTime + g_frameTime` inside the test (93); no change: `m_blinkTime += g_frameTime`, `g_frameTime + brake` (97). Left: the brake add loads g_frameTime first (the game adds it as the memory operand to the compare's XMM0), and ours stores m_blinkTime + g_frameTime before the phase maths where the game re-reads m_blinkTime and adds after the 0.5 > phase compare; earlier esc45 note: `this` now arrives in EAX and is copied to EDI like the game, since Drive 0x1A7910 (this=EDI direct) is real source: a function that passes its own used `this` to a callee taking it directly in a callee-saved register receives it in EAX and copies it; first difference now the float constants/xmm homes of the near-racer test (game xmm3/xmm4, ours xmm2/xmm3) and the jle displacement; block layout (nearAny arm, removal as the else-arm last), loops, timers and the inlined Remove now follow the game; tried: if/else restructure of the route test, local copies for the brake/blink/horn timers, driver loop with a live index in the harness (no effect on the convention: a single call gives the same EAX copy))
Per frame, per traffic vehicle (this=EAX; racers and count on the stack, ret 8): works out which racers are
close (m_17b bit per racer, the g_trafficSystem near lists), removes a vehicle that ran off the end of its
lane, then updates its link, places/reacts/drives it and runs the brake, indicator and horn timers.

`int param = (int)route->pathParam;`
esc414: converted before the mode test, as the game (cvttss2si above the je)

`#define g_trafficModelTab IN_OBJECT(g_vehicleStats, 0x88, const int (*)[])`
0x004795E8, q30x: was a name of its own, defined nowhere (stride 0xB0 by +0x176; dword 0 -> +0x168)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

## 0x001A7210 CB3TrafficVehicle::Setup

FUNCTION: 0x001a7210 ?Setup@CB3TrafficVehicle@@QAE_NHE@Z
(esc244, ddc body.) The axles are reset by the inline member CTrafficAxle::Reset (a member, not a free helper:
that keeps the body load below the axle stores), and the +0xCC floats are real members (m_cc) so the m_176
load schedules above their stores.
Initialises a freshly popped driver for a vehicle type (flags & 1: scripted).

## 0x001A7910 CB3TrafficVehicle::Drive

h3d (90 holds; 548 toggle combinations and 9 forms): step / dt stepped through a `float &`, step built in two or
three statements, g_frameTime at each use, k as if/else, other clamp spellings: none under 90 (123-164 by reference).
h8v 90 -> 76: the axle position copied through a named reference (`from`).
i1v 76 -> 43 (about 1100 builds): the first `delta * step` through the operator (60), then g_frameTime read into dt before
the target is built (43). Left, besides jump distances: the 2250 arm multiplies by g_frameTime from memory in the game,
ours reloads it into XMM2 first; and `movaps xmm1,[row 2]` stands one row later than in the game.
m7s 43 -> 39 (36 builds): row 2 read into a local in front of the axle's stores, the splat as the first factor. The 2250 arm:
g_frameTime or a volatile dt read there 121-183, `dt *= 225` 189.
m11s (35 forms, 39 holds): dt read volatile / `* one` with g_frameTime in the arm 125-184, `m = _mm_mul_ps(fwd, splat)` in any form 53 (the
product is then right but fwd takes XMM0 for XMM1), the operator on row 2 66, equal arms on the 2250 product 39.
m21s (23 forms, 39 holds): g_frameTime instead of dt in step 84, in the 2250 arm 157, in the 225 test 129; the axle product split or accumulated 39 / 53.
t8x (39 forms, 39 holds): no dt local, `step = speed + g; step *= g_frameTime;` and a volatile g_frameTime in the 2250 arm: 41, 518 instructions, all right
but the arm's operand order (game: k times [g_frameTime]) and fwd / splat in XMM0 / XMM1 (keys tie at 72, fwd is defined first; arms 57-185).
m47x (19 builds, 39 holds): the splat in two / three / nested equal arms or as an intrinsic inside the sum 53, in a helper 95; g_frameTime through a pointer in
equal arms 113-184; k inside the block, or multiplied by the constant first 41-55.
m58x 39 -> MATCH (47 builds, plain C++): (1) g_frameTime at each use, no local. The 2250 arm then multiplies g_frameTime by k, the game k by g_frameTime:
VC puts the operand with the larger symbol number first, and k's number was 16h against 21h of the global. With ten or more named values in front of k (any ten:
10 to 24 dead locals also give 0) k is numbered in the next chunk (C0h). The names route .. dodge below are those ten; `lateral` + `right` and `slow` + `push` go
together (each pair moves the later pointers' numbers by two, one pair alone gives 43). (2) Axle 0's stores through `this`, not `ax`: then row 2 can be read behind them
in the source and the scheduler lifts the load over them, as in the game (0x1A7D6D).
FUNCTION: 0x001a7910 ?Drive@CB3TrafficVehicle@@QAEXXZ (m58x MATCH; history: h2d 171 -> 90: `const float &speed = m_speed` (VC then loads the member first in each product), one `dt` local, the whole `delta = Vec4Add(..)` written in both arms (the game stores the splat scale separately in each), and the two DriveAxle offsets splatted from named floats. Left: the game multiplies step by dt in place and frees XMM2, then re-reads g_frameTime in the 2250 arm; ours loads dt first, keeps `old` in XMM7 and step in XMM6. Tried about 450 forms and combinations of parenthesised terms (Sqrt(1 - (s * s)) helps only with the global written in the arm: 106; `dt` in the arm: 90); w49aa 237 -> 171: the second DriveAxleAt is split: `DriveAxleDir(this); float rd = row[2].Dot(row[0]); row[3] = ax[0].pos - row[2] * m_150;` (the game computes rd BETWEEN the new row 2 and the row-3 store of the second axle step; the one-helper form put the Dot after both: 237 -> 171, 29 `moved` rows gone). Left (all one cascade): the game's step lives in XMM7 (`movss xmm7,[m_speed]; addss xmm7,xmm2; movss xmm2,[g_frameTime]; mulss xmm7,xmm2`, g_frameTime then destroyed in place by `* 225` and re-read for the 2250 arm), ours puts g_frameTime in XMM7 and step in XMM2 (spilled to [esp+0xc], so every later step use reads the slot). Tried this round, all worse: `float spd = m_speed` local (194), `g_frameTime * (m_speed + g)` (189), `step = m_speed + g; step *= g_frameTime` (189), `ft` local for step and the 225 test (178). w3c 255 -> 237: `step = ((m_speed + g) * g_frameTime)` (parenthesised, m_speed first as the game's movss xmm7,[m_speed]; addss xmm7,xmm2); parenthesising the 225/2250/10 expressions lost it again (255), `ft` local 244/260; left: ours keeps g_frameTime in XMM7 (game XMM7 = step, ft in XMM2 then reloaded from memory for the 2250 arm); esc435: the m_bc sway `x*-0.05f + m_bc` compiled to subss of +0.05; a named product `sway` keeps the game's mulss [-0.05] + addss (0x1A80DB): 289 -> 255; esc429 BEHAVIOUR FIX: the k test is `g_frameTime * 225 > m_speed * step` (the game multiplies XMM2 = g_frameTime by 225.0 at 0x1A7AE7), not `g * 225`; score 276 -> 289 with the fix (the game re-reads g_frameTime for the k arm, ours keeps it in XMM7; tried a `ft` local for step and the test, 297; `(m_speed + g) * g_frameTime`, 289). Older note: frame 0x38 and the first 88 lines agree; then the game loads m_speed into XMM7 and g_frameTime into XMM2 for step = (speed + g) * ft and keeps the g_frameTime operand in memory for k, where ours folds m_speed/g_frameTime as memory operands (and loads ft into a register for the k arm); the rest differs by that register cascade; tried: delta kept as one function-scope CVec4 (frame 0x48), dt/speed local copies, g_frameTime * (m_speed + g), m_route reloaded for the frame and lateral)
One driving step along the lane frame (this=EDI): moves axle 0 toward the lane's target, then rebuilds
the vehicle basis from the two axles and eases the steering/lean values.

m58x: the named values from here to `dodge` are counted, see the note above

m58x: axle 0 through `this`, not `ax`: the compiler then knows that these stores leave row 2 alone

## 0x001A8220 CB3TrafficVehicle::InitaliseTrailerPosition

FUNCTION: 0x001a8220 ?InitaliseTrailerPosition@CB3TrafficVehicle@@QAEXXZ
(esc114: the scaled row is `prod = at; prod = prod * k;`, a copy scaled in place; `prod = at * k` swapped
the at/prod XMM registers, score 31.)
Places every towed vehicle in the chain behind this one (this=EAX): copies the lead's state,
derives the trailer's two axles from the lead's frame and refreshes the racer distance lists.

## 0x001A8640 CB3TrafficVehicle::UpdateTrailerPosition

FUNCTION: 0x001a8640 ?UpdateTrailerPosition@CB3TrafficVehicle@@QAEXXZ
h3d 103 -> MATCH: m lives in a slot because CVec4::operator-'s asm names it (`-m->row[0]`), not because it is exposed:
CONV_EXPOSE removed, and the lead copy goes to m_matrix, not *m (458 -> 99); numRacers is read in front of the m_174 test
(86); the rebuilt at row is m_matrix.row[2] at every use, no pointer (37 less); tgt in two statements (6);
m is taken before the five lead copies, which keeps EAX busy, so the bytes go through DL (4 -> 0).
Older notes. esc446: a CVec4 reference for ax[1].m_pos's xyz stores (217), the list caps
(BEHAVIOUR FIX, 188), m_10c re-read for the axle copy (184), the copy through SAxleCopy (dword quad moves, 137).
esc448: plain `ax[1] = *(CTrafficAxle *)..` copy with the header's named STrafficQuad union (the game's
`add eax,0x30` source pointer and dword quad moves): 103. The anonymous-union form copied both members (192).
Per frame: re-places a towed vehicle (this=EDI) behind the vehicle it follows (m_10c): the hitch point
is the lead's position plus its at row * m_134; the axles follow it, the frame is rebuilt from them, the
wheel roll angle advances and the racer distance lists are refreshed (the PS2 build's
CB3TrafficVehicle::UpdateTrailerPosition). A removed lead (m_17a & 1) just copies the lead's frame.

esc446 BEHAVIOUR FIX: the game caps both lists (8 near cars, 25 AI candidates; 0x1A8B3D, 0x1A8B63).

## 0x001A8C30 CB3TrafficVehicle::ReleaseRoute

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

## 0x001A8C90 CB3TrafficVehicle::Reset

---- traffic_004.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x001a8c90
Three callers (the traffic set-up loops at 0x1A1100, 0x1A1813, 0x1A1E73).
Matching notes: m_17a is read into a local right after the memset (esc297); the zero vector for m_60
is formed at the top and stored late, so its XMM3 is live across the 0/-1/1 constants (esc303: also
fixes the +0xC4/+0x11C store order); the driver must not escape g_trafficHornCycle (the pop edi
placement before the tail stores).

## 0x001A9040 CB3TrafficVehicle::EnterLink

---- traffic_005.cpp until q2x (tools/filemerge.py) ----
Starts honking at racer i (one horn pattern of five, handed out in turn). esc343: the game expands it
in both callers (0x1A9360 idiv by 5 inline, 0x1A9600 too); plain `inline` left it out of line under
the driver's -inlT56 thresholds, which cost both callers and DoTraffic's convention (147 -> 70, 213 -> 152).

## 0x001A9170 CB3TrafficVehicle::DoTrafficBehaviour

FUNCTION: 0x001a9170
f9a: MATCH (38 -> 0) with the first loop's difference as a declared-then-assigned CVec4 (`CVec4 rel; rel =
Vec4Sub(..);`, the esc369 form of 0x1A9360): the game loads row3 before pos and copies the difference for the
multiply; the loop-head padding went with it. `m_matrix.row[2].Dot(rel)` stays at 38, a `float *` walk 14.
(history, when NONMATCHING: game this=EAX copied to ESI, now kept in XMM5 and the 0.4 store not tail-merged; ours this direct in ESI, now in XMM2; tried: named CVec4 d in loop 1, dropping the driver inliner-threshold line - both score-neutral; suspect: R3f - our ApplyNiceOncomingBehaviour 0x1A9600 takes this on the stack - push esi - where the game passes ESI; game ApplyNiceOncomingBehaviour re-reads m_route with no route local and keeps dodged in a stack byte, so drop its route local first; esc228: done (ApplyNiceOncomingBehaviour re-reads m_route, neutral for both); DoTrafficBehaviour' only register param is this, so no declaration order applies: the cause is ApplyNiceOncomingBehaviour's this-on-stack entry (R3f); best score 63; hk3_27 tried: `now` read after the vector loop (85), `reacted` inside the speed block (74), else-nested oncoming call (63, same): all no better; esc343: StartHorn __forceinline (the game expands it in both callees) 63 -> 60 and DoTraffic now takes this in EAX (convprobe SAME); left: Oncoming takes this in EDI (game ESI) so ours copies this to EBX/EDI, now XMM2 vs XMM5; an esc44 wrapper on the oncoming call is not needed (same 152 for the callee, 66 for this); best score 60; esc405: with 0x1A9600 matched (GetFrame stand-in this=ECX) 60 -> 38: left the first loop (ours jumps over loop-head padding, `jmp; lea esp,[esp]; nop`, the game has none) and its XMM numbering (game: row3 into XMM0 first, pos-row3 in XMM2 then copied to XMM0 for the multiply))
Caller 0x1A6E20 (0x1A6B40).

m47x: no CONV_STACK pins here or in the two callees: the conventions come out right without them, and the pins let
0x1A20F0's `view` escape in the whole-program link (17 -> 3 rows there).

## 0x001A9360 CB3TrafficVehicle::ApplyNiceSameWayBehaviour

FUNCTION: 0x001a9360
esc343: StartHorn expanded inline 147 -> 70. esc369: MATCH from three source changes: racers[i] read at
each use with no racer pointer local (racer ESI / frame EAX as the game, 70 -> 28), the side vector as a
declared-then-assigned CVec4 (`CVec4 rel; rel = Vec4Sub(..);`: the game loads row3/row0 before pos, 28 -> 6),
and the 10 m check nested inside the `dist < 25 && ahead < 0` test (constant hoist order, 6 -> 0).
A racer coming up behind: move over, away from its side.

## 0x001A9600 CB3TrafficVehicle::ApplyNiceOncomingBehaviour

FUNCTION: 0x001a9600
(esc405 match: the GetFrame stand-in takes this in ECX like 0x19FFA0, 152 -> 96; ONE `return dodged` at the end
that the failed tests jump to (the game spills dodged=0 across the GetFrame call: `mov cl,[esp+0x13]`), 96 -> 50;
the +-20 test as `!(side > -20 && side < 20)`, 50 -> 38; a `&racers[i].pos` pointer (`lea edi,[..+0x30]`), 38 -> 1;
the GetFrame output local is a CMatrix (0x40 bytes: frame 0x68), 1 -> MATCH.)
A racer ahead: swerve if it is beside the lane.
