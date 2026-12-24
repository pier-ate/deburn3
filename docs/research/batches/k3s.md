k3s: menu screens and flow, networking, the last EA SDK functions (wave i, Opus)

3 new MATCH (0x1BEF30, 0x84570, 0x73490), all three also in the link; 2 big EA SDK drops; 0 lost.
28 functions built, 5 more only read (listed under the table).

va | status | before -> now | builds | note
0x1BEF30 | MATCH | 17 -> 0 (link 0) | 8 | CPool::Init: m_stride and m_count stored in both arms of `if (init)`; either one alone stays 17
0x84570 | MATCH | 4 -> 0 (link 0) | 13 | the song row's clears in an inline helper that works the addresses out again from (base, i); pointers passed in: 14
0x73490 | MATCH | 35 -> 0 (link 0) | 10 | `unsigned char a` plus the SetRowArg(.., 7) call written in both arms of the split-screen test. The byte counter alone 239, the two calls with an int counter 25
0x213770 | NONMATCHING | 73 -> 21 | 39 | TagFieldSetAddress (EA SDK, no link score). Left: the last byte is read into DL and copied to AL in the game
0x213280 | NONMATCHING | 423 -> 398 | 40 | TagFieldSetRaw, written fresh. Left: the insert / replace code stands in front of the name loop, the two appends are merged
0x210BB0 | NONMATCHING | 7 | 24 | order of the two loads; a volatile + swapped-compare form gives 6, not applied
0x21C750 | NONMATCHING | 43 | 37 | static structs, volatile counts, inlined loops: 43-75
0x220460 | NONMATCHING | 16 | 18 | helpers with out flags, single-exit gotos: 16-130
0x21C440 | NONMATCHING | 9 | 8 | equal tails in both arms 75 / 64, while loop 9
0x220C70 | NONMATCHING | 24 | 8 | receive as an inlined inner function, tail as a wrapper, both: 24 (38 with `&&` tests)
0x2255E0 | NONMATCHING | 46 | 19 | parameter as the walking pointer 59-101, word in an array / struct 46, text loop as a helper 87
0x224400 | NONMATCHING | 4 | 8 | extra references to iCertLen 4 (VC drops them before it ranks the slots), pData kept unstepped 167
0x1B6E10 | NONMATCHING | 22 | 12 | by-value helpers and locals all 22, both arms 73
0x101790 | NONMATCHING | 7 | 10 | guards, stamps, locals all 7
0x828F0 | NONMATCHING | 17 | 12 | fill loop / title through helpers 17, walked pointers 28-89, title in both arms 34
0x82010 | NONMATCHING | 8 | 9 | row and hook helpers 8, the last m_2C store moved 10-25
0x80BD0 | NONMATCHING | 16 | 8 | SetCurrentScreen's stores in both arms: phase or timer 16, flag 30, all 52
0x102610 | NONMATCHING | 6 | 8 | copy loops as helpers that work the view out again 6, for loops 185
0xFBF50 | NONMATCHING | 15 | 6 | reset groups / player loop as helpers 15, written in both arms of the count test 68-71
0x103950 | NONMATCHING | 11 | 10 | whole part stored in both arms 11, scaled word in both arms 107, member store in both arms 35
0x7C060 | NONMATCHING | 15 | 7 | list address worked out again in helpers 15-20
0x1B5E70 | NONMATCHING | 6 | 6 | clears in a helper 6, in both arms 12
0x1B2F90 | NONMATCHING | 36 | 8 | 28 with the end stores swapped against the game (wrong order, not applied)
0x1BB6B0 | NONMATCHING | 49 | 9 | report call in both arms of the last-player test 192-368; id / address helpers 76
0xFA840 | NONMATCHING | 88 | 9 | end corner + midpoint in one (q, i) helper 127-237
0x837F0 | NONMATCHING | 48 | 9 | cell helper 172-191; the first object store first 73; icon store moved 113-232
0x73CE0 | NONMATCHING | 37 | 17 | block take from the layer index 37 / 328; bar slide in the matched sibling's form 37
0x8BFF0 | NONMATCHING | 33 (link 86) | 6 | see "0x8BFF0"
Read, no build: 0x8C920 68 (the third loop's inlined IdListIndexOf re-reads trackList.count at 0x8CBE2, ours carries it from the
  loop test), 0x103150 28 (shares 0x103950's helpers; the forms above did not improve it), 0x85F70 17, 0xFAE00 54, 0x1B33A0 10.

NEW RULE (3 cases)
Statements that are the same in both arms of an existing test are counted twice before VC merges them, so they shift the register
ranking without changing the code. For a function whose rest is a pure register swap, write the statement(s) after an if / else into
both arms: 0x1BEF30 (two stores), 0x73490 (one inlined setter call). It is only for statements next to the test; when the
block is large or a call lies between, VC keeps two copies (0x1BB6B0 192-368, 0x103950 107, 0xFBF50 68).
A setting that is wrong alone can be right together with it (0x73490: the byte counter 239 alone; 0x1BEF30: each store 17 alone;
0x213770: 84 and 118 alone, 29 together). Retry "worse" forms in the note once the both-arm form is in.
Second lever: an EAX / ECX / EDX swap in a block of clears goes away when an inline helper works the addresses out again from
(base, i) instead of taking pointers (0x84570). It did nothing for 0x7C060, 0x82010, 0x102610, 0x1B5E70.
The twice-counted effect does not reach frame slots (0x224400: 4 in all forms).

0x8BFF0
The harness already has the real Utf8ToUnicode body (screens_030.drv.cpp), so nothing was missing there. g_feColourSelected in a local
before the name loop: `const __m128` 61 in the harness and 191 in the link, CVec4 45 and 187 (link 86 before). Both rejected.

LINK (snapshot build/ltcgfull_i10, final forms of the three files)
k3s_c (exactly the three game files as they are in src/): 3,951 -> 3,954: gained 0x73490, 0x84570, 0x1BEF30, 0xB4B10 (flips by
itself). Listed as lost: 0x62B00 only. The snapshot still has FormatWithText's old prototype, so the new decorated name is not in
that link (checked: k3s_a and i10 hold only the old names). None of my files uses it.
(k3s_a / k3s_b are the trial links for 0x8BFF0; their "lost 0x8BD20" is a scoring slip for the scratch path, it scores 0 in k3s_b.)

CHECKS
branchmap --slack 0: 0x213280 4 rows (layout), 0x213770 / MATCHes none. alignrun2: no row in my folders except 0x9FC20
(frontend/online). constset, storec (--matches), fieldcheck, switchcheck, argroles, annbind: no row for the changed functions.
gate: 0 errors, 0 warnings. Re-run because their harness includes a changed file: audioengine 77 of 80, race_001 40 of 41,
graphicsmgr 5 of 6; each remaining one is a known NONMATCHING (0x3C8A0 1, 0x166C90 10, 0x1CBE00 6, 0x1CC130 22, 0x1CC910 17).

BEHAVIOUR
0x213280: the original indexes the class table with a signed name character, so a byte >= 0x80 reads in front of the table.
The old draft did not. No other difference found.

UNSAFE FORM
TAGFIELD_NAME_CHAR in src/eaonline/tagfield.cpp (that signed index), only under `#if defined(_M_IX86) && _MSC_VER < 1400`;
every other compiler gets the unsigned char cast.

MERGE ITEMS / SPLITS / SYMBOLS: none. No header or harness file changed.

FILES
src/cg1/online/online_010.cpp, src/frontend/screens/C_vt_003ABED4.cpp, src/frontend/screens/C_vt_003AC0A4.cpp, src/eaonline/tagfield.cpp
Scratch: build/agent_k3s (specs a1-y2, v.py, mk.py, rl.py)
