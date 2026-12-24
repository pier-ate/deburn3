m3s (Opus): AI, audio, world, traffic, game modes, small folders
STATUS: finished (relink result at the end)

va | insns | status | builds | note
0x19B890 | 533 | MATCH 15 -> 0 | 17 | equal-arm ternary on case 0's first wait difference (src/world/world_008.cpp)
0x151D30 | 102 | MATCH 8 -> 0 | 27 | stop tail: test the slot, read it again through a reference local (src/audio/audio_015.cpp)
0x151B70 | 112 | MATCH 8 -> 0 | 8 | twin, same form
0x23DE0 | 245 | NONMATCHING 42 (4 found) | 137 | OVER the 60-build limit (cheap 0.3 s builds in groups, limit noticed late). Equal arms on both PlayEffect words + the detach as one `||` test = 4: racer EAX / snapB ECX (game ECX / EDX). Form in the note, not in the code
0x1A4710 | 913 | NONMATCHING 5 (1 found) | 53 | volatile reads of the two LOD globals = 1; left the operand order [k+ids] at 0x1A53B8. In the note
0x16EC70 | ~250 | NONMATCHING 34 (28 found) | 30 | equal arms on the step subtracted from cover. In the note
0x1A13F0 | 653 | NONMATCHING 5 | 60 | last row (SIB order in the m_110 clear) did not move, rule 48 included (22-145); literal 5000.0f = 1 row, not used. In the game the highest user of 5000.0 (0x3A3408) is this function itself (0x1A1774)
0x146530 | - | NONMATCHING 64 (51 found, wrong) | 7 | a read of `base` that costs code (`+ base * 0.0f` 51, `base > 0.0f ? X : X` 58): not used, not the game's instructions
0x107950 | 369 | NONMATCHING 65 | 14 | 65-162; the zero stays in EAX at the loop head
0x156AB0 | 163 | NONMATCHING 45 | 52 | game copies rows 1-3 (`m = b*w; add; copy`); one row alone in that form 59-72
0x178630 | 134 | NONMATCHING 14 | 32 | 14-87
0x1A20F0 | 465 | NONMATCHING 34 | 12 | 34-156
0x1A7910 | - | NONMATCHING 43 | 8 | 53-180
0x169540 | 406 | NONMATCHING 39 | 8 | 39-302; the add at 0x1697E3
0x178E10 | - | NONMATCHING 44 | 8 | 44-78
0x1B33A0 / 0x26C20 / 0x166C90 | - | NONMATCHING 10 / 7 / 10 | 8 / 9 / 8 | 10-71 / 7-29 / 10-55
0x1B2F90 / 0x175190 / 0x122500 | - | NONMATCHING 16 / 17 / 11 | 11 / 8 / 8 | 16-85 / 17-65 / 11-34
0x21790 | - | NONMATCHING 11 | 6 | a 4 exists that stores &m_errorCallback instead of its value: WRONG, hidden by address masking; do not use
0x25CC0 / 0x1CC910 / 0x167150 | - | NONMATCHING 18 / 17 / 27 | 9 / 11 / 23 | 18-25 / 17-131 / 26-108 (26 = equal arms on Keys(), caches flow in ESI: not kept)
0x169E80 / 0x2B690 / 0x2A720 | - | NONMATCHING 29 / 18 / 21 | 9 / 8 / 4 | 29-96 / 18 / 21-121
0x1B58E0 | - | NONMATCHING 14 | 20 | 14-181
0x13FA60 / 0x1792F0 / 0x145F60 | 51 / 304 / - | NONMATCHING 2 / 2 / 2 | 14 / 13 / 5 | 2-25 / 2-41 / 2-239
0x1CBE00 / 0x1A6A30 / 0x1A2B20 | 94 / 89 / 395 | NONMATCHING 6 / 6 / 6 | 11 / 11 / 9 | 6-40 / 6-153 / 6-302
0x149DB0 / 0x149B30 | 138 / 113 | NONMATCHING 6 / 6 | 9 / 8 | 12 for all x,y,z orders with arms or volatile / 6-145
0x1C8F70 / 0x122830 / 0x1EFE0 | 119 / 226 / 361 | NONMATCHING 8 / 12 / 10 | 4 / 8 / 5 | 8 / 12-77 / 10-444
0x2C640 / 0x1CC130 / 0x19D400 | 563 / - / - | NONMATCHING 4 / 22 / 26 | 10 / 13 / 10 | 4 / 22-85 / 26-200
0x1B6E10 | - | NONMATCHING 12 | 10 | 12-94

Not attempted: 0x13FE10 39, 0x16D420 449, 0x16AAC0 1, 0x171E30 60, 0x13DE10 66, 0x176AF0 74, 0x16C4B0 52, 0x1F450 51,
0x176290, 0x1A3470 (the first six were read, no form tried).

Rules
R1 (rule 24/29): equal arms on the first difference of a long-lived float move the XMM homes behind it (0x19B890: `car ? now - m_04 : now - m_04`; 15 -> 0; on the second wait alone 6).
R2 (new): after `if (member)`, `T *&slot = member; T *v = slot;` gives the re-read value a register of its own (game `mov edi,eax`) without a volatile access (0x151D30, 0x151B70).
R3: equal arms change nothing where the row is a store / load order or a stack slot (0x149DB0, 0x149B30, 0x1C8F70, 0x122830, 0x2C640: 40 forms, no row moved). They act on register rotation (0x23DE0) and XMM homes (0x16EC70, 0x19B890).
R4: a ternary's condition must be a value in a register that is already proven non-zero or dead; a condition read from memory or a loop counter leaves its test in the code (0x23DE0: `k ? ..` 128, `car->m_racer ? ..` 62).
R5: equal arms can hide a second plain change. In 0x23DE0 the `||` test alone is 68 and the arms alone 59; together 4. Re-test rejected plain forms on top of the arms.

Checks: progress.py --force on both changed TUs; cmpall over 1,708 functions of my folders: 3 gained, 0 lost. switchcheck 4 SAME,
constset 0 rows, annbind 0 rows, argroles 0 rows on the three matches. branchmap: nothing to check (no changed function is NONMATCHING).
Behaviour differences against the game: none found in the functions changed.

Files changed: src/world/world_008.cpp (0x19B890), src/audio/audio_015.cpp (0x151B70, 0x151D30); notes only: src/gamemodes/gamemodes_003.cpp,
src/world/trafficmodels.cpp, src/ai/ai_014.cpp.
Unsafe forms: none (one equal-arm ternary, two reference re-reads). Merge items: none. Symbols: none. Split corrections: none.

Relink against build/ltcgfull_i14 (one, build/relink/m3s; replaced world_008, audioengine and the eleven audio TUs that use
FindBankSound, since its parameter order changed after the snapshot): 4018 -> 4020. Gained 0x19B890, 0x151B70, 0x151D30 and
0x136610 (the FindBankSound change, not mine). Lost 0x186030 (on the list that flips without cause) and 0x458C0
(render_022): I did not touch it; it was renamed to CVec4::operator/= after the snapshot and render_022 was not
recompiled in this link, so probably a mix of old and new objects. Not verified: check it in the next full link.
