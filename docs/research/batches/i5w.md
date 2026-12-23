i5w: front-end widgets (SatNav, globe, prompts), large functions, after i4w

No new harness MATCH. Three large SatNav functions improved, one harness-MATCH now matches in the link, 0 lost in the harness.
Baselines: build/agent_i5w/<478..5D0>.base.json (tools/tuscore.py, before any edit).

== Results (harness scores; link = build/ltcgfull_i4 -> build/relink/i5w)
va | size | status | attempts | note
0xC5670 | - | MATCH (harness, before and after); link differs -> MATCH | 2 | coordinator's extra job, see "0xC5670"
0xDC3E0 | - | NONMATCHING 1154 -> 191 (link 1149 -> 132), 1001 of 1001 instructions | about 60 variants
0xD8530 | - | NONMATCHING 688 -> 330 (link 573 -> 346) | about 35 variants + one harness repair
0xDB4E0 | - | NONMATCHING 783 -> 527 (link 749 -> 572) | about 50 variants; 392 with merge item 1; one behaviour bug fixed
0xC5B20 | - | NONMATCHING 109, unchanged | 2 | copysweep printed one gain (kIcon6Pos by copy, 102). My two source forms gave 114 and a compile
          error (C2719); reverted. The generated variant (build/agent_i4v/r/c5b20.copy.cpp) was not read: open lead
0xBF860 | - | not attempted | 0 | i5x's report says it was done there
Swept only (porder + copysweep, 100 s each), no gain: 0xDAED0 0xDDCF0 0xDF960 0xE0250 0xD6980 0xE0740 0xDA0B0 0xD77A0 0xD6D20 0xD5AD0 0xD4080
          0xD4C80 0xC8F10 0xC9460 0xD3060 0xEF600 0xEFF90 0xC4AC0 0xB8BC0; 0xC6720 porder only
