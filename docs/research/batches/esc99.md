esc99: cluster "suspect: inlining" (70 NONMATCHING annotations naming inlin* in their suspect: field)

SUMMARY
All 70 were re-diffed with tryfn (per-function blocks in build/agent_esc99/diffs/<va>.txt, summary.txt).
No diff shows a call that one side inlines and the other calls (or an inlined body with a different call
structure): "inline helper" in these notes is a guess for a scheduling/allocation difference. The one tree-wide
cause found is a callee DECLARATION ORDER (R9), not inlining: Draw2DTexturedStrip 0x1C7710, Draw2DRects 0x1C7430 and
Draw2DStrip 0x1C7C90 are really (colour=ECX, origin, pts=EAX, count[, uvs]).

GROUPS (by dominant diff kind; count, pattern, cause)
1. Argument set-up order at a register-convention call (14): game sets up EAX before ECX, or a `lea eax,[esi+k]`
   argument above a store run; ours the reverse.
   0x1C2110 0x1C5230 0xA8330 0x1705F0 0xFFF00 0x9E880 0x165750 0x165840 0x99B90 0xB6ED0 0x6AE80 0x89A20 0x2EBE0 0x95F10
   Cause for 0x1C2110/0x1C5230: Draw2DTexturedStrip/Draw2DRects declaration order (fixed, below). 0xA8330
   (SetupAnchoredRect 0x1C32C0): game sites mixed 6/3, ECX-first ones load [ebp+0x10] = scheduling (R9b), not
   changed. 0xFFF00: tried an esc79-style forceinline wrapper (hdr Reset + 0x1750 store + ResetBoundsAndMsg(bounds))
   = no change (score 8); the lea is a pure address, no aliasing involved; scheduler tie.
2. Store-run / load scheduling (12): 0x122500 0x17A3C0 0x85700 0x18C2C0 0x1A8C90 0x11A8F0 0x53AA0 0x188CF0 0x9F7D0
   0xD1E10 0x12B280 0x10E610. Not attempted beyond classification.
3. Frame-slot layout of temporaries (7, esc47/esc51 class): 0x1C4320 (27 stack-slot) 0x1C1B20 0x4E1B0 0xE8A70 0x35A80
   0x86D90 0x1C63A0. Not attempted.
4. Register-allocation ties only (11): 0x19E430 (49 regalloc) 0xBF860 0x175930 0x152F30 0xAFC00 0x1C0890 0x109BB0
   0x739F0 0x29DF0 0x6AC10 0xCD560. Not attempted.
5. Control flow / instruction count (26): 0x1706A0 0x175860 0x1788A0 0x14B3D0 0x151B70 0x15B100 0x6A7C0 0x98BC0
   0x7C060 0x89DC0 0xB8690 0x279C0 0x12C530 0x188EE0 0x189040 0x1A4150 0x1A8EE0 0x2D5B0 0x1C4510 0x1C57C0 0xC9870
   0x1C72F0 0x164830 0x97EE0 0xEC920 (+0x9F7D0 branch). Not attempted.

RULE (docs/research/ltcg-matching.md "esc99", one line in docs/RULES.md)
A callee's declaration order shows in every caller's register-argument set-up order; the sites that show it are
the ones whose ECX argument is a stack address (`lea ecx,[esp+k]` must follow the pushes, so the scheduler keeps the
declaration order); `lea ecx,[reg+k]` / `mov ecx,[mem]` arguments get hoisted above the pushes and hide it.
Evidence: game call sites EAX-first: 0x1C7710 51/62, 0x1C7430 47/66, 0x1C7C90 4/4; every exception has an
ESP-independent ECX. Before: all 25 game functions with a stack colour NONMATCHING, the only MATCHes member-colour
callers (0x1C2080, 0xC9990). Declared (colour, origin, pts, count, uvs) with colour kept in ECX by its first use
(Pack2DColour c=ECX), callers' set-up order = game. Stand-in: store pts first, then `g_shift <<= (int)colour`
(pins ECX), so pts takes EAX. Tool: tools/swapcallargs.py --name F --order 1,2,0,3,4 FILE... (new; rewrites calls
in place, skips declarations/comments).

