j1o (Opus): online menu screens, ninth pass + scan of i9o's rules over the whole tree (branch wave-i)

RESULT
4 new harness MATCHes in my files, 0 harness matches lost in the 305 functions of my baseline.
All 4 also match in the whole-program link. One link loss comes with these files: 0xB4B10 (see LINK).
One more MATCH is ready for another owner: 0xB4930 42 -> 0 (src/online, not edited).

va       | size | status      | attempts | note
0xAEE30  | -    | MATCH       | ~40      | 57 -> 0 (rules 2, 3; real GetCarId / WStrNCpy bodies in the harness)
0xAF380  | -    | MATCH       | ~60      | 28 -> 0 (inlined OptionCaption helper 28 -> 1; rule 4 1 -> 0)
0x8E8D0  | -    | MATCH       | few      | 10 -> 0 (rule 1)
0x90C50  | -    | MATCH       | few      | 11 -> 0 (rule 1)
0x759F0  | -    | NONMATCHING | 38       | 43 = 43, field fix kept (see BEHAVIOUR). Left: count in EAX (game ECX), score reload. `volatile int score` 33, not used
0xABE10  | -    | NONMATCHING | 55       | 22: SetListPos 59, item helper 22, direct field test 33-98
0x95190  | -    | NONMATCHING | ~125     | 39: left the B27 load at the function end, first bank load in EDX
0x9FA60  | -    | NONMATCHING | 17       | 10: other forms 38-78
0x9C360  | -    | NONMATCHING | 17       | 10: strcpy via helpers 44; struct / local / order forms 10
0x9D580  | -    | NONMATCHING | 22       | 8: request as one CgsID 8-43, own error copy 160 / 8, seven forms of fmt 8-109
0xAA4D0  | -    | NONMATCHING | 8        | 327 kept: plain copies 190, with sound wrappers / written-out back tails 190, own start tail 319. Plain copies also cost
         |      |             |          | 0xA9590 0 -> 8, 0xAA2F0 0 -> 4, 0xA9D10 19 -> 32 in the harness. WHY they lose audio functions in the link: not investigated
Diffs read, nothing built: 0xB1660 7, 0x9EE60 6, 0x97520 9, 0x9BF20 2, 0xA4220 18, 0xA76D0 3
NOT ATTEMPTED: 0x9CB60 55, 0xA3D80 54 (and why it is 131 in the link), 0xA9D10 19, 0x96BA0 19, 0x9FC20 18, 0x9C910 16, 0xA9A90 16,
0x90FC0 16, 0xA0BF0 2, 0xA3460 2, and the link-only pair 0xA1AC0 280 / 0x9F790. Most promising: rule 3 on 0xA3D80's ids 0x47B / 0x5AD.

LEADS FOR OWNERS
- 0xB4930 src/online/C_vt_003ABE64.cpp, Slot0: 42 -> 0 in the harness, score 0 in the link (relink j1o). Full text (needs re-indenting):
  build/agent_j1o/link/C_vt_003ABE64.cpp. No `failed` flag: each `case LOBBYREQ_FAILED` has its own copy of
     State() = 2;  int code = lobby->m_resultCount;
     lobby->m_failed = false;  lobby->m_busy = false;  lobby->m_aborted = true;
     ShowLobbyError(code);  return;
  and case 2 its own copy of the leaving tail, while case 1 still uses `goto advance`. Same effects as the current source.
  144 forms built, 4 reach 0 (they differ only in return / break). With the code read after the stores: 2.
- 0x4EF50 (hud): solved independently by j1p, already in src/hud/C_vt_003AB32C.cpp. Nothing to do.
- 0x183140 FxGlassSpray183140 (physics/corona.cpp): the only MEMBER-CANDIDATE of argorder --pinned (123 callees); caller 0x1834E0 sets
  eax before ecx, ours ecx before eax. Not built.
- 0x50F60 src/hud/C_vt_003AB374.cpp: 9 forms of the slide idea, 17-150, no gain.
- Diffs read, the residue is not at list / item / colour writes: 0x85F70, 0x828F0, 0x82010, 0x56300.
- Named by the scan, NOT tested: 0xBBB90 0xCC080 0x84570 0xC24E0 0xBAB00 0xB8BC0 0xC9460 0xEFF90 0xDDCF0 0xE8BC0 0xC5B20 0x125100
  0x12A210 0x109560. Full list with lines: build/agent_j1o/scan.txt. So the scan's "test each" is only partly done.
