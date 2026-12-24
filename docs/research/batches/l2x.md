l2x (Opus): menu widgets, 1 new MATCH (0xB5D80 39, also in the link), 0 lost: 0xB53F0 37 -> 33
STATUS: complete. 36 functions built (35 of the 39 on the list plus 0xD2020; 0xD4C80, 0xCC080, 0xD6D20, 0xBA1C0 not built).

va | size | status | before -> now | builds | note
0x000B5D80 | 945 insns | MATCH | 39 -> 0 | 31 | type 8's prompt in its own helper called with the layer and the text as argument
    expressions (39 -> 36); the total of types 19 / 20 as a helper expanded in both cases instead of shared code behind the
    switch (36 -> 1); cases 5 and 17 share `textL`, the slot case 17 reads unset (1 -> 0). MATCH in the link too.
0x000B53F0 |  | NONMATCHING | 37 -> 33 | 45 | `mid` exposed as `side` is, and the third quad's x through SumInOrder (by-reference sum).
    Left: that quad's bottom y (game movaps xmm2,xmm0; addss xmm2,[side.y]).
0x000E8BC0 |  | NONMATCHING | 53 | 48 | 25 in the harness with SetRowFade (see leads), but 138 -> 162 in the link: not kept
0x000EBE20 |  | NONMATCHING | 31 | 37 | rule 24 on the text argument (`w ? texts[i] : texts[i]`) 22; not a MATCH, not kept
0x000D2020 |  | NONMATCHING | 32 | 13 | table header: struct order 39-41, typed head / helper 138-145, rule 24 109
0x000C1BD0 |  | NONMATCHING | 17 | 58 | Set() helper (6 parameter x 5 store orders: only the store order counts, 24-38), rule 24 17-76, 16 orders 34-77
0x000E33B0 |  | NONMATCHING | 38 | 49 | arrows with rule 26, ternaries, by-reference products, one helper per arrow, volatile reads: 39-197
0x000EDDC0 |  | NONMATCHING | 46 | 28 | by-reference pair sums 46-305
0x000E5B90 |  | NONMATCHING | 64 | 39 | all three exits, kind arms, rule 24: 64-166
0x000F1410 |  | NONMATCHING | 30 | 12 | indexed titles 75-87, parameter forms 30
0x000E84E0 |  | NONMATCHING | 49 | 10 | dt set in each arm 49, clock in a local 88
0x000B8BC0 |  | NONMATCHING | 49 | 11 | rule 13 (all vectors temporaries, slot helpers) 121-168
0x000EB5E0 |  | NONMATCHING | 61 | 7 | rule 13 text / image helpers 61-97
0x000CCC90 |  | NONMATCHING | 131 | 23 | shared arms, one helper, straight-line frees: 131 or worse
0x000BDD90 |  | NONMATCHING | 33 | 17 | Ease helpers, separate variables, reused baseY: all 33
0x000E7A70 |  | NONMATCHING | 20 | 20 | sign store forms, rule 24: 20-119
0x000C9460 |  | NONMATCHING | 19 | 8 | flag forms 32-68
0x000BEC10 |  | NONMATCHING | 18 | 21 | sums in order 33-346, entry index by reference 18
0x000CA8F0 |  | NONMATCHING | 16 | 11 | 16-70
0x000BCBA0 |  | NONMATCHING | 14 | 10 | id store positions 14, SetupIcon by references 38
0x000C07E0 |  | NONMATCHING | 12 | 11 | MoveSide helpers 12, rows copied one by one 33
0x000EF600 |  | NONMATCHING | 11 | 9 | 11-191
0x000E0250 |  | NONMATCHING | 11 | 13 | product in order / RevealFraction helper 11
0x000BBB90 |  | NONMATCHING | 9 | 24 | index / name / rule 24 forms 9, compare operands swapped 44
0x000D4080 |  | NONMATCHING | 9 | 8 | 9-88
0x000C9B00 |  | NONMATCHING | 8 | 11 | corner references 8, helpers 40-245
0x000CBE40 |  | NONMATCHING | 6 | 11 | m_70 at the other positions 9-27
0x000D3060 |  | NONMATCHING | 6 | 10 | loop headers, explicit row * 3: 6-134
0x000DF960 |  | NONMATCHING | 6 | 9 | argument locals and helpers 6
0x000EFF90 |  | NONMATCHING | 5 | 8 | rule 17: 5-24
0x000ED530 |  | NONMATCHING | 4 | 9 | 4-115
0x000C24E0 |  | NONMATCHING | 2 | 24 | rule 24 at 13 places 2-88
0x000C8F10 |  | NONMATCHING | 2 | 12 | SetImage by references 21-47, rule 17 2
0x000DDCF0 |  | NONMATCHING | 2 | 16 | rule 24 at 6 places 2-205
0x000D5AD0 |  | NONMATCHING | 2 | 8 | rule 17, layer references 2-93
0x000EAC60 |  | NONMATCHING | 1 | 11 | rule 17 223, name pointers 1-2, names off the rows 213
0x000D4C80, 0x000CC080, 0x000D6D20, 0x000BA1C0: diff read only, nothing built. (0xC1BD0, 0xE33B0, 0xE8BC0, 0xB53F0 went over 40 builds: written batches
of 10-16 variants, no climbs.)

