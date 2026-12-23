i5v (Opus): vehicles, traffic, world, app, game modes, working from causes
STATUS: complete. 2 new harness MATCH, 2 improved, 0 MATCH lost; one score went up because its harness was wrong (0x10AC20).

va | size | status | attempts | note
0x19DDF0 | - | MATCH 9 -> 0 (link 19 -> 0) | ~25 load orders, ~1,500 climbed | world_009 CTrafficAxle::Probe. Real IntersectSegmentTriangle
   (math_001.cpp) instead of the stand-in: 9 -> 4; corners loaded vb, vd, va, vc: 0.
0x116E30 | 638 | MATCH 60 -> 0 (link already 0) | 17 links, 48 link orders | vehicle_007 DrawCollisionTris, harness only, source untouched.
   Needs the real caller DrawDebug 0x13FB0 (app_002) AND the real second pass 0x1171F0 (vehicle_008), linked in the order TU,
   vehicle_008, app_002 (other orders 60). Never found before because one callee at a time was tried.
0x11AEF0 | - | NONMATCHING 168 -> 144 | ~50 | counter `i` declared first and stored as the counts' zero (168 -> 150 / 144); the vel.w factor loaded first
   (-2). Left: one zero register (ESI) in the game, two in ours.
0x1A20F0 | - | NONMATCHING 61 -> 49 | ~33 + 315 climbed | inactive arm reads the physics pointer before the position.
0x10AC20 | - | NONMATCHING 115 -> 213, NOT A REGRESSION | 1,800 s climbed | the driver's TransformPointsSSE was a stand-in; with the real body the
   harness gives what the whole-program link always gave (213). 115 was a false score. 200 at best afterwards, noise edits, not kept.
0x126520 | - | NONMATCHING 54 (unchanged) | ~190 + 651 climbed | all stack slots. A `CMatrix *&` for the last copy scores 38 but stops spilling the pointer
   before the call as the game does (0x126C6B), so it was NOT kept. Note in the source lists the other forms.
0x10FCE0 | - | NONMATCHING 89 | ~3,700 micro forms | `CVec2 d2 = *s - *r` gives the game's frame (0x3C), instruction count and first rows, but XMM2 / XMM3
   are exchanged in every form: 137. Not kept.
