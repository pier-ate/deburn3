k2o (Opus): online menu screens, eleventh pass (branch wave-i)

4 new MATCH (0xABE10, 0x96BA0, 0xB1660, 0x932B0), 2 more (0x9D580, 0x9E880) with one merge item; 0 lost.
Relink k2o_b on build/ltcgfull_i9 (three own TUs + the merge item's three): gained 0x96BA0, 0xB1660, 0xABE10,
0x9D580; lost 0; 0xB5D80 59 -> 39. 0x932B0 and 0x9E880 were 0 in the link already.

va | size | status | attempts | note
0xABE10 | 231 insns | MATCH 22 -> 0 | 17 | the negation inside the inlined AddItem helper, test on the global itself; also in the link
0x96BA0 | 215 insns | MATCH 19 -> 0 | 10 | the four column stores, flag and colour copy written in both arms of the totals test; also in the link
0xB1660 | - | MATCH 7 -> 0 | 37 | the head's stores in plain order (sizes, pointers, start, then x / y / flag per column); also in the link
0x932B0 | 380 insns | MATCH 6 -> 0 | 18 | harness only: FormatWithText 0x2C080's stand-in kept &name through a shift-count pin
0x9D580 | 795 insns | NONMATCHING 8 -> 2; 0 (harness and link) with the merge item | ~60 | Join 0x1BAD70's stand-in reads the request; 0x62B00's parameter order. Over the 40-build limit (search shared with 0x9E880)
0x9E880 | 98 insns | NONMATCHING 13 (0 in the link); 0 in the harness with the merge item | ~40 | same callee
0xB5D80 | - | NONMATCHING 39, link 59 -> 39 with the merge item | 7 | same callee, not my file
0x95190 | - | NONMATCHING 39 | 12 | region test as goto / nested / ||, error arm shared or written out, prompt block at the tail: 65 to 293
0x759F0 | - | NONMATCHING 43 (41 in the link) | 4 | FormatWithText stand-in forms 55 to 111
0x97520 | - | NONMATCHING 9 (0 in the link) | 2 | same stand-in form 10; not kept
0xB0AC0 | - | NONMATCHING 32 | 14 | loop, name-list and wrapper forms
0xB1EA0 | - | NONMATCHING 23 | 87 | row addresses at row / column / arm scope or written out, all combinations: none below 23. The list position is now stored in both cases (branch 0xB22D8 wrong before, found by branchmap; same behaviour). Over the 40-build limit; not relinked with this form
0xA9D10 | - | NONMATCHING 19 | 28 | inline SetCount bodies, 23 at best
0xA3460 | - | NONMATCHING 2 | 28 | same bodies
0xA76D0 | - | NONMATCHING 3 | 31 | same bodies
0xA9A90 | - | NONMATCHING 16 | 31 | slot form x compare form
0x9CB60 | - | NONMATCHING 55 | 5 | ShowTextPanel's caption arm, which fixed 0xA9D10: 106 to 128 here
0x9C910 | - | NONMATCHING 16 | 28 | by-value id pair 41, max helpers 16
0xA0BF0 | - | NONMATCHING 2 | 14 | inline setter forms
0x9EE60 | - | NONMATCHING 6 | 18 | timer helpers, state test forms
0x90FC0 16, 0xA4220 18, 0x9FC20 18 (45 in the link), 0x9C360 10, 0x9BF20 2, 0x9FA60 3 | not-attempted | 0 | diffs read, nothing built
0xA1AC0 (link 280), 0x9F790 (link 3), 0xAA4D0 186 | not-attempted | 0 |

New rules
1. A negation folded to a constant next to its own test, where the game computes it: put `!x` inside the inlined
   helper and pass `x` (0xABE10).
2. The register pin `1 << (int)&ref` in a stand-in lets the caller's object escape; pin with the member instead
   (`(int)ref.text`) (0x932B0). ptrescape.py does not list this form. Not a general lever: worse in 0x97520, 0x759F0.
   Untested leads: harness/frontend/flow/flow_019.drv.cpp, harness/gamemodes/gamemodes_013.drv.cpp,
   harness/frontend/online/online_standins.h (all FormatWithText 0x2C080 stand-ins).
3. A request-struct stand-in that keeps the pointer moves the caller's last stores by a row (Join 0x1BAD70, 0x9D580).
4. Equal statements written in both arms are hoisted above the test, behind the constants already loaded there: a second
   case of j1b rule 2 (0x96BA0; it needs all the equal statements, the colour copy included).
5. Head stores kept in an order fitted by hand can hide the plain order: try whole records in declaration order, with
   the two arrays swapped, before position sweeps (0xB1660: k1o swept 47 positions at 7, the plain order gives 0).

Split corrections: none.

Merge items
1. 0x62B00 FormatWithText: parameters are (UTF16 *dst, const UTF16 *fmt, const CUniText &text), CUniText a one-member
   struct. `python build/agent_k2o/merge_62b00.py` checks the texts (dry run), `--apply` writes seven files:
   include/frontend/loadscreen.h, src/frontend/{loadscreen,widgets/widgets_002,online/C_vt_003ABE7C}.cpp,
   harness/frontend/{loadscreen.drv,widgets/widgets_002.tally,online/C_vt_003ABE7C.drv}.cpp.
   Tested on scratch copies of the three TUs: harness 0x9D580 0, 0x9E880 0, 0x62B00 0, 0xB5D80 39 (unchanged), no other
   function moved; link as above. Not run: the other TUs that include loadscreen.h (none of them calls the function).
   After it: set 0x9D580 and 0x9E880 to MATCH in their annotations.
2. The script gives 0x62B00's annotation its new decorated name (?FormatWithText@@YAXPAGPBGABUCUniText@@@Z): the plain
   name is ambiguous with 0x2C080's, and a relink without it listed 0x62B00 as lost although it scores 0.

Behaviour differences found: none. Unsafe forms added: none.
End checks: progress on the seven changed TUs, 0 lost against the 305 functions saved before the first edit; switchcheck
SAME; constset 0; argroles (0x96BA0, 0xB1660, 0xABE10) no crossing; annbind and gate clean; storec --matches on the four new MATCHes and 0x9D580: 0 rows. branchmap --slack 0 on the
twelve NONMATCHING functions built here except 0x759F0 and 0x97520: only 0x95190 (known) and 0xB1EA0 (fixed) had a row.

Files changed: src/frontend/online/{C_vt_003ABF84,C_vt_003ABF94,C_vt_003ABF9C,C_vt_003AC0F0}.cpp; annotations only in
{C_vt_003ABE7C,C_vt_003ABF34,C_vt_003ABE74}.cpp; harness/frontend/online/{C_vt_003ABE7C.drv,C_vt_003ABF94.p520}.cpp.
symbols.csv: no new addresses.
