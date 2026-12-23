i2o: online menu screens, pass 2 (Opus)

baseline = build/agent_i2o/base.json (progress --force of all of frontend/online, 2026-12-24). Link snapshot: build/ltcgfull_i1.

== Results (harness scores)
va | size | status | attempts | note
0x9AFE0 | 386 insns | MATCH (76 -> 0; link too) | ~50 | row 0 set up through (p + 8), read back through `body`; SetItemEnabled per arm
0x9B530 | 464 insns | MATCH (131 -> 0; link too) | ~900 generated | inlined list helpers for the region loop, columns stored in both arms, table
        local in three BodyDisabled calls
0x9BBA0 | 248 insns | MATCH (121 -> 0; link too) | ~130 | as above; vehicle id copied as one CgsID
0x995F0 | 329 insns | MATCH (292 -> 0; link too) | ~190 generated | break instead of return after the shared tails, plain for loop with the hit
        inside, screen globals through references
0xA05B0 | 180 insns | MATCH in the harness (238 -> 0); link 105, see merge item 1 | ~120 | `k = -1` on a hit and one report after both searches;
        IsSessionHost. BEHAVIOUR FIX: the pair search read the wrong tables, below
0xA01F0 | 253 insns | MATCH (43 -> 0; link too) | ~65 | entries through inline helpers (char `off` parameter), count byte stored after pos,
        layer read before the test
