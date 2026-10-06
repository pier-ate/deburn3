p376_fron report

va       | size  | status         | attempts | note
0x000AC170 | 0x2c1 | MATCH          | 2 | COnlineScreen3AC0F0::Func_AC170. Read g_widgetMgr.m_w49D0.m_0c at the store, not into a local (local swapped eax/ecx).
0x000AC440 | 0x2bd | MATCH          | 1 | COnlineScreen3AC0F0::Func_AC440 (pack said 0x2d8; disassembly ends 0xac6fd). Needed driver change, see rules.
0x000828F0 | 0x2aa | NONMATCHING    | 3 | C_vt_003ABFD4::Func_828F0. Layout/flow written fully; and esp,-16 + this=EBX reproduced with a dead CVec4 local (+ALIGN_UNTRUSTED_CALL in driver); still differs: original keeps a live 16-byte object (sub esp,0x18, count/a/c at [esp+0x14..0x1c]) and shares edi=0 / edx=3 constant registers.
0x000F0EA0 | 0x2ba | not-attempted  | 0 | C_vt_003AB558::Setup. Out of budget. Note: the first alloc (f0f60..f0fa4) is an inlined CFeTexDict::Alloc-like free-list pop on [g_feTextureId (0x557a34 = g_feTexDict+0x14, used as a POINTER: [eax+0x40] is the list)], not on the int the pack names; the loop later calls 0x1c6850 out of line.

Counts: matched 2 / attempted 3 / assigned 4. TU C_vt_003AC0F0 now 12/14 (was 10/12), C_vt_003ABFD4 1/3, flow C_vt_003AC148 2/3, C_vt_003AC174 1/1.

New matching rules
- A callee that gets only 2 register params in our build (user on the stack: CBuddyClient::Block 0x1BE5E0, original this=EAX done=ECX user=EDX) = the caller is under an aligned HarnessEntry (R11/R7d). Fix: HarnessEntry itself unaligned; aligned stuff in noinline helpers (AlignedRest), the dispatcher call (Slot0 -> Func_AC170/AC440) in a plain noinline helper (PlainSlot).
- Func_AC170: the inlined CSfxPlayer vertical cue is hand-written at both sites (not Func_141400), the OnlineScreenBack(3) helper covers the back arm; the home arm is the same with result 0x24 and phase 3 and PlayFeStartSound.
- Func_AC440: item gate is `nav.m_accept && !m_items[pos].enabled` (byte +0xcac = CMenuItem.enabled, accept fires when 0); cases 1 and 4 write FeSetPrompt(7, ..., 5) separately and the compiler merges them.
- 0x828F0: a dead `CVec4` local reproduces `and esp,-16`; provider rules alone give only `and esp,-8`.

Split corrections: none.

Merge items (header owners)
- include/frontend/screenmgr.h:821 C_vt_003ABFD4::Func_828F0 now returns bool (original sets al=1); stand-ins in harness/frontend/flow/C_vt_003AC148.drv.cpp and C_vt_003AC174.drv.cpp updated (return true).
- COnlineScreen3AC0F0 +0x28/0x34/0x40/0x58/0x88 of COnlinePlayerInput (g_onlinePlayers entries) are shorts: up / down / accept / back / home; I used a local view struct COnlineNavView in src/frontend/online/C_vt_003AC0F0.cpp. Owner of screens_C_vt_003ABF34.h could name these fields.
- 0x55494A group (g_widgetMgr.m_w4A10 +0xa/+0xb/+0xc/+0x10/+0x18/+0x1c) is C_vt_003AB590 (m_active, m_0B, Raw<>(0xC)=list, (0x10)=text object, (0x18)=-1, (0x1C)=1).

Files changed: src/frontend/online/C_vt_003AC0F0.cpp (+Func_AC170/AC440, COnlineNavView), harness/frontend/online/C_vt_003AC0F0.drv.cpp (real AC170/AC440, stand-ins for CBuddyClient::Block (real body over BuddyApiBlock stub), C_vt_003AB5A8::Func_D0120, g_onlinePlayers/g_onlineActivePlayer, HarnessEntry restructured), harness/frontend/online/C_vt_003AC0F0.strncpy.nogl.cpp (new), src/frontend/screens/C_vt_003ABFD4.cpp, harness/frontend/screens/C_vt_003ABFD4.drv.cpp (rewritten with new stand-ins: IsShowingReplay, StartSpeakerTest/StartEffectsTest, g_session/g_crashSetup2P/g_fe_5A3759), include/frontend/screenmgr.h (return type), the two flow drivers above.

Proposed symbols.csv rows (none new addresses beyond already-named functions):
0x00082F10,C_vt_003ABFD4::Slot1,function,thiscall,medium,p376_fron,already matched
(no new rows; Func_AC170/Func_AC440/Func_828F0 are named by placeholders already in the header)

Context pack issues
- F0EA0 pack: g_feTextureId (0x557a34) is shown as int but the code dereferences it as a pointer ([eax+0x40]); it sits at g_feTexDict+0x14.
- 0x828F0: pack's "0x559f8c g_fe_559F70+0x1c?" is &g_screenMgr.m_s0BFC (SetCurrentScreen preamble).
- Pack for Func_AC440 did not list 0x141440 Func_141440 harness stand-in already existing in the driver (fine) and had no alignment line for AC170/AC440 (they must NOT be in an aligned chain).