New rules
1. Code behind a switch that two cases `break` to: write it as an inlined helper called in both cases with `return` behind it.
   VC joins the two copies again (same instruction count), but the EAX / ECX / EDX rotation has advanced and the last pushes sit in
   the game's order (0xB5D80 36 -> 1). Same family as rules 2 and 4; signature: the rotation is off from the start of the LAST
   case that shares the tail, and the shared tail differs too.
2. An argument read too late against a member of the same object: pass both as argument expressions of an inlined helper (0xB5D80
   case 8: the text is loaded before the layer; locals in either order do not do it).
3. Uninitialised local read from the wrong slot: it shares a variable with another switch case. Declare that case's variable at
   function scope and use it in both (0xB5D80: textL of case 5 gives case 17's [ebp-0x10]; textR, or one of its own, does not).
4. A sum or product whose operand order VC changes: `float r = a; r += b; return r;` with `const float &` parameters keeps the
   source order where the operands are exposed locals (0xB53F0). It did nothing for globals (0xE0250, 0xE33B0) and hurts in
   CVec2 temporaries (0xBEC10, 0xEDDC0).

Leads
- 0xE8BC0: `bool SetRowFade(float *fade, float f) { if (f > 0 && f < 1) { fade[0] = f; return true; } fade[0] = -1; return f > 0; }`
  used as `if (SetRowFade(g_feRowFadeA, f2) && b2 == 0.0f)` gives the game's 715 instructions. In the link 0.4f then sits in XMM3
  and the running clock in XMM2 (the game the other way round) through the whole function; settle that swap in the link first.
- 0xE33B0: with the down arrow as `alpha = ternary; c2.w = *(MATCH_VOLATILE float *)&g_fe_557A60 * alpha` that arrow is right in both
  phases (39, not kept: no MATCH); left are the up arrow's product (`mulss fade,alpha`) and its fade load in phase 3/4.
- 0xEBE20: rule 24 on texts[i] moves the text load above the pushes; the sprite must then live in ESI from the Alloc.
- Header of the 2-axis tables (0xC1BD0, 0xD2020): the register rotation reads colAxis, cells, rowAxis, extent in 0xC1BD0 and rowAxis,
  colAxis, cells, text, extent in 0xD2020; those source orders score worse here (24-25 / 39), so something in front differs.

Behaviour: no difference found in the changed functions (switchcheck: all dispatches the same; constset: none; argroles: none).
Unsafe forms: 0xB5D80 passes textL unset for award types other than 11, 12 and 13, as the game does. It was unset before too, in
every build; now it is behind `#if defined(_M_IX86) && _MSC_VER < 1400`, the #else starts it at 0. `mode` in the same case already
had its #else.
Link: one relink (l2x_a on build/ltcgfull_i12, widgets_001 / widgets_002 / C_vt_003AB500 replaced, the last with the SetRowFade draft
since taken out): 3988 -> 3989, gained 0xB5D80, lost 0. Not relinked after taking the draft out: that file differs from the
snapshot in a comment only.
Checks: progress --force, tuscore --cmp (0 lost), switchcheck, constset, argroles, branchmap, annbind, gate (0 errors, 0 warnings).
Files changed: src/frontend/widgets/widgets_001.cpp, src/frontend/widgets/widgets_002.cpp,
src/frontend/widgets/C_vt_003AB500.cpp (annotation only)
Merge items: none. Split corrections: none. Symbols rows: none.
