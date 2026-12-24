k4s: menu screens and flow, networking, the last EA SDK functions (wave i, Opus)
STATUS: complete. 8 new MATCH (4 EA, 4 game code; the 4 game ones also in the link), 5 improved, 8 worked without a gain, 0 lost.

va | size/insns | status | before -> now | builds | note
0x21C440 | EA | MATCH | 9 -> 0 | ~65 | the parameter walks, a copy keeps the text; the next pointer is set ONCE behind the if / else from a temporary
0x210BB0 | EA | MATCH | 7 -> 0 | 20 | uTag and the table read volatile AND the tag assigned to a local in the condition (each alone 6-7)
0x220C70 | EA | MATCH | 24 -> 0 | 35 | the flag tail in both arms (inlined helper with one return); the pops then stay in the exits
0x224400 | EA | MATCH | 4 -> 0 | 17 | the three lengths as one struct { cipher, conn id, certificate }
0xFD7D0 | 0x5E | MATCH (link 0) | no source -> 0 | 1 | HandleFD7D0, message 6's second handler; FindSender's inline on g_netSession
0xFE100 | 0x6A | MATCH (link 0) | no source -> 0 | 1 | HandleFE100, message 0x12: the race snapshot's header (0x60 bytes) into g_snapshotInHeader
0x103950 | 0x3AC6E8 TU | MATCH (link 0) | 11 -> 0 | 10 | volatile read of the last vector component
0x1B5E70 | CXNetLink::Reset | MATCH (link 0) | 6 -> 0 | 5 | the two first stores volatile (either alone 6)
0x103150 | Pack | NONMATCHING | 28 -> 2 (link 28 -> 2) | ~57 | same read plus a volatile tag read; left: second exit reads the tag into CL (game) / AL (ours)
0x1B2F90 | CopyToNextArg | NONMATCHING | 36 -> 16 (link 36 -> 16) | ~75 | an `out` character of its own set in both arms; left: ECX / EDX exchanged
0x2255E0 | EA | NONMATCHING | 46 -> 26 | ~65 | word of the round in a local of its own; left: uWord's stack slot, iLen loaded before the hex table
0x1B6E10 | 188 insns | NONMATCHING | 22 -> 12 (link 22 -> 12) | 23 | id for Func_1B80C0 read first through volatile; left: `hello` into CL before the ack store
0x73CE0 | 466 insns | NONMATCHING | 37 -> 31 (link 37 -> 31) | 18 | volatile read of the bar's gain fixes the bar tail; left: XMM4 / XMM5 (zero, pitch), index order in four block takes
0x21C750 | EA | NONMATCHING | 43 | 52 | lock through inlined try / release helpers, loop forms: 43 or worse
0x220460 | EA | NONMATCHING | 16 | 26 | action helper per case 353-366, -3 written in every exit 16
0x101790 | - | NONMATCHING | 7 | 17 | volatile reads of the guards / stamp: all 7
0x7C060 | - | NONMATCHING | 15 | 17 | own list pointer per arm 20-23, volatile position reads 15-21
0x80BD0 | 126 insns | NONMATCHING | 16 | 31 | flag, phase and m_active stores all volatile: 6, not kept (three volatiles without a match); noted at the function
0xFBF50 | - | NONMATCHING | 15 | 37 | messages 0 and 1 written out with ten volatile stores: 6, not kept; noted at the function
0x82010 | - | NONMATCHING | 8 | 9 | volatile m_2C / hook stores 8, m_2C last 10
0x102610 | - | NONMATCHING | 6 | 8 | volatile reads or stores of the copy 6, walked destination 84-208
0x1B33A0 | 51 insns | NONMATCHING | 10 | 8 | success returned apart (goto, second variable, int zero) 56, volatile copy 47
0x85F70 | 297 insns | NONMATCHING | 17 | 12 | volatile layer-array read placed behind m_0B: 15 at best (three volatiles), not kept
Only read: 0x828F0 17 (branchmap TARGET row 0x82A29 = the order of the tail behind rep stosd, not a behaviour difference), 0x837F0 48.
Not attempted: 0xFA840 88, 0x8C920 68, 0xFAE00 54, 0x1BB6B0 49, 0x8BFF0 33, 0x213280 398, 0x213770 21.
Over the 40-build limit (failed compiles included): 0x21C440, 0x2255E0, 0x21C750, 0x1B2F90, 0x103150.