- Goto-shared tails (gotos.py: 37 unmatched functions). Tail copied per goto: 0xB4930 helped; no gain for 0x10DD20 0x1B58E0 0x11D460
  0x178630 0x1C1060 0x1BB6B0 0x102610 0x195DD0. 0xE5B90, 0x6D4C0 and 0x9D580 (automatic form) did not compile, so they are untested.

NEW RULES
1. A shared last call whose registers are set in reverse order (ESI before EDI), after a prompt text in EDI = the source writes that tail in
   every arm with its own return, not once behind a goto. VC merges the copies backwards. 0x90C50, 0x8E8D0, 0xB4930 (failure block).
   Per arm matters: in 0xB4930 copying the other tail (case 1's) gives 149. Not general: see the no-gain list above.
2. A macro and an inline function give incoming registers different roles: FORMAT_SIGNED as a static __forceinline: 0xAEE30 57 -> 23
   (measured together with GetCarId's real body, so the split between the two is not known).
3. `mov edx,[bank]; mov eax,[tab+i*4]` (bank before table index) = the text id comes from an inline `x > -1 ? table[x] : unknown` into a
   local, its test folded by the caller's own check. 0xAEE30 23 -> 1.
4. Base / index of `lea [eax+edi-3]` follow the declaration order of the two locals, not the form of the sum (~45 forms neutral). 0xAF380 1 -> 0.

BEHAVIOUR
- 0x759F0: SResultStyle's last pair was a CVec2, which is 8-aligned, so it sat at +0x30 instead of +0x2C. Now `int m_2c, m_30`, copied one by
  one. sizeof stays 0x40. The only users are screens_008.cpp and screens_008.layout.cpp; both fixed and compiled.
- No other behaviour bug found in the functions opened. Unsafe forms added: none. Volatile added: none.

LINK (both relinks against build/ltcgfull_i8, 3906)
- j1o_b (my three files only): 3910. Gained 0x8E8D0 0x90C50 0xAEE30 0xAF380 0x186030; lost 0xB4B10.
- j1o (the same + the 0xB4930 scratch copy): 3912. Gained the above + 0xB4930; lost 0xB4B10.
- Second relink run on purpose: 0xB4930 calls 0xB4B10, so the lead had to be ruled out as the cause. It is: the loss is in both.
- 0xB4B10 (src/online/statkeys.cpp) is 0 in the harness, 35 in j1o / j1o_b, tuscore 8 in the snapshot although ltcgfull counts it there. The diff
  is the operand order of a three-term sum. The task lists it and 0x186030 as flipping with load order, which fits, but I did not find which
  of my three files triggers it, so it is an open link loss of this batch until a full run says otherwise.
- The snapshot is older than the branch and only the replaced files were compiled against today's headers.
- 0x8E8D0 shows tuscore 2 in the link: only the addresses of two data tables; fullwhy lists no differing function.
- 0x759F0 41 in the link.

CHECKS
progress.py --force --no-map on eatos, C_vt_003AC094, screens_008: built, no errors. all.py cmp (305 functions): only the 4 rows above changed.
switchcheck: SAME 5 (eatos), SAME 2 (AC094), none in screens_008. constset: 0 rows. argroles: 5 functions, 59 paired sites, no rows.
storec --sites --matches: 0 rows. annbind: no hits. No full-tree progress run was made.

MERGE ITEMS
- Rules 1-4 into docs/research/ltcg-matching.md and docs/RULES.md (not written there by me).
- The 0xB4930 form (owner of src/online).
SPLIT CORRECTIONS: none. SYMBOLS.CSV ROWS: none.

FILES CHANGED
src/frontend/online/eatos.cpp
src/frontend/online/C_vt_003AC094.cpp
src/frontend/screens/screens_008.cpp
harness/frontend/online/C_vt_003AC094.callees.cpp
harness/frontend/screens/screens_008.layout.cpp
Scratch: build/agent_j1o/, build/relink/j1o, build/relink/j1o_b
