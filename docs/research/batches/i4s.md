i4s: offline menu screens and flow, then networking (Opus)

va       | status      | before -> now | note
0x82FC0  | MATCH       | 6 -> 0   | screens_022.cpp: the row's items / style / kind set by an inline taking the row's pointer (rule 6)
0x84CF0  | MATCH       | 8 -> 0   | C_vt_003ABED4.cpp: 1/2 mode as an int written in both arms of an if (rule 3)
0x1BBAE0 | MATCH       | 14 -> 0  | C_vt_003AC6F8.cpp: the queue starts at 0x49F148 (8 texts of 0x80, up to g_lobbyRecord 0x49F548), indexed
         |             |          | [count - 1] with the count in a local (rule 1). Not a match in my relink, see "Relink"
0xFC710  | MATCH       | 15 -> 0  | netsession.cpp: rules 2 and 3 took it to 4; the last 4 were three undefined harness floats (rule 4)
0x102610 | NONMATCHING | 99 -> 6  | C_vt_003AC6E8.cpp: one view struct, rule 5. Left: `mov eax,ebp` before `lea ecx,[edx+0xcb0]`
0xFA840  | NONMATCHING | 166 -> 88| net_002.cpp with the real 2D draw bodies in the harness (net_002.r2d6.cpp). The old source scores 220 there (also its
         |             |          | score in the i3 link). Left: the game stores q[4], q[5] later, each just before its midpoint
