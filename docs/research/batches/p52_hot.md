Batch p52_hot report

va | size | status | attempts | note
0x0013F1D0 | 0xe4 | MATCH | 2 | CAudioGame::Release (this=ESI). New stand-ins harness/audio/C_vt_003AD188.release.cpp; the CMusicPlayer::Func_153F80 stand-in needed a local with more uses so `this` takes EDI. TU 35/36
0x00154110 | 0x149 | MATCH | 5 | CMusicPlayer::SetModeOol; also decompiled 0x00153A20 CMusicPlayer::IsIdle (MATCH, noinline). TU 20/22
0x000AB850 | 0x164 | NONMATCHING | 8 | OnlineFriendsActivate; all matches except the m_nameList.count store (game movzx eax,byte / mov [..],ax; ours movzx cx) and the g_textBank load registers after it
0x0005AA60 | 0x1a4 | NONMATCHING | 8 | CHudSprite::SetPromptText; tail and float code match; only the head store order of the +0x10/+0x13 byte stores vs the float stores differs (3 lines)
0x000B3A80 | 0x1b8 | NONMATCHING | 6 | COnlineScreen3ABE34::PollUserState (this=EBX); layout identical; game this=EBX state=EDI ref=ESI, ours this=EDI state=EBX ref=ESI
0x000809D0 | 0x1d8 | MATCH | 5 | C_vt_003ABFB4::Slot0 (virtual); new TU src/frontend/screens/C_vt_003ABFB4.cpp + harness driver

Totals: 6 assigned, 6 attempted, 3 MATCH (+1 bonus: IsIdle 0x153A20), 3 NONMATCHING.
progress.py after: audio_020 20/22, C_vt_003AD188 35/36, C_vt_003AC0F0 8/9, C_vt_003ABE34 3/6 (unchanged), C_vt_003AC164 2/2, C_vt_003ABFB4 1/1, game_010 0/1, C_vt_003AB568 0/5 (was 0/5).

New matching rules
- A virtual Slot0 reached only by a qualified call on a global gets a custom convention (this on the stack, ret 4). Give the driver a real instance of the class (vtable address-taken), like C_vt_003AC0F0's driver: `C_vt_003ABFB4 g_screenBFB4;` and call `g_screenBFB4.C_vt_003ABFB4::Slot0()` inside ALIGN_UNTRUSTED_CALL.
- A callee whose EDX:EAX result feeds the next call's arguments returns CgsID: 0xCB010 Next is `return Refresh();` (the header said void). Read the caller's register use after the call.
- A stand-in `this`=EBX for a CgsID-returning method called from an `and esp,-8` function: use the recipe-5 shape (opaque call, use after it, loop with two int locals, two uses after the loop). With a one-use stand-in the caller gets a dead `push ecx` instead of the game's `push ebx`.
- Reading a field for a switch and an argument for the call in each case: do not hoist `int d = ...` above the switch (it moves the load into ECX and the switch value into ESI over this).
- Stand-in `this` in EDI (0x153F80): `int a = g_x;` at the top, used 3x after the calls (it takes ESI, this gets EDI).
- Two copies of one bool (bl and dl) in SetModeOol: `bool stopB = true; bool stopA = stopB;`; the order of the clearing assignments sets the order of `xor bl,bl / xor dl,dl`.
- Fall-through from one case into stacked labels (`case 4: ...; case 1: case 2: case 3: case 5:`) with a __forceinline shared body gives a 5-dword jump table where entry 4 goes to block A and the others to block B.
- `if (f <= 0.0f) f = 1.0f;` gives `xorps xmm0; comiss xmm0,f; jb`; `!(0.0f < f)` gives a comiss against a memory zero.
- `CVec2 offset = *pivot * size; this->pos = *pos - offset;` (operator*(CVec2,CVec2) then operator-) reproduces the GPR memory bounce of 0x5AA60's tail.
- CONV_STACK(c) in src (core/conv.h) is needed when a byte-stored int param (first use `(char)c`, later a full-width switch) stays on the stack in the game (0x5AA60).

Split corrections
- 0x5AA60 is 0x1a4 bytes (ends 0x5AC04), the task said 0x1b4. 0x154110 is 0x149 bytes (ends 0x154259), the task said 0x160. The jump table at 0x15425C follows.

