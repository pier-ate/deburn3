Batch j1a (Opus): AI, audio, scoring, by reading the disassembly
================================================================
Result: 2 new MATCH (0x13EF40, 0x152400), both also match in the link, 0 lost; 3 improved (0x176290 322 -> 117, 0x145F60 32 -> 2,
0x177B90 37 -> 20). Scores are per-function harness evidence; "link" = relink j1a against build/ltcgfull_i8: 3906 -> 3909, gained
0x13EF40, 0x152400 and 0x186030 (flips with load order, not mine), lost 0. In the link 0x169540 also went 424 -> 39.

va | insns | status | attempts (builds) | note
0x13EF40 | - | MATCH (21 -> 0; link 45 -> 0) | 108 | `any` declared at the top of the function IS the zero register, tested as `any == 1`; CONV_EXPOSE_BYTE(inSession). All three together (rule 3). First relink 24: the link re-read g_reverbRoom at each use; one `room` local gives 0 in both
0x152400 | - | MATCH (23 -> 0; link 23 -> 0) | ~120 | `life` read between pitch and gain, `(volume * gain) * life`, the fade reset written once per arm of `if (layer == 0)` (rule 4)
0x176290 | 537 | NONMATCHING 322 -> 117 (link 322 -> 117) | ~1,500 in 7 directed specs | branch-target lead. Both-flag arms in the game's order, one unset flag per end-of-track arm, RoadRangeClear's node is an unsigned short (rules 5, 6). Behaviour fix, see below
0x145F60 | - | NONMATCHING 32 -> 2 (link 32 -> 2) | ~50 | AssignAmbientSlot 0x147800 takes the slot first (rule 1). Left: count / j reloaded in the other order after the call; 10 loop forms + 8 orders neutral
0x177B90 | 420 | NONMATCHING 37 -> 20 (link 37 -> 20) | ~230 | RoadLaneCheck 0x1785C0 takes the planner first (25), its inlined copy with int parameters (20). Left: `movzx edi,[..]` where the game has `xor edi,edi; mov di,[..]`
0x175B10 | 363 | NONMATCHING 82 | 6 | node locals int 82, unsigned short 101; its branch rows are alignment shifts, the targets agree
0x16D420 | 1174 | NONMATCHING 640 | read only | the five branch leads are no bug: SweepKey's source already continues the loop at 0x16D520 / 562 / 583; VC lays our loop out with the call at the bottom
0x16C4B0 | 810 | NONMATCHING 52 | read only | 0x16CE17 jumps past the `mov eax,ebx` ours has extra at the join: same place, no bug. Left: scratch rotations
0x1CC910 | 363 | NONMATCHING 17 | read + parameter orders | the two jbe leads are the volume clamp's arm layout (same values)
0x169540 | 406 | NONMATCHING 39 | 7 | case 2 timer as Set() 187, `end = start + wait` 39, else form 148, reference to the timer 302, end helpers 39 / 148
0x169E80 | 138 | NONMATCHING 29 | 16 | CAITimer::Set in the first arm 66, at the end 45, with 1.0f 29; the unused argument and a reset helper neutral
0x178E10 | - | NONMATCHING 44 | ~390 | equal arms, `X ? X : 0`, member re-reads, evaluation wrappers (44-156), callee orders. Left: the game loads the racer late into EAX (0x17915B, 0x17928A)
0x171E30 | 388 | NONMATCHING 60 | 134 | velocity and matrix through one reloaded car pointer give the game's shape with racer ECX / car EAX exchanged (101)
0x1987A0 | - | NONMATCHING 26 | 18 | inlined trade helper, best 61. ScoreComboStep in the order 0,1,3,2,4 gives 25 but loses 3 matches
0x198E60 | - | NONMATCHING 9 | ~560 | 7 with `p->C8 ? p->C8 : 0` (one extra temp), not applied: nothing else supports it
0x1CC130 | - | NONMATCHING 22 | ~350 | 26 single forms + mixes with equal-arm uses
0x1CA9A0 | - | NONMATCHING 10 | 22 | exposure and type forms of gainSet
0x13FA60 | 51 | NONMATCHING 2 | 53 | listener re-read forms; any use of `player` later costs 20 or more
0x151D30, 0x151B70 | 102 / 112 | NONMATCHING 8, 8 | 10 each | the game copies the voice EAX -> EDI after the null test; ten load / test / copy forms give the same code
0x16A3E0 | - | NONMATCHING 9 | 10 | node index before the segment load: ten more access forms, best 9
0x192EA0 | 366 | NONMATCHING 7 | 9 | nine access forms of the last split read, best 7
0x149B30, 0x149DB0, 0x152CC0, 0x155FD0, 0x154A70, 0x136610, 0x194A80, 0x1935F0, 0x176AF0, 0x178630, 0x169D70, 0x1CBE00, 0x13DE10, 0x1792F0 | - | NONMATCHING, unchanged | callee parameter-order sweep each | no order better.
    0x154A70: the flow target sits in ECX in the game, EAX in ours. 0x136610: the bank is pushed after the lea of the id.
    0x194A80: the game loads frameTime first. 0x176AF0: from 0x177075 the game compares the stack copy of g and pushes the locals, ours re-reads the members.
