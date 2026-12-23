i4v (Opus): near misses in vehicles, traffic, world, game modes, app
STATUS: complete

RESULT: 3 new harness MATCHes (0x109560, 0x29140, 0x121560), 1 more ready as a merge item (0x125100), 3 improved, 0 lost.

va | size | status (harness old -> new) | attempts | note
0x109560 | - | MATCH (6 -> 0) | 5 | Mat3Mul 0x109040 declared (out, rhs, lhs): parameter order (0,2,1) or (2,0,1) = 0
0x29140 | 0x57B | MATCH (18 -> 0) | ~560 | BarTopUp: the scaled boost and the bar size read through a by-value copy (BarCopy), earned stored before fill is summed; the start-timer factor through g_game.current (same address as g_session: two names in one function is a mapping conflict)
0x121560 | - | MATCH (2 -> 0) | 135 | the random scale read by value (ReadValue) in all three places; f29a had called the two rows a harness artifact
0x125100 | - | MATCH in scratch (13 -> 0), MERGE ITEM 1 | 19 | CTrackAudio::Func_151490's parameters (pos, t, flag)
0x166C90 | 0xC4 | NONMATCHING 18 -> 10 | ~2,900 climbed | blended point bound to a const reference, point table read per point, v[0] stored through a reference. Left: the +0x18C4 load goes through EAX. With a plain read there everything agrees but ESI / EDI are exchanged (also 10), and its five callers lose their match, so the copy stays
0x19DDF0 | - | NONMATCHING 17 -> 9 | ~1,500 climbed | corners loaded a, b, c, d; edge sums as nested intrinsics bound to const references. Left: the corner load order
0x122830 | - | NONMATCHING 18 -> 12 | ~1,000 climbed | the part record indexed at every use, no `rec` pointer. Left: two instructions one step early
0x18CBC0 | - | NONMATCHING 2 | ~480 | 41 forms of Alloc (template / reference / signed size, p + size spellings) all 2
0x19FFA0 | - | NONMATCHING 3 | ~365 | no change
0x104E20 | - | NONMATCHING 6 | ~855 | 298 store orders of case 3 in place of StartSlotEase, and the climber: no gain
0x10A490 | - | NONMATCHING 6 | ~90 valid | copy sweep and parameter orders only; the climber run on it was INVALID (the source was edited under it), not repeated
0x1C8F70 0x1EFE0 0x1A6A30 0x26C20 0x25CC0 0x2A720 0x2B690 0x11A810 0x110AF0 0x18D790 0x1A3AE0 0x110420 0x23DE0 | - | NONMATCHING, unchanged | 60-1,500 each | parameter orders of the callees, by-value copies, and for all but 0x1C8F70 / 0x1A6A30 one climber run. 0x25CC0: 30 forms of the step store, 18
0x23DE0 | - | unchanged | - | the climber reaches about 34 (from 42) with noise edits; not worth landing
0x122500 | - | NONMATCHING 11 | ~590 | REJECTED a 7: the variant wrote m_1352 = 1 into a local copy, so the store was lost
0x21790 | - | NONMATCHING 11 | ~425 | REJECTED a 5: the variant assigned a local copy of g_defaultDevice, not the global
0x1A3470 0x1F450 | - | NONMATCHING 52, 51 | 17 of 32, 103 of 289 forms built | loop bounds, pins and the end clamp (0x1A3470); loop kinds and zero types (0x1F450): base is best
0x18C510 | - | NONMATCHING, unchanged | ~300 | both automatic sweeps and one climber run
0x2C640 0x1A13F0 0x19B890 0x117520 0x19D400 0x121B50 0x167150 0x1A2B20 0x111750 0x1AD120 0x156AB0 0x1B58E0 0x105BD0 0x12AC0 0x126520 0x1084E0 0x134D0 0x1A20F0 0x107950 | - | NONMATCHING, unchanged | 10-250 each | only the two automatic sweeps (parameter orders, by-value copies; both cut by their time limit on the large ones); no climber run, no hand forms. 0x1AD120: parameter orders only
0x13D10 | - | NONMATCHING 76 | 5 | copy sweep only (5 sites); parameter orders not run

HOW THE MATCHES WERE FOUND (selection)
All three landed matches and the merge item are the best of a search, not a predicted form. Three automatic methods ran over the target list:
 - parameter orders of every callee: 47 targets, 2 hits (0x109560, 0x125100);
 - one operand at a time read by value: 45 targets, 1 hit (0x121560);
 - random structural climber: about 20 targets, led to 0x29140, 0x166C90, 0x122830; two more "gains" were wrong code.
