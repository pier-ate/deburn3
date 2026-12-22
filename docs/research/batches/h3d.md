h3d (Opus): traffic, continuation of h1d / h2d. DONE. 6 new MATCH, 2 improved, 0 lost, 1 worse (harness reason below).
15 of the 18 targets tried; the three large ones (0x1A2B20, 0x126520, 0x19F560) not worked on.
Baselines: build/agent_h3d/*.base.json (tools/tuscore.py --save before the first edit).

va       | size | status | attempts | note
0x120F30 | 1132 | MATCH (83 -> 0)  | ~75  | PoolCarUpdate; rules 1, 2, 3, 4
0x1A55D0 |  162 | MATCH (25 -> 0)  | 27   | CGlowModelRef::Streak; rule 1
0x1A0750 |  487 | MATCH (83 -> 0)  | 32   | CTrafficRoute::FindLink; rule 5
0x1A8640 | 1511 | MATCH (103 -> 0) | ~330 | UpdateTrailerPosition; rules 6, 7
0x1A6B40 | 1737 | MATCH (15 -> 0)  | 23   | CB3TrafficVehicle::Update; rules 8, 9
0x1A0B70 |  974 | MATCH (23 -> 0)  | 13   | TrafficCarLaneOffset; rule 8
0x1A20F0 | -    | NONMATCHING 148 (was 159) | ~270 | TrafficUpdate: three statement orders; pos stays an __m128
0x126520 | -    | NONMATCHING 491 (was 496) | 0    | only from the real VelocityAt body in the harness; source not worked on
0x107950 | -    | NONMATCHING 65   | ~800 | 60 with `return false` in an int helper + `n == 0`: not applied
0x1A3AE0 |  918 | NONMATCHING 44   | 10   | 7 forms gave 44, 46 or 103; 2 did not compile, 1 gave no score
0x1A3470 | 1151 | NONMATCHING 52   | ~125 | without CONV_EXPOSE(path) best 77; the expose is probably not original
0x121560 | -    | NONMATCHING 38   | 28   | the up/dn clamp gives the same code for nearly every source form
0x122830 | -    | NONMATCHING 18   | 15   | three independent instructions one slot off
0x1A7910 | -    | NONMATCHING 90   | ~560 | step/dt register cascade; nothing under 90
0x125E20 | -    | NONMATCHING 141  | 476  | nothing under 141
0x19FFA0 | -    | NONMATCHING 3    | 8    | float & on the square: 3 or 17
0x1A2B20 | -    | not-attempted    | -    | read only
0x19F560 | -    | not-attempted    | -    |
0x1A4710 | -    | worse 585 -> 648 | -    | RenderTraffic (not a target): the harness FxGlowStreak is the real body now, so
                                          origin / vel no longer escape; the draft was tuned against the wrong stand-in

NEW RULES
1. A harness stand-in with CONV_STACK(p) on a pointer parameter, or one that stores the pointer, makes the caller's
   locals escape: wrong stack slots, unfolded `subps x,[m]`, other GPR order. Link the real body instead.
   0x120F30 (VelocityAt 0x1066A0), 0x1A55D0 (FxGlowStreak 0x187BE0: 25 -> 2, then 0; the same source scored 45 with the
   old stand-in), 0x126520 (496 -> 491). tools/ptrescape.py does not see CONV_STACK escapes.
2. A difference vector passed to a call gets its own local (`closing = vb - va`): it then shares the calls' return slot
   (0x120F30, 83 -> 64).
3. A vector whose address goes into an asm operator escapes and lives through its whole scope: declare it with the outer
   vectors when the game keeps it apart from earlier locals (0x120F30, 47 -> 9).
4. A reference local for the last read-modify-write of a member keeps its store above the next compare (0x120F30, 9 -> 3);
   two adjacent `if (!flag)` guards instead of a nested one fixed AL/CL (3 -> 0).
5. A clamp of a 16-bit local re-reads the member and steps it (`last = (unsigned short)table->count; last--;`), not
   `count - 1`: `mov cx,bx; dec cx` and the register homes follow (0x1A0750, 83 -> 18); a store per if/else arm, not
   `?:` (18 -> 0).
6. A pointer local in a stack slot may be there because operator-'s asm names it as `this`, not because it was exposed:
   drop CONV_EXPOSE and write the whole-matrix copy to the member, not through the pointer (0x1A8640, 458 -> 99).
7. 0x1A8640 details: a value read before the guard even if only used inside it (99 -> 86); a pointer local taken before a
   group of byte copies keeps EAX busy so the bytes use DL (4 -> 0).
8. `x -= y` / `x += y` through a `float &` local (of a local or a member) makes VC treat the result as a register variable:
   loaded early, left operand first, not destroyed by the next multiply. By-value locals, compound assignment on the
   variable itself and helpers gave the old code. 0x1A0B70 23 -> 0 (~100 earlier forms had failed), 0x1A6B40 2 -> 0
   (`blinkTime += g_frameTime`). It did NOT help in 0x121560, 0x1A7910, 0x125E20 or 0x19FFA0.
9. A constant-register swap (game 0.0 in XMM2 / 0.5 in XMM3, ours reversed) with otherwise equal code can mean the
   original stores the constant once per arm and VC merged the identical tails: write the `(a ? k1 : k2) > x` test as
   two arms with their own store. 0x1A6B40 11 -> 2. The same for a call ending two arms (`if (frozen) { if (t)
   t->Remove(); } else if (..) t->Remove();`, 15 -> 11), which f5a had measured but not kept as a duplicated call.
   Merged arms made 0x121560, 0x1A0B70 and 0x1A3470 worse: try it where a constant's use count looks off by one.

MERGE ITEMS
- Sweep the other harness files for stand-ins of VelocityAt / FxGlowStreak, and for CONV_STACK on pointer parameters.
- tools/ptrescape.py: count CONV_STACK(p) of a pointer parameter as an escape.
- RenderTraffic 0x1A4710 needs tuning again against the real FxGlowStreak body.
- No shared header changed. No split corrections. No symbols.csv rows.

BEHAVIOUR BUGS: none found.

FILES CHANGED
src/traffic/traffic_001.cpp, src/traffic/traffic_003.cpp, src/traffic/C_vt_003B1188.cpp (annotations only),
src/world/trafficmodels.cpp, harness/traffic/traffic_001.tow.cpp, harness/traffic/C_vt_003B1188.wheels.cpp,
harness/world/trafficmodels.standins.cpp

CHECKS
progress.py --force --no-map per TU: traffic_001 11/13 (was 10), traffic_003 7/8 (was 5), C_vt_003B1188 22/28 (same),
trafficmodels 57/66 (was 54). tuscore.py --cmp against the baselines: 6 gained, 0 lost. datacheck.py: no data-operand error
in the MATCHes of traffic_001, traffic_003 and trafficmodels. argroles.py on the 6 new matches: no CROSS / ADJ rows.
annbind.py: no hit. Not run: ltcgfull.py, a play build (the matches are per-function harness evidence).
