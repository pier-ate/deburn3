i7w (Opus): SatNav, globe, options and prompts widgets, third pass. 1 new MATCH, 4 improved, 0 lost.
Baselines: build/agent_i7w/<478..5D0>.base.json (tuscore --save before the first edit).

va | size | status | attempts | note
0xD77A0 | - | MATCH (82 -> 0, harness) | ~110 | FeDrawFlash. Rotation from a helper returning CMatrix2D by value; the digits buffer is 4 bytes (a scalar reuses the slot behind it); sprite set-up struct through a named reference; alpha read from the colour first; the value negated before the minus sign is stored
0xEFF90 | - | NONMATCHING 24 -> 16 | ~95 | the 3/4 loop as a plain indexed for; the caller passes the box it tested. Left: slots of x0 / labelX / x, one SIB order, `cmp [i],keep`, a load order in case 5
0xDC3E0 | - | NONMATCHING 149 -> 40 | ~150 | the vehicle arm works on `found` alone (48); +0x34 of the +0x23C image after both uv corners (40). Left: XMM3 / XMM4 exchanged, the last panel's +0x20 / +0x28 stores
0xD8530 | - | NONMATCHING 205 -> 169 | ~50 | tile pointers written on `this` (183 with the two below); +0x8E4 and the +0x188 image's +0x34 through AssignRef; the two region counts from two helpers with the event number set between them (169). Left: slots 8 apart, `mov eax,esi` before the region switch, SIB order in PickAllocAtOffset
0xDB4E0 | - | NONMATCHING 363 -> 314 | ~55 | the first layout box position is a named local (316: all the low slots then agree), origin before scale (314). The frame is still 0x54 (game 0x74): results bound to const references, named per arm, at function scope, unbraced arms, by-value and out-parameter wrappers, conditional expressions, one `half` for the arm: none separates the slots (named function-scope results are coalesced again)
0xDA0B0 | - | NONMATCHING 81 | ~140 | none below 81; the pt / size slots never swap; the zero should sit in XMM2 before pt.x is loaded into XMM0
0xD4C80 | - | NONMATCHING 243 | 123 | game read by hand: three induction variables (i - 1 from -1, 10 - i, &kHintOrder[i]) and unset e / j; index form or pointer form, five ways of the visibility test, the slot's text sprite local or re-read at each of four uses: 243 or worse
0xC5B20 | - | NONMATCHING 109 | 56 | uv1 stored before uv0 for blk[6] gives 100 but the wrong store order (35 rows instead of 31 with slots masked): NOT kept. The game fills the uv1 temporary and the white colour first, then interleaves uv0 / uv1
0xC4AC0 | - | NONMATCHING 119 | 37 | the row counter scoped per case in all useful subsets, or one zero-initialised counter for cases 1 / 2 (as the game, which uses the zero register as i there): 119-127
0xEF600 | - | NONMATCHING 14 | 21 | the text pivot in every shared pair, at function scope, after the position; pivX later (118)
0xE0740 | - | NONMATCHING 21 | 20 | status / lock through helpers, index spellings, second entry local: 21-23
0xD6980 | - | NONMATCHING 11 | 23 | y-first forms, float locals, `+=`, halves: 11-27
0xE0250 | - | NONMATCHING 11 | 15 | the scale through references, `u *=` at four places: 11 or 17
Looked at, first differing row read, no sweep: 0xDAED0 1, 0xDF960 6, 0xD3060 6, 0xC9460 19, 0xB8BC0 49.
Annotation read only: 0xD5AD0, 0xDDCF0, 0xC8F10, 0xC24E0, 0xC9B00, 0xD4080, 0xCA8F0, 0xC1BD0, 0xD6D20 (not attempted in this batch).
0xC6720 395: not attempted.

== Checks
Convention scan: 28 functions, all callee conventions agree (the one row, GetTrackValue 0x158770 in 0xDB4E0, is false: 64-bit id).
tuscore --cmp after progress.py --force on both TUs: 0xD77A0 gained, four better, 0 lost.
switchcheck, constset, argroles, storec, annbind: no rows for the changed functions.
Relink of build/ltcgfull_i5 with the two TUs: 3,878 -> 3,879. Gained 0xD77A0 and
0x186030 (corona.cpp, untouched: link-state dependent, see i6w / i6x). Reported lost: 0x1314D0 (physics_002.cpp), an
artefact: i7p's uncommitted change of its annotation / parameter order, which the i5 snapshot's object lacks (i6x, i7p).

== Behaviour
No behaviour bug found. No unsafe forms, no volatile, no guards added.

== Rule candidates
1. Strength-reduced loop base: VC bases the walked pointer on the array member the loop names most. Passing the already
   tested pointer to the inline helper (so m_lists[1][i] is named once) moved the base to m_lists[2] as in the game, and
   the plain indexed `for` beat the hand-written pointer loop (0xEFF90 24 -> 16; named twice: 51).
2. A second scan in one arm reuses the first scan's variable: a separate `pick` cost 100 rows (0xDC3E0 149 -> 48).
3. A scalar spilled into the slot just behind an assumed text buffer proves the buffer is shorter (0xD77A0: 4, not 8).
4. A helper that sets two results through references keeps both stores ahead of the caller's; two value helpers let a
   caller store sit between them (0xD8530 183 -> 169, the h rule at 0xDA0B0 confirmed).
5. A by-value result read once: `T r = F(); a += r;` and `a += F();` give different frame layouts below the result
   (0xDB4E0 363 -> 316).

== Leads
foldaudit, 0xEF600: Draw2DTextB 0x1C51A0, 0x398E18 (g_k398B94 + 0x284) and 0x4D532C are unresolved at one address in its
harness (masked, so it does not explain the 14 left). ptrescape: SetText 0xF68E0 pins in C_vt_003AB4D0.dc3e0.cpp:38 (0xDC3E0).

== Merge items
GetLayoutBoxPosAt duplicates GetLayoutBoxPos (camera_003.cpp / screenlayout.h): not done; 0xDB4E0 calls the plain form.

== Files changed
src/frontend/widgets/C_vt_003AB4C8.cpp, src/frontend/widgets/C_vt_003AB4D0.cpp
