Batch h8b (Opus): crash effects (corona) and rendering, seventh pass
====================================================================
No new harness MATCH. 3 functions closer, 0 lost. The two corona functions whose harness hid the whole-program link are
repaired: harness and link now give the same score. One link-recipe finding: +1 match in a test relink, 0 lost
(merge items 1 and 2).

va        score harness  score full link  status        attempts                    note
0x17FB10  27 -> 8        366 -> 8         NONMATCHING   ~190 climber + ~310 grid    loop is `while (count--)` over the byte
0x187E40  54 -> 40       444 -> 40        NONMATCHING   ~570 climber + ~130 forms   FxPlaneDots, FxNegate, the box as one struct
0x43FC0   49 -> 44       not compared     NONMATCHING   ~1,060 climber + ~700 grid  CSparkPool::Add; `pz` read first, one expression
0x365D0   68             -                NONMATCHING   92 climber + 42 pin forms   no change
0x35A80   12             -                NONMATCHING   ~290 grid forms             no change (see annotation)
0x33130   19             142 (25 with item 1)  NONMATCHING  81 climber             no change in the source
0x4AE40   29             153 (31 with item 1)  NONMATCHING  0                      only its link context was looked at
0x3E520   0              879              MATCH in the harness only  5 relinks     cause narrowed, not fixed (below)
0x1871E0  0              0 in ltcgfull_h7 MATCH         -                           dropped on the coordinator's message
Read or diffed only, nothing built: 0x4D310, 0x393C0, 0x31AB0, 0x40B90, 0x17F7E0.
Not attempted: 0x3BA10, 0x32930, 0x367C0, 0x33740, 0x2F650, 0x2EF90, 0x49AD0, 0x461C0, 0x3AAD0, 0x488A0, 0x4A470, 0x17F360,
  0x184BE0, 0x181780, 0x1834E0, 0x17E8A0, 0x182CB0, 0x1868A0, 0x1807C0, 0x181A80.
Attempt counts marked ~ are sums of the climber counters and grid sizes; the counters include builds that failed to compile.

What the harness was hiding in corona
-------------------------------------
The driver linked with -inlT60. In the whole-program link CVec4::Dot (x6) and operator- in 0x187E40, and TransformPoint in
the loop of 0x17FB10, are calls; at T60 they expand. The driver is at T54 now, which shows all three and loses no match.
T56 misses operator-; T52 also changes 0x1807C0 (3 -> 240), which the link does not.
Checked with relinks of corona.cpp + render_019.cpp on build/ltcgfull_h7: 0x17FB10 8, 0x187E40 40, no other corona function
changed. 0x183140 stays 79 there (harness 6): the real CSparkPool::Add 0x43FC0 takes height in XMM4, the game in XMM5.

Left in the functions
- 0x17FB10: car->def loaded one row early; e[5] / e[1] of the third anchor crossed.
- 0x187E40: slots of the amount (game 0x9c) and hh (game 0xdc), and with them the frame, 16 bytes short; 2 moved rows.
- 0x43FC0: with py and pz both locals all XMM registers are the game's, but pos arrives in EBX and vel in EAX (74).
  24 parameter orders do not move that. Solving it should also give 0x183140 its registers in the link.

RenderBloom 0x3E520 in the whole-program link (879)
---------------------------------------------------
The harness calls D3DDevice_End out of line (its own body); the link expands the library's at all three sites (3 SetFence
calls), the game calls it. That is w5d's finding and it still holds. Relinks, End expanded in every one:
  vertex / fill helpers as plain `inline`  3319 (the helpers themselves become calls)
  End in a forceinline helper with a bool  1320
  End in do { } while (0)                   879
  End behind `if (gm)`                      879
  vertices as macros in RenderBloom's body  879
Not tried: making EntityMgrSetLobbyCursor call it through a wrapper again (w5d item 3), together with a fix for End.

Many render functions score 2-58 in tuscore on an ltcgfull dir only because the g_rwXb* externs are unresolved there
(`[eax*4 + 0x10000000]`): e.g. 0x35D00, 0x474D0. build/agent_h8b/md.py hides those rows: 0x31AB0, 0x393C0, 0x38200 and
0x3DA90 have no other difference from the game than their harness diff (0x3DA90 and 0x38200: none at all).

Rules
-----
1. The execution-count estimate decides inlining: a header inline the game expands inside a loop and calls elsewhere in the same
   function wants a loop with no `if (count)` around it. `while (count--)` 27 with the plain TransformPoint, against 366 for
   `if (count) { do .. while (--n) }` and 395-400 for the `for` forms (0x17FB10, at T56). Do not reach for a forceinline copy first.
2. A run of the same inline (six Dots) that the link calls and the game expands: put the run in one __forceinline helper of its
   own (0x187E40: 356 -> 54 at T56). A plain `inline` helper does not do it (365, 445).
3. Two vectors read as one box are one {lo, hi} struct: their slots then come in the game's order (0x187E40 54 -> 40).
4. After removing the reason for a raised -inlT, lower it again: `tools/tsweep.py <tu> --t 52,54,56` against the snapshot's scores
   tells which T behaves like the link.

Merge items
-----------
1. config/ltcgfull_native_pins.cpp: a native reference to the `vector constructor iterator` 0x11000 (??_H). In the game native
   code calls it (0x24E206 and on, xvoice), so it keeps stdcall; in ltcgfull it has no native caller and LTCG passes count and
   pointer in registers or expands it. Body: that of harness/render/render_006.vctor.nogl.cpp (a small class with a
   constructor, a function that builds a local array of it).
     pin alone, on ltcgfull_h6:   0x4AE40 153 -> 31, 0x33130 142 -> 25; 0 gained, 0x11BE50 lost (0 -> 157)
     pin + item 2, on ltcgfull_h7 (with this batch's corona.cpp and render_019.cpp):  0x11BC60 gained (17 -> 0), 0 lost
   Not separated: whether 0x11BC60 needs the pin or only item 2.
2. src/vehicle/playercarrumble.cpp, 0x11BE50 (not my file): `CVec4 saveA[6], saveB[6];` -> `__m128 saveA[6], saveB[6];` with `.v`
   on the four copies. The game has no ??_H call there, so the arrays have no constructor. Harness: MATCH kept, no other
   function of the TU changed. Exact edits: build/agent_h8b/pcr.py. Items 1 and 2 go in together.

Behaviour bugs: none found.
Split corrections: none.  symbols.csv rows: none.  New XDK functions: none.

Files changed
-------------
src/physics/corona.cpp
src/render/render_019.cpp
src/render/render_007.cpp      (comments only)
src/render/water.cpp           (comments only)
harness/physics/corona.drv.cpp (HARNESS-LINK -inlT60 -> -inlT54)
build/reports/h8b.txt
No header was changed.

Checks
------
- progress.py --force --no-map on the four TUs after the last edit: no DRIFT or error line; tuscore --cmp against baselines saved
  before the first edit: corona 40/54, render_019 0/1, render_007 12/15, water 16/20, 0 lost.
- gate.py: 0 errors; its one warning (fetextures.h alias) is not from this batch.
- 9 whole-program relinks, one at a time (5 of them for water.cpp); two ran relink.py --score, which the coordinator's note had
  asked to leave out: I wanted gained / lost over all files for item 1.
- All build/relink/h8b_* folders are deleted. No background job of mine is running.
- Tools for the next pass in build/agent_h8b/: grid.py (scores a product of a climber spec's genes), md.py, calls.py (callee names
  of a function in any DLL dir), rlnat.py (relink with an extra native object).