0x14A710, 0x16FCD0, 0x16EC70, 0x175190, 0x16AAC0 | - | NONMATCHING, unchanged | read only | no named cause found
0x13FE10, 0x195DD0 | - | not attempted | | 0x13FE10's current harness score is 39 (21 was a stale build)

Behaviour
---------
0x176290 UpdateCurrentSegment. The end-of-track arms do not read "was link 0 clear" from the first part of the function. Each has
its own flag "link 0 was taken", set only to true; when link 0 is not clear the original reads it unset (stack garbage at
[esp+0xf]) and may skip link 1. Our old source shared the first part's flag, so after a lane change with link 0 clear it could skip
link 1 where the game's outcome depends on the garbage. The matching build keeps the unset flag; the port gets `false` (link 1 tried).

Item 3, the timer member: done
------------------------------
CAITimer { m_end, m_start, Set() } is now a member `m_timer` of CAIBehaviour (+0x2C) in include/ai/aibehaviour.h, in an anonymous
union with the old names m_endTime / m_startTime, so ai_002 / ai_004 / ai_017 and the harness copies stay as they are. The cast
TaskTimer() is gone from ai_003. ai_002, 003, 004, 005, 016 and score/score re-scored: nothing changed. Set() in the remaining
hand-written places does not help (0x169540, 0x169E80 above). The header now includes debug/entitymgr.h for g_worldTime.

New rules
---------
1. Arguments are evaluated right to left, so a call site shows the callee's parameter ORDER. If the game computes an object
   address after the other arguments, or keeps an index out of EAX, the callee's object pointer is its FIRST parameter (a
   member in all but name). 0x147800: 0x145F60 32 -> 2. 0x1785C0: 0x177B90 37 -> 25. A sweep of all orders over the callees of
   about 33 other near misses found no further case.
2. An inlined copy that widens `from` before `to` has int parameters with the narrowing inside:
   `int d = (unsigned short)to - (unsigned short)from` (0x177B90 25 -> 20).
3. `or bl,[..]` into the function's zero register: that flag local is declared first and is the zero register itself
   (0x13EF40). It needs the `== 1` test and the byte exposure of the neighbouring bool at the same time; each alone is worse.
4. A tie between `this` and a parameter can be broken by one equal store in each arm of a test (`if (c) x = 0; else x = 0;`): VC
   counts the uses, then merges the arms (0x152400). Only useful once every float row already agrees.
5. Four-way decisions on two flags: when the game tests flag A, then B in both arms, and lays out "A only, B only, both, none", the
   source is `if (A && !B) .. else if (!A && B) .. else if (A && B) .. else ..`, not nested ifs. VC threads the repeated tests
   away. A register diff shows only noise for this; the branch targets show it (0x176290).
6. An unset stack byte tested after a path that may set it is a flag declared without a value and set only on success:
   `bool hopped; if (..) { ..; hopped = true; } if (!hopped) { .. }` with ONE shared tail after it. The set path is threaded past
   the test and gets its own copy of the tail (0x176290: 287 -> 180 by this alone).
7. A callee parameter pushed as a full register that was loaded with `xor r,r; mov r16,[..]` is an unsigned short parameter; an int
   one gives `movzx` before the push (RoadRangeClear 0x173C40, 135 -> 127).

Merge items (headers I do not own)
----------------------------------
- include/audio/audio014.h: replace AssignAmbientSlot(driver, carId, racer, slot) with (slot, driver, carId, racer).
- include/ai/airoad.h: replace RoadLaneCheck(slot, int, from, to) with (CAIPlanner *, slot, from, to), and RoadRangeClear(uchar, ushort,
  int) with (uchar, ushort, ushort). The new forms are declared in ai_016.cpp / the driver as overloads; the old ones are defined nowhere.

Unsafe forms
------------
HOPPED_FLAG (src/ai/ai_016.cpp): an unset bool, only under `#if defined(_M_IX86) && _MSC_VER < 1400`; `#else` starts it at false.

Files changed
-------------
src/ai/ai_016.cpp, src/ai/ai_003.cpp, src/audio/audio_014.cpp, src/audio/audio_018.cpp, src/audio/C_vt_003AD188.cpp,
include/ai/aibehaviour.h, harness/ai/ai_016.drv.cpp

Checks
------
progress.py --force + tuscore --cmp: ai_002, ai_003, ai_004, ai_005, ai_014, ai_016, audio_014, audio_018, C_vt_003AD188, score/score,
race/race_001, vehicle/vehiclemodel: 0 lost (race_001's 0x166C90 went 18 -> 10 against the older base_i baseline; not mine to claim).
gate: 1 error, the expected merge item: include/ai/aibehaviour.h (owned by this batch, item 3) re-indents m_endTime / m_startTime into the
union; needs --force-gate. Two relinks were run, not one: the first showed 0x13EF40 at 24, the second confirms the fix.
Over the 40-build guide: 0x176290, 0x177B90, 0x13EF40, 0x152400, 0x178E10, 0x171E30, 0x198E60, 0x1CC130, 0x13FA60, 0x145F60. annbind clean; constset 0 rows on the changed functions; switchcheck SAME; argroles no CROSS.
