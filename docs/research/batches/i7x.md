i7x (Opus): menu widgets, the functions the last batches did not open.
Harness: 1 new MATCH, 6 more functions better, 0 lost. Link: +1 in a file of this batch, not the new harness match.
Baselines: build/agent_i7x/base/<tu>.json (tuscore.py --save before any edit). Scratch: build/agent_i7x/.

va | status | attempts | note
0xED6C0 | MATCH (harness, 20 -> 0); link 68 | 42 | the row index set by an if / else (0xED140's form, i4x). NOT a match in the whole-program link (88 -> 68): there the pos call and the sprite reads keep `&m_18[i]` in ESI
0xEAC60 | NONMATCHING 4 -> 1; link 3 | ~1,400 | mode 0's record typed SRecordRow * and indexed by k; left: base / index of mode 1's second copy loop
0xEBE20 | NONMATCHING 45 -> 31 | 0 | not worked on: moved with the 0xEAC60 edit in the same file (cause not looked into)
0xCE2B0 | NONMATCHING 401 -> 349; link 349 | ~700 | the column loop's test as a switch, the grid header's pointers first, CONV_STACK(r); left: cell index per draw arm (170 forms on the new base, none better), the column loop is strength-reduced in ours, header store order
0xB6F90 | NONMATCHING 282 -> 241; link 241 | ~620 | the text's drop as a named CVec2 before the sum, Cos through ScaleRef, a local font pointer for the first glyph; left: frame 0xB4 against 0xC4 and the slots, `buf[0]` through DX, the ring flag's alpha products
0xF1DB0 | NONMATCHING 63 -> 53; link 187 -> 173 | ~1,900 | sprites indexed, a dead test on the free's argument (see "Forms to judge"); left: ECX / EDX rotated in the second and third free
0xD2020 | NONMATCHING 38 -> 32; link 32 | ~900 | the cells' draw records as an indexed array of label / value pairs; left: the table header's four stores (+0x108..+0x114), `[eax+0x1bc] = 0` one row early
0xE8BC0 | NONMATCHING 53, REVERTED | ~350 | a second `fade = g_feRowFadeA` gives 18 in the harness but 138 -> 156 in the link. f28a had already found and refused that form as implausible source: found again here because I read its note only after the climb
0xD19F0 | NONMATCHING 30, REVERTED | ~680 | the second slot loop through items[i] gives 24 in the harness but 10 -> 26 in the link
0xE84E0 | NONMATCHING 49 | ~450 | first difference: the game adds dt from its stack slot and reloads it at both joins, ours keeps it in XMM2; separate clock variable, views of dt, sum helpers: no change (a separate variable: 88)
0xEB5E0 | NONMATCHING 61 | ~160 | text helper orders, anchors, pitch copy: no change; first difference: `movss [esi+0x28]` one row early
0xE33B0 | NONMATCHING 38 | ~330 | 17 forms of each arrow's product: no change; the destination register of four mulss
0xBDD90 | NONMATCHING 38 | ~400 | no change; 3.0 loaded early into XMM1, the game defines it after y in XMM0
0xCF2E0 | NONMATCHING 133 | 3 | by-value test below, nothing applied
Read with the diff, no form tried (score unchanged): 0xE9C50 8, 0xBBB90 9, 0xC07E0 12, 0xE7A70 20, 0xF1410 30, 0xCBE40 6, 0xCC080 8, 0xBCBA0 14, 0xBEC10 18, 0xCD7F0 69, 0xCE080 53, 0xCE140 34, 0xB53F0 37, 0xED530 4, 0xECB60 8 (only `push esi` in front of the g_feArrowsEnabled store).
Not attempted: 0xB5D80, 0xCCC90, 0xE5570, 0xE5B90, 0xBA1C0, 0xEDDC0 (task item 5: no new idea).
Attempt counts are builds of generated variants, rounded.

0xCF2E0 by-value test (build/agent_i7x/cf2.py: header, source and driver copied to scratch, nothing in the tree changed)
  now 133; `Func_CF2E0(CFeIdPair page)` 130, the same for page.type / page.index, two int locals, two references.
  Rows with slots masked are unchanged (33). No other function of the TU moved. The other callers' TUs were NOT built
  with the changed header, so the effect on the 25 call sites is unknown. 3 points alone do not pay for it.

Whole-program link (relink.py i7x2 on build/ltcgfull_i5, final sources of the six changed TUs): 3878 -> 3879
  gained 0xCF820 FeDrawArrowCell (C_vt_003AB5A8). The snapshot holds an older version of that file (0xCE2B0 593 there,
    401 at the start of this batch), so the gain may come from i6x's edit and not from mine; not separated.
  gained 0x186030 (corona.cpp), lost 0x1314D0 (physics_002.cpp): neither object was replaced. 0x1314D0: the annotation
    carries i7p's new parameter order, the snapshot's object still the old one, so the scorer does not find it.
    0x186030: corona.cpp is changed in the tree by another batch; not looked into.
  For the same reason the snapshot's "before" scores of 0xB6F90 (691), 0xCE2B0 (593) and 0xEAC60 (293) are not this
  batch's starting point; only their final link scores are given above.

Rules
1. A test VC folds away (`i < N ? x : x`) on a free's pointer argument keeps an up-counting loop counter that VC would
   otherwise turn into dec / jne (0xF1DB0 63 -> 53). On the layer argument, with a walking pointer: no gain (63).
2. A start index derived from a flag bit is an if / else into the variable, not a ?: or a bit expression (0xED6C0; i4x rule 2).
3. Typed records indexed by the loop counter, in place of a pointer stepped by a byte size, fix the increment order and
   can change the base / index order of another loop in the same function (0xEAC60, 0xD2020).
4. Score a near miss in the link before keeping it: 2 of 8 harness gains here were losses there (0xE8BC0, 0xD19F0).

Forms to judge
  0xF1DB0: `i < 9 ? d.sprites[i] : d.sprites[i]` is always the same value. It is safe and portable, but as artificial as
  the form f28a refused in 0xE8BC0; it is kept because the link improves too. Drop it if that standard applies (63).
  No unset values, dead slots or MATCH_VOLATILE were added; 0xEAC60's guarded unset `rec` was there before.

Behaviour bugs: none found (switchcheck, constset, argroles, storec on the changed functions: one storec row, 0xCE2B0's
  column metrics, the same values through another base register).
Convention scan (convscan.py, all 40 TUs of the batch): only 0xED530's callee DrawFeIcon 0x1C4320 differs (the game does
  not read stack argument +0xC); not acted on. foldaudit.py and ptrescape.py were not run.

Merge items: none required. No header or harness file changed. Optional: 0xCF2E0 by value (above).
Files changed (all src/frontend/widgets/): C_vt_003AB538.cpp, C_vt_003AB558.cpp, C_vt_003AB5A8.cpp, widgets_002.cpp,
  widgets_007.cpp, widgets_009.cpp; C_vt_003AB500.cpp (annotation text only).
Checks: progress.py --force --no-map and tuscore --cmp on the seven TUs: 0 lost; no harness file includes them; gate i7x:
  0 errors, 0 warnings; annbind: no rows. Full progress.py not run.
Symbols: none.
