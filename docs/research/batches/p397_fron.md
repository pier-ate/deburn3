Report p397_fron (4 assigned: 0x92EA0, 0x92B30, 0xA30D0, 0x93F40)

va         | size  | status         | attempts | note
0x00092EA0 | 0x30c | MATCH          | 6 | PollRosterList (this=EBX). The two GetPads loops each need their OWN `CPad *pads[4]` in a bare block scope, and `char name[16]` at function scope: with one shared pads array / name[0x14] the frame slots (name esp+8, pads esp+0x18) came out swapped or the frame was 0x1c/0x2c instead of 0x24. The C_vt_003AB560::Release stand-in needs an address-taken PFN member pin to keep this=ECX.
0x00092B30 | 0x33b | NONMATCHING    | 6 | PollNameEntry (this=EAX). Left: (1) block layout: the game keeps the EARLIER `call CloseBusyDialog` copy right after the AddBuddy arm (state-7 len test jumps back to it) and the shared FeSetPrompt(2) tail LAST; ours is the reverse (esc33 class; a goto label in the else-arm did not move it); (2) `test eax,eax` after _stricmp where ours has `cmp eax,ebx` (the direct `if (_stricmp(..)==0)` gives test but then m_state is stored before the call). AddBuddy arm order fixed (r==0 prompt first, else EnterBrowse).
0x000A30D0 | 0x34d | not-attempted  | 0 | Prompt-hint refresh of COnlineScreen3ABF34 (this on stack, ret 4; callers 0x9EC08, 0x9F4AA). Needs about 5 new stand-ins in the ABF34 harness (Func_EDC70: 3 stack args + XMM2; SetItemDisabled EAX/ECX/EDX; RefreshItem XMM5 + 2 stack; m_w0D80 virtual Release; GetGameInfo and IsGameOwner exist) and the tool budget ran out; adding the src function without them would zero the TU in progress.py. Decode notes below.
0x00093F40 | 0x35b | NONMATCHING    | 4 | PollBuddyPrompt (this on stack, ret 4; jump table of 5 on this+0xF0 = sub state). Everything identical (slots, switch, chains) except the no-request else arm: the game does `mov eax,[esp+0x1c]` (dword load of the bool slot IsPending wrote) then `test eax,eax`; ours constant-folds the false flag. Dword-aliased forms (int cast, union, int slot) move the three flag slots (game 0x17/0x16/0x1c) so were rejected. The listed size 0x370 is too long: code ends 0x9429B, table 0x9429C-0x942AF.

Counts: 1 MATCH / 2 NONMATCHING / 1 not-attempted of 4 assigned. progress.py C_vt_003ABF94: 20/27 (19 at my first build, 18 per the pack; no regression).