LINK (one relink on build/ltcgfull_i11, five files, build/relink/k4s_a): 3,969 -> 3,975, 0 lost. Gained 0x103950, 0x1B5E70, the two new
functions, and 0xB4B10 and 0x1B64E0. Those last two are on the list that can flip by themselves: do not credit them.

NEW RULES
1. A flag / result tail written in both arms (inlined helper with ONE return, called in each path) keeps the callee-saved pops in
   the exits; VC merges the tails after placing the pops (0x220C70 24 -> 0; a `return` inside the helper's test 91-108).
2. A loop variable set once BEHIND the if / else from a temporary, not in each arm, keeps the loop's copy register and changes which
   value takes the parameter's load (0x21C440 9 -> 0; set in each arm 29).
3. The other direction: a value of its own assigned in both arms, or per round, in place of one reused variable (0x1B2F90 36 -> 16,
   0x2255E0 46 -> 26).
4. Spilled scalars whose stack slots are exchanged: one struct in slot order (0x224400 4 -> 0).
5. k3o's rule 3 (both accesses volatile) also holds for two STORES in front of a call's pushes (0x1B5E70 6 -> 0, either one 6) and for the
   two sides of a compare (0x210BB0 7 -> 0, together with a local assigned in the condition).
6. ONE volatile read can be enough when the difference is which float is loaded first or which XMM register it takes: the last vector
   component (0x103950 11 -> 0), a factor of `a - b * c` (0x73CE0 37 -> 31), an argument read ahead of the pushes (0x1B6E10 22 -> 12).
   Read the value through volatile, never make the variable volatile: a volatile local or parameter moves the frame (0x1B6E10 102).

CHECKS
progress.py --force and tuscore --cmp on every changed TU and every TU whose harness includes a changed file (33 TUs, build/agent_k4s/deps.log;
eaonline/ all: 424 of 429): 0 lost. The two new functions score 0 with tuscore.py in the harness and in the link. gate.py k4s: 0 errors, 0
warnings. branchmap --slack 0: one row (0x828F0, above). alignrun2 and annbind: no rows. switchcheck: 9 dispatches, all SAME. constset: 0 on
the four improved functions. argroles: no crossed arguments. net_010.cpp and C_vt_003ABFB4.cpp (comments only) rebuilt last: unchanged.
Rule slips: one read-only `git diff --stat` was run by mistake (output discarded), and one scratch spec in build/agent_k4s/ was written with sed.

BEHAVIOUR DIFFERENCES: none found.
port/online/eagaps.cpp against the new bodies: HandleFD7D0 and HandleFE100 do the same thing. The port adds an fprintf in HandleFD7D0. Signature: the
second parameter of HandleFD7D0 is the message, so it is now (int unused, CNetMsgHeader *msg, CNetSession *session), as HandleMark; the port has
(CNetMsgHeader *, int from, CNetSession *). Remove both port copies when this lands, or they are defined twice / under two decorated names.

VOLATILE USED FOR MATCHING (value reads / stores only; harmless on a port): 0x210BB0, 0x103950, 0x103150, 0x1B5E70, 0x1B6E10, 0x73CE0. The last two and
0x103150 are not matches yet: drop them if the policy is "matches only" (12 -> 22, 31 -> 37, 2 -> 28). No form relies on undefined behaviour.

MERGE ITEMS
- port/online/eagaps.cpp: the two copies above (coordinator).
- config/symbols.csv, existing row 0x000FD7D0: its notes still say "not decompiled".
- docs/RULES.md / ltcg-matching.md: rules 1-6.

FILES CHANGED
src/eaonline/eaonline_21c3e0.cpp, src/eaonline/xluserxbox.cpp, src/eaonline/buddyclient.cpp, src/eaonline/protossl.cpp, src/eaonline/cryptmd5.cpp,
src/cg1/string/string_001.cpp, src/cg1/online/C_vt_003AC7CC.cpp, src/cg1/online/online_001.cpp, src/net/C_vt_003AC6E8.cpp,
src/frontend/screens/C_vt_003ABEBC.cpp, src/net/net_010.cpp (comment), src/frontend/screens/C_vt_003ABFB4.cpp (comment),
harness/net/C_vt_003AC6E8.drv.cpp (two stand-ins removed, g_snapshotInHeader defined and escaped)

SPLIT CORRECTIONS: none.
NEW SYMBOLS
0x000FE100,HandleFE100,func,msg handler (msg unused session),likely,k4s,receive handler of message 0x12: the race snapshot header into g_snapshotInHeader

SCRATCH: build/agent_k4s/ (v.py specs, deps.py, rl.py), build/relink/k4s_a/