So the two rules below rest on 2 hits each. They show what VC does in those functions, not that the original source was written that way.
Climber scores before 2:00 used a weaker measure than harness.score (0x23DE0 looked like 30 -> 19 and was really 42 -> 72); the measure was fixed during the batch. Scores in the table are tuscore's.

RULES (candidates for docs/research/ltcg-matching.md; 2 cases each, more needed)
A. The declared parameter order of a CALLEE decides the lea / push / load order at its call sites even when the conv line says SAME and the note blames the scheduler. Try every order before tuning the caller (0x109560: 2 of 5 orders give 0; 0x125100: 3 orders give 0). Several orders tie, so a match does not identify the original order. Known counter-example: CFeTexDict::Alloc (1,0) gives 0x1C6850 a 0 and has been reverted three times (esc238, esc621).
B. An operand read through a by-value inline (`template <class T> T Read(const T &v) { return v; }`, what a getter does) changes which operand of a float mul / add / comiss is loaded, without changing the value (0x29140 18 -> 7 from one such read, 0x121560 2 -> 0).
C. (procedure) A climber that may introduce copies and references together can turn a store to memory into a store to a local. Read each diff for stores; 2 of the 5 improved variants I reduced were wrong this way.

SCRATCH TOOLS (build/agent_i4v/, not in tools/): porder.py + poall.py (parameter orders), copysweep.py + copyall.py (by-value reads), rnd.py + sweep.py + red.py (climber, reducer), mapc.py (names behind an address mapping conflict). porder and copysweep take 5-90 s per function. Both were started on other owners' near misses and stopped early: porder about 9 functions (only the known-false 0x1C6850), copysweep fewer than 15, no hit. The rest of the pool is untested.

MERGE ITEMS
1. 0x125100 -> MATCH: `python tools/reorderargs.py Func_151490 3 021 --apply` (one site each in include/audio/trackaudio.h, src/audio/audio_015.cpp, src/traffic/C_vt_003B1188.cpp, harness/audio/audio_015.drv.cpp, harness/traffic/C_vt_003B1188.standins.cpp). In scratch 0x151490 stays 0 and no other function of audio_015 changed. Not tested in a whole-program link.
2. include/traffic/carview.h: an EXISTING declaration was changed (Mat3Mul's parameter order; every caller is in my own files). reorderargs has already been applied for Mat3Mul: do not apply it again.

WHOLE-PROGRAM RELINK (build/relink/i4v, one relink of the six sources on build/ltcgfull_i2): 3,831 -> 3,833.
 gained by this batch: 0x29140, 0x109560. 0x121560 was already matched there and stays matched.
 The list also shows 0x66C40 gained (flow_004) and 0x3D690 lost (graphicsmgr); I replaced neither object.
 0x3D690 is reported "not emitted": the working tree now declares OpenRenderWare(int, int) while the snapshot's object still has OpenRenderWare(void), so the scorer looks for a name the old object lacks. The two links' code for it is the same (dllcmp A vs B: no difference). 0x66C40 was not traced; flow_004.cpp also has another agent's edits. Confirm both on the next full ltcgfull run.

CHECKS
 progress.py --force --no-map + tuscore against the baselines for the six TUs: 3 gained, 3 better, 0 lost, nothing else changed.
 switchcheck, constset, argroles on 0x29140 0x121560 0x109560 0x166C90 0x122830 0x19DDF0: nothing reported (argroles paired 20 call sites). annbind: nothing reported.
 The other TUs that include carview.h (app/boottask, fx/fx_001, physics/physics_001, physics/physics_002, vehicle/crashprops, vehicle/playercarrumble, vehicle/surfaces) do not use Mat3Mul and were NOT rebuilt.
 For a few minutes three compile jobs ran at once (limit 2).

BEHAVIOUR BUGS FOUND: none. UNSAFE FORMS LANDED: none.

FILES CHANGED
 include/traffic/carview.h
 src/vehicle/C_vt_003B1108.cpp
 src/traffic/C_vt_003B1188.cpp
 src/traffic/traffic_001.cpp
 src/world/world_009.cpp
 src/race/race_001.cpp
 src/gamemodes/gamemodes_013.cpp
 harness/traffic/C_vt_003B1188.standins.cpp

SPLIT CORRECTIONS: none. SYMBOLS: none.
