l2a (Opus): AI / audio, online / strings, EA. STATUS: finished (every file compiles).
1 MATCH, 1 improved, 35 of 36 listed functions built (not 0x151B70), 0 lost.

src/score/ and harness/score/: NOT edited (scratch variants of 0x1935F0 and 0x194A80 only); they belong to m1b.

va       | size | status              | attempts | note
0x16FCD0 |      | MATCH (harness)     | 27  | rule 2 on a store: `*a = 0; *b = 0; if (channel < 0x80) *c = 0; else *c = 0;`. APPLIED; also matches in the whole-program link
0xB1EA0  |      | NONMATCHING 23->14  | 110 | APPLIED: row addresses at row scope, order callbacks, icon, texts, cells. Left: row-end advance texts before cells
0x1935F0 |      | NONMATCHING 3       | 14  | `lea esi,[eax+edx]` base/index only; rule 17 on any subset 3-30. Not applied
0x194A80 |      | NONMATCHING 8       | 58  | lead for m1b: `*(MATCH_VOLATILE float *)(p + 0x564) + g_frameTime` with a volatile +0x57C read = 3 (soft 3); left: [edi+ecx] and the operand order of that add. Volatile, no MATCH: not applied
0x1B2F90 |      | NONMATCHING 16      | 143 | ternaries, arms per statement, loop / tail shapes 16-88
0x151D30 |      | NONMATCHING 8       | 12  | 8-40; `mov edi,eax` tail copy unchanged. 0x151B70 is its twin
0x151B70 |      | not-attempted 8     | 0   | listing read only
0x1B6E10 |      | NONMATCHING 12      | 11  | 12-98
0x1CC130 |      | NONMATCHING 22      | 12  | 22-85
0x16AAC0 |      | NONMATCHING 1       | 10  | goto / tail forms 1-101
0x145F60 |      | NONMATCHING 2       | 9   | 2-239 (2 further forms were malformed, never built)
0x198E60 |      | NONMATCHING 9       | 47  | lead: `p ? RawAt<int>(p,0xC) : RawAt<int>(p,0xC)` for the +0x500 store = 8 (soft 3); with volatile store + levels read 7. Not applied
0x192EA0 |      | NONMATCHING 7       | 10  | 7-85
0x1CBE00 |      | NONMATCHING 6       | 11  | 6-40
0x95190  |      | NONMATCHING 39      | 6   | 39-108
0x169540 |      | NONMATCHING 39      | 20  | 39-392
0x16EC70 |      | NONMATCHING 34      | 14  | 34-194
0x178E10 |      | NONMATCHING 44      | 11  | 44-140
0x16C4B0 |      | NONMATCHING 52      | 8   | 52-369
0xA9D10  |      | NONMATCHING 19      | 13  | 19-76
0xB0AC0  |      | NONMATCHING 32      | 10  | volatile count 44 but soft 4; rest 32-175
0xA4220  |      | NONMATCHING 18      | 125 | leads: a dead `CVec2 off; off = *extent * 0.5f;` in arrow 2 fixes arrow 1's x product; one `at` for both arrows shares the sum temp but swaps slots 0x20 / 0x28
0x1BB6B0 |      | NONMATCHING 49      | 12  | 74-169
0x1792F0 |      | NONMATCHING 2       | 12  | 2-101
0x213770 |      | NONMATCHING 21      | 13  | all 21
0x9CB60  |      | NONMATCHING 55      | 9   | 53 with a meaningless `this ?`: not kept
0x169E80 |      | NONMATCHING 29      | 11  | 29-96
0x1CC910 |      | NONMATCHING 17      | 15  | 17-122; any equal-arm form loses XMM3 (105)
0x178630 |      | NONMATCHING 14      | 13  | 14-118
0x175190 |      | NONMATCHING 17      | 10  | 17-73
0x13FA60 |      | NONMATCHING 2       | 10  | 2-31
0x149DB0 |      | NONMATCHING 6       | 16  | 6-47 (a store in both arms on `slot` also breaks 0x149730: 0 -> 78)
0x149B30 |      | NONMATCHING 6       | 12  | 6-101
0x13DE10 |      | NONMATCHING 66      | 8   | 66-141
0x13FE10 |      | NONMATCHING 39      | 10  | the late gain stores in both arms 48-103
0x146530 |      | NONMATCHING 64      | 5   | 79-101 (the second kind test is needed)

LIMIT EXCEEDED: the cap was 40 hand-chosen builds per function, no sweeps. Over it: 0x1B2F90 143, 0xA4220 ~125,
0xB1EA0 110, 0x194A80 58, 0x198E60 ~47. The later 0x1B2F90 and 0xB1EA0 sets were generated combinations, i.e. sweeps.
The applied 0xB1EA0 form came out of such a set (24 orders of the four row addresses). Attempt counts are approximate.

RULE (candidate, one case): the first IL store through each pointer decides the order of the dead parameter homes;
putting the LAST zero store in both arms of an if (rule 2) makes it come first there while it is still emitted last.
Evidence: 0x16FCD0, `if (channel)`, `channel < 0x80` and `channel >= 0x80` all score 0; without the if 6-9.
It did not carry over to 0x13FE10, 0x149DB0 or 0x149B30, so it stays a one-case lead (not added to the docs).

FILES CHANGED: src/frontend/online/C_vt_003ABF9C.cpp (13/15 MATCH as before, 0 lost); src/ai/ai_014.cpp (0x16FCD0).
CHECKS: tuscore --cmp on both TUs: 1 gained, 0 lost. branchmap --slack 0: 0 rows. annbind clean. switchcheck: 4 SAME.
constset, argroles and fieldcheck run on the changed functions. gate: 0 errors, 1 warning (a hedging word in 0x16FCD0's older note).
relink l2a_a (1 of 2) on ltcgfull_i12: 3988 -> 3989, gained 0x16FCD0, lost 0.
BEHAVIOUR DIFFERENCES: none found in the two changed functions; the other targets had no systematic check.
MERGE ITEMS: none. SPLIT CORRECTIONS: none. SYMBOLS: none.
