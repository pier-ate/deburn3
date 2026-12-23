i5x (Opus): front-end widgets, large functions and i4v's two sweeps. STATUS: done, see LINK for the last relink

va | status | attempts | note
0xE99A0 | MATCH (4 -> 0) | 1 | i4w's rule 1 in FeFreeRootNode; matches in the link too
0xEA640 | MATCH (4 -> 0) | 3 | i4w's rule 1; FreeChildren's level written out so the link matches too (it was 107 there); driver body no longer inline
0xE3980 | MATCH (2 -> 0) | ~50 | last free slot through a reference; matches in the link too
0xBF860 | MATCH kept in the harness, now also in the link (765 -> 0) | 10 | FreeRootInline (FreeChildren one level) AND FreeInline for the three sprite frees; driver has the real FreeChildren. DONE as asked
0xD19F0 | NONMATCHING 223 -> 30 | ~2,600 | link score 268 -> 10. Left: the constant 1 store of `ok` in loop 1's empty arm, label/item ESI/EDI in loop 2
0xCE140 | NONMATCHING 48 -> 34 | ~45 | i4x's climbed form cleaned up; `<= 11` is a stand-in for the game's `< 12` (68), same meaning
0xE7A70 | NONMATCHING 20, unchanged | ~290 | a form at 13 exists but costs three matches in the link: reverted, see rule 1
0xCE2B0 | NONMATCHING 593, not applied | ~700 | masked distance 166 -> 156 with the text field's block on (r * 15 + c), but its real score is 608; 579 is reachable by testing the arrow cells first through an IsCell helper (build/agent_i5x/sce2.py, gene ar = 4)
0xCF2E0 | NONMATCHING 133 | ~140 | the page as ONE by-value pair changes nothing; the xor stored as a byte is worse (soft 33 -> 96)
0xE33B0 | NONMATCHING 38 | ~500 | left: only the destination of the four `mulss fade, alpha` in FadeArrows
0xE5570 | NONMATCHING 115 | 4 | SetRowType's whole body inlined: 123
0xCCC90 | NONMATCHING 131 | read only | the second call site was NOT tried
NOT WORKED BY HAND (at most the sweeps): 0xB6F90 0xEAC60 0xB5D80 0xE5B90 0xBA1C0 0xEBE20 0xEDDC0 0xCE080 0xB53F0 0xCD7F0 0xF1DB0 0xEB5E0 0xE8BC0
  0xE84E0 0xBDD90 0xD2020 0xCF820 0xF1410 0xED530 0xCBE40 0xCC080 0xE9C50 0xECB60 0xBBB90 0xC07E0 0xBCBA0 0xBEC10 0xED6C0

SWEEPS (build/agent_i5x/sweep.log; 90 s per tool and function, functions scoring <= 260 only, so 0xB6F90 0xCE2B0 0xEAC60 were not swept)
  copysweep's only useful hit was E7A70's separator (rule 1). Two tiny drops of the distance (0xCF2E0, 0xD19F0) were not used.
  Not a clean "no gain" everywhere: porder could not test orders of SetupPanelEx, SetupFontText, SetupTextBox, Free, FeTextCharPos,
  strncpy and DrawFeIconRow (the real body is in a file the driver includes: C2511 / LNK2001). Runs that errored out: copysweep on
  0xCBE40 and 0xCC080, porder on 0xCC080 and 0xE7A70. Those cases are untested.

NULL TEST AT THE OTHER COPIES (as asked): C_vt_003AB4E0.cpp 483 and 529, C_vt_003AB500.cpp 231 and FeRowFreeRoot, C_vt_003AB548.cpp 17,
  widgets_002.cpp 468, one at a time: no score in the TU changes at any of the six. None applied.

LINK (tools/relink.py on build/ltcgfull_i4)
  Null relink: 3864 -> 3862; 0x3D690 and 0x103F50 are "lost" without any of my files (other agents' newer sources rename them).
  With the six files before E7A70's revert: 3863, gained 0xBF860 0xE3980 0xE99A0 0xEA640, lost 0x63F50 0x640B0 0x7C210 + the two above.
  After the revert (the sources as they are now): 3866, the same four gained, lost only the two of the null relink. So +4, 0 lost by me,
  and the revert alone brought the three back.

GATE: tools/gate.py i5x reports one error, not from the files below: core__loadqueue.lib (with .exp) in the worktree root, written
  2026-12-24 03:27 by some link run there. I don't know whose it is and left it; it must not be committed.

RULES (candidates)
1. Passing a global to a `const T &` helper, even a forced inline, can cost matches elsewhere in the link although the harness gains.
   Evidence: g_thousandSep through ReadChar(const UTF16 &) in 0xE7A70: 20 -> 13 in the harness, and 0x63F50 / 0x640B0 / 0x7C210 lost in the
   link. Presumed cause: the address counts as taken, so its readers reload it. copysweep's by-reference hits need a relink.
2. A Release matching in the harness can be far off in the link when it calls FreeChildren or CFeTexDict::Free by name: the harness inlined
   the driver's body, the link does not. Write the FreeChildren level out and use FreeInline; give the driver a real, non-inline
   FreeChildren. Evidence: 0xBF860 765 -> 0, 0xEA640 107 -> 0.
3. `neg cl; sbb; and` is `return cond ? count : 0;` (0xD19F0).
4. A last freed slot cleared through a reference puts the previous slot's zero store first (0xE3980).
5. A flag known to be true, written as the constant, can take the zero register away (0xD19F0).

BEHAVIOUR: no behaviour bug found in the game code read. The variants applied were read for changed behaviour (one 0xD19F0 climb result
  that skipped `ok = false` per iteration was rejected).
UNSAFE FORMS: none. SPLIT CORRECTIONS: none. SYMBOLS: none. MERGE ITEMS: none.

FILES CHANGED
  src/frontend/widgets/C_vt_003AB500.cpp, C_vt_003AB538.cpp, C_vt_003AB578.cpp, C_vt_003AB588.cpp, C_vt_003AB5A8.cpp, widgets_007.cpp
  harness/frontend/widgets/C_vt_003AB578.drv.cpp, widgets_007.drv.cpp (neither is included by another harness file)
