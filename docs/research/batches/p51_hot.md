Batch p51_hot report

va | size | status | attempts | note
0x00155420 | 0x7c | MATCH | 3 | CMusicPlayer::Restart (audio_020). Local CMusicPreset; Load via CSoundtrackInfo cast; `int song = NextSong()` (not unsigned char: orig passes ebx whole).
0x00155330 | 0x91 | MATCH | 6 | CMusicPlayer::Func_155330. ReleaseHandle written inline (the out-of-line one takes EDI and drags this to EDI). Store order: m_5fc first, then 600/604 (-1), 608, 60c (variant zero_first) gives ecx=-1 hoist.
0x00153230 | 0x92 | NONMATCHING | 8 | this arrives in ECX (orig EAX; temps al/dl vs cl), Pause call: orig sets flags via eax before the pushes. Definition kept in src under `#if 0` because defining it makes LTCG put this=ECX in its tail-caller Func_1532D0 (0x1532D0 regressed, DRIFT). Harness keeps the EAX stand-in.
0x001CD760 | 0x96 | MATCH | 2 | CSoundPlayer::StopAll (audioengine). Needed RwSoundStopHandle stand-in to differ from RwSoundStop (ICF fold, recipe 7).
0x000CB470 | 0xea | NONMATCHING | 9 | C_vt_003AB5B0::Setup. Convention matches (this stack, count EAX, colours EDX, ret 0x1C); remaining diff is the prologue schedule: orig loads d (ESI) before the three widget stores and pushes edi after them. Loop bound is m_count (reloaded), parent=g_feTextureId hoisted into a stack slot (needs the global escaped in the driver), CONV_STACK(d) needed (else d takes ECX). Permuter candidate.
0x0006EF70 | 0xf6 (not 0x148) | MATCH | 1 | FlowState130_Mode0Result (C_vt_003AC130). Real definition replaces the driver stand-in; OnMessage and PromptResult still MATCH.

Counts: 6 assigned, 4 matched, 2 NONMATCHING (attempted 6).

New rules
- A function that only tail-calls (jmp) another with an unmatched/changed `this` register inherits the callee's register: defining a NONMATCHING callee with the wrong register regresses a matching tail-caller (0x1532D0 via 0x153230). Keep the callee out (#if 0 + stand-in) until it matches.
- Two stand-ins with the same body (RwSoundStop / RwSoundStopHandle) fold under ICF and the harness reports "addresses map inconsistently": add a distinct trailing store to one (recipe 7 applies to library stand-ins too).
- Caller loop bound reloaded from `this->m_count` after a call while the entry test uses the incoming param: write the loop as `i < m_count` after `m_count = count`; the param then dies and stays in EAX (otherwise count/colours were pushed to the stack and ret grew to 0x20).
- A loop-invariant global read (g_feTextureId) spilled to a stack slot instead of reloaded each iteration needs the global escaped (address in a volatile array) in the harness plus a local copy in the source.
- Inlined small out-of-line helper (ReleaseHandle, this=EDI) in the game: write it open-coded; calling the plain member kept its EDI convention in the caller.

Split corrections
- 0x6EF70: size is 0xF6 (ends 0x6F066, `mov edi,edi` pad); 0x6F068-0x6F0BF is its jump table + byte index table (9 dwords at 0x6F068, 44 bytes at 0x6F08C). The batch's 0x148 included the table and PromptResult 0x6F0C0.

Merge items (header additions only)
- include/audio/musicplayerdata.h: added `void CMusicPlayerImpl::Func_1535C0(const CMusicPreset *preset, int song, int mode);` (0x1535C0, this=EAX, preset=EDX, song/mode stack, ret 8; not decompiled).
- include/frontend/online/screens_online_004.h: added `void COnlineScreen3ABDF4::Func_A7D50();` (0xA7D50, this=EAX; not decompiled).
- CMusicPlayer fields +0x568 (soundtrack index), +0x5FC, +0x600, +0x604, +0x608, +0x60C, +0x62D are reached through a file-local PlayerInt() accessor in src/audio/audio_020.cpp; fold into CMusicPlayerImpl when the header owner allows (m_5f0[] / m_567[] arrays cover them).
- Stand-in changes: harness/audio/audio_020.standins.cpp gained CMusicPlayerImpl::Func_1535C0, CSoundtrackInfo::Load, CMusicStream::CreateDecoder, CMusicPlayer::NextSong, IDirectSoundStream_Pause, g_musicPreset. harness/cg1/audio/audioengine.drv.cpp: case 34 (StopAll) and RwSoundStopHandle gained a trailing store. harness/frontend/widgets/C_vt_003AB5B0.drv.cpp rewritten (Alloc via widget_standins.h FE_ALLOC, SetImage via fe_setimage.h). harness/frontend/flow/C_vt_003AC130.drv.cpp: stand-in FlowState130_Mode0Result removed, callee stand-ins added.

Proposed config/symbols.csv rows
0x00155420,CMusicPlayer::Restart,function,thiscall-stack-this,medium,p51_hot,this on the stack ret 4; stops, picks soundtrack preset, starts a song (0x1535C0)
0x00155330,CMusicPlayer::Func_155330,function,custom-eax-this,medium,p51_hot,state 13; Stop, releases cue handle, tail-calls Func_1553D0
0x001535C0,CMusicPlayerImpl::Func_1535C0,function,custom-eax-edx,low,p51_hot,this=EAX preset=EDX song/mode on stack ret 8 (not decompiled)
0x001CD760,CSoundPlayer::StopAll,function,thiscall-stack-this,medium,p51_hot,stops 16 channels (+0x2304) and 140 voices (+4)
0x000CB470,C_vt_003AB5B0::Setup,function,custom-stack-this,medium,p51_hot,icon row: count=EAX colours=EDX ids/pos/pivot/size/uv0/uv1 on stack ret 0x1C
0x0006EF70,FlowState130_Mode0Result,function,custom-eax-ecx,medium,p51_hot,result code switch of the lobby menu state (mode 0); jump table 0x6F068
0x000A7D50,COnlineScreen3ABDF4::Func_A7D50,function,custom-eax-this,low,p51_hot,result code 27 of the lobby menu (not decompiled)

Context pack gaps
- Pack listed 0x1535C0 as "?" with no decl; no hint that it takes preset in EDX (read from the disassembly: edx=&local).
- For 0x155420 the pack did not tell that [ebp+0x568] and the local being CMusicPreset vs CSoundtrackInfo (0x58 both); the save [esp+0x5c] is preset.m_50.
- Batch size for 0x6EF70 (0x148) disagrees with the pack's own 0xf6; the tail is the jump table.
- Pack gave no hint that 0x153230's caller 0x1532D0 (matching) depends on its register; the DRIFT only showed in progress.py.
