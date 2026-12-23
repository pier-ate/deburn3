i1v (Opus): vehicles and traffic. DONE: 0 new MATCH, 3 improved, 0 lost.

va | size | status | attempts | note (harness before -> after)
0x18F060 | 0xda1 | NONMATCHING | ~480 | 519 -> 458. `mine` set in two arms keeps CurrentEvent's call in front of EitherMet; tri at function scope, halfBar its own local, window copied before the view matrix
0x1A7910 | 0x90f | NONMATCHING | ~1100 | 76 -> 43. `delta * step` operator; g_frameTime read into dt at the top
0x10AC20 | - | NONMATCHING | ~800 | 132 -> 115. both plane indices named, hull B's count read in the call
0x10FCE0 | 0x594 | NONMATCHING | ~1300 | 89, no change (85 by declaration order only, not applied)
0x125E20 | - | NONMATCHING | ~500 | 141, no change
0x110420 | 0x6aa | NONMATCHING | ~250 | 45, no change (cue table as one object: neutral)
0x105BD0 | - | NONMATCHING | ~420 | 51, no change
0x10B500 | - | NONMATCHING | ~230 | 114, no change
0x10DD20 | 0x7df | NONMATCHING | ~230 | 144, no change
0x126520 | - | NONMATCHING | ~135 | 54, no change
0x112E70 | - | NONMATCHING | ~40 | 158, no change
0x116E30 | 0x27e | NONMATCHING in the harness only (60; 0 in ltcgfull_h20) | 0 | the harness keeps k in EBX over CLine3D::Draw, the game spills it; read only
0x111750 37, 0x11A810 18, 0x107950 65 | - | read only (h2c / g10 / f8b / h3d logs cover the forms I would have tried)

RULES
1. A bool that holds a call's result and is used once is substituted at its use, so the call moves behind other calls
   (VC does this when it can see the callee is pure). Assigning it in two arms (`if (..) m = true; else m = false;`)
   keeps the call where it is written and still compiles to setcc. 0x18F060 case 4: 509 -> 471/478.
   `? true : false`, an int, or a declaration apart from the assignment do not have the effect.
2. A global read into a local well before its first use can set the XMM homes of the whole function (0x1A7910 60 -> 43).
3. `v * f` through the operator for the first of two splats while the second keeps its own float (0x1A7910 76 -> 60).
4. Forms measured worse must be re-tested after a structural fix: tri at function scope and halfBar as its own local
   were worse at 519 / 509 and are better with rule 1 in place (0x18F060).
5. Method: a TU cut to the function and its callees (other bodies turned into prototypes, /FORCE:UNRESOLVED) builds in
   0.3-0.5 s. It is NOT always the same score: check it (0x18F060 vanishes, 0x126520 reads 147 instead of 54).

SPLIT CORRECTIONS: none.   SYMBOLS: none.
MERGE ITEM (optional): g_cueRows / g_cueCounts / g_cueRecs / g_cueMatrices (0x110420) are fields of g_crashPropTable 0x737674.

LATE CLIMBS (declaration placement and safe swaps, no gain): 0x125E20 +879 builds, 0x1A7910 +725, 0x10AC20 +330.

CHECKS
progress.py --force --no-map + tuscore --cmp on the 5 TUs: 3 better, 0 gained, 0 lost. switchcheck, argroles, constset on the
3 changed functions: no finding. websubst_check: 16 replacements, 0 bad. Not run: fieldcheck, smoke test.
Relink (1 of 2, build/relink/i1v, against ltcgfull_h20): gained 0, lost 0; 0x18F060 519 -> 459, 0x10AC20 238 -> 213,
0x1A7910 76 -> 43.
Behaviour bugs found: none.

FILES CHANGED
src/traffic/traffic_003.cpp, src/vehicle/vehicle_004.cpp, src/vehicle/vehicle_012.cpp
comments only: src/vehicle/surfaces.cpp, src/traffic/C_vt_003B1188.cpp
