i7s (Opus): menu screens and networking
STATUS: complete

va | size | status | before -> now | attempts | note
0x1BEA60 | 0x58 | MATCH | 31 -> 0 | ~250 | online_009.cpp JoinPacketCallback: type / value / port read as volatile (MATCH_VOLATILE) before the flag store
0xFDBA0 | - | MATCH | 37 -> 0 | ~60 | net_013.cpp HandleJoinInfo: one ApplyPendingProfile call after an if / else that sets the value (37 -> 2); g_session in a local for ModeMoveScore's first call (2 -> 0)
0xFD830 | - | MATCH | 6 -> 0 | ~140 | netsession.cpp NetPollLobbyPeer: the message header filled by an inline that takes the typed header pointer
0xFBF50 | - | NONMATCHING | 42 -> 15 | ~700 | net_010.cpp CNetSession::ResetMessages: three unrolled loops of 2 / 8 / 10. Left: `or eax,-1` in front of the first block's stores
0x8C920 | - | NONMATCHING | 68 | ~80 | NOT APPLIED: a volatile read of the list count in the third loop's inlined IdListIndexOf gives 26 (the game reloads the count from memory at the loop top; no plain form does it: 54 forms of the find helper x loop condition, all 68). Left at 26: `mov edi,0x2cb` one block early and one `jmp`+pad of the loop entry
0x6D4C0 | - | NONMATCHING | 79 | ~690 | NOT APPLIED: `CLobbyClient *lobby = &g_netSession.m_lobby` in the Joined block gives the game's `mov ecx; push` order and its split load / or / store; with both arms storing +0x13A8 before m_done and the first arm through the global itself 77, right instructions but the wrong arm holds the shared tail. The rotation of EAX / ECX / EDX starts at +0x27F (one more temporary in the game before it); insensitive to the block layout (7 layouts) and to 270 forms of the two tests and stores above it
0x1BB6B0 | - | NONMATCHING | 49 | 52 | typed / char rows chosen independently for the two loops: none below 49; the second loop is entered by `jmp` in ours
0x73CE0 | - | NONMATCHING | 37 | 80 | index order of the block take: parameter order of the sprite helper, list / heap locals, layer pointer passed in, dict by reference: all 37. Bar tail: 12 forms 37; a volatile read of the gain 31 (not applied)
0xB4770 | - | NONMATCHING | 36 | 15 | caption re-read or copied through a helper 36-81; the texture as a volatile local 53-55
0xFA840 | - | NONMATCHING | 88 | 150 | q[4] / q[5] store forms (per field, CVec2, reference, setter) before or between the midpoints: 101 at best
0x8BFF0 | - | NONMATCHING | 33 | 97 | store orders at the FormatTime and Min spots; the game loads the text pointer before the cell address
0x1B6E10 | - | NONMATCHING | 22 | ~130 | NOT APPLIED: a volatile re-read of `id` before Func_1B80C0 gives 12; left there: the `hello` byte load before the ack store
0x7C060 | - | NONMATCHING | 15 | 90 | five bodies of an inlined Prev member (always-true pointer tests too) x per-arm / shared pointer x selection read: 20 at best
0x1BEF30 | - | NONMATCHING | 17 | 10 | the untried `unsigned count` (and `unsigned size`) signature, header included: 17. Lead closed
0x1B5E70 | - | NONMATCHING | 6 | ~700 | sweep + statement orders
0x101790 | - | NONMATCHING | 7 | ~60 | dead tests, AssignRef / volatile sweep
0x102610 | - | NONMATCHING | 6 | 50 | copy loop forms + sweep
0x103950 | - | NONMATCHING | 11 | 5 | accessors 11, pad first 25 (only c2.z's XMM pair is exchanged)
0x80BD0 | - | NONMATCHING | 16 | ~30 | flag / phase stores scheduled behind the widget stores; expanded / reference / volatile stores 16
0x82010 / 0x828F0 | - | NONMATCHING | 17 / 17 | 79 / 98 | single edits, none better
Diffs read only: 0xB4930 42 (two failure heads), 0x837F0 82 (order of the first table / column stores), 0x73490 106, 0x1B2F90 36,
0x84570 4, 0x6A130 8, 0x103150 28, 0x1B33A0 10, 0x85F70 17.
Not attempted: 0xFAE00 210. 0x759F0 is i7o's.

RULES
1. A byte flag that the game keeps in BL and stores AFTER the loads of later call arguments: the arguments were loaded first.
   Plain locals are moved past the store by VC; volatile reads (MATCH_VOLATILE) into locals keep the place (0x1BEA60).
2. Fields of a message header filled by an inline helper that takes the typed header pointer get another store schedule
   than the same stores written in the body (0xFD830 6 -> 0; 120 orders written in the body stayed at 10 or more).
3. The game pushes a call's arguments inside each arm while ours hoists the pushes above the branch: there is ONE call
   after an if / else that sets the value; VC copies the call into both arms itself (0xFDBA0 37 -> 2).
4. The first of several reads of one global sits in ECX instead of EDX: the global in a named local for that first
   call only (0xFDBA0 2 -> 0).
5. A long run of identical resets whose store order changes at certain elements is several `for` loops that VC unrolls,
   not explicit calls and not one loop (0xFBF50 42 -> 15 with 2 / 8 / 10).
6. `mov ecx,this; push arg` where a twin block has `push arg; mov ecx,this`: the object is addressed through a pointer
   local in that block, which also splits a following `or [mem],1` into load / or / store (0x6D4C0; seen in scratch only).

BEHAVIOUR
No behaviour difference between the old and the new drafts of the four changed functions; no behaviour bug found.
Port-unsafe forms: none.

CHECKS
Audits: convscan over all 32 functions: no callee whose convention matters differs. ptrescape, xmmclobber and xmmkeep ran for
one TU only (online_003), not for the whole list. foldaudit: no hit in my files.
switchcheck, argroles, constset, storec on the four changed functions: no row.
Harness re-runs: online_009 11/11, net_010 1/2, net_013 7/7, netsession 24/24, statkeys 2/2, online_010 6/7, flow_019 8/9;
0 lost. No other TU's harness includes a changed file.
Link: see LINK.

LINK
relink.py i7s on build/ltcgfull_i6 with the four changed objects: 3881 -> 3882.
Gained 0xFD830 and 0x1BEA60. 0xFDBA0 does not match in the link: 76 -> 44 (there the constant 4 sits in ECX and is formed
late, the game keeps it in ESI from the start). 0xFBF50 scores 15 there as in the harness.
Listed as lost: 0x1314D0 (physics_002.cpp, PartMeshRefit). Not from this batch: i7a, i7w, i7v_a and i6x_b relinks list it
too; its annotation has i7p's new parameter order, the snapshot's object the old one, so the symbol is not found
(tuscore: 0 symbols). i7p's own relink, which replaced that object, does not list it.

FILES
src/cg1/online/online_009.cpp, src/net/net_010.cpp, src/net/net_013.cpp, src/net/netsession.cpp,
src/cg1/online/online_010.cpp (comment only), harness/online/statkeys.drv.cpp (comment only)

MERGE ITEMS
None. Observation: ApplyPendingProfile's two ints are the halves of a 64-bit track id (loadscreen.cpp passes them so);
typing the pair CgsID was neutral in 0xFDBA0.
