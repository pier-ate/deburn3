j1s (Opus): shared panel drawing, menu screens, networking, EA's online SDK
STATUS: done. My folders (screens, flow, net, online, cg1 online/fs/string, eaonline): 1231 -> 1236 of 1301 match, 0 lost.

va | size (insns) | status | before -> now | attempts | note
0x21E8C0 | BuddyClientXboxFriends    | MATCH       | 180 -> 0  | 27   | pEvents[i].x at every use, no pointer local
0x225FD0 | BuddyXboxDiff             | MATCH       | 237 -> 0  | 69   | search / event store / flush as __forceinline helpers
0x2205E0 | BuddyUtf8ToAnsi           | MATCH       | 103 -> 0  | 23   | table walk as a __forceinline helper; iOut, iIn set after iDstLen--
0x220B90 | BuddySockSend             | MATCH       | 101 -> 0  | ~15  | the parameters themselves are changed, no locals
0x21F3A0 | BuddyClientDropRec        | MATCH       | 97 -> 0   | ~5   | iResult = 0 only when a flag was cleared (behaviour bug)
0x214520 | TagFieldGetTime           | NONMATCHING | 133 -> 3  | 62   | left: sub eax,1900 (game) / add eax,-1900
0x213EC0 | TagFieldGetListItem       | NONMATCHING | 150 -> 3  | ~230 | left: one back jump, jmp (game) / jne
0x214040 | TagFieldGetString         | NONMATCHING | 88 -> 9   | 82   | left: iLength in EDX, pushed after the lea (one call)
0x220460 | BuddyClientInviteReply    | NONMATCHING | 64 -> 16  | 29   | left: eax = -3 set before the range test in the game
0x220C70 | BuddySockRecv             | NONMATCHING | 138 -> 24 | ~50  | left: pop edi/esi inside each return path in the game
0x2147A0 | SocketLookupNew           | NONMATCHING | 45 -> 25  | 69   | left: auZero[1] re-read from its slot for the last argument
0x2125F0 | BuddyApiRequestEx         | NONMATCHING | 130 -> 46 | ~85  | left: arm order of the first test
0x222450 | EaCacheUpdate             | NONMATCHING | 206 -> 78 | ~210 | four behaviour bugs fixed; left: register rotation, pCache load
0xFAE00  | DrawFePanelEx (501)       | NONMATCHING | 210 -> 54 | ~2,000 | the same 54 in the link; left: W*C computed twice in one operand
                                                                        order before the style test, one swapped add in the top line
0xFA840  | DrawFePanel               | NONMATCHING | 88 -> 88  | ~980 | the 0xFAE00 forms make it worse (118); climb: nothing better kept
0x21CB70 78 (29 forms), 0x2255E0 46 (37), 0x213770 73 (18), 0x214A30 73 (48), 0x210BB0 / 0x21ACA0 / 0x21A3C0 / 0x212450 /
0x226E70 / 0x212B00: diffs read only, no new form (0x21CB70, 0x2255E0, 0x213770, 0x214A30: no form better). Unchanged.
Read only, no form tried: 0x6D4C0, 0x8BFF0, 0x1BEF30, 0x80BD0, 0x7C060, 0xFBF50, 0x1B33A0, 0x6A130, 0x101790, 0x102610,
0x1B5E70, 0x84570, 0x85F70, 0x82010.
Not attempted: 0x8C920, 0x73CE0, 0x1B6E10; 0x8BFF0's link gap (86 vs 33) was not looked into. The remaining EA functions:
0x224400 4, 0x219020 9, 0x21C440 9, 0x2234B0 18, 0x220550 20, 0x223240 41, 0x2141D0 42 (diff read), 0x21C750 43, 0x219F10 48,
0x21B860 51, 0x214AB0 136, 0x21CCF0 227, 0x226B90 249, 0x2190E0 266, 0x222AE0 366, 0x2142B0 370, 0x21F630 398, 0x219570 404,
0x213280 423.

LINK
relink j1s on build/ltcgfull_i8 with net_004_panelex replaced: 3906 -> 3906, 0 gained, 0 lost. 0xFAE00 210 -> 54 there too;
SetupPanelEx 0xFAD30 / SetupPanel 0xFA780 stay 0, DrawFePanel 0xFA840 stays 88. (eaonline is not part of the link.)

