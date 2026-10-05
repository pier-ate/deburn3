Batch p334_fron report

va | size | status | attempts | note
0x000615D0 | 0x1f4 | NONMATCHING | 4 | Func_615D0 (loadscreen). Structure and frame (0x44, struct {UTF16 empty[0x1E]; ptr}) match; orig keeps EBP (pushed at entry) for the format string and EDX for the lobby state, ours pushes ebx/edi and shrink-wraps ebp into the racer loop. Tried: fmt local per arm / hoisted / direct m_04, two WStrFormat calls.
0x000942B0 | 0x1f5 | MATCH | 2 | COnlineScreen3ABF94::PollMarkPrompt. The fail prompt (CCC90 + FeSetPrompt(2,..)) must be written twice: once inside the `if (!ready)` arm after the error test, once after it (like PollUninvitePrompt); a single shared copy gives the other `mov ecx`/`xor al` order.
0x0009C910 | 0x1f7 | NONMATCHING | 7 | OnlineListGameCb (ABE7C). Only the scheduling of the (i,j) pair stores and the `players` load differs. Registers, switch, strncpy order match.
0x000938C0 | 0x227 | NONMATCHING | 2 | COnlineScreen3ABF94::PollPageInput. Block layout only, same as COnlineScreen3ABE14::State1 (0xAFF30): orig lays out Right arm, hit arm, shared Play tail, then Up arm (jumps back to Play).

Counts: 1 MATCH / 4 attempted / 4 assigned.
TU progress: ABF94 18/22, ABE7C 8/10, loadscreen 34/39 (no previously matching function regressed).

New matching rules
- Two exits that end in the same inlined FeSetPrompt: when the game has `mov ecx,widget; xor al,al` order (not `xor al,al; mov ecx`), write the failing prompt in each of the two paths (inner arm with its own `return`), not once as a shared tail (0x942B0 MATCH).
- A 64-bit CgsID whose two dwords come from two non-adjacent stack params is built in a union {CgsID q; struct {int lo, hi;}} : the call pushes the registers directly (no shift/or), and the member store is two 32-bit stores from the registers with one count load (0x9C910).
- A pointer result read once (`int *info = LobbyApiGetInfo(...); int fles = info[9];`) vs `*(int *)((char*)call() + 0x24)` changed which of EAX/EDX/ECX holds the value (73 -> 49 diff lines); reusing a param as the difference (`value = fles - value`) took it to 34.
- A param modified in the callee (flags |= 0x10) arrives as a dword (`mov [esp+N],eax`); declare it `int`, not `unsigned char`, and store `(unsigned char)flags`.

Split corrections: none.

Merge items (header owners; only additions made)
- include/frontend/online/screens_C_vt_003ABE7C.h: added struct SOnlineListEntry1 (+CheckSize) and OnlineListGameCb declaration (LobbyGameListCb layout in cg1/lobbyclient.h, 15 cdecl params, user = screen; the screen's table is at +0x15E8, count +0x1B08, byte +0x1B14 = dirty).
- include/frontend/online/screens_C_vt_003ABF94.h: added COnlineScreen3ABF94::PollMarkPrompt (0x942B0) and PollPageInput (0x938C0), both `this` on the stack, ret 4.
- include/frontend/loadscreen.h: added Func_615D0(CLoadScreenBlock *) (block=ESI).
- Harness: harness/frontend/online/C_vt_003ABF94.input.cpp now includes the real src/game/game_001.cpp + game_002.cpp (instead of the ABF9C stand-ins) and defines g_timeNow / CPad::IsComboHeld; new harness/frontend/online/C_vt_003ABF94.pages.cpp (page selectors, CF2E0, PlayKb*); buddy.cpp gained BuddyApiNamedRequest, BuddyRosterSetMark, BuddyF0Callback; new harness/frontend/online/C_vt_003ABE7C.list.cpp and C_vt_003ABE7C.strncpy.nogl.cpp. src/frontend/online/C_vt_003ABF94.cpp now includes core/conv.h.

Proposed config/symbols.csv rows (check they are not already present)
0x000615D0,Func_615D0,func,custom(esi=block),low,p334_fron,load screen layout for the lobby outcome (texts by g_73B8A8)
0x000942B0,COnlineScreen3ABF94::PollMarkPrompt,func,stdcall(this on stack),medium,p334_fron,named-request confirm prompt poll
0x000938C0,COnlineScreen3ABF94::PollPageInput,func,stdcall(this on stack),medium,p334_fron,page list pad/menu navigation
0x0009C910,OnlineListGameCb,func,cdecl,medium,p334_fron,LobbyGameListCb: appends a lobby game to the friends screen table

Context pack gaps
- 0x9C910 pack said "no direct callers"; the callback registration is in Ghidra's output at 0x9C360 (FUN_001bb040(.., 9, 0x3c, FUN_0009c910, screen)) and the matching typedef LobbyGameListCb is in include/cg1/lobbyclient.h; the pack could list address-taken references (xref data) and typedefs with matching arg counts.
- For 0x938C0 the pack did not point out that sibling COnlineScreen3ABE14::State1 (0xAFF30) is the same code shape (same layout NONMATCHING).
- Stand-ins for CInput::GetPads/MenuRight/MenuPressed12/13, page selectors and CgsID/lobby callees had to be found by grep across other TUs' harness dirs.