0xFB900  | NONMATCHING | 167      | net_005 harness repaired the same way (r2d6), score unchanged; source not worked on
0x80BD0  | NONMATCHING | 16       | ~1,600 climbed + 8 full-Open forms. The climber's best (8, m_68 stored first) is a false match, not applied (rule 7)
0x1BEA60 | NONMATCHING | 31       | 1,737 body forms, all 31. Untried: OnPacket's parameter types
0x1BB6B0 | NONMATCHING | 49       | 56 forms; typed rows + game local give the second loop exactly but rotate the first (74)
0xB4930  | NONMATCHING | 42       | 18 forms of two failure copies: 92-103
0xFBF50  | NONMATCHING | 42       | 793 forms of Reset (orders, AssignRef, wrappers)
0x7C060  | NONMATCHING | 15       | 13 forms (per-arm inlines, nested arms): 15-167
0x1B33A0 | NONMATCHING | 10       | 17 forms (return in the loop, both arms, inlines): 10-71
0x84570  | NONMATCHING | 4        | 16 forms of the else arm: 4-158
0x73490  | NONMATCHING | 106      | rule 3 at its TU's three `(splitScreen != 0) + 1` sites: unchanged
0x102730 | MATCH (kept)| -        | CONV_STACK(p) added (i2o's merge item), see "0xFF160"
read, no edit tried: 0x6A130 8, 0x82010 17, 0x828F0 17, 0x85F70 17, 0x8BFF0 33, 0x1B2F90 36, 0x103950 11, 0x103150 28, 0xB4770 36, 0x1020A0 309
not worked on: 0x759F0 43, 0x73CE0 60, 0x8C920 68, 0x837F0 389, 0xFD830 20, 0x1B6E10 22, 0xFDBA0 37 (only its argroles row was checked)

== 0xFF160 (the coordinator's question)
Not a real loss. relink i2o2 scored the scratch copy build/agent_i2o/AC6E8.cpp beside the original and called the name `ambiguous`; the
real file's row is MATCH there and dllcmp shows the same instructions in ltcgfull_i2 and i2o2. In my relink of the real file with
CONV_STACK(p), 0xFF160 and 0x102730 are both MATCH. 0xA05B0 could not be confirmed: the i3 snapshot holds its old body (238).

== Relink (build/relink/i4s over build/ltcgfull_i3, six changed src files): 3838 -> 3840
gained 0x82FC0, 0x84CF0, 0xFC710.
lost 0x3D690 (graphicsmgr.cpp, not my file): not real. Status is `not emitted`: its source was changed in the worktree by someone else after
  the snapshot, so the name is not found in the snapshot's object. dllcmp: the function's code is the same in both links.
0x1BBAE0 not gained: one operand differs because g_lobbyMessages is a new name with no data stand-in in the snapshot (LNK2001 in link.log).
  ltcgfull.py makes stand-ins from the declarations' address comments, so a full run should define it; not verified.
0x96520 (merge item A) was not in this link.

== Checks
tuscore --cmp against the scores saved before the first change: C_vt_003AC6F8 95/96, C_vt_003AC6E8 53/58, netsession 22/24, net_002 2/3,
net_005 1/2, screens_022 1/1, C_vt_003ABED4 10/12, online_009 10/11, net_010 1/2, C_vt_003ABE64 0/1: 4 gained, 0 lost.
moviegains 3/3 after its harness repair (g_valueDB native). I have no score saved from before that repair.
switchcheck, constset, argroles on the changed functions: no rows. storec over the targets: nothing meaningful.
argroles 0xFDBA0 -> 0x61E00: false row. The game pushes [obj+0xC] then [obj+8] with EBX = 0x463C78, which is the source's (a, b) order.
No behaviour bugs found.

== Rules
1. `lea edx,[ecx+SYMBOL]` where ours has `add ecx,SYMBOL`: the source index has a constant in it (`a[n - 1]`), so SYMBOL is not the
   array's start (0x1BBAE0).
2. A dead field read the game keeps in front of a store, in the register after the store value's: a volatile read written AFTER the
   store (`l->m_10 = clock; int s = *(MATCH_VOLATILE int *)&l->m_14;`). 0xFC710, and PollAuth 0x96520 (10 -> 0, merge item A).
3. A flag or 1/2 value as an int written in both arms of an if (`int m; if (c) m = 2; else m = 1;`) gives other registers than the
   expression forms. 0xFC710: keeps `movsx eax,al` with `add esp` in place (about 45 expression forms do not). 0x84CF0: the EAX/ECX swap is
   gone (19 other forms 8-34; `m = 1; if (c) m = 2;` is 19). No effect at 0x73490.
4. "instructions agree" with score 4: two game addresses are one of ours. Undefined globals share one address under /FORCE:UNRESOLVED.
5. Two arrays copied with TWO pointers (`mov edi,[eax-0x20]; mov [ecx-0x20],edi; add eax,4; add ecx,4`): walk one side, index the other.
   Two walked pointers become one register plus a difference, two indexed ones one register (0x102610).
6. Loop whose pointer sits on a later field while an earlier field is stored first (`mov [eax-4],imm; mov byte [eax],2`): the stores
   come from an inline taking the element's pointer, written in store order (0x82FC0; the forms tried in the loop body itself: 6-99).
7. A lower score can be a wrong match: 0x80BD0's masked zero-byte stores to two globals exchanged. Check the symbols.

== Merge items
A. src/frontend/online/xblserver.cpp 0x96520 PollAuth: 10 -> 0 in a scratch harness build (rest of the TU and the link not checked).
   Add above it a copy of PollLinkState named PollLinkDrop whose last lines are
     g_xnetLink.m_10 = clock; int status = *(MATCH_VOLATILE int *)&g_xnetLink.m_14; return status;
   and call it in place of PollLinkState() in the `m_phase == 1` arm (build/agent_i4s/vpoll.py, variant `drop`).
B. include/cg1/lobbyclient.h: g_lobbyMsgs (0x49F0C8, wrong start) is unused now: delete it.

== Symbols
0x0049F148,g_lobbyMessages,data,char[8][0x80],likely,i4s,"lobby message queue, 8 texts of 0x80, up to g_lobbyRecord"

== Files changed
include/cg1/lobbyclient.h (one declaration added)
src/cg1/online/C_vt_003AC6F8.cpp, src/net/C_vt_003AC6E8.cpp, src/net/netsession.cpp, src/net/net_002.cpp,
src/frontend/screens/screens_022.cpp, src/frontend/screens/C_vt_003ABED4.cpp
annotations only: src/cg1/online/online_009.cpp, src/net/net_010.cpp, src/online/C_vt_003ABE64.cpp
harness/cg1/online/C_vt_003AC6F8.drv.cpp, harness/net/netsession.voip.nogl.cpp, harness/net/net_002.drv.cpp, harness/net/net_005.drv.cpp,
harness/frontend/screens/moviegains.drv.cpp
new: harness/net/net_002.r2d6.cpp, harness/net/net_005.r2d6.cpp, harness/frontend/screens/moviegains.vdbptr.nogl.cpp
No new unsafe form: the MATCH_VOLATILE read in NetLinkPoll was there before, moved one line.
