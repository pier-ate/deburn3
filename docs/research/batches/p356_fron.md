Batch p356_fron report

va        | size  | status        | attempts | note
0x000A84A0| 0x22d | NONMATCHING   | 6 | this=EDI, flag logic, calls match; game computes &m_items (ESI) / &m_list (EBP) inside each arm of the m_464==pos test and saves ebx/ebp/esi (sub esp,8); ours hoists the leas before the compare. tried: top locals, per-arm locals, phi locals, direct m_items/m_list
0x00091F10| 0x22e | MATCH         | 6 | COnlineScreen3ABFAC::ConfirmName (this=EBX)
0x000CFA90| 0x1c3 | NONMATCHING   | 8 | size in batch (0x22e) is wrong, see split corrections; only the load schedule of max/text in the WStrNCat/WStrNCpy tails of case 8 and default differs
0x000A80F0| 0x231 | NONMATCHING   | 4 | prelude, widget calls, global copies match; same unsolved schedule as Func_A8BA0 after SetupAnchoredRect (m_root loaded early, pos.x stored as integer) + EAX/ECX arg load order of SetupAnchoredRect
Counts: 1 matched / 4 attempted / 4 assigned. progress.py: online_004 12/20 (was 12/18), C_vt_003ABFAC 2/2, C_vt_003AB5A8 12/22 (was 12/21).

New matching rules
- A function whose single-arm values (&m_items, &m_list) the game recomputes per arm cannot be reproduced by named locals: any local/direct use gets hoisted before the compare (0xA84A0, unsolved).
- 0x91F10: a char selected by `x ? 0x4D : 0x46` stored into a 2-byte buffer matches only as `char g[2]; *(short *)g = x_unsigned_char ? 0x4D : 0x46;` (neg/sbb/and 7/add 0x46 then word store); `bool` source or char constants give test/sete or movsx.
- 0x91F10: stand-in for CLobbyClient::RegisterAccount (this=ESI, account=EDI) needs `this` used more often than `account` (3 vs 2 uses after clobbers) so this takes ESI.
- 0x91F10: this=EBX direct only when the driver calls the target from HarnessEntry itself (no ONL_ALIGNED_FRAME caller); from an aligned helper it was re-homed on the stack (R7d confirmed).
- Struct-field store order: SLobbyAccount spamA/spamB (+0x20/+0x21) must be assigned before m_from/m_lang (+0x18/+0x1c) to get the game's store order.
- 0xCFA90: switch with `case 7,9,11,12,13: return;` explicit + case 10 before case 8 + default last reproduces the jump table (table idx 7..13 all to the shared epilogue except 8/10); clear flag store `m_1D=false` before memset(,0,0x40) gives the game's store/rep stosd order.

Split corrections
- 0xCFA90 is 0x1c3 bytes (0xCFA90-0xCFC53); the batch's 0x22e is wrong. The jump table is at 0xCFC54-0xCFC6F (7 dwords). A separate function starts at 0xCFC70 (push ebp; and esp,-8; 8-aligned frame, reads [ebp+0x10]+0x80 flag, writes a CVec2 to [ebp+8]; ~0x4E bytes, ends before 0xCFCC0 = Func_CFCC0). It is not in the batch; check config/tu_split/function list for it.

Merge items (header owners)
- include/frontend/online/screens_online_004.h: m_items[4] -> m_items[5] (fifth row +0x50 used by 0xA84A0) and m_pad50[0x180-0x50] -> m_pad58[0x180-0x58] (layout unchanged); declarations Func_A80F0/Func_A84A0 unchanged.
- include/frontend/online/screens_C_vt_003ABFAC.h: added ConfirmName() (0x91F10); m_pad4c[4] replaced by `unsigned short *m_name` (+0x4C).
- include/frontend/C_vt_003AB5A8.h: added Func_CFA90(unsigned short key).
- src/frontend/widgets/C_vt_003AB5A8.cpp now includes net/netsession_min.h.

Harness files added/changed
- harness/frontend/online/online_004.a84a0.cpp (buddy roster query stand-ins), online_004.a80f0.cpp (layout globals g_fe_406C60/68/70/78 + CED80B stand-in); online_004.drv.cpp: removed the Func_A80F0/Func_A84A0 stubs, A76D0 stub and HarnessEntry now call Func_A84A0.
- harness/frontend/online/C_vt_003ABFAC.{unicode,crt.nogl,lobby}.cpp; drv gained ONL_PROMPTTEXTS, ONL_LOBBY and g_menuFlow raw storage.
- harness/frontend/widgets/C_vt_003AB5A8.drv.cpp: g_netEventSink/g_netEventArg defined, Func_CFA90 called.

Proposed symbols.csv rows
0x00091F10,COnlineScreen3ABFAC::ConfirmName,function,member(this=EBX),medium,p356_fron,checks typed account name (4..16 chars no leading digit) then RegisterAccount + prompt
0x000CFA90,C_vt_003AB5A8::Func_CFA90,function,member(this=ESI;ret 4),medium,p356_fron,text entry key press (Enter/Backspace/insert)
0x000A80F0,COnlineScreen3ABDF4::Func_A80F0,function,member(this=EAX),medium,p356_fron,enter state 1 and build the help text box
0x000A84A0,COnlineScreen3ABDF4::Func_A84A0,function,member(this=EDI),medium,p356_fron,build buddy-name menu from roster flags
0x00406C60,g_fe_406C60,data,CVec2,low,p356_fron,help box layout (4 CVec2 at 0x406C60..0x406C7F)

Context pack issues
- 0xCFA90 size/extent wrong (see split corrections); pack listed 0x22e but disassembly ended at 0xCFC53.
- 0x91F10 had no `this` type: the pack guessed COnlineScreen3ABFAC (correct); +0x4C is a UTF16 pointer.
- Utf8ToUnicode "defined ... NONMATCHING; can be included" is misleading: including its real body gives the wrong convention (size in EAX); the stand-in in C_vt_003ABE34.drv.cpp:167 is the right recipe.
- Pack truncated the disassembly (xbedis re-run needed); a "full disassembly" option would help.