BEHAVIOUR BUGS FIXED (all in src/eaonline)
1. BuddyClientDropRec 0x21F3A0 returned 0 when the record had none of the list flags; the game returns -2.
2. EaCacheUpdate 0x222450: the query's "NAME" field is the entry's index (game: push i), ours always sent 0, so an answer
   was matched to entry 0 first.
3. EaCacheUpdate: the pending-name callback gets the result's key (lea of oResult), ours passed the text buffer.
4. EaCacheUpdate: EaDnsResultT.iStatus is at +0x24 as its comment says; the filler array was one int too long (+0x28), so the
   status was read past the record the resolver fills.
5. EaCacheUpdate: iLen is set once, before the poll loop; ours reset it after each answer.

RULES (for docs/research/ltcg-matching.md; the coordinator decides)
1. EA SDK (/Ob1, no /GL): the functions that look "register-permuted" are mostly several small helpers expanded inline. Write
   them `static __forceinline` (a plain __inline stays out of line at the second call) and let the helper's own parameters be
   the cursors. 0x225FD0 237 -> 0, 0x2205E0 103 -> 0, 0x220C70 138 -> 24, 0x222450, 0x213EC0. Signs: a `cmp eax,-1` right after a
   search loop whose exhausted path jumps past it (an index-of helper returning -1), and two copies of one struct on the
   frame (an inlined helper's by-value local per call).
2. A single running pointer at &p[i].middleField with `lea r,[esi-0x14]` for the first member = the source indexes p[i].x at
   every use. A `T *pEv = &p[i]` local keeps the pointer at the struct's start. 0x21E8C0 180 -> 0.
3. Use the parameters as variables (0x220B90 101 -> 0) where the game reuses their slots; a copy loop with its own cursor
   (`pIn = pItem`) where the game has `mov eax,ecx` in front of the loop (0x214040 41 -> 9).
4. One `if (c == '%' && p[1] == c) .. else if (c == '%' && ..) .. else` chain keeps c in its register; nested ifs let VC put the
   constant '%' in and emit a separate copy of the last arm (0x214040 88 -> 41, 0x213EC0 112 -> 59).
5. A second, redundant test the game really has: read the memory again (`*pStr > '9'`) in the second one; two tests of one
   local are folded (0x214520 88 -> 3). memset for a run of zero stores through EAX instead of a chained `= 0`, which
   takes a callee-saved zero register for the whole function (0x214520 133 -> 88, 0x2147A0 45 -> 25).
6. `do { c = *p; } while (c != a && c >= b && c != d && ++p);` gives an unrotated walk (0x213EC0 59 -> 3).
7. A result variable the game keeps in a stack slot is not assigned on every path (0x21F3A0): check the return value first.
8. i1p's by-value accessor rule holds for CVec2 (0xFAE00 210 -> 54): GX(v) / GY(v) by value, corners through Set(x, y) in plain
   order, and the whole corner set in both arms of a flag test (VC moves the common x out).
9. `((a - b) & 0xFF) >= 60u` gives the game's 32-bit subtraction with zero-extended bytes; an (unsigned char) cast gives byte
   arithmetic (0x222450).

SPLIT CORRECTIONS: none.   SYMBOLS: none.
MERGE ITEMS: none (no shared header changed; all new helpers are file-local statics).
NO port-unsafe code added (no __asm, no MATCH_VOLATILE). `++pItem` in a condition and the re-read of *pStr are plain C.

FILES CHANGED
src/eaonline/buddyclient.cpp, buddyapi.cpp, buddyxbox.cpp, eaonline_221e80.cpp, tagfield.cpp, dirtynetxbox.cpp;
src/net/net_004_panelex.cpp. No harness/ or include/ file.

CHECKS
progress.py --force --no-map on all seven files; base comparison over my folders: only the 14 functions above changed, none
worse. storec, constset: 0 rows on the changed functions; switchcheck SAME on buddyclient / buddyapi; argroles: no crossed
argument on the changed functions (it could pair call sites in only one of the five functions I gave it, so it says little
about the EA ones); annbind clean; gate j1s: 0 errors, 0 warnings.
Scratch: build/agent_j1s/ (scripts only), relink output deleted.
