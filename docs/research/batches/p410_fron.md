Batch p410_fron report

va | size | status | attempts | note
0x000A01F0 | 0x3bb | NONMATCHING | 7 | COnlineScreen3ABF34::Func_A01F0. 24/36 harness-line match region identical except the id-8 entry: game stores enabled via `sete cl` reusing the flags of the connected test; ours folds it to a constant 0 store (global re-read, local bool/int/uchar, offline flag, enabled-first all tried). Roster queries, other entries, Setup call (pushed float immediates), panel all match.
0x00093B60 | 0x3da | NONMATCHING | 4 | COnlineScreen3ABF94::PollDialog10 (new name, state 0xA). Frame (0x24), prompt block, Poll tail and page-key arms match; roster-name loop: game is top-tested (two back edges), ours is rotated and hoists lea esi,[ebp+4]; shifts later jumps.
0x000E4E10 | 0x3bc | not-attempted | 0 | FeFindRowSource: tool-call budget used up on the other three.
0x000A07F0 | 0x3e3 | NONMATCHING | 7 | COnlineScreen3ABF34::UpdateNormalPageMode (was labelled CB3OnlineLobbyPage::...). Whole switch + jump table matches; two diffs: 0x3C-byte scratch at esp+0x10 vs game esp+0xC (game keeps 4 spare bytes above), and case 6 (kick prompt) load order before `cmp al,1`.

TU progress (progress.py): C_vt_003ABF34 24/37 (was 24/35 matched), C_vt_003ABF94 20/28 (was 20/27); no regression.

New matching rules
- Two same-lifetime locals of different structs (lobby GetGameInfo 0x3C + GetGameParams 0x28) share one slot in the game: use a union declared first in the function; separate locals give 0x68 frame instead of 0x40. A union of exactly 0x3C still leaves a 4-byte gap at the bottom (game's at the top): unsolved.
- Frame size lesson (0x93B60): the game's `char buf[0x10]` used with strncpy(...,0x10) was a 0x20 array (frame 0x24 matched only with buffer[0x20]).
- `item->enabled = !flag` inside `if (flag)` is folded to a store of 0 for every local/global/type form tried; the game kept `sete cl` from the shared test flags (unsolved, 0xA01F0).
- Loop `for(;;){name=f(); if(!name) break; ...}`, `while((name=f())!=0)` and a goto loop all compile to the same rotated loop; the game's un-rotated top-tested loop is unsolved (0x93B60).

Split corrections
- none (all four addresses lie in the ranges of their TUs). 0xA07F0 ends at 0xA0BD3 (jump table follows at 0xA0BD4), 0xE4E10 ends at 0xE51CC per ctxpack.

Merge items for header owners (all pure additions)
- include/cg1/buddyclient.h: `const char *BuddyApiNameAt(BuddyApiRefT *ref, int index);  // 0x211270` (placeholder name, tail-jumps to 0x21E2D0).
- include/frontend/online/screens_C_vt_003ABF34.h: `void UpdateNormalPageMode();  // 0xA07F0`.
- include/frontend/online/screens_C_vt_003ABF94.h: `void PollDialog10();  // 0x93B60`.
- harness: removed the Func_A01F0 stand-in from harness/frontend/online/C_vt_003ABF34.stubs.cpp (now defined in src); new stand-in files harness/frontend/online/C_vt_003ABF34.a01f0.cpp and C_vt_003ABF34.a07f0.cpp; BuddyApiNameAt stand-in added to C_vt_003ABF94.buddy.cpp; drivers call the new functions (ONL_SETUP_F0EA0 defined in the ABF34 driver).
- src/frontend/online/C_vt_003ABF34.cpp: new includes frontend/felist.h and net/fesprites.h; local externs g_fe_4A2FD8, g_fe_554954, g_fe_56EB58/56EB20/56EBB8 and statics s_popupSize (0x4054E0 = 48,192) / s_popupAnchor (0x4054E8 = 544,176).

Proposed config/symbols.csv rows
0x00211270,BuddyApiNameAt,func,cdecl,likely,p410_fron,name of roster/ignore entry i (ref+8 list); 0 past the end; tail-jmp 0x21E2D0
0x00093B60,COnlineScreen3ABF94::PollDialog10,func,stdcall,likely,p410_fron,state 0xA: typed-name match + prompt + page keys (this on stack ret 4)
0x0056EB58,g_fe_56EB58,data,,likely,p410_fron,float runtime-set: pop-up menu width (A01F0)
0x0056EB20,g_fe_56EB20,data,,likely,p410_fron,float runtime-set: pop-up menu y (A01F0)
0x0056EBB8,g_fe_56EBB8,data,,likely,p410_fron,float runtime-set: pop-up menu x (A01F0)
0x004054E0,s_popupSize,data,,likely,p410_fron,CVec2 (48,192) pop-up panel size
0x004054E8,s_popupAnchor,data,,likely,p410_fron,CVec2 (544,176) pop-up panel anchor
0x004A2FD8,g_fe_4A2FD8,data,,likely,p410_fron,CVec2 (0,0) pivot

Context pack gaps
- The pack named the 0xA07F0 class "CB3OnlineLobbyPage" and 0x9FC20 "UpdateKeyboard"; in src they are COnlineScreen3ABF34 and ShowRows (a stand-in exists under that name).
- 0xA01F0 already had a harness stand-in in stubs.cpp (not listed as such in the pack); it had to be removed before defining the real body.
- Callee 0x211270 had no decl/name; 0x1BC640/0x1BC3A0 had no stand-in for this TU (added).
- The pack listed 0x93B60 without a name or a header declaration.
