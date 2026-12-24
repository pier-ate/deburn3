m4x (Opus escalation): menu widgets, src/frontend/widgets, worktree wave-i

A harness MATCH is per-function evidence only.

TABLE (va | score before -> now | status | builds, about | note)
0xB8BC0 |  49 -> 0   | MATCH       | 36 | second prompt's text read as an equal-arm ternary (rule A), sprite in a local
0xDAED0 |   1 -> 0   | MATCH       | 16 | by-value call result needs a stack slot of its own (rule B)
0xC6720 | 395 -> 109 | NONMATCHING | 130 | OVER THE 60-BUILD LIMIT. 123 mine, 91 with m2p's parameter order; then 109 because I corrected
        TurnBlend's constant order (see BEHAVIOUR). The harness masks the two addresses, so 91 looked better but was wrong
0xDB4E0 | 237 -> 223 | NONMATCHING | 45 | rule B; code nearly aligned, frame 0x64 against the game's 0x74
0xB6F90 | 199 -> 196 | NONMATCHING | 3  | m3b's lead: 2.5 read from g_k3A2D50 (game 0xB723B)
0xBBB90 |   9        | NONMATCHING | 28 | rule A gives 2; NOT applied because it does not reach 0. Form is in the note
0xC4AC0 |  58        | NONMATCHING | 36 | volatile reads of text[i] 53, not applied; ternaries 58-153
0xCCC90 | 131        | NONMATCHING | 19 | zero register EBX (game EDI)
0xCF2E0 | 133        | NONMATCHING | 10 | the byte xor stored without setne: volatile / ternary forms 149-291
0xD4C80 | 120        | NONMATCHING | 9  | kHintOrder[i] as ternary / volatile: 173-335
0xE8BC0 |  18        | NONMATCHING | 15 | three reload ties; ternaries on both sides: same code
0xCA8F0 |  16        | NONMATCHING | 12 | 16-83
0xE7A70 |  20        | NONMATCHING | 14 | 20-119
0xF1410 |  30        | NONMATCHING | 12 | five load / store pairs; 30-82
0xC9460 |  19        | NONMATCHING | 29 | the step in both arms gives the game's test position but 34
0xB53F0 |  33        | NONMATCHING | 12 | 33-123
0xEF600 |  11        | NONMATCHING | 12 | 11-142
0xCC080 |   8        | NONMATCHING | 15 | 33-459
0xDF960 |   6        | NONMATCHING | 12 | ternary on the buffer argument puts the push right and shifts the registers (6)
0xEFF90 |   5        | NONMATCHING | 10 | 5-40
0xC8F10 |   2        | NONMATCHING | 19 | the ternary texture in the call itself is also 2
0xDDCF0 |   2        | NONMATCHING | 12 | 2, one form 205
0xC24E0 |   2        | NONMATCHING | 9  | 2-121
0xEAC60 |   1        | NONMATCHING | 12 | m3b's rule 55 (const int & index in the earlier loop) does not work here: 1-299
Diff read only, nothing built: 0xD6D20 2, 0xD3060 6, 0xC9B00 8. Not looked at: 0xC07E0's diff (source read only) 12.
The builds for the unchanged functions only ruled forms out; those sources are as before (0xBBB90 has a new note).

NEW RULES (each rests on the functions named, no more)
A. Equal-arm ternary on the WHOLE loaded expression, not on the pointer or index inside it: `c ? bank->strings[v] : bank->strings[v]`
   delays the load to where the argument is pushed and leaves v in its callee-saved register. Around the sprite pointer it gave 13,
   around the index 139. 0xB8BC0 49 -> 0; the same on 0xBBB90 gives 9 -> 2. The condition matters: another local gave 38 / 54 there.
   In ten other functions of this batch it did nothing or made it worse.
B. The slot of a by-value struct result: bound to a named or const-reference local it shares a slot; assigned directly
   (`POS = Lerp(..)`) or passed straight to a `const T &` of an inlined helper that covers the rest of the block, it gets its own.
   0xDAED0 1 -> 0, 0xC6720 (frame 0x44 -> 0x54), 0xDB4E0 237 -> 223.
C. A position copied x, y, z one by one against a struct assignment moves the scratch register rotation from there on (0xC6720).
D. A local char buffer under 8 bytes is placed after an 8-byte vector, from 8 bytes on before it (0xC6720, 143 -> 123).

BEHAVIOUR
0xC6720 TurnBlend: the game multiplies by 720 first, then by pi / 180 (+0x997, +0xE7B); ours had it the other way round (a last-bit
rounding difference only). Fixed in src. Found by fieldcheck.py (FLOAT rows), gone after the fix.

CHECKS
progress.py --force --no-map + tuscore --cmp on C_vt_003AB478, 4D0, 530, 560, widgets_002: 2 gained, 3 better, 0 lost.
branchmap --slack 0: only 0xB6F90 has rows (two TARGET rows, 0xB72C1 and 0xB77A5). I changed one constant there and did not trace them.
switchcheck, constset, fieldcheck: nothing left on the five changed functions. argroles, run once per function: no
crossed argument on any of the five.
Store offsets were not compared separately.
Link: build/relink/m4x_a (one relink, against ltcgfull_i14): 4018 -> 4018. Gained 0xB8BC0 and 0xDAED0; lost 0x186030 (known to flip)
and 0x458C0 (see below).
0x458C0 is a naming artefact, not a loss of mine: render_022.cpp now names it CVec4::operator/= (m3b), the i14 snapshot's object
still has DivideInPlace, so the score cannot find it.
gate.py m4x: 0 errors, 0 warnings.

MERGE ITEMS
None open. SetupStyledText / SetupStyledTextB parameter order: already applied by the coordinator.

SPLIT CORRECTIONS / SYMBOLS: none.
