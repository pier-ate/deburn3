esc69_setitem report

Summary: SetItem 0xEF600's float parameter is now in XMM5, as in the game. The cause was in the callee body:
one SetupText call site where the game has two. SetItemOn 0xF0CB0 and SetSeparatorOn 0xF0CF0 have the game's
convention in the final link: two out-of-line names had been aliased or forwarded. In the final link, all
13 SetItem neighbours went from differs to masked-equal. CFeTexDict::Alloc 0x1C6850 went from 31 to 2 lines,
in the harness and in the final link. No MATCH was lost. About 130 tool calls. The remaining esc65 culprits
(0xCCC90, 0xB9620, 0xCBE40, 0x15F10, 0xC9240) were not attempted.

va | size | status | attempts | note
0xEF600 C_vt_003AB4C8::SetItem | 0x660 | NONMATCHING (draft, B3_FINAL_DRAFTS) | 4 sublink variants | Caller-visible entry = game (x XMM5). CAUSE: the draft built anchor(x,y) once and made one SetupText call, choosing only the size pointer by `type == 6`. The game has two arms, each with its own pivot/anchor and its own call. With one call, xr = x+5 took XMM5 and x XMM6. FIX: two arms (pivot declared before anchor: the game's store order and slots). Body also moved toward the game: the game's cmp-chain on the type (1/2, 3, 4, 5, 6, 7, 8) with separate 7 and 8 blocks, layer+4/+3/+2 computed up front, m_10 re-read for the item buffer (sublink score 885 -> 803). LEFT: frame 0x50 vs 0x40 (the game shares slots: pivX with uv1.y, the layer+4 temp with size.y; the 7/8 blocks look like one inline helper expanded twice, with Find("volumebar") evaluated inside the SetImage argument list; a lead, not tried); `text` in ESI in the game but in the value slot here; IntToWStr 0x1B2EF0 called with 3 pushes (game: buf=EAX, 2 pushes; a callee-convention issue).
0xF0CB0 C_vt_003AB4C8::SetItemOn | 0x31 | MATCH (harness), masked-equal (final link; was differs) | 2 | CAUSE: defined (int,bool), called as (int,int) by eatos/C_vt_003ABECC -> finallink aliased the int name to the bool definition (finallink_esc68 aliases.csv row 43), so the target kept plain thiscall (esc68 rule). It also called the out-of-line SetItem(int,bool,float) forwarder (finallink_esc68 0x1B49F0) instead of 0xEF600. FIX: the game's SetItemOn(int item, int on) (0x85138 pushes `movsx eax,al`; the body passes the dword on unchanged) is the only out-of-line form, and the bool form is a __forceinline forwarder in the header. Harness: matches only with the game's call shape `SetItemOn(item, 0)` (0x7AC02 push 0); with a bool variable (movzx/push) it lost the dead `push ecx` pad.
0xF0CF0 C_vt_003AB4C8::SetSeparatorOn | 0x3E | MATCH (harness), masked-equal (final link; was differs) | 1 | Calls SetItem(item, off, ..) with its int directly (the `*(bool *)&off` hack is gone).
0x1C6850 CFeTexDict::Alloc | 0x64 | NONMATCHING, 2 lines (was 31), the same 2 in finallink_esc69 | 21 variants | An inline helper `FeMoveBlock(list)` with an early `return 0` gives the game's empty-heap-first layout and its three tail copies. `if (!used) b->next = used; else { b->next = used; used->prev = b; }` gives its two link tails (a hoisted store: 16; `b->next = 0`: 25; `if (used)` first: 11). LEFT: SIB order of the two entry loads ([edx+eax+4], game [eax+edx+4]), unchanged by int address arithmetic, a layers local, (m_layers+layer), a helper taking (layer, layers) or (heap, list), and CONV_STACK last or absent. Applied (render2d_006.cpp; annotation updated).
0xCCC90, 0xB9620, 0xCBE40, 0x15F10, 0xC9240 | - | not attempted | 0 | out of budget.

Final link (fresh, build/finallink_esc69, --data-at-orig --data-redirect --blob-libs)
- link 1 (SetItem + overload fix) vs finallink_esc68, per function (build/agent_esc68/fdcmp.py): 16 better,
  2 worse. Better: 0xF0CB0, 0xF0CF0, 0x79880, 0x79A00, 0x79B20, 0x7AB90, 0x8D020, 0x8D330, 0x8D490, 0x8D590,
  0xB2B90, 0xB2E50, 0xAB750 (draft) all differs -> masked-equal; 0x25FD0 and 0x10ED30 -> identical;
  0x1B2C60 -> masked-equal (esc68's MATCH, first re-measure). Worse: 0xBD850 C_vt_003AB4E0::Update and
  0x131780 PartProbeExtents, both from p585_lit's literal-operand commit that landed between the links
  (0xBD850's diff is its g_k3A7F34 load).
- link 2 (+ Alloc) vs link 1: 9 better, 0 worse (0x24DF0, 0x2B4C0, 0x2DB60, 0x56B30, 0x60120, 0xBDA90,
  0x1371A0, 0x194400, 0x194430; other agents' commits are mixed in). Alloc itself: the 2 SIB lines only.
  The first retry of link 2 failed on a transient C1083 temp-file race; the rerun went through.

New matching rules (in docs/research/final-link.md "esc69" and docs/RULES.md)
1. One out-of-line name per function. An overload pair for one game function (bool/int) must be one real
   definition with the game's types plus `__forceinline` in-class forwarders. Two out-of-line names become
   either a src-other-name alias, whose target keeps its declared convention, or a separate forwarder
   function that callers call instead of the real one.
2. A float parameter one XMM too high for every caller = a callee-body cause. Look for a call site the game
   has twice (one per arm) that the draft merged: x's extra uses keep it in the lower register (SetItem).
3. A layout with the null/empty path first and the tail copied 3x = an inline helper with an early
   `return 0`, expanded into the function (Alloc). A store written in both arms of `if (!x) {..} else {..}`
   stays in the arms instead of being hoisted.
4. (harness) A dead `push ecx` pad in a function that calls an aligned-mode callee can depend on the driver's
   call shape. Copy the original call site exactly (0xF0CB0: `push 0` matches, a bool variable does not).
Tool: build/agent_esc69/sl.py is a private ebxhunt-style LTCG sublink: one TU recompiled with
-DB3_FINAL_DRAFTS against a snapshot of the finallink objects, ~15 s per try, and it diffs the target and its
callers against the original. It is useful for final-link drafts that are not harness-visible.

TU counts (progress.py; none dropped)
TU                                  before  after
frontend/widgets/C_vt_003AB4C8       7/12    7/12   (0xF0CB0 lost in between with a bool driver arg; restored by the push-0 call)
cg1/render2d/render2d_006           15/35   15/35
frontend/online/C_vt_003ABE34        6/14    6/14
frontend/online/C_vt_003ABE54        3/10    3/10
frontend/online/C_vt_003AC0B8        1/3     1/3
frontend/online/eatos               12/17   12/17
frontend/online/C_vt_003ABECC, frontend/screens/* (C_vt_003AC0D0, C_vt_003AC0F8, C_vt_003ABF1C, screens_014/022/024, ...):
  all 207 frontend TUs compared per function (build/agent_esc69/before_frontend.json vs after1/after2*):
  no change except the 0xF0CB0 round-trip above.
Other TUs rebuilt for the header change: boottask 18/20, worldtime 13/18, audio_020 36/45, players 1/5,
C_vt_003AC6F8 90/95, C_vt_003AC03C 4/5, eventrecords 5/10, gameobj 44/53 (= esc68), net_013 3/7, net_014 11/14,
C_vt_003ABE64 0/1, online_002 1/1, statkeys 1/2, profile_002 11/19. Whole tree: 2615 matched (morning summary 2614).

Split corrections: none.
Proposed config/symbols.csv rows: none (no new addresses).

Merge items
- The other src-other-name aliases listed in esc68 (KeyLookup, Func_1318F0, Func_109560, DvdFTell, ...)
  should get the same check. Overload pairs (bool/int) are a second source of them: grep headers for two
  declarations of one game address.
- SetItem 0xEF600 body: try the 7/8 blocks as one file-scope inline helper (pos/pivot/uv0/uv1 locals inside,
  Find in the argument list), expanded twice. That should give the game's slot sharing and frame 0x40.
- IntToWStr 0x1B2EF0: the game passes buf in EAX (2 pushes); our build pushes 3. Check its convention.

Files changed:
include/frontend/C_vt_003AB4C8.h
src/frontend/widgets/C_vt_003AB4C8.cpp
src/cg1/render2d/render2d_006.cpp
harness/frontend/widgets/C_vt_003AB4C8.drv.cpp
harness/frontend/online/C_vt_003ABECC.drv.cpp
harness/frontend/online/eatos.drv.cpp
harness/frontend/online/eatos.8e8d0.cpp
harness/frontend/screens/C_vt_003AC0D0.drv.cpp
harness/frontend/screens/screens_022.drv.cpp
harness/frontend/screens/screen_standins.h
docs/research/final-link.md
docs/RULES.md