Merge items for header owners
- include/frontend/flow_p15.h: OnlineFriendsActivate changed void -> bool (returns true, `mov al,1`); stand-in in harness/frontend/flow/C_vt_003AC164.drv.cpp updated to return true.
- include/frontend/C_vt_003AB568.h: C_vt_003AB568::Next void -> CgsID; src/frontend/widgets/C_vt_003AB568.cpp updated to `return Refresh();`. The widget TU was 0/5 before and after.
- include/audio/audiogame.h: added CAudioGame::Release (0x13F1D0) and CAudioGame1150::Release (0x14CEC0). Still missing: CAudioGame::m_3d3d (byte at +0x3D3D, written via a cast) and the CSoundBankList field at +0x44 (g_soundMgr+0x528, written via m_pad[0x44]).
- include/audio/musicplayer.h: added CMusicPlayer::Func_153F80 (this=EDI).
- include/audio/audio014.h's CAmbientSlots cannot be included together with vehicleaudiomgr.h (CVehicleSoundSlot is defined twice). src/audio/C_vt_003AD188.cpp uses a one-method local `struct CAmbientSlots { void ReleaseAll(); }` (same mangled name). Fix the duplicate definition and drop the local struct.
- include/frontend/online/screens_C_vt_003AC0F0.h: added Func_ACB90 (0xACB90, this=ESI, realigns to 16).
- include/frontend/C_vt_003AB5A8.h: added Func_CD7F0 (0xCD7F0, this=ECX).
- include/frontend/online/screens_C_vt_003ABE34.h: added PollUserState (0xB3A80), Func_B3E70 (0xB3E70, this on stack, ret 4), fields m_114 (+0x114) and m_378 (+0x378).
- include/cg1/netconn.h: added XlUserFn_210BB0(ref,state) and XlUserFn_210C40(ref,value), placeholder names, non-LTCG cdecl.
- Names: pack's "kMenuSound" at 0x40B7F4 is really &g_soundMgr.m_banks. 0x4AED44 is g_onlinePlayers[4].m_pad00[0], a signed byte (not the 0x4AED45 active-player byte).
- src-local placeholders to promote to headers: CPromptTextView (CHudSprite+0x20..0x37), g_hudPromptTable (0x54FE20), g_uiFadeTable (0x49FAC8, 8-byte pairs), MeasurePromptText (0x5DFD0, scale=EAX, view on the stack, returns a table index), PromptDrawA/B/C (0x5AC20, 0x5B670, 0x5C380), SOnlineMessage g_onlineMessages (0x3EB0D0).

New or changed harness files
- harness/audio/C_vt_003AD188.release.cpp (new; defines g_musicPlayer, g_audioStreamPool and the stand-ins; the driver now calls Release)
- harness/audio/audio_020.drv.cpp (SetModeOol and IsIdle calls, g_musicFlag_40FBAE)
- harness/frontend/online/C_vt_003AC0F0.drv.cpp, C_vt_003ABE34.drv.cpp, C_vt_003ABE34.widgets.cpp (SS_SETPROMPT)
- harness/frontend/flow/C_vt_003AC164.drv.cpp (OnlineFriendsActivate returns bool)
- harness/game/game_010.drv.cpp and harness/frontend/screens/C_vt_003ABFB4.drv.cpp (new)

Proposed config/symbols.csv rows
0x0013F1D0,CAudioGame::Release,function,this=esi,likely,p52_hot,stops music/sfx/streams and unloads the in-game and front-end banks; called from CB3World::Release
0x00153A20,CMusicPlayer::IsIdle,function,this=eax,likely,p52_hot,returns m_566 when m_538 else true (matches in harness)
0x00153F80,CMusicPlayer::Func_153F80,function,this=edi,low,p52_hot,called by CAudioGame::Release on m_music
0x0014CEC0,CAudioGame1150::Release,function,this=eax,low,p52_hot,called by CAudioGame::Release
0x0005DFD0,MeasurePromptText,function,scale=eax view=stack,low,p52_hot,measures prompt text and returns an index into the 0x49FAC8 table (aligned frame)
0x0005AC20,PromptDrawA,function,custom,low,p52_hot,draw callback of SetPromptText type 0/1
0x0005B670,PromptDrawB,function,custom,low,p52_hot,draw callback of SetPromptText type 2
0x000B3A80,COnlineScreen3ABE34::PollUserState,function,this=ebx,likely,p52_hot,maps the Live user state/error to a message prompt
0x000B3E70,COnlineScreen3ABE34::Func_B3E70,function,this on stack ret 4,low,p52_hot,state 4 handler of PollUserState
0x00210BB0,XlUserFn_210BB0,function,cdecl,low,p52_hot,XlUser helper (ref;state) returns int
0x00210C40,XlUserFn_210C40,function,cdecl,low,p52_hot,XlUser helper (ref;value) returns the error kind
0x000ACB90,COnlineScreen3AC0F0::Func_ACB90,function,this=esi,low,p52_hot,called by OnlineFriendsActivate (and esp -16 frame)
0x000CD7F0,C_vt_003AB5A8::Func_CD7F0,function,this=ecx,low,p52_hot,called by OnlineFriendsActivate
0x000809D0,C_vt_003ABFB4::Slot0,function,this=ecx (virtual),likely,p52_hot,selector/list screen update; matches in harness
0x000CB010,C_vt_003AB568::Next,function,this=eax returns CgsID,likely,p52_hot,tail returns Refresh()

Pack errors / gaps (for tools/ctxpack.py)
- 0x13F1D0: the `this` type was reported as C_vt_003AD188 (listener) but it is CAudioGame (g_vehicleAudioMgr, 0x40E120); "kMenuSound" at 0x40B7F4 is g_soundMgr.m_banks.
- 0x154110: callee 0x153A20 was listed "not yet decompiled"; once defined in the same TU it was inlined unless marked noinline.
- 0xACB90 was reported "no ret (noreturn?)": it is a normal function (realign16 frame, this=ESI read at 0xACBCF).
- 0x809D0: the pack did not say that CInput::Menu* are this=EDX/player=AL, or that 0xCB010 Next returns EDX:EAX (header said void).
- The pack's stand-in hints did not mention SS_E9DA0 and SS_SETPROMPT in harness/frontend/screens/screen_standins.h.
