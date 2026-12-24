l2s (Opus escalation, wave i): fresh rewrites HUD / camera, online screens, EA library, network
STATUS: done. 21 functions assigned, 15 tried with builds: 4 new MATCH, 2 improved, 9 unchanged after builds
(0x5C380 with one build only), 6 not attempted (diff read or base measured, no build).

va | size | status | attempts | note
0x9FC20 | 13 -> 0 | MATCH | 30 | text at function level, everything up to the sum in one block, the two MaxF calls behind it; sz.x read through volatile keeps the sum inside the block (else it sinks and nothing shares slots)
0x2255E0 | 26 -> 0 | MATCH | 26 | uWord = 0 before pOut is copied (own slot instead of pOut's dead home), iLen re-read through volatile (load order)
0x21C750 | 43 -> 0 | MATCH | 29 | uCount++ in BOTH arms of the owner test
0x220460 | 16 -> 0 | MATCH | 52 | over the limit of 40 (was falling). One return at the end, reached by goto with iResult still -3; the client re-read through volatile after sprintf
0x213280 | 398 -> 214 | NONMATCHING | 62 | over the limit of 40 (was falling). Rewrite from the listing: p stays the field's place up to iDelta and is then the end scan; pTail / pDst set per arm; second delimiter append as p[0] / p[1] so VC does not merge it with the first; pB stepped before pA. ED 136 -> 43. Left: the shared set block stands behind the second append in ours, behind the first in the game (13 branchmap TARGET rows, same code reached); second append is *p++ in the game; class of *p read twice there (a volatile read gives it: score 220, ED 41, not kept)
0x1C59A0 | 122 -> 119 | NONMATCHING | 26 | vsize.y stored after uvs[0]. Slot map worked out (in the annotation): the game's corners is at 0x38, not 16-aligned, shares with the minimum's copy of invSize; ratio * uvs[0] has its own slot because its y is alive across the minimum. All forms that put the product before the minimum: 188-254
0xA4220 | 18 | NONMATCHING | 27 | shared `scaled`, helpers, blocks, volatile product 18-246
0xA9D10 | 19 | NONMATCHING | 20 | compare turned, sel / count / limit locals, volatile reads, raw and typed colour addresses: 19-52. Whole diff = scratch registers one step off from the colour loop on
0x1BB6B0 | 49 | NONMATCHING | 26 | zero variable, volatile test, typed / raw rows per loop 74-194
0xB0AC0 | 32 | NONMATCHING | 25 | i before count, do-while, struct counter, volatile clears 32-159
0xB1EA0 | 23 | NONMATCHING | 7 | explicit walking pointers for the four tables 116-130; row base forms unchanged 23
0x9CB60 | 55 | NONMATCHING | 6 | ShowTextPanel itself 106, SetupStyledTextInline on a local 55, on the member 126-128, on a local re-read from the member 69 (the zero register is still held in EDI over the block; the game gives EDI to the sprite)
0xFAE00 | 54 | NONMATCHING | 9 | zero-variable products 112-280 (z1 gives the game's push order, but one product), edge.x first 54; the volatile edge.x forms did not compile (MATCH_VOLATILE not declared there) and stay untested
0x213770 | 21 | NONMATCHING | 25 | 21-81; the last byte goes to DL and then AL in the game
0x5C380 | 124 | NONMATCHING | 1 | slot maps read: the game keeps the strip origins o1..o4 in the reverse order of ours
0x95190 | 39 | not-attempted | 0 | diff read: the 0xB27 load at the function's end and the first text bank load one register on
0x759F0 | 43 | not-attempted | 0 | diff read
0x15C130 | 210 | not-attempted | 0 | ED 83 of 709; source and l1s's forms read; no new idea
0x58F80 | 417 | not-attempted | 0 | base measured only: ED 168
0x5CA10 | 136 | not-attempted | 0 | base measured only: ED 40
0x5B670 | 291 | not-attempted | 0 | base measured only: ED 43; no new idea
So the fresh rewrites asked for in part 1 were NOT done for 0x15C130, 0x58F80, 0x5CA10 and 0x5C380.

NEW RULES (merge item: docs/research/ltcg-matching.md, one line each in docs/RULES.md)
1. Param home or own slot (0x2255E0): a spilled local takes a parameter's dead stack home only if its first store comes
   after the parameter's last read in SOURCE order. Clear the local before the parameter is copied: own slot (`push ecx`).
2. The same statement in both arms of an if (0x21C750, 43 -> 0): VC merges the copies into a block of its own, so its
   temp can take a register that is live as a web in the next block.
3. A result constant loaded before a range test and set again in the default exit (0x220460): `int r = -3`, early arm
   `goto done`, one `return r` at the end, the switch default with its own `return -3`.
4. Slot sharing follows the real lifetimes, not the braces (0x9FC20): a value computed in a block but used behind it is
   sunk to its use and keeps the block's vectors alive. One volatile read of an operand keeps the computation in the
   block, and later inline temporaries can take the block's slots.
5. Volatile re-read of a parameter, `n = *(volatile int *)&n`: orders its load against a global load (0x2255E0 6 -> 0)
   or lowers its register priority after a call (0x220460, EBX / EDI).
6. Two equal two-statement tails (`*p++ = c; *p = 0;`) are merged by VC even in distant arms; writing one as
   `p[0] = c; p[1] = 0; ++p;` stops that and the whole block layout with it (0x213280 386 -> 227).
7. A walking pointer reused for a later scan (0x213280): computing the delta from the walker, not from its copy, keeps the
   copy in its own callee-saved register (419 -> 308).
No use: an `int z = 0` variable on addresses or integers to make VC compute something twice (0xFAE00, 0x1BB6B0, 0x213770).

BEHAVIOUR DIFFERENCES: none found; the 0x213280 rewrite does what the old source did.
PORT NOTES: only value-preserving volatile reads added; nothing undefined.
SPLIT CORRECTIONS: none.   SYMBOLS: none.   HEADERS / HARNESS: not changed.

FILES CHANGED
src/frontend/online/C_vt_003ABF34.cpp, src/eaonline/cryptmd5.cpp, src/eaonline/eaonline_21c5c0.cpp,
src/eaonline/buddyclient.cpp, src/eaonline/tagfield.cpp, src/cg1/render2d/render2d_006.cpp

CHECKS
tuscore --cmp against the scores saved before the first edit, 6 changed TUs: 4 gained, 2 better, 0 lost
  (C_vt_003ABF34 44/47, cryptmd5 4/4, eaonline_21c5c0 9/9, buddyclient 73/73, tagfield 26/28, render2d_006 32/35).
progress.py, incremental: the 32 TUs whose harness includes render2d_006.cpp rebuilt; per-function results compared
  with build/progress.json as it stood before that run (which already held my earlier per-TU runs): no change, no error.
Relink l2s_a on ltcgfull_i12 (one of two allowed): 3988 -> 3989, gained 0x9FC20, lost 0. EA files are not in that link.
switchcheck (C_vt_003ABF34 only), constset and argroles (C_vt_003ABF34, render2d_006): no rows. annbind: no hit.
branchmap --slack 0 on the changed TUs: only 0x213280's 13 rows. branchmap checked 0 functions in cryptmd5,
  eaonline_21c5c0 and buddyclient (it lists NONMATCHING ones only, and none is left there).
gate l2s: 0 errors, 0 warnings.