FUNCTIONS CHANGED (score before -> after; all NONMATCHING still)
va       | size | status      | attempts | note
0x1C2110 |  250 | NONMATCHING | 3 | 39 -> 33 (Draw2DTexturedStrip order); left: origin copy vs inlined Set2DTexture compare tie
0x1C5230 |  249 | NONMATCHING | 2 | 39 -> 33 (Draw2DRects order); same remainder
0x1C2210 |    - | NONMATCHING | 1 | 144 -> 129
0x1C5330 |    - | NONMATCHING | 1 | 144 -> 129
0x1C23E0 |    - | NONMATCHING | 1 | 371 -> 360
0x1C5500 |    - | NONMATCHING | 1 | 268 -> 252
0x1C3020 |    - | NONMATCHING | 1 | 225 -> 216
0x1C2D90 |    - | NONMATCHING | 1 | 253 -> 250
0x1C7430 |    - | NONMATCHING | 1 | 209 -> 204 (Draw2DRects body, declaration swapped)
0x1C7C90 |    - | NONMATCHING | 1 | 12 -> 6 (Draw2DStrip body, declaration swapped)
0x1C0BD0 |    - | NONMATCHING | 2 | 256 -> 244 (one call each to 0x1C7710 and 0x1C7C90)
0xFFF00  | 1004 | NONMATCHING | 1 | 8 -> 8 (scratch only, esc79 wrapper: no change; src untouched)
Tried and rejected: `g_2dTexture != tex` in Set2DTexture (6 matched render2d_005 functions +1 each).

TU COUNTS (before -> after)
render2d_004 2/8 -> 2/8; render2d_005 23/51 -> 23/51; render2d_006 17/35 -> 17/35.
Tree (progress.py over all TUs including every twod.h includer): no MATCH lost; see FINAL CHECK below.

FILES CHANGED
include/cg1/twod.h                       (additive: new-order overloads of Draw2DRects, Draw2DTexturedStrip, Draw2DStrip)
src/cg1/render2d/render2d_004.cpp        (2 calls rewritten)
src/cg1/render2d/render2d_005.cpp        (38 calls rewritten, 2 annotations)
src/cg1/render2d/render2d_006.cpp        (Draw2DRects and Draw2DStrip definitions reordered, 1 call, 1 annotation)
harness/cg1/render2d/render2d_004.drv.cpp (stand-ins Draw2DTexturedStrip, Draw2DStrip new order)
harness/cg1/render2d/render2d_005.drv.cpp (stand-ins Draw2DRects, Draw2DTexturedStrip new order)
harness/cg1/render2d/render2d_006.drv.cpp (Draw2DRects/Draw2DStrip calls + declaration)
tools/swapcallargs.py                    (new)
docs/research/ltcg-matching.md           (section "esc99")
docs/RULES.md                            (one line, esc99)

MERGE ITEMS
- Convert the remaining callers of 0x1C7710/0x1C7430/0x1C7C90 to the new order with tools/swapcallargs.py
  (--order 1,2,0,3,4 for Draw2DRects/Draw2DTexturedStrip/Draw2DPoly/HudDrawPoly, 1,2,0,3 for Draw2DStrip) and flip
  each TU's stand-in (pts stored first, colour via a shift-count use): game_010, frontend/render/render_001/003/004/
  005/007, frontend/widgets/C_vt_003AB490/C_vt_003AB4C0/C_vt_003AB4D0/C_vt_003AB5A8/widgets_002, hud/strikeout,
  hud/C_vt_003AB32C, hud/hud_003, render/C_vt_003AB368, render/eatrax, render/render_026, net/net_001/002/004,
  world/environment, vehicle/vehicle_012. Expect score drops in every caller with a stack colour (the 25
  game functions listed by the survey are all NONMATCHING today: 0x5B670, 0x5C380, 0xC7FF0, 0xD77A0, 0xF29B0,
  0xF7C20, 0xF8B90, ...). Then delete the old-order declarations in include/cg1/twod.h,
  include/frontend/feicons.h (Draw2DTexturedStrip, Draw2DPoly) and include/hud/hudwidget.h (HudDrawPoly). Until
  then the final link has callers of an old-order symbol that no src defines (it was already so for 0x1C7710).
- 0x1C32C0 SetupAnchoredRect: do NOT swap (mixed 6/3 sites, R9b).

PROPOSED symbols.csv rows: none (no new addresses).

FINAL CHECK
progress.py (incremental, 246 TUs rebuilt incl. every twod.h includer) vs build/agent_esc99/progress_before.json:
lost: none. matched 2816 -> 2818; the two gains (ai/C_vt_003A964C 0x168E50, net/net_013 0xFDB40) are not from
this batch's changes as far as I can tell (other sessions' edits in the shared tree, or rebuild of stale entries).
render2d_004 2/8, render2d_005 23/51, render2d_006 17/35 (unchanged counts, scores lower as listed).
Matched 0 of 70 assigned functions; 12 functions improved (2 of them in the cluster).
