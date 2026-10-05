p264_fron report
va | size | status | attempts | note
0x00094690 | 0x1d0 | NONMATCHING | ~8 | PollBlockPrompt (COnlineScreen3ABF94, this=EBX in game, BuddyRosterIsBlocked, BlockEx mode 2, cb PromptCallbackB 0xAC920, texts 0x44/0x46). Body shape ok; only this convention differs (ours: stack this, ret 4).
0x00094860 | 0x1d0 | NONMATCHING | shared | PollInvitePrompt0: BuddyRosterIsInvited, mode 0, cb LobbyPromptCb3, texts 0x38/0x3a. Same this problem.
0x00094A30 | 0x1d0 | NONMATCHING | shared | PollInvitePrompt1: IsInvited, mode 1, cb LobbyPromptCb4, texts 0x3c/0x3e. Same.
0x00096520 | 0x1d0 | NONMATCHING | 3 | PollAuth stays #if 0 (enabling it needs the driver stand-in removed and breaks Slot0 match); tried in scratch build/agent_p264_fron/: g_audioTime instead of g_timeNow fixes the time arg (mov edx,[g];push edx); dead CVec2 local gives no EBP frame/and esp,-8; this still EDI, bool in BL.
TU progress: C_vt_003ABF94 8/18 (8/15 before; 3 new NONMATCHING), xblserver 2/4 (2/3 before; PollAuth now annotated inside #if 0).

New rules / findings
- tryfn/harness diff display prints the diff body BEFORE its "0x... name: differs" header line.
- The three prompt pollers differ per function in: Is{Blocked,Invited} predicate, BlockEx mode (2,0,1), done callback (0xAC920 / 0x95010 / 0x95090), text ids; Poll result 4 = accept, 5 = back (m_state=3), 0 = EnterBrowse.
- Float global passed by value on the stack: use a non-volatile float (g_audioTime 0x4AE200) to get `mov edx,[g]; push edx`; the volatile g_timeNow gives movss+store.

Split corrections: none.

Merge items (headers, only additions/edits by me)
- include/frontend/online/screens_C_vt_003ABF94.h: added PollBlockPrompt/PollInvitePrompt0/PollInvitePrompt1 members, replaced m_pad138[0x18] by m_pad138[4] + char m_name[0x14] (+0x13C; size check kept), declared PromptCallbackB (defined in C_vt_003AC0F0.cpp).
- Harness: new harness/frontend/online/C_vt_003ABF94.buddy.cpp (buddy lib stubs, BuddyTranslateError, CSfxPlayer::Func_141480, PromptCallbackB, BuddyBlockCallback stand-ins); drv gained PromptCaller.
- xblserver.cpp: only the #if 0 comment annotation was changed.

symbols.csv rows (new)
0x00094690,COnlineScreen3ABF94::PollBlockPrompt,function,thiscall-custom(this=EBX),medium,p264_fron,block-confirm prompt poll
0x00094860,COnlineScreen3ABF94::PollInvitePrompt0,function,thiscall-custom(this=EBX),medium,p264_fron,invite prompt poll mode 0
0x00094A30,COnlineScreen3ABF94::PollInvitePrompt1,function,thiscall-custom(this=EBX),medium,p264_fron,invite prompt poll mode 1

Pack gaps: pack's first-page disasm truncated ("76 more") so the per-function text ids (0x38/0x3c/0x44) had to be read from xbedis; the convprobe-derived EBX this is the unresolved item (see PollBrowseInput 0x931B0, same class).
