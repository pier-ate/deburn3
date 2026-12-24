m9h (Opus escalation, wave i): HUD, game, network. STATUS: done
6 new MATCH, 0 lost. No score change on the functions left open.

va | size | before -> after | builds | note
0x57FA0  |  | 150 -> 0 MATCH | 11 | second body of CFeTexDict::Alloc with (layer, parent), folded by /OPT:ICF (rule 1)
0x1B58E0 |  | 14 -> 0 MATCH  | 42 | compound op in equal arms swaps EBX / EDI (rule 3)
0x1B6E10 |  | 12 -> 0 MATCH  | 40 | volatile read of the pointer after the value local (rule 6)
0x102610 |  | 6 -> 0 MATCH   | 38 | byte-offset loop counter (rule 5)
0x56DB0  |  | 3 -> 0 MATCH   | 70 | equal-arm float store keeps two registers alive (rule 2). OVER THE 60 LIMIT
0x103150 |  | 2 -> 0 MATCH   | 64 | Pack tail written out, sign tested again behind the word (rule 4). OVER THE 60 LIMIT
0x5F0A0  |  | 59 unchanged   | 69 | closest 55, not kept (volatile + equal arms, not 0). OVER THE 60 LIMIT, no result
0x1BB6B0 |  | 49 unchanged   | 60 | typed rows 69-175; second loop exact with both typed (74), first loop then has the wrong shape
0x54700  |  | 13 unchanged   | 26 | equal arms 17-183, `row` stays at slot 0x20
0x4FCA0  |  | 7 unchanged    | 16 | 7-146
0x54D90  |  | 8 unchanged    | 15 | 8-110
0x56300  |  | 6 unchanged    | 14 | 6-87
0x5DD40  |  | 31 unchanged   | 10 | 42-109
0x4E960 8, 0x15F10 34, 0x5DFD0 34: only read, nothing built.
0x58F80 255, 0x5CA10 73, 0x5C380 122, 0x55150 67, 0x5AC20, 0x5B670, 0xFA840 88: NOT ATTEMPTED. Three of these (0x58F80,
0x5CA10, 0x5C380) were named in task 3; only 0x57FA0 of that list was done.

The 0x5F0A0 closest form (55), for the next try: no CONV_EXPOSE(colour); the car compared first; both halves of the car, the
slot's halves and the two colours read as volatile; `i ? hi : hi` on the slot's hi; a dropped volatile read of i after the j
loop. All stack slots and the 0x1c frame are then the game's. Left: j loop registers (game EDX value, EAX counter, ESI
colours; ours ECX, ESI, EDX) and the operand order of the hi compare. Spec: build/agent_m9h/i6.py variant c1.

TASK 2 (link against harness, build/ltcgfull_i16): no open function of these folders scores better in the link. Two are worse there:
0x5C380 122 / 125 and 0x5B670 281 / 291. build/reports/fullscore_m9h.tsv.

CHECKS
- progress.py --force and tuscore.py --cmp against baselines saved before the first edit, for the 9 TUs with edits: 6 gained, 0 lost.
- branchmap --slack 0 --matches, fieldcheck --matches, argroles, constset on the 6: 0 rows. annbind on the four folders: 0 rows.
- datacheck: 7 LOW rows for 0x57FA0 (0x754C48..0x754C60 shown as g_hudManager + n). That object is a function-local static, which
  the map does not list, so the tool names the nearest symbol. Not checked by hand beyond that.
- gate.py --all-src: only [magic-offset] warnings, several of them in the C_vt_003AC6E8.cpp code that was written out here.
- One relink (build/relink/m9h_a, five files replaced in ltcgfull_i16): 4048 -> 4054. All 6 gained. Also printed as gained: 0x66C40
  (known flipper), 0x1824C0 (annotation fix). Printed as lost: 0x5F4A0 (known flipper; its file was not replaced) and 0x12AD60
  (known rename). AllocNode and Alloc share one address in the map (0x1004DEC0) and 0x1C6850 still matches.

NEW RULES (evidence = the function named)
1. Twin by ICF (0x57FA0). When one call site needs another parameter order than the declaration gives every other caller, write a
   second body with that order. The two compile to the same code and /OPT:ICF folds them. Needs ICF in the link (default since i7).
2. Life-extension compare (0x56DB0). An equal-arm FLOAT CONSTANT store survives the early folding that removes equal-arm int
   constant stores and ternaries. Its condition can read two registers that must stay busy, which pushes the next value into a
   third one; the compare itself leaves no instruction.
3. Compound operations in equal arms survive too (0x1B58E0: `frames += extra`). A condition that reads a callee-saved variable
   raises its priority and swaps the homes over the whole function. First find the form in which only that swap is left.
4. Sign tested a second time behind the joined value (0x103150). Form the word once, then `if (neg) {..} else {..}` with each
   arm's own stores: every exit gets its own register.
5. Byte-offset loop counter (0x102610: `for (k = 0; k < 32; k += 4)` over char * bases). Both sides are strength-reduced
   separately and the target is set up before the source.
6. Volatile read of the POINTER after the value local (0x1B6E10). Orders the value's load before the pointer's. An older volatile
   in the same function was no longer needed afterwards: retest old volatiles after each fix.

MERGE ITEMS: none required. No shared header or harness file changed. CTexDictNodes is local to hud_012.cpp and depends on /OPT:ICF.
RULES.md / ltcg-matching.md were not edited (outside this batch's folders); the six rules above are for the coordinator to file.

BEHAVIOUR: no difference from the game found in the functions worked on.

SYMBOLS: no new rows.

FILES CHANGED
src/hud/hud_012.cpp, src/hud/strikeout.cpp, src/net/C_vt_003AC6E8.cpp, src/cg1/online/online_001.cpp, src/cg1/timer/timer.cpp
notes only: src/hud/hud_003.cpp, src/game/game_010.cpp, src/game/eventrecords.cpp, src/cg1/online/C_vt_003AC6F8.cpp