0x9BF20 | - | NONMATCHING 214 -> 2 | ~370 generated | left: id's two halves are loaded in the other order before the last loop
0xA3460 | - | NONMATCHING 399 -> 10 | ~150 | SetRowStyle 0xA28F0 no longer `inline` (called at all four sites); left: shl/xor order, one register
0xA2C20 | - | NONMATCHING 12 -> 8 | ~100 | left: ECX/EAX of the last two address computations (30 forms neutral)
0xAF090 | - | NONMATCHING 158 -> 42 | ~1,000 generated | left: slot order of the three CVec2, place of two header stores
0xA1AC0 | - | NONMATCHING 757 -> 518 | constants only | BEHAVIOUR FIX (i3n's list), below
0xACB90 | - | NONMATCHING 711 -> 666 | constants only | BEHAVIOUR FIX (i3n's list), below
0x9C910 (16) | NONMATCHING | 57 | (i, j) as one CgsID parameter gives the game's store pair but the later registers move (41); not applied
0x9E880 (14) | NONMATCHING | 14 | FormatWithText through 8 inline helpers: all 14 or 27
0x97EE0 (22) | NONMATCHING | 14 | record start / ReportPlayer helpers: all 22 or worse
0xB15A0 (19), 0x97520 (9) | NONMATCHING in the harness, 0 in the link | - | context is several TUs (sublinks: alone 54, + all frontend + audio 17);
        harness not repaired
NOT ATTEMPTED (budget): 0xAE800, 0xA3D80, 0x9CB60, 0xA9A90 harness repairs, 0xB0AC0, 0x95190, 0xAF380, 0xA4220, 0xB1EA0, 0xA16E0 (14: the new
        OnlineNoBars did not move it), 0x9FA60, 0xB1660, 0x9EE60 (sources and diffs of the last five read only)

== Behaviour fixes
1. 0xA05B0 UpdateNATData: with a second player in the slot, the first test read player a's tables at +0x500/+0x520; the game reads
   +0x580/+0x5A0 (0xA073A lea edx,[ecx+0x5a0]; cmp [edx-0x20],ebx; cmp [edx],4). Unlinked pairs were reported from the wrong table.
2. 0xA1AC0 (i3n's five values, each read again in the code by this batch): row pivot +0x580 (1, 0) at 0xA200E; sizes +0x7E8 42x21 at
   0xA2014/0xA2042, +0xA20 13x15 at 0xA2048..0xA207B, +0xA60 10x16 and +0xAA0 21x16 (y at 0xA2081..0xA2099, it was never written).
3. 0xACB90 (i3n's two): arrow colour (1,1,1,1) at 0xADA59..0xADA76, arrow pivot (0, 0.5) at 0xADAB1..0xADAD1.
storec.py still lists six 0xA1AC0 rows and one 0xACB90 row; the two FIELD rows (0 against 0.5 at -0xc / +0xc) are taken from different base
registers on the two sides. I read them as artefacts but did not trace each one.

== Rules
1. A store that the game keeps although the value was just read from the same field, or a field it re-reads right after storing a
   constant into it (`movzx edx,[ebx+0xc]` after `mov byte [ebx+0xc],5`): the store and the load go through DIFFERENT base
   expressions in the source (a member / `p + 8` on one side, a pointer local on the other). VC forwards only through one base
   (0x9AFE0 76 -> 3).
2. `setX(3, on)` with the item register loaded after `this`: the call written once per arm, tails merged by the compiler (0x9AFE0 2 -> 0).
3. A constant kept in a register for two uses (`mov ecx,7; cmp ax,cx; mov [m],cx`) had a third use that was merged away: the
   same store written in both arms of the following if (0x9BBA0, 0x9B530; 139 of 1110 micro forms, all with the doubled store;
   build/agent_i2o/mic.py).
4. A zero held in a callee-saved register from the entry, with a global count re-read each pass, needs the searches as inlined
   helper functions returning the index (`IdListIndexOf(list, id) < 0`, `TrackIsOpen(id)`), not found-flags written out (0x9B530
   89 -> 4, 0x9BF20 214 -> 102).
5. A loop whose head re-reads both the index and the count = `int i = 0; if (count > 0) do { .. } while (++i < count);`
   (0x9BF20 86 -> 2, 0xA3460 166 -> 94 with other changes).
6. The base / index order of one [r+r] byte load follows which operand sits in a local of the inlined helper; try table local /
   table + index locals per call site (0x9B530 4 -> 0).
7. Global stores that the game keeps in front of a later member store: write them through references (0x995F0 24 -> 0).
8. A flag byte passed on without test / setne = the helper returns bool from a `const bool *` table (0x9BF20).
9. `cmp eax,-1; je` after a search loop that only runs to 8, with each hit jumping straight to the report: the hit sets `k = -1` and breaks,
   and one `if (k == -1)` follows (0xA05B0 238 -> 93 with rule 10 still open).
10. A compare block with its own `ret` placed after a later loop: the inline test ends `if (a == b) return true; return false;`. Written
   `return a == b` it gives sete or an in-line block (0xA05B0: 48..115 for the other forms, 0 for this one). net/sessionhost.h
   IsSessionHost has that form; OnlineIsController in screens_C_vt_003ABF34.h still has `return a == b`.
11. Each arm of an if computing the same cell addresses again: the two stores sit in an inline helper called once per arm (0xA3460).
   Stores that each recompute the address in a loop are plain `array[i].member`, not a pointer local (0xAF090 158 -> 98).
12. `test cl,cl; je; .. sete cl`: the tested byte is passed to an inline helper as `char off` and stored as `off == 0`; `!link` on a
   local folds to a constant 0 (0xA01F0 43 -> 17).
13. `mov cl,[m]; ..; movzx cx,cl`: a byte local assigned first and stored after another store (0xA01F0 10 -> 0).

== Whole-program link (relink.py, ltcgfull_i1 + the four changed units; build/agent_i2o/relink.log)
3814 -> 3818: gained 0x995F0 0x9AFE0 0x9B530 0x9BBA0 0xA01F0; listed as lost: 0xFF650 (net/C_vt_003AC6E8.cpp, unit not changed). dllcmp.py
gives it the same score (4, address rows) in the snapshot and in the relink and their diff shows only addresses, so I take it for an
address-map conflict of the comparison, not a code change. fullwhy.py did not list it, so the reason itself is not confirmed.
Second relink (coordinator read build/agent_i2o/relink2.log; the agent hit its turn limit before filling this in): all six gained,
0xA05B0 included, with CONV_STACK(p) at the top of AllPeersReady 0x102730 (build/agent_i2o/AC6E8.cpp); lost 0xFF160 (AngleBetween,
same file), cause not looked at. Its total (3,880) counts the replaced file twice: ignore it.

== Merge items
1. src/net/C_vt_003AC6E8.cpp 0x102730 AllPeersReady: in the link its parameter goes to EBX (the game pushes it, one caller, 0xA062F).
   CONV_STACK(p) there gives 0xA05B0 its match in the link, but 0xFF160 of the same file was then lost: not applied, passed to i4s.
2. include/frontend/screenmgr.h SetCurrentScreen: 0x995F0 needed the four stores through references with the heap bump between its two halves;
   worth trying in other screen activations that show those stores late (screens' owner).
3. The row-choice helpers in C_vt_003ABECC.cpp (InitBodyChoiceN / Toggle / Text, BodyDisabledT) may serve C_vt_003AC0F8 / C_vt_003ABF1C.

== Files changed
src/frontend/online/C_vt_003ABECC.cpp, C_vt_003ABF34.cpp, C_vt_003AC094.cpp, C_vt_003AC0F0.cpp. No header, no harness file.
Split corrections: none. Symbols: none.

== Checks
progress --force on the four units and comparison with base.json: no function worse, no MATCH lost. annbind: 0 rows. websubst_check: 0 bad.
switchcheck SAME, argroles no crossed arguments, constset no game-only or ours-only constant on the changed functions. storec: see above.
