i5s: offline menu screens and flow, then networking (Opus)
STATUS: finished (whole-program relink: see the last section)

2 new MATCH in the harness, 0 lost (833 -> 835 over all files of my folders), 3 large or medium drops.

va       | size | status      | before -> now | attempts | note
0x1020A0 | 0x3B8 | MATCH      | 309 -> 0  | ~700  | net/C_vt_003AC6E8.cpp Func_1020A0 (send the local car's pose)
0xFB900  | -    | MATCH       | 167 -> 0  | ~650  | net/net_005.cpp DrawFeBar (front-end bar sprite)
0x837F0  | 2663 | NONMATCHING | 389 -> 82 | ~2,500 | screens/C_vt_003ABED4.cpp Layout; frame 0x58 and 454 insns as the game; left: store order only
0x73CE0  | -    | NONMATCHING | 60 -> 37  | ~80   | screens/C_vt_003ABEBC.cpp Start: the bar's two range floats through one pointer
0xFD830  | -    | NONMATCHING | 20 -> 6   | ~250  | net/netsession.cpp NetPollLobbyPeer: clock stamp stored through a reference
0xFA840  | -    | NONMATCHING | 88 = 88   | ~560  | DrawFePanel: corners 4/5 and their midpoints; loops, forms, orders all worse than 88
0x6D4C0  | -    | NONMATCHING | 79 = 79   | ~270  | OnMessage: both arms in the same store order gives 92 / 16 opcode rows, registers rotate
0x103150, 0x103950 | | NONMATCHING | 28, 11 | ~45 | c2.z's XMM0/XMM1; not an unrolled loop (three loop forms 194-609)
0x8BFF0, 0x1B2F90  | | NONMATCHING | 33, 36 | ~600, 2,570 | climbed: 30 / 27 at best by score with no understood cause: not applied
Read and swept only (no hand form better): 0x84570 0x6A130 0x1B33A0 0x7C060 0x80BD0 0x82010 0x828F0 0x85F70 0x759F0
  0x8C920 0x73490 0x102610 0x1B5E70 0x101790 0x1BEF30 0x1B6E10 0xB4770 0xFDBA0 0xB4930 0xFBF50 0x1BB6B0 0x1BEA60
0x88CF0 and 0x103660 were matched already. 0xFCE80, 0xFAE00: not attempted.

== The two automatic sweeps (log: build/agent_i5s/both.log)
Both ran over every unmatched function of my folders except 0xFCE80 / 0xFAE00.
- Parameter orders: no net gain. Func_1B80C0 (0,2,1) takes 0x1B6E10 22 -> 20 but 0x1B80C0 0 -> 5. PackFull orders move
  0x1020A0 by 1-5 and cost 0x103950 3-7. ApplyPendingProfile (0,2,3,1): 0xFDBA0 37 -> 36, noise.
  0x102610's order run ended with an error, so its orders are untested.
- By-value reads: one lead that led to 0xFD830's reference store; 0x6D4C0's gain (-10) did not repeat by hand.
- 0x1BEA60: OnPacket's 12 parameter orders change nothing (31). Its parameter TYPES were not tried by hand.
- A random structural climber (90 s each) finished 17 functions before I stopped it: nothing kept. Two small gains are
  unread leads: 0x1B6E10 (20 -> 17.5 on its own measure) and 0xB4770 (42.5 -> 40), in build/agent_i5s/r/*.best.cpp.
  Not reached: 0xFDBA0 0x73CE0 0x8BFF0 0x1B2F90 0x6D4C0 0x73490 0xFA840 0x837F0 0xB4930 0xFBF50 0x1BB6B0. Its 0x80BD0 result (20 -> 15) was
  REJECTED: it had turned the m_fade / m_68 / m_pageBase stores into stores to locals.

== New rules (please add; docs not edited by me)
1. A frame slot's rank depends on the object's SIZE, not only on its reference count (corrects w6a rule 5). 0x1020A0's
   `tail` record at 0x24 bytes lies below three scalar spill slots; at 0x30 bytes it lies above them as in the game
   (score 103 at 0x24 and 0x28 bytes, 50 at 0x2C, 8 at 0x30). If an aggregate sits on the wrong side of the scalars, look at the
   gap behind it in the game's frame: the record may be longer than the fields you know.
2. The same for a "scalar" in an 8-byte gap: 0xFB900's `tail` is alone in slot 0x28 of a 0x28-byte area. As a CVec2
   (distance, 0) added with `+=` it goes there (y + 0 folds). A `v.Set(v.x + d, v.y)` that rewrites an unchanged y is the
   sign of a vector add.
3. When a block repeated 2-4 times keeps its small vectors in slots that differ inside the block but repeat in each copy,
   the source is a `for` loop the compiler unrolled: every temporary's lifetime spans all copies. Three calls of an
   inlined helper let them share slots (0x837F0: 389 -> 96 from the loop alone).
4. `bool g = a && F();` and `bool g = false; if (a) g = F();` are different code (0x1020A0, -17).
5. A by-value struct result assigned at once: try it in place before giving it a named local (0x1020A0: 103 in place at all three sites,
   189-231 with any of them named).
6. A narrow store that floats past its neighbours: store it through a reference declared before the group (0xFD830, 20 -> 7).

== Behaviour
No behaviour bug found. SPoseTailPack has 12 trailing bytes that nothing sets or reads; the size is inferred from the
frame (rule 1), not from a use.

== Unsafe forms
None needs a guard. 0x1020A0 binds `(const SRec16 &)obj->GetRec()` and reads it inside the same full expression.

== Merge items
- CNetRecQueue::Push takes `unsigned char a` (was int) in src and in its driver; the mangled annotation is ...@@0EH@Z.
  0x103F50 still matches. config/symbols.csv row needs no change. Its `b` is really a CPoseMatrix *.
- No shared header changed.

== Files changed
src/net/C_vt_003AC6E8.cpp, src/net/net_005.cpp, src/net/netsession.cpp
src/frontend/screens/C_vt_003ABED4.cpp, src/frontend/screens/C_vt_003ABEBC.cpp
harness/net/C_vt_003AC6E8.drv.cpp (Push's type; g_hudCarCount escaped, as other modules write it)

== Checks
progress.py on the five files, on every file whose harness includes net_005.cpp / net_002.cpp, and on the seven whose
harness names one of the other changed files: no score changed outside the rows above. switchcheck 8 SAME; constset,
annbind clean; storec 0 rows for 0x837F0 / 0xFD830 / 0x73CE0 (it skips matched functions). argroles only covered 0x837F0's sites (0 rows).

== symbols.csv
No new addresses.

== Whole-program relink (one, against build/ltcgfull_i3, the five changed src files replaced)
3838 -> 3841: gained 0x1020A0, 0xFB900, 0x84CF0, 0xFC710; lost only 0x3D690, the known artefact of this snapshot.
0x837F0 389 -> 82, 0xFD830 26 -> 12, 0x73CE0 60 -> 37 there. (0x84CF0 and 0xFC710 already matched in the harness;
I did not check whether their gain comes from my edits or from other changes since the snapshot.)
