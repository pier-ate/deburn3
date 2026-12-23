i7o (Opus): online menu screens, sixth pass (branch wave-i)
2 new harness MATCHes (0x8F580, 0xACB90), 1 improved (0xABE10 73 -> 22), 0 lost in this folder. Link: 5 gained.

va | size | status | attempts | note
0x8F580 | 1530 insns | MATCH 640 -> 0 | ~50 | eatos.cpp (date-of-birth screen, Slot0). Callee stand-ins repaired first, rules 1-5
0xACB90 | 840 insns | MATCH 666 -> 0 | ~3,500 generated (head alone 2,880) | C_vt_003AC0F0.cpp, rules 6-10
0xABE10 | 231 insns | NONMATCHING 73 -> 22 | 60 | C_vt_003AC0F0.cpp. Left: item 2's flag (game `cmp cl,bl; sete cl`, ours `cmp cl,1; setne`) and
        the two `!m_connected` exits of items 0/1, which the game threads past item 2 (6-byte jumps, every later displacement
        moves with them). `online == (this == 0)` gives the game's compare (16) but is no source form
0x75950 | - | MATCH, unchanged | 1 | screens_008.cpp: `extern inline __declspec(noinline)`; TU stays 4/5; 0x96FE0 then matches in the link
0xA2640 | 85 insns | MATCH, unchanged in the harness | 1 | `.v =` for g_feRowColours[0]/[2]: now matches in the link (was 43)
0x9C910 | 135 insns | NONMATCHING 16 | 17 | the (i, j) pair as an 8-byte record copied whole (41-50), row struct (23): no gain, source unchanged
0xA3D80 | 286 insns | NONMATCHING 66 | 0 | read only. First row: the +0x1384 clear is before the mode load in ours
0xA9A90 16, 0x90FC0 16, 0xA9D10 93 | NONMATCHING | 0 | read only: the diffs were looked at, nothing tried
0x9CB60 705 | not-attempted | 0 | i6o's draft depends on the callee stand-ins i7t is repairing; take it after that batch lands
Not attempted: 0xA4220 0xB1660 0x9EE60 0x9E880 0xAA4D0 0xA4CB0 0x95510 0x8E8D0 0x9D580 0x932B0 0x96BA0 0x977D0

RULES
1. Convention repairs that each made a big function WORSE alone (0x8F580: esc356 706, esc366 642, esc504 670 against 640) were
   right: with the source still wrong, much of such a score is jump displacements. Repairing them together with the first source
   changes gave 346. Do not revert a stand-in that the conv line calls SAME because of the caller's score.
2. A stand-in for a function that calls the CRT must call it too: NumRows 0xD06D0 is `(int)ceil(..)`. As a plain float
   expression LTCG sees that it writes nothing and moves the caller's loads across it. (286 -> 143 together with the parent
   address moved into the helper and Init's list register; not isolated.)
3. `list->pos = 0; list->count = N()` where the game stores the count first and materialises `lea ecx,[list]`: a setter
   `Set(list, pos, count)` in source order pos, count. Its immediate zero is `mov word [ecx],0`, not the zero register.
4. Slots of an inlined helper's locals overlay the caller's arrays. If the game's frame is bigger by exactly such an array,
   the locals belong to the caller (0x8F580: birth date and gender letter passed in, frame 0x38 -> 0x48; 331 -> 308).
5. Two equal tails, the game keeps the later copy and ours the earlier: end the later block with `break` instead of `return`
   (0x8F580, last 143 -> 0). The terms text / fallback choice with the call written in both arms (308 -> 298 alone).
6. `dec eax; neg eax; sbb al,al; inc al; mov [slot],al; jcc` with the slot never read = an inlined helper that writes its bool
   result through an out pointer (as CBuddyClient::GetBuddyFlag does). It also gives the frame its extra 16 bytes
   (0xACB90 0x28 -> 0x38, all slots right). The same instructions occur at 0xAC760, 0x94690, 0xAF7B0, 0xBBB10, 0x95510 (six
   times) and 0xA3761: leads, not tried there.
