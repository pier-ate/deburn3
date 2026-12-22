Batch h5b (Opus): crash effects (corona) and rendering
======================================================
No new harness MATCH. 7 functions improved, 0 lost (corona 36/54, skids 9/10 unchanged in count).
One behaviour bug fixed (0x181A80). 0x186030's whole-program difference is explained and has a fix that costs
another function (below).

va        size    status                         attempts                 note
0x3B350   -       MATCH (kept)                   -                        now CSkidMgr::AddPoint(trail, type, pos, normal, mat)
0x1807C0  -       NONMATCHING 358 -> 3           ~400 climber + 60 forms  left: load order of the three col[] bytes in !(a|b|c)
0x181A80  0x650   NONMATCHING 301 -> 36          1255 climber builds      BEHAVIOUR fix; left: 1.0 of the width clamp loaded early, operand
                                                                          order of *newPos + step * r
0x17FB10  -       NONMATCHING 319 -> 110         ~500 climber builds      left: frame 0xe4 vs 0xf4 (own slot for the loop's point), kind/dt slots
0x181130  -       NONMATCHING 191 -> 130         442 climber builds       left: see annotation
0x187E40  -       NONMATCHING 160 -> 149         ~250 climber builds      139 with a scrambled E[] store order, not landed
0x3BA10   -       NONMATCHING 123 -> 88          one 330 s climb (*)      colour packed before the side vector is scaled
0x1834E0  -       NONMATCHING 126 (no change)    313 climber builds       117 by interleaving hi/lo constants, not landed. The game's only
                                                                          extra instructions are the dead r.y^4 store (0x183954..0x18396E)
0x184BE0  -       NONMATCHING 210 (no change)    climb with auto.py       only declare/assign splits and statement order tried; see a1.log
0x186030  -       MATCH in the harness; full link 6 -> 0 in a test relink, see below
                          (0x184BE0: best 209 after one 420 s climb, not landed)
(*) hc.py's counter reads 23775 for this run, far more than 330 s of builds allow (449 at 115 s): most of the later ones
    must have failed at once. Only the best source was rebuilt and checked, which is what counts. Attempts for 0x1807C0
    and 0x17FB10 are estimates; the others are the climbers' counts.
Not attempted (budget): 0x1868A0, 0x182CB0, 0x180EE0, 0x181780, 0x181610, 0x17F360, 0x17E8A0, 0x1871E0, 0x2F650,
0x31AB0, 0x2EF90, 0x4D310, 0x4AE40, 0x49AD0, 0x488A0, 0x4A470, 0x43FC0, 0x365D0, 0x35A80, 0x40B90, 0x461C0, 0x33130,
0x17F7E0, 0x32930, 0x33740, 0x367C0, 0x3AAD0. (Sources and annotations of 0x32930, 0x4A470, 0x43FC0, 0x365D0 and
0x461C0 were read: each has hundreds of earlier builds, no new idea.)

Behaviour bugs
--------------
0x181A80 SpawnSparksAlongLine: with `b` set, the byte carried in *flag must be the fraction left after BOTH counts are
taken out. The game subtracts (float)n1 (+0xfb jumps into the shared cvtsi2ss / subss); ours stored frac with its whole
part, so (unsigned char)(frac * 255.99f) carried garbage into the next frame. Fixed (`frac -= (float)n1`). The sibling
FxSpawnSteam 0x1820D0 (MATCH) does the same subtraction.

0x186030 in the whole-program link (score 6: movss xmm3,[1.0] one row early)
---------------------------------------------------------------------------
Cause: g_breakerRandScale (0x54F46C) is visible to LTCG. Not AddPoint, Alloc, Reset or CScrape::AddPoint: pasting those real
bodies into the harness keeps 0. Sublinks from the ltcgfull_h3 objects (corona + sparks + render_019):
  - no definition of the scale: row absent. A /GL definition alone (zero, initialised or dynamically initialised): row present.
  - a definition in a native object: row absent. Native definition plus audio_014.cpp: row present again, because
    src/audio/audio_014.cpp:33 takes the address (g_linkEscapeBreakerRand, the p572 link-only escape).
Relinks of build/ltcgfull_h3 (B3_LTCGFULL_ROOT_ORDER=1), compared with a null relink:
  - native definition only: 0 gained, 0 lost, 0x186030 still 6.
  - native definition and no escape in audio_014.cpp: +0x186030, -0x1A6070 (RunLink, 0 -> 2; src/world/trafficmodels.cpp
    reads the scale too). Net 0, so nothing is changed.
  (0x3B350 is reported lost in every one of them, the null relink included, so it is not caused by these edits. Not
  looked into; the likely reason is that the snapshot holds the old class name CSkidTrail and src/ the new one.)
Open: whether 0x1A6070 can be made to hold without the escape. If so, the pair (config/data_native.csv row for the scale,
escape line removed) gains 0x186030. Caution: the scale is set at run time by an initialiser (mvploop62 note), so a
native definition is a link device and not a fact about the original. The coordinator decides.

Rules
-----
1. Climb over STRUCTURE, not only over statement order. The large drops came from genes for: vectors declared at function
   level and shared by two branches (0x17FB10), one block per {hi, lo} range so the ranges share slots (0x181A80), a count
   clamped in place `n = Min(n, 8)` instead of a second local, `CVec4 x; x = f();` against `CVec4 x = f();` per vector
   (0x181130, 0x187E40), a member read twice for two flags (0x1807C0).
2. `X = X * k` and `X *= k`, and `.v =` against `=`, are separate genes: 0x3BA10 wants the assignment, 0x187E40 the operator.
3. A score reached by a statement order nobody would write (0x1834E0 117, 0x187E40 139) is left out and noted.

Merge items / symbols
---------------------
- config/symbols.csv: 0x3B350 should be CSkidMgr::AddPoint (this = the manager, trail is the first argument).
- 0x186030 / 0x1A6070 trade above (config/data_native.csv and src/audio/audio_014.cpp are not mine).

Files changed
-------------
include/render/skids.h
src/render/skids.cpp
src/physics/corona.cpp
harness/render/skids.drv.cpp
harness/physics/corona.p379.cpp

Checks
------
tools/progress.py --force per TU + tuscore.py --cmp, 0 lost and 0 changed in every TU that includes skids.h, corona.h or
sparks.h directly or through a harness file: render/sparks, ai/C_vt_003A9398, vehicle/vehiclemodel, world/world_001,
render/render_006, audio/audio_014, world/trafficmodels, debug/entitymgr; physics/corona and render/skids 0 lost.
For the seven TUs other than render_006 the baseline was the last harness build found on disk late in the batch, not one
taken at its start. No whole-program link was run with the new sources.
Scratch: build/agent_h5b (hc.py climber, auto.py generic generator: exec it from a spec with TU, VA, SIG).
