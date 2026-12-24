m2x (Opus): menu widgets. STATUS: done. 2 new MATCHes (also in the whole-program link), 3 lower, 0 lost.

va | size | status | before -> now | builds | note
0xD4080 | 67 insns | MATCH | 9 -> 0 | 16 | equal-arm ternary on the load of `half` (pure XMM0 / XMM1 swap); a volatile read gives 0 too, not needed
0xD5AD0 | 249 insns | MATCH | 2 -> 0 | 33 | second free's offset written out behind an equal-arm ternary: base / index order of the lea (rule below); the `off` locals are gone
0xB6F90 | 593 insns | NONMATCHING | 217 -> 199 | ~135 | first character read in each arm; glyph scale as ts, product, product * 0.7; `step + off`
0xE5B90 | 473 insns | NONMATCHING | 64 -> 60 | ~125 | the !recB arm of case 0x100 returns directly, through tag
0xD2020 | 592 insns | NONMATCHING | 32 -> 30 | ~60 | row records through a named pointer; table header orders / helper 37-163
0xC1BD0 | 165 insns | NONMATCHING | 17 | 29 | header orders with the column block in between 28-79
0xCE2B0 | 551 insns | NONMATCHING | 230 | 45 | measure store by row + column 415 (549 insns), row in a pair / pinned / ternaries: no change
0xCF2E0 | 189 insns | NONMATCHING | 133 | 26 | xor stored raw / volatile / struct of three flags 134-283
0xCC080 | 244 insns | NONMATCHING | 8 | ~80 | boxA + boxB: boxB's load always comes first; 13-195
0xC4AC0 | 715 insns | NONMATCHING | 58 | 11 | volatile reads of text[i] 53, not kept
0xB53F0 | 192 insns | NONMATCHING | 33 | 34 | third quad's y: every written-out form 87-123; ternaries on inner / ci 33-101; namesearch.py: insensitive to the names
0xD8530 | 1190 insns | NONMATCHING | 40 | 20 | the lea lever on the tile / mode stores: no change; on the bars 121-284; region / m_id ternaries no change
0xE0250 | 130 insns | NONMATCHING | 11 | 24 | kPickScale's load order: volatile / ternaries 11-44
0xEFF90 | 602 insns | NONMATCHING | 5 | 15 | item type through a ternary 36-55, keep compare 6-148
0xBDD90 | 79 insns | NONMATCHING | 33 | 16 | 33-111: 3.0 always goes into XMM1 first
0xE7A70 | 130 insns | NONMATCHING | 20 | 12 | plus sign store: EBX for the text pointer in every form that keeps the shape (20-119)
0xCA8F0 | 285 insns | NONMATCHING | 16 | 15 | 16-83
0xE5570 | 281 insns | NONMATCHING | 16 | 12 | the else arm keeps `score` (game: a copy in EAX): 16-75
0xC24E0 | 252 insns | NONMATCHING | 2 | 12 | 2-279
0xDDCF0 | 326 insns | NONMATCHING | 2 | 13 | 2-272
0xC8F10 | 206 insns | NONMATCHING | 2 | 11 | 2-60
0xBEC10 | 486 insns | NONMATCHING | 18 | 14 | 18-336
0xBBB90 | 499 insns | NONMATCHING | 9 | 14 | 9-151
0xEAC60 | 683 insns | NONMATCHING | 1 | 27 | base / index of the L"-" copy: own copy loops 1-290
0xDAED0 | 341 insns | NONMATCHING | 1 | 13 | temporary of the second GetLayoutBoxPosAt: 1-145
0xD3060 | 307 insns | NONMATCHING | 6 | 12 | 6-343
0xED530 | 84 insns | NONMATCHING | 4 | 25 | 4-142; the fourth 8-byte object is not in an array / struct with s (13-115)
diffs read, no build: 0xD6D20 2, 0xDF960 6, 0xC9B00 8, 0xEF600 11, 0xBCBA0 14, 0xE8BC0 18, 0xC9460 19, 0xF1410 30, 0xCBE40 6
not attempted: 0xDB4E0 237, 0xCCC90 131, 0xC6720 395 (named as a start in item 1), 0xEBE20 31, 0xEB5E0 43, 0xEDDC0 46, 0xB8BC0 49, 0xE84E0 49,
  0xD4C80 120, 0xC07E0 12

RULES
1. (0xD5AD0) `lea r,[a+b+k]` with base and index reversed at the SECOND use of a shared product: write the product out again at that use
   behind an equal-arm ternary (`p ? layer * sizeof(T) : layer * sizeof(T)`). Written out without the ternary it moves the whole
   function (93); `p ? off : off` on the shared local changes nothing (2). The ternary is folded, no test is left. Only that one site so far:
   0xD8530's tile loop and mode stores, 0xEAC60 and 0xEFF90 did not follow it.
2. (0xD4080) confirms the equal-arm ternary for a pure XMM swap between two loads: put it on the load the game gives XMM0.
3. Rule 41 (one pointer for a sprite set-up) as a search: the table headers of 0xC1BD0, 0xD2020 and 0xCE2B0 do not follow it (28-163). It
   helped only on 0xD2020's row records. 0xC6720 was not searched.

LEADS
- 0xE5B90: the EAX / ECX / EDX rotation is one step off from case 0x40's !res arm on. When that is right, write case 0x100's store indexed
  again (`((unsigned short *)w)[t + mode]`): VC merges the arm today (97).
- 0xB6F90: `off` shares the head's size * 0.5 temporary at [40] and ctr is at [58] in the game; ours has them reversed.
- 0xD8530: in-place `l6 *= 16; l14 *= 16` before the stores still is the only form with the right lea order there (slots move, 208).

UNSAFE FORMS: none added. No volatile added. The equal-arm ternaries in 0xD4080 and 0xD5AD0 are plain C++.

BEHAVIOUR: no difference found on the five changed functions (branchmap --slack 0, switchcheck, constset, argroles, fieldcheck).
branchmap has two TARGET rows on 0xB6F90, both read and harmless: 0xB72C1 (the game stores col1.w after the join, ours in the arm) and
0xB77A5 (the glyph search leaves to the loop head, ours to its own copy of it). switchcheck: one ARMS? row on 0xE5B90, same case groups.

CHECKS: progress.py --force + tuscore --cmp on the 4 TUs: 2 gained, 0 lost. Relink build/relink/m2x_a on build/ltcgfull_i14: 4018 -> 4020,
gained 0xD4080 0xD5AD0, lost 0. annbind 0, gate 0 errors 0 warnings.

FILES: src/frontend/widgets/{C_vt_003AB500,C_vt_003AB538,C_vt_003AB5D0,widgets_002}.cpp
MERGE ITEMS: none for headers. Rule 1 belongs in docs/research/ltcg-matching.md and docs/RULES.md (docs not edited here).
SPLIT CORRECTIONS / SYMBOLS: none.
