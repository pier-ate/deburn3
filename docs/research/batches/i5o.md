i5o: online menu screens, pass 4 (Opus)

baseline = build/agent_i5o/base.json (300 functions, 256 matching, last harness builds 2026-12-24).

== Results (harness scores)
va | size | status | attempts | note
0xA30D0 | 215 insns | MATCH (172 -> 0) | ~2,300 generated | one unsigned __int64 mask; `(s == 0 && !en) || s != 0`; BEHAVIOUR FIX below
0xA3D80 | 286 insns | NONMATCHING 300 -> 66 | ~3,200 generated | aligned SetText stand-in, slot-sharing record, whole calls per arm
0xA9A90 | 210 insns | NONMATCHING 217 -> 16 | ~12,000 generated | fifteen scalar parameters (CLobbyClient::ListCallback), 12-byte track record, driver pin removed
0x9C910 | 135 insns | NONMATCHING 16, unchanged | ~125 forms | records of 2, 3 and 4 words, by-value CgsID / pair parameters, four `players` forms: 16 at best
0xACB90 | not worked | storec's 7.0f row traced only: the game stores 7.0f (0x3B1708) at screen+0xBC = m_cols[0].a, as ours does. Tool pairing, no bug.
Read only, no change: 0xAA4D0 0xA4CB0 0x95510 0x8E8D0 0x9D580 0x932B0 0xA9D10
NOT ATTEMPTED (step 1): 0xA1AC0 0x96FE0 0x8F580 0x9CB60 0x90FC0. (Step 2): 0x92B30 0xB1190 0xB3340 0x923F0 0xABE10. Only three of the
"five or six" large ones were done.

== Sweeps (step 3)
porder (callee parameter orders): 0x9BF20 0xA0BF0 0xA6140 0xA76D0 0x9EE60 0xB1660 0xA2C20 0x9FA60 0xA3460 0xA4220 0xAF380 0x9C360 0x90C50
0x9E880 0xA16E0 0x9C910 0x9FC20 0x97EE0 0xB1EA0 0x95190 0x96BA0 0x977D0 0x97520 0xB15A0 0xB0AC0: no gain. 0xAEE30 ended in an error
on its second run (first run: no gain). One lead, not followed: 0x9E880 with other FormatWithText orders 14 -> 13.
copysweep (by-value reads): 24 of 25 unchanged (0x97520 and 0xB15A0 were not in this sweep). 0x9EE60 printed 222.5 -> 198.75, but its base there
is 222.5 while the harness score is 6, so that sweep built the wrong context: not a result.
The first copysweep run failed on every function (its helper cut.py was missing); the numbers above are from the repeated run.

