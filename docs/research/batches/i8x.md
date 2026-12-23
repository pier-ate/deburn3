i8x (Opus): menu widgets, callee repairs together with the source. STATUS: done

2 new harness MATCH (0xCD7F0, 0xD19F0), both also in the link. 0 lost.
"Attempts" counts harness builds in this batch.

va | size | status | attempts | note
0xCD7F0 | - | MATCH 69 -> 0; link 0 | ~440 | a per-glyph helper GlyphUv(dst, x, y, w, h, atlasW, atlasH) that copies the two corners as pairs, called in a loop of three plus one call for the last glyph
0xD19F0 | - | MATCH 30 -> 0; link 0 | ~600 | driver: &g_saveSpaceNeeded escaped again (the link exports it; esc567 had dropped it): 30 -> 10; then `ok = true` in the empty arm (same value as before): 0
0xED6C0 | - | MATCH in the harness (kept, now without the unknown-pointer store); link 68, 0 with merge item 1 | 14 | harness repaired: CONV_STACK(text) in both text metric functions
0xC1BD0 | - | NONMATCHING 20 -> 17; link 17 | 96 | i8a's lead, written `Raw<SLogTable>(0x10).rowData[0].flag` (same code, no always-true test)
0xBA1C0 | - | NONMATCHING 108 -> 105; link 105 | ~2,900 | base named and loaded first, one use left on the global. 101 is possible (build/agent_i8x/ba3.py, {'qbo':72,'qao':51}, SPLIT=1) with a different store order in each quad helper; not kept, reads as fitted
0xCF2E0 | - | NONMATCHING 133 | ~310 | page id by value with 6 xor forms, 9 flag homes, 7 toggles: best 130, not kept
0xE84E0 | - | NONMATCHING 49 | 277 | no form below 49
0xE8BC0 | - | NONMATCHING 53 / link 138 | 6 link sets | every object set of its neighbourhood gives 138: cause NOT found (XMM2/XMM3 swapped in the link)
0xCE080 | - | NONMATCHING 53 | 196 | forced-inline GoTo / InGroup helpers, early returns: best 64. Left: the game holds the constant 1 in EAX from the first test
0xEDDC0 | - | NONMATCHING 46 / link 44 | 477 | row helpers in 10 sum forms x 5 products: none below 46. Left: `base + off` operand order in the text row and the final row
0xBEC10 | - | NONMATCHING 18 | 96 | operand-order forms of the first text's x: none below 18
0xB53F0 | - | NONMATCHING 37 | ~1,780 | ci before co gives the right slots but moves the product order (60); not kept
0xE5570 | - | NONMATCHING 115 | 0 | compared only: harness = link, no form tried
0xCCC90 | - | NONMATCHING 131 / link 148 | 0 | diff read only: the zero register is EBX, the game has EDI
0xCE140 | - | NONMATCHING 34 | 0 | diff read only: the game keeps 12 in EDX for both tests
0xE33B0, 0xCBE40, 0xCC080, 0xBBB90 | - | NONMATCHING | 0 | diffs read only: E33B0 mulss destinations; CBE40 push vs store order; CC080 operand order of [ebx+4]+[esi+4]; BBB90 ESI/EAX/EDX rotation
0xECB60 | - | NONMATCHING 8 (matches in the link) | 0 | not-attempted: widgets_007's driver still lacks the real render2d_005/006, CTexDict::Find and render_026 bodies
0xE7A70 | - | NONMATCHING 20 | escadd only | escaping all driver globals gives 13 but loses 7 MATCHes
0xB5D80, 0xE5B90, 0xCE2B0, 0xB6F90, 0xF1DB0, 0xEB5E0, 0xBDD90, 0xD2020, 0xEBE20, 0xF1410, 0xEAC60, 0xED530, 0xE9C50, 0xC07E0, 0xBCBA0 | - | not-attempted | 0 | not opened

Against the brief: "at least four of the six large ones" was NOT met. BA1C0 and CF2E0 were worked, E5570 and CCC90 only read, B5D80 and E5B90 not opened.

RULES (candidates; each rests on the cases named, not on three)
1. A function that scores better in the link than in the harness: shrink the link's object set until the score holds, then
   compare the globals those objects export with the driver's escape array. An escape dropped on an old draft goes stale
   (0xD19F0: g_saveSpaceNeeded, 30 -> 10).
2. A caller that reloads memory after a leaf callee which writes only through its out pointer, while XMM registers stay
   live: the callee has a pinned pointer parameter (CONV_STACK(text)), not an unknown store (0xED6C0). An artificial
   unknown store in a stand-in gives the harness MATCH and hides the link difference (68).
3. An unrolled constant loop whose last pass is scheduled differently: a loop of n-1 plus a separate call of the same
   inlined helper, struct copied member pair by member pair (0xCD7F0: loop of four 69, one struct copy 69, both together 0).
4. Two float constants with swapped XMM homes: name the global once and leave one use reading the global (0xBA1C0 108 -> 105).

MERGE ITEM 1 (not my file): src/cg1/render2d/render2d_005.cpp: `CONV_STACK(text);` first in FeTextCharPos 0x1C3380 and
FeTextCharSize 0x1C34A0. Relink i8x1 with it: 0xED6C0 68 -> 0, both functions still 0. It is NOT in relink i8x2.

SPLIT CORRECTIONS: none. SYMBOLS: none. BEHAVIOUR BUGS: none found. UNSAFE FORMS: none added.

FILES CHANGED
src/frontend/widgets/C_vt_003AB538.cpp, C_vt_003AB540.cpp, C_vt_003AB4F0.cpp, C_vt_003AB5A8.cpp
harness/frontend/widgets/C_vt_003AB538.drv.cpp, widgets_009.drv.cpp, fetextcharpos_real.h

CHECKS
- progress --force + tuscore --cmp against the baseline: C_vt_003AB4F0, 5A8, 538, 540, widgets_007, 009, 010: 0 lost.
- Relink i8x1 (snapshot i7 + 540, 538, widgets_009, scratch render2d_005 with the pins): gained 2 (0xD19F0, 0xED6C0), lost 0.
- Relink i8x2 (snapshot i7 + 540, 538, 4F0, 5A8, the sources as landed): gained 2 (0xCD7F0, 0xD19F0), lost 0.
- gate 0 errors, 0 warnings; switchcheck 9 SAME; annbind clean; constset, argroles, storec: no row for the changed functions;
  datacheck: no row for 0xCD7F0, 0xD19F0, 0xED6C0. No full-tree progress run was made.