0x10DD20 | - | NONMATCHING 140 | 5 | real NormaliseLook, read-through Func_125490, no pins: 140-144
0x112E70, 0x115130 | - | NONMATCHING 138, 328 | 7 | real ApplyForce / GenerateContacts forms are worse and lose 0x1135E0, 0x113960, 0x1121F0. Not kept.
0x19D400 | - | NONMATCHING 26 | 792 climbed | 16 reachable, noise edits only, not applied (build/agent_i5v/r/19d400.red.cpp)
0x121B50 | - | NONMATCHING 27 | 335 + 1,294 climbed | 21 at best with noise (a volatile reference), not applied
0x111750 | - | NONMATCHING 37 | 389 climbed | true score 39 at the climber's best
0x167150 | - | NONMATCHING 27 | 776 climbed | 26 with noise
0x1B58E0 | - | NONMATCHING 47 | 378 + 879 climbed | every spelling of the pending / accumulate / behind statements: 47
0x117520, 0x1A2B20, 0x156AB0, 0x105BD0, 0x12AC0, 0x1084E0, 0x134D0, 0x107950, 0x19B890, 0x1AD120 | - | NONMATCHING, unchanged | 220-1,536 climbed each, 240 s
   each | no gain worth reading (12AC0 and 1084E0 moved by 1 or less on the climber's own measure)
0x1AE340, 0x1C340, 0x18A170, 0x21790, 0x2C640, 0x1A13F0, 0x13D10 | - | NONMATCHING, unchanged | read only | 0x1AE340 is 87 in the link: only the missing
   `and esp,-8` and what follows from it is left; an unknown-alignment call gives it but costs 0x1AE2A0 its MATCH (h13v).
0x1A4710, 0x19F560, 0x1AB820, 0x11ECF0, 0x118410, 0x1ADD60 | - | NOT ATTEMPTED (0x1AB820 and 0x118410 were read) | - | the budget went into the harness causes

So of part 2's large drafts only 0x11AEF0 moved; the "five or six" asked for were not reached.

HARNESS CAUSES (part 1)
- fullscore on ltcgfull_i3 over my folders: FULL-MATCH 0x116E30 (fixed), FULL-BETTER 0x115130 and 0x123FD0 (not fixed).
- ptrescape: 6 ESCAPES-OURS, 21 PINNED-OURS; the ones tested gained nothing. rocallee: 4 rows, equal reload counts, no action.
- NOT DONE: standinaudit --conv over my folders (--tu takes one value; my run printed an older table). loadonly.py crashes in the
  worktree (IndexError, line 205).
- g_valueDB is now a native definition in the crashprops and trackbloom harnesses: no score changes (20/21 and 2/2 at 0).

LINK (build/relink/i5v on build/ltcgfull_i3; world_009, trafficmodels, playercarrumble replaced): 3838 -> 3838.
  gained 0x19DDF0. "lost" 0x3D690 (graphicsmgr.cpp, not replaced) is the known artefact of i4v / i4s / i4o: dllcmp shows the same code,
  score 20, in both links. One relink used.

NEW RULES
1. A harness score well BELOW the link's also means a wrong stand-in (0x19DDF0 9 / 19, 0x10AC20 115 / 213). Fix it before climbing:
   1,500 forms missed what the real callee plus 24 load orders gave.
2. FULL-MATCH rows need a SET of real objects. Halving the whole-program link's object list finds it: 849 objects to 1 plus a named core
   in 17 links, 400 s, of which the first two take most (build/agent_i5v/bis.py 0xVA NAME CORE,..). Then try the link orders of the set.
   Worth moving to tools/ (merge item).
3. Link order alone is not a lever for the rest: every NONMATCHING TU's harness objects relinked in up to 5 other orders (179 TUs,
   build/agent_i5v/ordsweep.py): one row better, eventrecords swap01 0x5FD30 18 -> 16, and it loses 0x5F4A0. Do not repeat.
4. A loop counter declared at the top of the block and stored as the zero of neighbouring fields (`countFlat = i`) moves the game's zero
   register towards the counter's (0x11AEF0).

BEHAVIOUR BUGS: none found. switchcheck, constset and argroles on the changed functions: nothing.
UNSAFE FORMS: none added.
SPLIT CORRECTIONS: none. SYMBOLS: none.

MERGE ITEMS
- tools: bis.py (rule 2) as a tool; loadonly.py's IndexError in a worktree.
- docs/RULES.md: rules 1-3. Not written there by me.
- No shared header was changed.

FILES CHANGED
  src/world/world_009.cpp, src/world/trafficmodels.cpp, src/vehicle/playercarrumble.cpp
  src/vehicle/vehicle_004.cpp, src/vehicle/vehicle_007.cpp, src/traffic/C_vt_003B1188.cpp (notes only)
  harness/world/world_009.drv.cpp, harness/world/world_009.math001.cpp (new)
  harness/world/trackbloom.drv.cpp, harness/world/trackbloom.vdbptr.nogl.cpp (new)
  harness/vehicle/vehicle_004.drv.cpp
  harness/vehicle/vehicle_007.drv.cpp, vehicle_007.line3d.cpp, vehicle_007.drawhulls.cpp (new; must sort before line3d)
  harness/vehicle/crashprops.drv.cpp, harness/vehicle/crashprops.vdbptr.nogl.cpp (new)

CHECKS: progress.py --force and tuscore.py --cmp on all eight TUs against the baselines from the start: 2 gained, 0 lost. annbind run on
vehicle, world, traffic. No other TU's harness includes a file changed here.
