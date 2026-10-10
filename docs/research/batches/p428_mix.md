Batch p428_mix report

va | size | status | attempts | note
0x000B6F90 | 0xA06 | not-attempted | 0 | DrawTallySprite: real extent 0xB6F90-0xB7996 (start list cuts it at 0xB7120, a false start). Budget ran out; ~590 instructions, SSE float math + x87 fcos twice, three Draw2DRects/Set2D sequences, CTexDict::Find("HUD_Strikeout"), IntToWStr. Nothing written; left for a dedicated batch.
0x0014EB00 | 0x1AB | NONMATCHING | 2 | CTrackAudio::Func_14EB00 defined in src/audio/audio_015.cpp (was only a harness stand-in). Same x87-spill problem as 0x14ECB0/0x14EEA0 (game stores pitch to a slot before the out-of-line CgsSoundParams ctor and reloads params.m_sound after Jitter). Convention, constants, calls, both Play tails line up. tried: plain, volatile pitch.
0x0006E4C0 | 0x19D | NONMATCHING | 2 | C_vt_003AC170::OnMessage (slot 0). Dispatch, jump table order (cases 0,1,2,3,6,7,4,5), case-3 arms, msg-0 stores written from the disassembly. Differs: the game calls Activate2 (0x96120) with this=EBX (saves ECX+EBX at entry); the harness Activate2 stand-in still gets this in EAX (mov ebx,eax inside), so our prologue lacks push ecx/push ebx. tried: stand-in with the "EBX direct" loop recipe.
0x000826F0 | 0x1C5 | NONMATCHING | 3 | C_vt_003AC004::Slot0. Frame matches (and esp,-8 + push ecx via CONV_ALIGN_NEED in the function and ALIGN_NEED in the D5DA0 stand-in). Differs: the game keeps a zero in EBX (xor ebx,ebx) where ours uses immediates; zero stores counted: m_phase, m_group clamp, g_feFlag_55927F (3, esc50 wants 4), which also changes block layout, the Play tails and Release (call+ret vs our jmp tail). tried: ?: vs if for the icon id, CONV_ALIGN_NEED, ALIGN_NEED stand-ins.

Totals: matched 0 / attempted 3 / assigned 4. No previously matching function regressed (progress.py audio_015 19/48, C_vt_003AC170 8/11, screens_021 5/9, physics_002 14/55 - the physics_002 number was not recorded before my edit; its stand-in file was only touched to receive the moved Func_14EB00 stand-in).

New matching rules / observations
- OnMessage-type virtuals of the C_vt_003AC1xx menu states: msg 3's `a` is the CState* being entered (id at +8), msg 5's `a` is the result code handed to the sub-state handler in EAX; the sub-state jump table at 0x6E660 maps 0..7 to Mode0,1,2,3,6,7,4,5.
- 0x826F0 (goal group chooser): the game's sfx start cue is Play(0, 0xB701A7E2A9E00000, 0.4f, 1.0f, loop = g_sfx.m_enabled, 0) written as two full calls (if m_enabled / else), not one call.

Split corrections
- 0xB7120 is a false function start inside DrawTallySprite (0xB6F90-0xB7996); remove it from config/function_starts_vtable_agent.csv (the pack says so; confirmed by the continuous float code through 0xB7120: `mulss xmm1,[0x3b1fb4]`).

Merge items (shared headers): none (no include/ changes).

Harness changes (for the owners of these files)
- harness/audio/audio_015.callees.cpp: removed the Func_14EB00 stand-in (the real function is now in src/audio/audio_015.cpp); the stand-in moved to harness/physics/physics_002.standins.cpp (which includes callees.cpp for g_csf/g_cs4/EdxSink). Any other harness that includes audio_015.callees.cpp and calls Func_14EB00 without src/audio/audio_015.cpp needs the same stand-in (grep showed only physics_002.standins.cpp and audio_014.replay.cpp, a comment).
- harness/frontend/flow/C_vt_003AC170.drv.cpp: removed the OnMessage stub, added the COnlineScreen3ABE44::Activate2 stand-in, g_fe_55FC44, HarnessEntry case 8 (OnMessage through a volatile CState pointer).
- harness/frontend/screens/screens_021.drv.cpp: added CInput::MenuAccept, C_vt_003AB520::SelectPrev/SelectNext, C_vt_003AB570::Release, C_vt_003AB5D0::Func_D5DA0 stand-ins and a g_groupScreen.Slot0() call; removed the empty Slot0 stub.
- New extern in src/frontend/flow/C_vt_003AC170.cpp: `extern char g_fe_55FC44; // 0x55FC44` (no header; defined in the driver; in the MVP link it needs its original-data copy).

Proposed config/symbols.csv rows
0x0055FC44,g_fe_55FC44,data,,medium,p428_mix,byte cleared by C_vt_003AC170::OnMessage msg 0
0x000826F0,C_vt_003AC004::Slot0,function,thiscall,medium,p428_mix,goal group chooser per-frame input (NONMATCHING)
0x0006E4C0,C_vt_003AC170::OnMessage,function,thiscall,medium,p428_mix,sign-in flow state message handler (NONMATCHING)

Context pack gaps
- ctxpack listed 0x6E4C0 size 0x1C0 but the code ends at 0x6E65D (0x19D); noted by the pack itself.
- The pack lacked field names for g_netSession+0x92E8 (0x57BC68), g_menuFlow+0x854/0x874/0x920 and the byte at 0x55FC44; I used raw offsets.
- For virtual targets with stand-ins that must hold EBX this (Activate2), the pack gives no recipe pointer to a working EBX-direct example.
- The harness MATCH diff for a TU prints each function's diff BEFORE its label line (tryfn output); easy to misattribute to the next function.
