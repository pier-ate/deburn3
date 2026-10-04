p37_fe report: 1 MATCH / 6 attempted / 6 assigned

va | size | status | attempts | note
0x000AF380 | 0x14a | NONMATCHING | 4 | UpdateList: whole body right except (a) strength-reduced base pointer is the sprite array (+0xBE4; text -0x384, other -0x5D8), ours bases on m_text (+0x860); (b) game's inlined WStrCpy uses the dst-src offset form (sub edx,eax / [edx+eax]); ours walks both pointers. Tried: baseline, sprite local first, three explicit pointer walks, sprite-only walk. Permuter candidate.
0x000A6030 | 0x82 | NONMATCHING | 4 | HandleLobbyStatus: 2-line diff only: game does `mov eax,g_lobbyRequestData` before `mov ecx,0x57BFC0`, we emit ecx first (Connect call). Tried: baseline, account local, persona local, reversed case order. Permuter candidate.
0x000A5800 | 0x85 | MATCH | 1 | StartTosDownload (same shape as StartTextDownload 0xA6E50 with GetTosUrl)
0x000A59A0 | 0xf1 | NONMATCHING | 4 | ShowTermsText: game copies this EAX->ESI and does `add esi,0x1c`; ours arrives in ESI or on the stack. Root cause is the stand-in for C_vt_003AB498::Setup (0xD0150: this=EDI, pos=EBX; every shape I tried gave this=ESI pos=EDI, or pos on the stack once a third long-lived local was added). Source body believed right.
0x000A5890 | 0x101 | NONMATCHING | 2 | PollDownload: source believed right; diff dominated by stand-in conventions (SkipBlockHeader should be EAX in/out with caller doing `mov edx,[g_fe_57C1C4]; mov eax,edx`; Utf8ToUnicode build stack[+8] vs orig [+4]; ShowTermsText call). Not iterated.
0x000A5EE0 | 0x14e | NONMATCHING | 2 | PollTermsPrompt: SendSpam now gets raw bytes (m_agreed/m_accepted made bool). Remaining: g_feTextBoxParams store order and the CVec2 temporary pair ([ebp-4]/[ebp-8] copies), Alloc/SetupTextBox/SetupPanelEx set-up, SetupTextBox stand-in (this=ESI, xmm6) convention. Not iterated.
(src/frontend/online/C_vt_003AC0C0.cpp: the 5 previously matching functions still MATCH, 6/10 in the TU incl. StartTosDownload.)

New matching rules / observations
- A stand-in that reads a pointer param first through a memory operand (cvttss2si [pos]) loses the register: `(int)pos` as a value use is needed (R2). Adding a long-lived "keep" local to push the others to EDI/EBX made pos land on the stack in a small stand-in: ESI/EDI/EBX targets this=EDI,pos=EBX are hard to reproduce for a small body (0xD0150 is 0x276 bytes in the game).
- convprobe match lists "stack[+4,+8,+c,+10 ...]" extra slots when a param was demoted to the stack: read those as a sign that a stand-in param lost its register.
- Release stand-ins called directly (non-virtual call of a virtual) need the COnlPinned::Touch pointer-to-member pin or they become tail jumps with an eax/ecx forward.

Split corrections: none.

Merge items (header owners)
- include/frontend/online/screens_C_vt_003AC0C0.h (existing, edited): m_agreed char->bool, m_pad13 renamed m_accepted (bool), added m_download (+0x18), CFeListPos m_list (+0x1C), methods HandleLobbyStatus/PollDownload/ShowTermsText/PollTermsPrompt, struct CFeTextBoxParams + g_feTextBoxParams (0x571DA0), g_fe_56ED58, g_fe_56ECD8, g_fe_56ECCC, g_fe_4A3000, StartTosDownload(). Only this TU uses the class.
- include/frontend/feicons.h: added CFeSpriteDef::SetupTextBox (0x1C2790: this=ESI, height XMM6, 7 stack dwords, ret 0x1C).
- NEW include/frontend/online/screens_C_vt_003AC094.h: COnlineScreen3AC094; screenmgr.h owner should typedef C_vt_003AC094 to it (offsets: m_other +0x60C, m_text +0x860, m_sprites +0xBE4, m_index +0xC00; size <= 0xC20).
- g_feTextBoxParams (0x571DA0) is owned by the widgets_010 TU (also written by Func_EDAF0); my driver defines it.
- 0x57C1B8 / 0x57C1C4 are lobby m_webHttp / m_webText (g_netSession+0x937C+0x4BC/+0x4C8): g_fe_57C1B8/g_fe_57C1C4 alias them.

New files: src/frontend/online/C_vt_003AC094.cpp, harness/frontend/online/C_vt_003AC094.drv.cpp, harness/frontend/online/C_vt_003AC0C0.stubs.cpp (stand-ins incl. Connect, GetTosUrl, GetBuddyServer, SendSpam, ReceiveWebText, SkipBlockHeader, LobbyTranslateError, Utf8ToUnicode, Release x2, PlaceCursor, Setup, Init, ceil, Alloc, SetupTextBox; includes src/net/net_004.cpp for the real SetupPanelEx). Edited driver harness/frontend/online/C_vt_003AC0C0.drv.cpp (ONL_LOBBY/BUDDY/ERRORTEXT/WIDGETS, HarnessEntry calls).

Proposed config/symbols.csv rows
0x000AF380,COnlineScreen3AC094::UpdateList,func,stack this ret 4,likely,p37_fe,fills seven list rows (text + fading colour)
0x000AEE30,COnlineScreen3AC094::Func_AEE30,func,this=eax index=ecx 2 stack ret 8,likely,p37_fe,caption row helper called by UpdateList
0x000A5800,StartTosDownload,func,cdecl no args,likely,p37_fe,starts the terms text download
0x000A6030,COnlineScreen3AC0C0::HandleLobbyStatus,func,this=eax,likely,p37_fe,lobby status: buddy connect / download / fail
0x000A5890,COnlineScreen3AC0C0::PollDownload,func,this=eax,likely,p37_fe,terms text arrived or failed
0x000A59A0,COnlineScreen3AC0C0::ShowTermsText,func,this=eax,likely,p37_fe,text box + scroll bar for the terms
0x000A5EE0,COnlineScreen3AC0C0::PollTermsPrompt,func,stack this ret 4,likely,p37_fe,accept/decline answer then rebuild text box and panel
0x0056F230,g_fe_56F230,data,,likely,p37_fe,float: list colour fall-off per row
0x003EB058,s_captionIds,data,,likely,p37_fe,15 caption text ids of the option list

Context pack gaps
- Pack did not say 0x57C1B8/0x57C1C4 alias CLobbyClient m_webHttp/m_webText (found by offset arithmetic).
- No decl or stand-in for 0x1C2790 SetupTextBox, 0xEDD80, 0xD0610 stand-in-by-pin; pack listed "stand-in" files from other TUs whose conventions differ in context (Setup 0xD0150).
- Sibling TU C_vt_003ABFA4 (same terms-text flow, StartTextDownload, stubs file) was the best template; ctxpack could list "similar function in sibling TU".
