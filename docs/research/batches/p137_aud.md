p137_aud report

va | size | status | attempts | note
0x00152CC0 | 0x139 | NONMATCHING | 4 | CDspFilter::Commit. Body complete; only the lea of &value is scheduled before the div (EAX) and the call args take EAX/ECX/EDX in another rotation (game: lea ECX, handle ECX, value EDX, &param EAX). Tried: separate value/param locals, one struct {value, param}, hoisted due flag, size/data store order. Permuter candidate.
0x001CA350 | 0x14E | NONMATCHING | 7 | CSoundMgr::InitEngine. Register homes match (this ESI, listener EDI, config EBP, effects EBX, zero not hoisted); scratch regs differ (game reloads effects into EDX for the player-init stores, other arg regs); CVoicePool::Init (same TU) is itself NONMATCHING so the arg set-up of that call may be its fault. Permuter candidate.
0x00153660 | 0x142 | NONMATCHING | 4 | CMusicPlayer::NextSong. Case 1/5 loop: game keeps try counter in a plain stack slot and shares the m_d0=1/-1 tail; ours needs a volatile counter to stop it merging with the index. Permuter candidate.
0x001C9F10 | 0x162 | NONMATCHING | 5 | CListenerRef::Update(pos, time). Only the merged velocity's scratch regs differ (game x/y/z = ECX/EAX/EDX, ours EAX/ECX/EDX).
0x00153390 | 0x166 | NONMATCHING | 3 | CMusicPlayerImpl::Func_153390. Flags byte kept in DL then copied to AL in the game; m_streamState=4 store scheduled after the strstr arg pushes. Rest equal.
0x001CD9F0 | 0x17A | MATCH | 4 | CSoundPlayer::PlayLooped (and esp,-16 frame; two CVec4 locals).
Matched 1 / attempted 6 / assigned 6. progress.py: audio_019 3/6 (unchanged), audio_020 31/39 (unchanged), audioengine 50/66 (was 49), camera_008 0/1 (unchanged, still compiles), audio_021 10/11.

New matching rules
- A byte counter loaded as `unsigned char n = p->m_x; for (i = 0; i < n; ...)` gives `mov al,[..]; movzx ebx,al` (cast to int at load gives movzx directly): 0x1CD9F0. Order locals as the loads appear (handle before count in loop 1, count before handle in loop 2).
- A struct {int value; Param p;} vs separate locals made no difference for 0x152CC0 (same schedule).
- CONV_STACK(config) is needed on InitEngine (config otherwise lands in EDI, ret 0 instead of ret 4 because LTCG sees it as a register arg).
- A stand-in whose `this` must be EDI: give a local `t` three uses after an opaque g_fp() call (then this takes EDI, t ESI). Used for CSoundBankList::Init (0x1C9B30).

Split corrections: none.

Merge items (headers; additions only)
- include/audio/dspfilter.h: added struct SDspParam, RwDspPushParam (0x20A1B0, cdecl), g_dspJitterBase (0x3EC430), g_dspJitterRange (0x3EC434), g_dspJitterRandom (0x47A078; struct CRandom fwd-declared).
- include/cg1/audioengine.h: added SListenerObj, AudioCreateListenerObj (0x1F7A90), AudioAttachEffects (0x20A1F0), SPlayerInit, CListenerRef::Update (0x1C9F10), StartChannel (0x1CAE30, stdcall ret 8).
- include/audio/soundparams.h: added CSoundBankList::Init(int a, void *effects, const void *table) 0x1C9B30 (this EDI, a EAX, effects ECX, table EDX) and CSoundPlayer::Init(SPlayerInit *) 0x1CD200 (init EAX, this on stack, ret 4); neither defined yet.
- include/audio/musicplayerdata.h: added g_eaTraxMatch (0x3EC440, "EATraxD") and CMusicPlayerImpl::Func_153390.
- Note: CDspFilter in dspfilter.h stops at +0x54 and SDspFilterSlot unions it; Commit reaches +0x54..+0x60 through a local view struct. When the TODO(merge) in enginedsp.h is done, add kind (+0x54), count (+0x58), period (+0x5C), handle (+0x60).
- NextSong is defined as CMusicPlayer::NextSong but uses CMusicPlayerImpl fields (m_548, m_4bc, m_4c0, m_d2) via a cast; the CMusicPlayer view should gain them.
- audio_020.standins.cpp: removed the NextSong stand-in (now real in src), added strstr stand-in and g_eaTraxMatch. camera_008.drv.cpp: removed the Commit stand-in (real one now comes via camera_008.dsp.cpp, which gained RwDspPushParam and globals).
- audioengine.drv.cpp (harness): added stand-ins AudioCreateListenerObj, AudioAttachEffects, CSoundPlayer::Init, CSoundBankList::Init, CAudioStreamPool::Init, GetSystemTime, RwV3dLength, StartChannel; cases 55-57 in HarnessEntry.

Proposed symbols.csv rows
0x00152CC0,CDspFilter::Commit,function,thiscall-esi,high,p137_aud,pushes 6 params via 0x20A1B0 every m_5c-th call; period = 0xF + rand%0xA
0x0020A1B0,RwDspPushParam,function,cdecl,medium,p137_aud,(handle; SDspParam* {mode,id,data*,size}) RW DSP parameter push (outside LTCG)
0x001F7A90,AudioCreateListenerObj,function,cdecl,medium,p137_aud,(4;0;0) returns listener object (+0x64 gain +0x70 flags)
0x0020A1F0,AudioAttachEffects,function,cdecl,medium,p137_aud,(effects; listener) keeps EDX
0x001CD200,CSoundPlayer::Init,function,thiscall-eax-arg,medium,p137_aud,init=EAX {effects; listener set}; this stack; ret 4
0x001C9B30,CSoundBankList::Init,function,custom,medium,p137_aud,this=EDI a=EAX effects=ECX table=EDX
0x001CAE30,StartChannel,function,stdcall,medium,p137_aud,(channel; params) ret 8
0x001C9F10,CListenerRef::Update,function,thiscall-esi,high,p137_aud,pos=EAX time=stack; velocity from position delta; rejects jumps >100
0x00153390,CMusicPlayerImpl::Func_153390,function,thiscall-esi,high,p137_aud,pauses the current song stream and rebuilds the EATrax bank path
0x003EC440,g_eaTraxMatch,data,-,high,p137_aud,"EATraxD" needle
0x003EC430,g_dspJitterBase,data,-,medium,p137_aud,0xF
0x003EC434,g_dspJitterRange,data,-,medium,p137_aud,0xA
0x0047A078,g_dspJitterRandom,data,-,high,p137_aud,CRandom used by CDspFilter::Commit
0x003F7B84,g_audio3F7B84,data,-,low,p137_aud,-1 = unset (InitEngine resets to 0); also 3F7B88 and 3F7B8C

Context pack errors/gaps
- Callee 0x20a1b0 was labelled "CDspFilter::Commit" (grep of the decl by address matched the comment): it is an RW DSP cdecl (handle, SDspParam*), not Commit.
- 0x2f575b is IDirectSoundStream_Pause (already used in audio_020.cpp); the pack listed it as unknown XDK stub.
- NextSong pack size (0x158) vs 0x142: the pack noted it; also no field names for m_548/m_4bc/m_4c0 in the CMusicPlayer view it chose.
- Callee conventions for 0x1cd200 / 0x1c9b30 had no decls: the pack could suggest member forms (this-on-stack with first arg EAX).
- Pack's globals 0x3ec430/0x3ec434 were labelled g_sfxGainCScale+0xc/+0x10; they are separate ints.