NOT swept: 0xC9B00 0xCA8F0 0xC24E0 0xC1BD0 (the sweep's cutter failed, no variant was built). I stopped the sweep before 0xD8530 0xDB4E0 0xDC3E0.
Not attempted by hand: 0xC6720 0xD4C80 0xC4AC0 0xD6D20 0xD77A0 0xEFF90 0xB8BC0 and the near-misses of item 4 (no new idea).
FreeInLayer in C_vt_003AB5B8.cpp (back to FreeInline): not done.

== 0xC5670 (exact lines, src/frontend/widgets/C_vt_003AB480.cpp)
- line 577: `static __forceinline void FreeRootInline(CFeSpriteDef *def)`, the same body as FreeRootInline in C_vt_003AB4D0.cpp
  (first level of FreeChildren expanded, unlink with `list->used = block->next ? block->next : 0;`).
- line 657, in Release: `FreeRootInline(m_60);` in place of `FeFreeRootSprite(m_60);`.
- new harness file harness/frontend/widgets/C_vt_003AB480.freekids.cpp: the real CGt2dFrame::FreeChildren body.
- A form that calls FreeChildren instead of expanding its first level scores 222.

== Behaviour bug (fixed)
0xDB4E0, vehicle arm: the flash sprite's Init got the unit (map pixel size) as its anchor. The game passes slot 0x40, the entry's
point plus the layout box. The marker of a selected vehicle event was placed at the wrong point.

== What changed the scores
0xDC3E0 (src only)
 1. 888 -> 414: the panel's +0x2C is an INTEGER 0, not 0.0f (same bits). It keeps the zero in EBX alive across the join, and the join then
    sits behind the first scan arm as in the game. h12w had tried 15 control-flow layouts for this.
 2. 1154 -> 888: one `found` for both arms, `pick` for the vehicle arm's second scan, entries read by index at each use.
 3. 888 step also: CVec4 colours declared, then assigned. 414 -> 265: each sprite's set-up as one inline taking CVec2 temporaries.
 4. AssignRef on five stores, and byte offsets for the layers used twice.
 Left: the vehicle arm loads `found` before its -1 test; XMM3 / XMM4 exchanged in the last sprites.
0xD8530
 1. 688 -> 561 HARNESS: C_vt_003AB4D0.uipanel.cpp left CRaceClock::Update unresolved, so SUiPanel::Init counted as clobbering all XMM.
    With harness/cg1/timer/raceclock_real.h it writes XMM0-XMM5 as in the game, and 0.0f stays in XMM7 across the call.
 2. 561 -> 368: the tile index as one `t = i * 3 + k` (not `n + k` with a second loop counter, not a running counter: 631).
 3. 368 -> 330: bars' sizes built in place, tint before scale before origin, `e = m_id; e += base;`, PickPlaceImage.
0xDB4E0
 1. structure read again: two function-level points (anchor, size), the hold arm in its natural place, `sc` shared by both arms.
 2. the stream wait as a flag loop (about 100 points); `CVec2 box; box = f();` rather than `CVec2 box = f();` (644 -> 474 in the test set-up).
 3. HARNESS: Lerp 0x485F0 as a COMDAT (`extern inline`) in C_vt_003AB4D0.db4e0.cpp, 568 -> 527. This is inferred from the caller keeping
    no XMM register across its calls; render_026.cpp still has it as a plain function, so the link does not get this part.

== Rules (candidates for ltcg-matching.md)
- A block that the game places "behind" another one can come from a constant kept in a register across the join, not from the control flow.
  Compare the zero register's uses first; one float 0.0f store that should be an int 0 splits the web. Evidence: 0xDC3E0. One case only.
- A struct local that receives a by-value result: declare, then assign, when the game copies through the hidden slot. Evidence: 0xDB4E0 (box),
  0xDC3E0 (colours). It is not general: for `sz` and `pt2` in 0xDB4E0 it was neutral or worse.
- When a real callee body is linked into a harness, check that its own callees resolve too: one opaque leaf makes the whole callee clobber-all
  (xmmclobber.py `MORE!` with a live register names it). Evidence: 0xD8530, SUiPanel::Init.

== Link (one relink, build/relink/i5w on build/ltcgfull_i4; C_vt_003AB480 and C_vt_003AB4D0 replaced): 3864 -> 3862
gained 0xC5670. Reported lost:
- 0x3D690, 0x103F50: known artefacts (renamed functions, "0 symbols"; i5x's null relink shows the same two).
- 0x186030 (corona.cpp, not mine): a real difference in this link, score 6. It is 0 in ltcgfull_i4, i5x_null and i5x. i4o recorded the same
  swap of two constant loads in 14 of 32 earlier relinks, so it looks like an ordering tie, but one of my two objects triggers it here. I did not
  isolate which. Please check it in the next full link.

== Merge items
1. GetLayoutBoxPos 0x158840: the game keeps XMM1 / XMM2 across the call in 0xDB4E0, so the callee is not a COMDAT there. Add a plain twin as was
   done for GetLayoutBoxEndAt (declaration in include/camera/screenlayout.h, definition in src/camera/camera_003.cpp) and call it from
   Func_DB4E0's three sites. Tested in the harness only: 484 -> 392 (both with item 3's escape on).
2. Lerp (CVec2) 0x485F0 as `extern inline` in src/render/render_026.cpp: would carry the harness gain of 0xDB4E0 to the link. Not tested in a link.
3. Not applied: escaping g_fe4A1D50 in C_vt_003AB4D0.drv.cpp gives 0xDB4E0 527 -> 484 but 0xDAED0 1 -> 2, and esc305 found no address-taking.

== Checks
progress.py --force and tuscore --cmp: C_vt_003AB4D0 33/45, 3 changed, 0 gained, 0 lost; C_vt_003AB480 6/7, 0 changed. C_vt_003AB530 is back to
its original text (re-run after the revert: 3/5, 0 changed). switchcheck: 5 dispatches SAME. constset: 0 rows. storec --sites: 0 rows.
argroles: 0 rows on each of the three functions. annbind: no hits. No full progress.py run. No unsafe forms were used.

== Files changed
src/frontend/widgets/C_vt_003AB480.cpp
src/frontend/widgets/C_vt_003AB4D0.cpp
harness/frontend/widgets/C_vt_003AB4D0.uipanel.cpp
harness/frontend/widgets/C_vt_003AB4D0.db4e0.cpp
harness/frontend/widgets/C_vt_003AB480.freekids.cpp (new)
No new symbols.csv rows, no split corrections.
