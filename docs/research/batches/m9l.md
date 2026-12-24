m9l (Opus): link recipe default, link gaps, then physics / online / debug. New snapshot build/ltcgfull_i17 (4063 of 4257).
STATUS: complete, except merge item 1 (src/cg1/audio, not my folder).

va | size | status | builds | note
0x1ADD60 | - | MATCH (110 -> 0), link 0 (relink m9l_2) | about 50 | src/debug/entitymgr.cpp, rules 1-3
0x1CC130 | - | MATCH in a scratch copy (22 -> 0), link 0 (m9l_1, m9l_2) | - | MERGE ITEM 1, rule 1
0x14B600 | - | link 456 -> 0 through 0x1CC130; harness MATCH before | 0 | gained by merge item 1, no edit of its own
0x40820 | - | link 418 -> 0 with the new default recipe | full run | task 1
0xFAC70 | - | link 20, open | 0 | read only: the game pushes EBX at entry, ours around the two pass calls; no aligned callee in the game
0x9C910 | - | NONMATCHING 16; scratch 12 | about 80, OVER THE LIMIT OF 60 | volatile players read + 8-byte struct copy; see the note in src
0xA4220 | - | NONMATCHING 18; scratch 12 | about 41 | both products right, only the slots of the second centre left
0x183140 | - | NONMATCHING 6 | 14 | 6-235
0x12FEE0 | - | NONMATCHING 6 | 14 | 6-440
0xB1EA0 | - | NONMATCHING 14 | 13 | 14-164
0x131F60 | - | NONMATCHING 59 | 14 | 59-372
0xA9D10 | - | NONMATCHING 12; scratch 8 | about 55 | at the limit; scratch form below
0xB0AC0 | - | NONMATCHING 32 | about 38 | 32-175
0x95190 | - | NONMATCHING 39 | 11 | 39-190
0xA76D0 | - | NONMATCHING 3 | 23 | equal arms on z / shown 3-52
0xA3460 | - | NONMATCHING 2 | 21 | 2-19
0x175190 | - | NONMATCHING 17; scratch 9 | 25 | src/ai, not mine; lead 1
0x178E10 | - | NONMATCHING 44 | 11 | src/ai, not mine; equal arms on c0 change nothing
0x130C80 0x12D640 0x184BE0 0x9BF20 0x9C360 | - | not attempted | 0 | source or rows read only
0x17FB10 0x17E8A0 | - | not attempted | 0 | rows read only
0x17F360 0x12A210 0x12C860 0x12B390 0x90FC0 0x17C170 0x1AB820 | - | not attempted | 0 | turn budget

