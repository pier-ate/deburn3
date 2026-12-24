k2x: menu widgets (Opus escalation). STATUS: complete.

1 new MATCH (0xE0740, also in the whole-program link), 5 functions improved, 0 lost.
29 functions looked at with builds; score = weighted diff in the harness; "builds" counts variants of this batch.
Nothing here is proved byte for byte: only the final link's SHA-1 does that.

va      | outcome        | before -> after | builds | note
0xE0740 | MATCH          | 2 -> 0     | 27 | link 0 too (relink k2x_b, with the export that config/data_cppescape.csv already has for 0x464514)
0xD6D20 | NONMATCHING    | 8 -> 2     | 35 | link 2; left: reload order of n and numClasses after the class loop
0xB5D80 | NONMATCHING    | 59 -> 39   | 29 | link 39; case 17's `mode` has no first value; instruction count now the game's (945)
0xE5B90 | NONMATCHING    | 84 -> 68   | 24 | link 68; recB EBP / id EBX as in the game
0xBDD90 | NONMATCHING    | 38 -> 33   | 40 | link 33; instruction count now the game's (79); left: 3.0 loaded early into XMM1. Budget used up
0xCE2B0 | NONMATCHING    | 234 -> 230 | 14 | link 230
0xDC3E0 | MATCH already  | 0          | 0  | k1t's match (the 40 in my list was an old score); still 0, and it shows as gained against ltcgfull_i9
0xCF2E0 | NONMATCHING    | 133        | 24 | by-value CFeIdPair = 130 in a scratch copy: not applied, see merge items
0xDF960 | NONMATCHING    | 6          | 23 | only `push ecx` / `lea edx` at the FormatInt call; 23 forms of the wrapper and of the destination pointer: 6
0xDA0B0 | NONMATCHING    | 81         | 15 | pt / size slots; tools/namesearch.py says names and order do not move them (20 more builds of its own)
0xD4080 | NONMATCHING    | 9          | 12 | dead first values, x read again, in-place sums: 9 or worse
0xC9B00 | NONMATCHING    | 8          | 14 | named pointers to c[2] / c[3], store order: 8 or worse
0xBCBA0 | NONMATCHING    | 14         | 12 | (the function cut is not faithful, 108: use the full TU)
0xD2020 | NONMATCHING    | 32         | 12 | the table header through one inlined Set() or a table pointer: 138-163 (cut not faithful either, 217)
0xB53F0 | NONMATCHING    | 37         | 22 | ci before co gives the game's slots but 60
0xEDDC0 | NONMATCHING    | 46         | 15 |
0xE33B0 | NONMATCHING    | 38         | 31 | the arrow fade as `t * alpha`: 72-115 when t gets its own register
0xE5570 | NONMATCHING    | 115        | 13 |
0xD8530 | NONMATCHING    | 169        | 19 | `[blocks + off + 4]` base / index order: 9 spellings give the same code
0xD4C80 | NONMATCHING    | 157        | 9  | plain kHintOrder[i]: 274-307
0xCA8F0 | NONMATCHING    | 16         | 35 |
0xC9460 | NONMATCHING    | 19         | 15 |
0xED530 | NONMATCHING    | 4          | 37 |
0xD5AD0 | NONMATCHING    | 2          | 28 | rule 1 below does not help here
0xE7A70 | NONMATCHING    | 20         | 12 |
0xEFF90 | NONMATCHING    | 5          | 9  |
0xF1410 | NONMATCHING    | 30         | 24 |
0xEBE20 | NONMATCHING    | 31         | 13 |
Read only (diff and source or diff alone, nothing built): 0xC24E0, 0xDAED0, 0xD3060, 0xEF600, 0xC1BD0, 0xBEC10, 0xE8BC0,
0xEB5E0, 0xCCC90, 0xBA1C0, 0xB6F90. No function was written fresh from the disassembly (list 3): small variants only.

RULE CANDIDATES (each rests on the cases named, no more; the values are dead stores, harmless on other compilers)
1. A variable given a first value BEFORE another one is defined, and set again later, changes the register roles of the
   pair: in `[a + b + disp]` it becomes the index (0xE0740 2 -> 0). In 0xBDD90 (38 -> 33) `s = 0` before `step` removed the
   last register copy; after `step`'s arms it does nothing. No effect in 0xD5AD0, 0xD4080, 0xD8530, 0xE33B0, 0xE5B90 (id).
2. Setting a variable again to the constant it already holds, in one arm, can exchange two callee-saved homes:
   0xE5B90 `recB = 0` in the offline arm, 84 -> 68. In another arm the same store costs 29-256 points.
3. A pointer member read after the position vector is built, not before: 0xD6D20 8 -> 2.
4. A local that the game reads from a dead parameter slot may be an unset local, not a copy: 0xB5D80 case 17, 59 -> 39.

BEHAVIOUR
No difference against the game found. 0xB5D80 case 17: for awards other than 11 / 12 / 13 the game passes an unset text and
an unset mode; mode's slot is `extra`'s, so the value it passes is extra. The source has `int mode;` under
`#if defined(_M_IX86) && _MSC_VER < 1400` and `int mode = extra;` in the #else (the PC port takes that one).

LINK (relinks of build/ltcgfull_i9: build/relink/k2x_a, k2x_b)
k2x_b: 3928 -> 3933, 0 lost. Gained: 0xE0740 (this batch); 0xDC3E0 (k1t), 0xE9C50 (k1x), 0xCE080 and 0xCE140 (these two have no
edit of mine in their bodies: earlier landings or the replaced TU, not separated).
k2x_b passes -EXPORT for g_feTexture464514 by hand because the snapshot is older than that config row; without it 0xE0740 is 24.

CHECKS after the edits
progress.py --force + tuscore --cmp on the five changed TUs and on frontend/screens/C_vt_003AC03C (its driver includes one of
them): 0 lost. switchcheck on the five TUs: all SAME. constset, argroles: no rows for the changed functions. branchmap --slack 0:
0xCE2B0 three jumps into a merged tail (known), no other rows. storec: 0 rows for the six functions. gate.py k2x: 0 errors.
alignrun2 (tree-wide): 5 rows, none in widget files. No full ltcgfull run.
0xDF960 shows 26 in k2x_b: I exported only g_feTexture464514, and its other config row (g_feTexture464504) was not in that link.
The build counts are my own tally of variants, not a log: read them as approximate.

MERGE ITEMS
- 0xCF2E0: `void Func_CF2E0(CFeIdPair page)` instead of (int type, int index): 133 -> 130. Needs include/frontend/C_vt_003AB5A8.h,
  about 25 call sites in src/frontend/online and screens, and 11 stand-ins in harness/frontend/online and screens, none mine.
  Ready scratch spec: build/agent_k2x/s_cf2.py. With the pair, storing the raw xor byte costs 273-291, so 130 is the floor so far.

FILES CHANGED
src/frontend/widgets/C_vt_003AB4D0.cpp, C_vt_003AB500.cpp, C_vt_003AB4E0.cpp, C_vt_003AB5A8.cpp, widgets_002.cpp
No header, harness or config change. No symbols.csv rows, no split corrections.
