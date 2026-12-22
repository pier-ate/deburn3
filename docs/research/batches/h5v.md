h5v (Opus escalation): vehicles and traffic
===========================================
3 new MATCH, 3 improved, 0 lost. 14 functions worked on; 9 more read only; 7 not attempted.

va | size | result | attempts | note
0x1121F0 | 3187 | MATCH (158 -> 0) | ~55 | vehicle/surfaces Func_1121F0: the shunt helper writes the mode's answer into the caller's `hit` (158 -> 65); `big` false, then set by an if (16); car B's matrix read after dirA (6); `+=` for car B's impulse (0)
0x1135E0 | - | MATCH (48 -> 0) | ~35 | vehicle/surfaces HandleCarContact: PIN_FUNC dropped (11), real C_vt_003B1108.cpp linked, `vel = VelocityAt(..)` then the difference in place (0)
0x18EA50 | - | MATCH (120 -> 0) | ~45 | vehicle/vehicle_012 DrawResultTags: one counter step written as if / else-if with two identical statements (10), the count read before the camera copy (4), the car through the index local (0)
0x113960 | - | NONMATCHING 285 -> 81 | ~70 + three hc.py climbs | vehicle/surfaces Func_113960: pins of Func_114F30's vecA / vecB dropped (293 -> 263 with the real callees), one `r` for the three push arms and a CVec4 of its own for the blend (169, frame 0x2B4 = the game's), the boxes in their own block with the call and both matrices as locals (81). Left: about 10 rows (one `lea eax,[esp+0x70]` against `mov eax,edi`, the argument registers of the box-box call) and the jump targets behind them
0x10E690 | - | NONMATCHING 67 -> 57 | 77 | vehicle/crashprops: `rel.Dot(row2)` (rel is `this`)
0x11F890 | - | NONMATCHING 28 -> 20 | 19 | vehicle/playercarrumble: real QueryB (world/worldstream.cpp) in the harness; = the whole-program score
0x110420 | - | NONMATCHING 45 | 76 | vehicle/surfaces; `int n` for the section count is the game's type but scores 50 (ours then keeps g_cueCounts[sec] across the i loop)
0x10F8D0 | - | NONMATCHING 22 | climb + 14 | vehicle/surfaces; 0x10A490 ends with the same two crosses and misses the same two movaps copies: one cause for both
0x10DD20 | - | NONMATCHING 193 | 32 | vehicle/crashprops; the game ranks la / lb above the call temporaries
0x11AEF0 | - | NONMATCHING 189 | 12 | vehicle/playercarrumble
0x113890 | - | NONMATCHING 40 | 27 | vehicle/surfaces
0x116E30 | - | NONMATCHING 96 | ~10 links | vehicle/vehicle_007; 37 in the whole-program link, but no single real callee and not all 24 together change the harness
0x18FFB0 | - | NONMATCHING 64 | 18 | vehicle/vehicle_013
0x121B50 | - | NONMATCHING 27 | 21 | traffic/traffic_001
0x1A7910, 0x107950, 0x10A490, 0x121560, 0x18E2F0, 0x122830, 0x111750, 0x117520, 0x11BC60 | - | NONMATCHING, unchanged | 0 | diff and notes read only (1A7910, 107950, 121560, 111750 have long variant logs already)
0x110AF0, 0x11A810, 0x11ECF0, 0x105BD0, 0x18D790, 0x18C510, 0x125E20 | - | not-attempted

New matching rules
1. A flag that an inlined helper only needs for a moment can be the CALLER's variable. With `took` local to the shunt helper,
   both `light` flags shared one byte slot and `took` had its own; writing it into the caller's `hit` swapped that (0x1121F0
   158 -> 65). A function-scope `bool took` gives the same score. Signature: two byte slots whose users are grouped differently.
2. The same for a float: one `r` declared above three arms instead of one per arm gave it the game's slot (with a CVec4
   of its own for the blend: 263 -> 169 at 0x113960, the frame then 0x10 smaller).
3. Large by-value argument arrays go in a block of their own around the call that takes them (0x113960 137 -> 83).
4. Two identical statements under `if (a) x--; else if (b) x--;` merge in the code but both count: the counter gets the
   callee-saved register (0x18EA50 120 -> 10). `if (a || b) x--;` does not.
5. PIN_FUNC on a target makes it save EDI / ESI at entry. When only pushes and frame offsets differ, drop the pin first
   (0x1135E0 48 -> 11). It is not general: 0x113890 goes 40 -> 54 without its own pin and 40 -> 50 without 0x113960's.
6. `x = f(); .. x.v = sub(y, x.v);` with x declared earlier reads the result through EAX and shares the slot (0x1135E0).
7. Finding the stand-in at fault: put real whole-program objects in front of the harness objects, one at a time
   (build/agent_h5v/hy.py). It found 0x1135E0's (C_vt_003B1108) and 0x11F890's (worldstream).
8. `cond ? true : false` as `bool b = x > y` against `b = false; if (x > y) b = true;`: the second gives `xor al,al` before the
   compare (0x1121F0 65 -> 16, together with rule 1).

Behaviour bugs: none found.
Split corrections: none. Merge items for header owners: none. New symbols.csv rows: none.

Limits
- 0x1121F0, 0x1135E0 and 0x18EA50 are harness results; no whole-program link was run.
- datacheck lists two WRONG rows for 0x1121F0 (0x754B8C, 0x754B88). They are the function's own static s_swipeSpeedGap and its
  guard, which the harness map does not name. The other two new matches have no rows.
- 0x110420 and 0x113960: whole-program scores were 121 and 420 before this batch and were not measured again.

Checks: progress.py --force --no-map on the 7 changed TUs, no DRIFT line; tuscore.py --cmp against the baselines from the start:
3 gained, 0 lost, nothing worse. annbind.py on src/vehicle and src/traffic: 0 rows.

Changed files
src/vehicle/surfaces.cpp
src/vehicle/vehicle_012.cpp
src/vehicle/crashprops.cpp
src/vehicle/playercarrumble.cpp (annotations)
src/vehicle/vehicle_013.cpp (annotation)
src/vehicle/vehicle_007.cpp (annotation)
src/traffic/traffic_001.cpp (annotation)
harness/vehicle/surfaces.drv.cpp
harness/vehicle/surfaces.bind.cpp
harness/vehicle/surfaces.box.cpp
harness/vehicle/surfaces.crashobj.cpp
harness/vehicle/playercarrumble.standins.cpp
harness/vehicle/playercarrumble.worldstream.cpp (new)
