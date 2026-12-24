l3x (Opus): large menu widgets, few functions in depth. STATUS: done. No new MATCH, 0 lost.
Harness scores (tuscore). The first four improved; the others are unchanged.

va | size | status | before -> now | builds | note
0xE5570 | 281 insns | NONMATCHING | 115 -> 16 | ~125 | same length as the game now. FeCopySprite 0xD3CB0 is a COMDAT (rule 1); member function; mode pointer before the player pointer; score stores in both arms. Left: 9 rows in the two score arms (game `mov eax,esi` and &g_playerScore[racer] in ECX). One store after the if gives those rows but swaps the homes of row and parent in the head (30).
0xE8BC0 | 715 | NONMATCHING | 53 -> 18 | ~75 | loop 3's fade arm sets `fade = g_feRowFadeA` again (a redundant assignment that keeps both arms). Left: three reload order ties (+0x2FA, +0xA48, +0xB96).
0xD4C80 | - | NONMATCHING | 157 -> 120 | ~110 (over the limit of 60) | edge test and edge distance as helpers taking both sprites (131); `int j, e` without start values (120, unsafe form, see below). Left: the loop's three values (game prologue 10 / -1 / &kHintOrder[i]).
0xC4AC0 | 713 of 715 | NONMATCHING | 82 -> 58 | ~60 | `v = -v` before the minus sign store; case 15/20 sets text[1] before `extra`. Left: the title loop (game reads text[i] three times).
0xEB5E0 | - | NONMATCHING | 61 | ~27 | nothing kept. A volatile read of the pitch in loop 4 gives 36, no match, so not kept.
0xCCC90 | - | NONMATCHING | 131 | 6 | the zero register stays EBX (game EDI).
0xEBE20 | 297 of 296 | NONMATCHING | 31 | 38 | `w ? texts[i] : texts[i]` gives 22 in every combination and nothing on top of it goes lower; not kept (no match, not honest code). Left: the second Alloc's result goes straight to ESI in the game, through ECX here.
0xE33B0 0xE5B90 0xEDDC0 | - | NONMATCHING | 38 64 46 | 0 | rows and notes read only. 0xE33B0's left rows are the forms l2x already tried in FadeArrows.
0xB53F0 | - | NONMATCHING | 33 | 0 | only its note read (l2x: ~600 forms).
0xD8530 0xB6F90 0xDB4E0 0xC6720 | - | not attempted | 169 217 237 395 | 0 | five large functions were done already.

RULES
1. A leaf whose callers reload constants after it is a COMDAT: `extern inline __declspec(noinline)` in the owning TU and in
   the harness stand-in. Signs: ours keeps 0.0 (or another constant) in an XMM register over the call, moved with
   `movaps`, and copies it before an in-place `subss`; the game makes it again with `xorps`; other places in the program
   have an inlined copy of the same function. Probe first: put a global in place of the constant at the later use and see
   whether the other rows fall. 0xD3CB0 in 0xE5570: 93 -> 30 alone, 54 -> 16 with the other changes.
   xmmclobber.py and xmmkeep.py did not list it: ours kept a register the callee really does not write.
2. `[slot + this]` against `[this + slot]` in byte stores: write the free function as a member function (0xE5570, 5 rows;
   casts, operand order and row views change nothing).
3. A test and the distance it guards, written as two small helpers that take both sprites, keep the pointer of the test
   for the result (0xD4C80 -26).
4. Try the game's statement order again after another fix: 0xC4AC0 case 15 was worse before `extra` lost its start value
   and is better now (-16).
5. A redundant assignment in one arm keeps two arms the compiler would merge (0xE8BC0).

LEADS
- 0xE5570: what decides the row / parent homes (EDX / EDI) is outside the node block. Every form with one
  g_playerScore store after the if gives EDI / EDX, every form with a store in each arm gives the game's homes.
- 0xEBE20: find why the second sprite does not take ESI from the Alloc.
- Rule 1 for other small functions that have both inlined and called copies. FeCopySprite's callers are only in two TUs.

BEHAVIOUR: no difference found. fieldcheck 0 flagged, constset 0, branchmap --slack 0 0 rows, switchcheck SAME (7
dispatches), argroles one CROSS/lo row in 0xC4AC0 (SetPromptText 0xC52C6): read, same roles, only the source register of text[i].
0xE5570 stores the same values in the same slots as before.

UNSAFE FORM: 0xD4C80 `int j, e;` without start values, under `#if defined(_M_IX86) && _MSC_VER < 1400`; `#else int j = 10, e = 10;`.
No volatile was added.

LINK: relink l3x_a on build/ltcgfull_i13 with the four objects: 4001 -> 4001, 0 gained, 0 lost. Scores in the link:
0xE5570 115 -> 16, 0xE8BC0 53 -> 18, 0xC4AC0 82 -> 58, 0xD4C80 120 (all equal to the harness). One relink used of two.

CHECKS: progress.py + tuscore --cmp for the four TUs: 0 lost. annbind clean. gate l3x: 0 errors, 0 warnings.

FILES
src/frontend/widgets/C_vt_003AB500.cpp
src/frontend/widgets/C_vt_003AB5D0.cpp
src/frontend/widgets/C_vt_003AB480.cpp
src/frontend/widgets/C_vt_003AB4A0.cpp   (FeCopySprite `extern inline`; still 5/5)
harness/frontend/widgets/C_vt_003AB500.copy.cpp   (the same)
include/frontend/C_vt_003AB500.h   (added: member CB3PostEventComponent::Func_E5570)

MERGE ITEMS
- include/frontend/C_vt_003AB500.h: remove the free `void __stdcall Func_E5570(CB3PostEventComponent *w, ...)`; nothing defines or calls it now.
- docs/research/ltcg-matching.md and docs/RULES.md: rule 1.
SPLIT CORRECTIONS: none. SYMBOL ROWS: none.