TASK 1, RECIPE. Now default in tools/ltcgfull.py; B3_LTCGFULL_LIBCMT=0 gives the old link (another baseline).
- config/ltcgfull_lib_members.txt: libcmt's sehprolg.obj first, xgraphicsltcg's swizzler.obj in front of globals.obj; -DB3_LINK_LIBCMT is
  passed, src/render/water.cpp then leaves out its own swizzle copy (#if and note only). relink.py follows the snapshot's own setting.
- tools/nativerefs.py no longer counts the .XTLID section (a table of address and id) nor unaligned dwords in data as references. Five rows
  were false: XGBytesPerPixelFromFormat, GetType 0x34C8F0, SwapFlip 0x350DB0, DoNotCullUncompressed 0x355000, CommonSetTextureBumpEnv
  0x355700 (this one stays as a "# doubtful:" comment). In each case the game passes a register argument, which a native caller could not.
- Full run i17: 0 files failed to compile, 4048 -> 4063 of 4257.
  Gained 16: 0x14170 0x23DE0 0x40820 0x5FD30 0x66C40 0x828F0 0xC24E0 0xCC080 0xFAE00 0xFBF50 0x169E80 0x1824C0 0x1A2B20 0x1AE340 0x1B24A0
  0x1B33A0. Most of these come from source landed since i16, not from the recipe; I did not separate the two.
  Lost 1: 0x5F4A0, the known two-row tie.
- Harness MATCH but different in i17, 8: 0x2AEA0 0x303D0 0x5F4A0 (ties), 0x50F60 0x80BD0 0xC1BD0 (files edited after the snapshot, as I take
  it; not relinked), 0xFAC70, 0x14B600.

TASK 2. 0x14B600: cause is the register order of 0x1CC130 (name ESI, mode EBX), fixed there. 0xFAC70: open, see the table.

RELINKS, 2 of 3, both on i17:
  m9l_1 (audioengine copy): gained 0x14B600 0x1CC130, lost 0.
  m9l_2 (audioengine copy + src/debug/entitymgr.cpp): gained 0x14B600 0x1CC130 0x1ADD60, lost 0. So i17 + 3 = 4066.
  The printed totals (4144 of 4337) are too high: they count the scratch copy's annotations a second time.

TASK 3. build/agent_m9l/spt.py lists the unmatched functions whose game code calls SetPromptText 0x5AA60: one, 0xC4AC0 (58, C_vt_003AB480.cpp),
and its harness already links the real body (C_vt_003AB480.prompt.cpp, h8w). Nothing to repair, no merge item.

RULES
1. **One more use of a pointer, weighted by the loop: an equal-arm ternary INSIDE the loop with that pointer as the condition**, `ch = name ?
   *s : *s;`. The pointer must be known non-null there (dereferenced before). No instruction comes out; the pointer moves up in the
   callee-saved order. Position decides. Two matches: 0x1CC130 (22 over about 1,000 earlier forms) and 0x1ADD60. It is no general cure: six
   other functions tried here did not move or got much worse (0x178E10, 0x12FEE0, 0xB1EA0, 0x183140, 0xA76D0, 0xA3460). In corona.cpp a condition
   on the loop counter also broke six neighbours.
2. `[table + offset]` against `[offset + table]` on reads that occur once: the FIRST record address in a local of its own, used once, the
   later ones written out again (0x1ADD60, 5 -> 0). Seen once.
3. Equal arms on a byte field: cast to int in BOTH arms, else `movsx` becomes `mov cl` (0x1ADD60, 21 -> 5). Seen once.
4. Lead: loads and stores of an adjacent int pair through one scratch register, `[esi+edx*8]` / `[esi+edx*8+4]`: an 8-byte struct copy from the
   parameter's address, with an earlier read forced by a volatile read of the value in front of it (0x9C910; scratch only).
5. Lead: `x * y` whose operands turn round: volatile on the operand that must load first, and turn the sum behind it (0xA4220; scratch only).

MERGE ITEMS
1. src/cg1/audio/audioengine.cpp, BuildLangDir 0x1CC130: +2 (0x1CC130 in the harness and the link, 0x14B600 in the link). Replace
       strcpy(buf, name);
   (the one in front of `if (d >= 10 && d < 36)`) by
       const char *s = name;
       char *t = buf;
       char ch;
       do {
           ch = name ? *s : *s;      // equal arms: one more use of name inside the loop (name ESI, mode EBX)
           *t = ch;
           s++;
           t++;
       } while (ch);
   and set the annotation to MATCH. name is dereferenced earlier, so behaviour is unchanged. The whole file with the change:
   build/agent_m9l/cc/cg1__audio__audioengine.cpp (made before m8v's one-line note there: apply the change, do not copy the file).
2. Docs: B3_LTCGFULL_LIBCMT, its off value 0 and the new baseline build/ltcgfull_i17 = 4063 in CLAUDE.md and docs/research/final-link.md.
3. Rules 1-3 for i_rules_late.md / ltcg-matching.md.

LEADS
1. 0x175190 (src/ai/ai_016.cpp) 17 -> 9 with equal arms on next anywhere cheap (`count = next ? count - 1 : count - 1`), also with a do-while
   outer or inner loop, or `*(n->m_seg + link)`. m7s had 9 with another form. Left: the lea inside the loop entry's pad, [esi+edx].
2. 0xA9D10: `int row = old * 0x190; *(CVec4 *)((char *)this + row + 0x4F0 + k * 0x50)` gives 8, not in src.
3. FULL-MATCH in i17 but not in the harness, so the harness may be stale or wrong: 0x192EA0 7, 0x1987A0 26, 0x453F0 2, 0x367C0 12,
   0x459C0 114, 0x3C8A0 1. Not checked.
4. regwebs --scan (pure swaps of callee-saved registers) outside my folders: 0x4FCA0, 0x365D0, 0xCCC90. Not tried.

BEHAVIOUR. No difference from the game found in the functions worked on.
symbols.csv rows: none. Split corrections: none.

FILES CHANGED
tools/ltcgfull.py nativerefs.py libmembers.py relink.py test_libmembers.py; config/ltcgfull_lib_members.txt ltcgfull_native_refs.txt;
src/render/water.cpp (#if and note); src/debug/entitymgr.cpp (0x1ADD60);
notes only: src/frontend/online/C_vt_003ABE7C.cpp C_vt_003ABF34.cpp C_vt_003ABF9C.cpp, src/physics/corona.cpp physics_002.cpp.
Outside the repo's tracked files: I also left build/agent_l4t/bl9.py, a micro test, in another batch's scratch folder.

CHECKS (log build/agent_m9l/final.log)
progress.py --force and tuscore --cmp on the six TUs of src/physics, src/frontend/online, src/debug: 1 gained (0x1ADD60), 0 lost, no other score
changed. src/render/water.cpp: 20 of 20 at 0. 0x1ADD60: branchmap --slack 0, constset, argroles, switchcheck: no rows. annbind: no hits.
gate.py: 0 errors, 0 warnings. test_libmembers and nativerefs --check: OK. I did not run a tree-wide progress.py.
The full run i17 and both relinks used the tree as it was then; other agents have changed files since.
