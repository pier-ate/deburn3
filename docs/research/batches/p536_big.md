p536_big report

va | size | status | attempts | note
0x0008E0C0 | 0x7e7 (extent 0x8e0c0-0x8e8a7) | NONMATCHING | 8 | COnlineScreen3AC02C::Slot0 written in src/frontend/online/eatos.cpp (before Func_8E8D0). With the false start 0x8E800 removed the harness compares the whole body: every instruction agrees except the two Func_D5DA0(flags, b, 3) calls in the list-move arm (game: mov eax,[0x550CC0]; mov ecx,[0x550CC4]; or eax,4; push ecx; push eax. ours: [+0x14] loaded into EAX first, pushed before the or) and the 2-byte jump displacements that follow (5-byte mov eax,[abs] vs 6-byte mov ecx,[abs]). Tried: direct args via casts, f0/f1 locals in both declaration orders, f0|4 folded into the local, int pointer d[0]/d[1].
0x001BCA20 | 0x679 | not attempted by me (pre-existing draft) | 0 | src/cg1/online/C_vt_003AC6F8.cpp already holds a full 102-case body under #if defined(B3_MVP) with a DISABLED-FUNCTION note (harness MATCH, but enabling it makes the matching LobbyGameCallback 0x1BAF10 differ: LTCG treats the real body as memory-free and moves 0x1BAF10's stores above the call; cause unknown, esc43). I cross-checked 71 of its case values against the original's compare chains (all agree; my generator missed the other 31 chains, not verified). I did not re-enable it (it would cost 0x1BAF10), and did not re-measure it.

Build state: python tools/progress.py eatos -> 11/16 matched (same 11 as before, no regression). C_vt_003AC6F8 TU untouched.

New matching rules
- (p536) A function whose `jmp [reg*4+table]` is compared against a register (`mov edi,3 / cmp eax,edi / ja`) is fine, but the harness window stops at the first indirect jmp when the table lies beyond (next known start + 0x40): a false start inside the function (here 0x8E800) hides the whole body. Remove it from config/function_starts_vtable_agent.csv before judging "differs" (the diff then showed Slot0 almost entirely equal).
- (p536) `xor ecx,ecx; mov cl,[x]; push ecx` for a bool member passed to a bool parameter = pass the bool lvalue directly (`SetSeparatorOn(4, ((bool *)acc)[0xD2])`); `char != 0`, an (int) cast or an int local all give movzx or test/setne.
- (p536) Template for account-form style screens: C_vt_003ABFAC.cpp Slot0 (keyboard state, Poll/prompt state, lobby-status switch with ErrorTextId) transfers almost line for line; stand-ins copied from harness/frontend/online/C_vt_003ABFAC.slot0.cpp + C_vt_003ABE74.slot0.cpp into harness/frontend/online/eatos.slot0.cpp.

Split corrections
- config/function_starts_vtable_agent.csv: remove 0x0008E800 (inside Slot0 0x8E0C0-0x8E8A7). Already removed in this tree (one line); please keep it removed.

Merge items for header owners
- none (an SetSeparatorOn(int,int) overload was tried and reverted; include/ is unchanged).
- harness: removed the empty COnlineScreen3AC02C::Slot0() stand-in from harness/frontend/online/eatos.drv.cpp, added ONL_POLL, ONL_CCC90, ONL_ERRORTEXT, ONL_REL_AB558 defines there, and new harness/frontend/online/eatos.slot0.cpp.

Proposed config/symbols.csv rows
(none; 0x8E0C0 and 0x1BCA20 are already named)

Context pack corrections
- The pack listed 0x1BCA20 as "unattempted" although src already has a disabled full draft (marker DISABLED-FUNCTION, #if B3_MVP); ctxpack should note that.
- Its xbedis excerpt for 0x1BCA20 is truncated at 0x1BCB10; the other chains need `xbedis ... 440`.
- Slot0's pack already warned about the false start 0x8E800 but did not say it truncates the harness window at the jump table.
