m1w (Opus): world, traffic, game modes, race, profile, engine library. 1 new MATCH, 0 lost in the harness.

va | status | before -> now | builds | note
0x126520 | MATCH | 54 -> 0 | 13 | the hinge point and the axis row are two variables, the axis row declared in a block that opens after Length(): the two share a stack slot, as in the game
0x1A20F0 | NONMATCHING | 49 -> 34 | 53 | CTrafficCar::Advance takes a bool; left: entity pointer in EDX (game EDI), Velocity's vtable load one store late, leadProgress / progress[0] store order. m_69 stored first and x read before z gives the active arm exactly, but moves `i` into EDI (143)
0x19F1C0 | MATCH (kept) | 0 | - | Advance(bool); needs CTrafficRoute::Attach(.., bool) as well, else 5
0x1A09F0 | MATCH (kept) | 0 | - | Attach's third parameter is bool; the `(char)` cast is gone
0x1CC910 | NONMATCHING | 17 | 23 | equal arms on frequency / level / volume / rate 17-169
0x166C90 | NONMATCHING | 10 | 23 | plain `d->m_18C4` loads the argument as the game does, but swaps ESI / EDI and loses 7 other functions
0x1B33A0 | NONMATCHING | 10 | 13 | return / result forms 10-56
0x1B2F90 | NONMATCHING | 16 | 24 | equal arms, for / while 16-76
0x1A6A30 | NONMATCHING | 6 | 19 | 6-122
0x1CBE00 | NONMATCHING | 6 | 10 | all 6
0x1A3470 | NONMATCHING | 52 | 12 | rule 27 on `path` 176; no expose 115
0x2B690 | NONMATCHING | 18 | 10 | 18-79
0x1CC130 | NONMATCHING | 22 | 10 | 22-85
0x167150 | NONMATCHING | 27 | 22 | `(cur ? flow : flow)->m_c46 = false` 22, no match, so not kept (rule 24)
0x23DE0 | NONMATCHING | 42 | 26 | two equal arms 39, no match, not kept; left: one-step EAX/ECX/EDX rotation from 0x23F8B
0x1C340 | NONMATCHING | 189 | 30 | `level = 0` after the id test 226 but fewer non-register rows (48 -> 30 with two more forms); not kept
0x1EFE0 | NONMATCHING | 10 | 24 | 10-1224
0x1A7910 | NONMATCHING | 43 | 24 | 43-201
0x1A4710 | NONMATCHING | 5 | 10 | all 5
0x26C20 | NONMATCHING | 7 | 9 | equal arms and volatile reads on the session load 7
0x21790 | NONMATCHING | 11 | 9 | equal arms do not stop the shared &g_dvdDevice constant (11-32)
0x122500 | NONMATCHING | 11 | 10 | volatile stores for +0x1352 / +0x1160 12; others 15-34
0x122830 | NONMATCHING | 12 | 10 | 12-77
0x1B6E10 | NONMATCHING | 12 | 10 | volatile read of `hello` 94, others 12-33
0x25CC0 | NONMATCHING | 18 | 12 | equal arms / aggregates for the kind copy 18-35
0x1C8F70 | NONMATCHING | 8 | 10 | per-lane equal arms and volatile stores 8, volatile w read 28
0x1B58E0 | NONMATCHING | 47 | 31 | a volatile re-read of m_pending gives the game's register adds (`add` / `adc` in registers) but reloads the low half of m_accum and moves now: 77 at best
0x1BB6B0 | NONMATCHING | 49 | 14 | the address split in the first loop makes VC reduce the loop to a pointer walk (128-159)
0x156AB0 | NONMATCHING | 45 | 10 (1 did not compile) | sums through temporaries 103, equal arms 165-246
0x1A2B20 | NONMATCHING | 6 | 10 | 6-311
0x1F450 | NONMATCHING | 51 | 13 | cases 2 / 3 as for, while, equal arms: 51-191
0x107950 | NONMATCHING | 65 | 20 | `if (count > 0)` before the loop 63 (not the game's compare form, not kept); do-while 492
0x2C640 | NONMATCHING | 4 | 14 | blocks and own copies in the last arm 4, own direction vector 163
0x125E20 | NONMATCHING | 141 | 13 | blocks alone never move a slot here; second impulse with variables of its own 313
0x1A13F0, 0x19D400, 0x19B890, 0x19F560 | not-attempted | 5, 26, 15, 320 | 0 | diffs read only
Read-only tests in other folders (scratch copies, no file changed): 0x10AC20 36, 16 forms 82-144; 0xED530 4, 9 forms 4-123.

Rules
1. (0x126520, 54 -> 0) A function that differs only in stack slots, where the game lets an inline helper's temporary share a slot
   with a variable that is used for two things: make the second use a variable of its own AND declare it in a block that opens
   after the helper call. Either half alone fails: one variable 54, a second variable in the function's own scope 127, a block
   around the old variable 54 (0x125E20 and 0x2C640: blocks without a new variable never moved a slot). It does not hold
   everywhere: 0x10AC20 looks the same and gets worse (82-144).
2. (0x1A20F0 49 -> 34) `xor edx,edx; mov dl,[m]; push edx` where ours has `movzx edx,byte [m]` = the parameter is bool, ours int.
   Compare with another call in the same function that has bool parameters. Change the whole forwarding chain in one step
   (esc146): Advance alone cost 0x19F1C0 its match (0 -> 5), Advance + Attach together 0.

Behaviour differences found: none. branchmap --slack 0 on the changed functions: 0 rows; constset, argroles: 0 rows; switchcheck: only 0x19F560
"default / unaligned arms", same case groups.

Whole-program relink against build/ltcgfull_i13 (build/relink/m1w1, one relink used): 4001 -> 4002, gained 0x126520, lost 0. After it only
comments in the two headers changed.

Unsafe forms added: none.

Split corrections: none.

Merge items
- include/world/trafficlight.h: delete `bool Advance(int flags)`; the bool form replaces it, nothing defines or calls the int form.
- include/traffic/trafficcar.h: delete `void Attach(CTrafficPath *, bool, int)`; same reason.
- Files changed by this batch: src/traffic/C_vt_003B1188.cpp, src/world/trafficmodels.cpp, src/traffic/traffic_004.cpp,
  harness/world/trafficmodels.drv.cpp, harness/traffic/traffic_004.drv.cpp, and the two headers above. The changes in
  src/frontend/online/ and src/frontend/widgets/ are another agent's.

symbols.csv rows: none.