NEW MATCHING RULES / OBSERVATIONS
- Two separate GetPads loops in one function: give each its own `CPad *pads[4]` block scope. A shared array at function scope swaps the slot order against another local (0x92EA0). The BC490 out buffer is `char name[16]` (as ABE14's buddyName), not m_name's 0x14.
- A stand-in for a callee reached by a DIRECT call on a global object (g_widgetMgr.m_w4BF0.Release(), this=ECX) must be address-pinned with a PFN member pointer (`PFN volatile g = &CPinned::Touch;`), otherwise LTCG passes this in EAX.
- `test eax,eax` vs `cmp eax,ebx` (ebx = the function's zero register): `x = f(); stores; if (x == 0)` gives cmp ebx; a direct `if (f() == 0)` gives test. When the game has test but stores in between, the source form is still unknown.
- The game reading a stack bool as a whole dword (`mov al,[m]; test al,al` ... `mov eax,[m]`) is not reproducible with bool / int cast / union (the slot layout changes); unsolved.

SPLIT CORRECTIONS
- None. 0x93F40 real end is 0x9429B (pack said 0x370 bytes; the 5-entry jump table follows at 0x9429C).

MERGE ITEMS (additions only)
- include/frontend/online/screens_C_vt_003ABF94.h: added COnlineScreen3ABF94::PollNameEntry / PollRosterList / PollBuddyPrompt / Func_95510 / SubState() and `void LobbyAddDone(bool, COnlineScreen3ABF94 *)` (0x94DD0). Func_95510 (0x95510: this=EAX, arg on stack, ret 4) and LobbyAddDone (0x94DD0) are declared but NOT decompiled: ltcgfull needs bodies. m_pad0f0 (+0xF0) is the screen's second state (sub state 0..4): rename when 0x95510 is decompiled.
- src/frontend/online/C_vt_003ABF94.cpp: new includes cg1/unicode.h, cg1/wstring.h, frontend/online/screens_C_vt_003ABE14.h (OnlineShowPrompt).
- Harness: new harness/frontend/online/C_vt_003ABF94.poll.cpp (stand-ins: Func_BC2F0, AB560::Release, Func_D0120, Func_95510, LobbyAddDone, BuddyApiRosterCount/Login/Presence, BuddyRosterIsInGame/IsPending, BuddyApiInvite/Add/SetFlags/Remove, _stricmp, Invite/Add callbacks, copies of the real bodies of CBuddyClient GetBuddyFlag/IsInGame/IsPending/AddBuddy/Invite/RemoveBuddy/Uninvite, UnicodeToUtf8 via src include). Driver harness/frontend/online/C_vt_003ABF94.drv.cpp: defines ONL_A7D50 and ONL_REL_AB5D8, PlainCaller calls PollNameEntry, PromptCaller cases 0x12/0x13 call PollRosterList/PollBuddyPrompt, LobbyAddDone added to ALIGN_TAKE.

DECODE NOTES for 0xA30D0 (COnlineScreen3ABF34, this=EBP from the stack)
- GetGameInfo(&info at S+0xC); return if g_widgetMgr.m_w0E70.m_active or state(+0x13AC)==0xB.
- Locals: hint flags dword at S+0 ([esp+0x10]); the prompt style is stored INTO the dead `this` stack slot ([esp+0x5c] = 0xF if state==2 else 3); EBX=0 constant (hi dword of the 64-bit prompt-flag pair); EDI=hint (0x100 / 0x104).
- state 2: flags=0x40000104, style 0xF. Else style 3: state 0 with an enabled item at pos (+0x1284 word, items +0x128C enabled flag) keeps hint 0x100, otherwise flags=hint=0x104. state 1: ebx|=0x10; lobby vcall slot 3 GetRequestStatus()==2 -> flags=hint|1. state 0: FindEntry(6): if found and items[i].enabled == (status==2) -> SetItemDisabled(0x5509F4, i, status==2); then hint|=1.
- Then if (+0x13A5 && +0x13A4 && IsGameOwner() && g_netSession.m_numPlayers>1 && !(m_game->flags(+0x114)&0x80000) && +0x13A6 && state not in {0xC,0xD,0xE}): flags|=0x400; Func_EDC70(0x554960, 0x405498, 0x4054A0, textId 0xBEE, height XMM2=28.0f); then FindEntry + item enable using pool float 2.0 (0x3B1688) vs this+0xC, writing the 8-byte item's enabled byte (+4) via [0x550A04]; RefreshItem(0x5509F4, i, selected=(m_w0AC4 selected(0x550A98)==i), width XMM5=[0x550AB0]).
- Else branch: IsGameOwner(); text 0xC19 / 0xC1A (flags +0x13AB / +0x13AA) or 0xBFF with numPlayers>=2, same Func_EDC70 + FindEntry + item enable, then the same RefreshItem tail.
- Tail: if m_w0D80.m_active compare its flags pair (0x550CC0/0x550CC4/0x550CC8) with {flags, 0, style} and return when equal; else Release (vcall slot 1) then Func_D4700(&m_w0D80, flags, 0, style in EDX). When inactive: first D4700(0,0,3).

PROPOSED config/symbols.csv ROWS (grep found none of these addresses in the file)
0x00092B30,COnlineScreen3ABF94::PollNameEntry,func,custom(this=EAX),medium,p397_fron,states 9/7/6 of the typed buddy name (add / send text / copy)
0x00092EA0,COnlineScreen3ABF94::PollRosterList,func,custom(this=EBX),medium,p397_fron,roster list keys: accept/back/presence toggle/pages
0x00093F40,COnlineScreen3ABF94::PollBuddyPrompt,func,stdcall(this on stack ret 4),medium,p397_fron,buddy action prompts with sub state at this+0xF0
0x00094DD0,LobbyAddDone,func,cdecl,low,p397_fron,AddBuddy done callback (bool ok; screen) not decompiled
0x00095510,COnlineScreen3ABF94::Func_95510,func,custom(this=EAX arg on stack ret 4),low,p397_fron,not decompiled; called with 0 after the roster accept
0x000A30D0,COnlineScreen3ABF34::UpdateHints,func,stdcall(this on stack ret 4),low,p397_fron,prompt-hint overlay + list item enable refresh; not decompiled

CONTEXT PACK GAPS
- Same-TU callees 0x94DD0 and 0x95510 have no declaration or stand-in (had to add both); the pack flags 0x95510 but not 0x94DD0 (it appears only as a code address).
- "no stand-in" for CBuddyClient::GetBuddyFlag/IsInGame/IsPending/AddBuddy/Invite/RemoveBuddy/Uninvite meant copying the real bodies plus 6 library stubs; a hint "copy the bodies (see C_vt_003AC0F0.drv.cpp Block)" would help.
- tools/tryfn.py prints every function's diff in the TU, with the diff BEFORE its status line; a per-target filter would save work (I used build/agent_p397_fron/blk.py).