7. Two arms that each end in their own copy of the same address + store can be ONE statement after the if: VC copies it into
   both. Written inside each arm it moves the arms' last stores into a shared tail (0xACB90 80 -> 25).
8. `m[row].col[col].f` with the loop variables at every use, inside arms that test them, gives one address with the column
   folded in and one with it in the base. Constant column indices, a cell pointer or a cell reference lose it.
9. A view struct laid over an object starts at the object itself: from this + 0x10 VC keeps the 0x10 in the lea (0xACB90).
   An else-if chain whose last failing test goes to the NEXT group of tests, not to the loop end, is one chain
   (`row == 0 && col == 2`, `row == 0 && col == 0`, .., `col == 0`), no nested block with `continue` (25 -> 0).
10. A long head of independent stores: climb it alone on a cut body, scoring only the first N instructions (2,880 forms in about
   two minutes). Unrolled record loops: m_4c before text (confirms i4o).
11. (link) A colour copy that must stay inline in the whole-program link: `.v = src.v`, not the class operator= (0xA2640).
12. (link) A function the game realigns (`and esp,-8`) where ours trusts its entry: a root-order row can fix it (0xA66A0).
13. `!flag` inside `if (flag && ..)` folds; `flag != true` / `flag < 1` does not (0xABE10).

LINK (relink i7o_d: ltcgfull_i6's objects + screens_008, C_vt_003AC0F0, C_vt_003ABF34, eatos + the root row 0xA66A0)
3881 -> 3885. Gained 5: 0x8F580, 0xACB90, 0x96FE0 (from 0x75950 as extern inline), 0xA2640 (`.v =`), 0xA66A0 (root-order row).
Listed lost: 0x1314D0 only, a name artefact (PartMeshRefit's parameters were reordered after the snapshot; checked in i7o_a: 0 rows).
i7o_b and i7o_c (without eatos) also listed 0xB4B10 and 0x1B64E0; both came back in i7o_d with eatos replaced as well. Both are
known load-order flippers (final-link.md, ltcg-matching.md esc593), so expect them to move in the next full run.
Still differing here: 0xA1AC0 280 (load order of its constants), 0x9F790 3 (`sub esp,0x104` against 0x100: ours pads; a root-order
  row for it changed nothing), 0x923F0 4 (PollDialog19 duplicates PollDialog4: the game has one function, 0x93890).

MERGE ITEMS
- config/ltcgfull_root_order.txt: add the row `0xA66A0`.
- 0x75950 as `extern inline __declspec(noinline)` in harness/frontend/widgets/C_vt_003AB5A8.drv.cpp (i7x's file): tested in a
  scratch copy on 0xCE2B0, 0xCF2E0, 0xCD7F0 and 0xCE080 only: no score changes, so the driver can stay as it is.
- config/data_noescape.csv: no row. Exporting g_fe_56EBDC (written only by a static initialiser at 0x2993A0) gives 0xA1AC0 284.
- i6o's 0x9CB60 draft: retry after i7t's stand-ins (rule 1).

BEHAVIOUR: no bug found. constset 0 rows, argroles no crossed arguments, switchcheck SAME for the functions changed here.

UNSAFE FORMS: none added. One comparison is always false by construction: 0xABE10 `online != true` inside `if (online && ..)`.
CHECKS: progress.py --force on screens_008, C_vt_003ABF34, C_vt_003AC0F0, eatos; folder compare against the start: only the three
  functions above changed; WEB_SUBST check 16 / 0 bad. Full progress.py and ltcgfull.py were not run.
FILES: src/frontend/online/{eatos,C_vt_003AC0F0,C_vt_003ABF34}.cpp, src/frontend/screens/screens_008.cpp,
  harness/frontend/online/{eatos.dob,eatos.crt.nogl}.cpp
SYMBOLS: none