== Link
Relink 1 (build/relink/i5o over build/ltcgfull_i4; C_vt_003ABF34, C_vt_003ABE74, C_vt_003AC094 replaced): 3864 -> 3864.
  gained 0xA30D0 (this batch), 0xAE800 (i4o's source, newer than the snapshot). In the link 0xA9A90 is 16 and 0xA3D80 275 -> 143.
  listed lost 0x3D690 and 0x103F50: not my files, I replaced neither object; i5a and i5b report the same two on this snapshot.
  0x103F50 scores 0 in this very DLL (dllcmp.py); 0x3D690 I did not check myself.
0xAF090, cause found (step 4): NOT Func_ED140. Its real body writes no XMM register in the game or in our link (build/agent_i5o/clob.py), and
  with every kind of ED140 stand-in the harness gives 0, 5 or 10, never the link's 33. The row loop reads g_fe_56F228 and g_fe_56F230.
  ltcgfull.py /EXPORTs every global that has no row in config/data_noescape.csv, so in the link stores through the cell pointers may
  change them: both are reloaded in the loop, where the game keeps them in XMM2 / XMM3 (that moves the zero as well).
Relink 2 (build/relink/i5o_deny: the same without those two exports): 3864 -> 3865, gained 0xAF090, lost 0.

== Merge items
- config/data_noescape.csv (not my file), two rows:
  0x0056F228,g_fe_56F228,i5o: exporting it reloads it in 0xAF090's row loop; relink without the two exports: 0xAF090 33 -> 0 / 0 lost
  0x0056F230,g_fe_56F230,i5o: same relink as g_fe_56F228
  (0x56F228's only writer class in loadonly.tsv is STORE, no address taken; 0x56F230 is not listed there.)
- include/frontend/online/screens_C_vt_003ABE74.h: I added the real prototype of OnlineAddGame (and the typedef OnlineAddGameFn). The
  old SOnlineGameInfo struct and the by-value prototype above it are now unused and can be deleted (deletion = not mine).

== Behaviour fixes
1. 0xA30D0 UpdateHints: the host branch jumped (`goto refresh`) into the other branch's block, whose own `int idx` was never set: the
   Start entry's refresh ran with a stale stack value. One idx for both branches now.

== Rules
1. VC shares a stack slot between objects of disjoint blocks only when they are of about the same size: a 0x40-byte record and a
   0x140-byte struct never shared, 0x40 with a 0x3C array did (micro: build/agent_i5o/m/slot.cpp). A struct that overlaps an earlier
   local in the game but not in ours is several objects (0xA3D80: frame 0x188 -> 0x148 by taking buf[0x80] out of the struct).
2. `add esp,4` after every cdecl call where ours merges them = the function keeps ESP aligned for an 8-aligned callee: give that
   callee's stand-in the alignment (0xA3D80: SetText 0xCAD00; tools/alignscan.py says ALIGNED). Not a source form.
3. The same push in front of a branch (`push 0x100` before `je`) = the whole call written once per arm (0xA3D80).
4. Two 32-bit "flag words" always pushed as a pair = one `unsigned __int64` changed in place (0xA30D0).
5. `test al,al; jne L; test en; je L; test al,al; je skip; L:` = `(state == 0 && !en) || state != 0` written out (0xA30D0).
6. `movzx ecx,byte; xor edx,edx; cmp eax,2; sete dl; cmp ecx,edx` = the call's result stored first (`int st = F();`), then
   `flag == (st == 2)` (0xA30D0).
7. A callback's address taken in the DRIVER's aligned entry function changes the callback's own prologue: every push moves in
   front of the first test instead of behind the early return (0xA9A90: 16 without the driver line, 123 with it). If the source
   takes the address anyway, drop the driver's line; else use a file-scope `void *volatile X[] = { (void *)F };` (both give 16).
8. Low byte tested and top byte used of one parameter: `(signed char)k` and `(k >> 24) & 0xFF` with `int k` give two separate
   loads (movsx byte / mov dword, shr 24) as in the game; `k >> 24` with `unsigned k`, unions and bit-fields share one dword load
   (0xA9A90: 17 against 151; 98 forms tried, only the seven with that group form gave it).
9. Three argument words held in registers across a call and stored one after the other later = one record copied whole
   (`*(STrack *)&e.m_20 = ref`), 113 -> 36 (0xA9A90). Single field copies re-read the stack at the store.
10. A by-value "info struct" parameter is wrong when a typedef of the caller lists scalars: read the call site first.
11. A float global read in a loop from memory in the link but from a register in the game and the harness = the link recipe exports
    it. Name the loads (build/agent_i5o/absn.py DIR NAME prints each load's symbol) before suspecting a callee's clobbers.

== Unsafe forms, split corrections, symbols.csv rows
None. (0xA9A90 needed a volatile read for a while; the int / & 0xFF form of rule 8 replaced it.)

== Checks
progress.py on all of frontend/online + tuscore comparison against base.json: 0xA30D0, 0xA3D80 and 0xA9A90 changed, 0 lost.
annbind, switchcheck, constset, argroles, fieldcheck: run on each of the three; the only row is 0xA9A90's known leftover (+0x21e, the entry pointer).
0xA9A90's entry stores were compared with the game's field by field: same offsets, no behaviour change.

== Files
src/frontend/online/C_vt_003ABF34.cpp, src/frontend/online/C_vt_003ABE74.cpp, harness/frontend/online/C_vt_003ABF34.drv.cpp,
harness/frontend/online/C_vt_003ABE74.drv.cpp, include/frontend/online/screens_C_vt_003ABE74.h (added declarations only)
