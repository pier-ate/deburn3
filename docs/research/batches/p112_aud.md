p112_aud report
===============
va | size | status | attempts | note
0x00153E50 | 0x114 | MATCH | 5 | CMusicPlayer::Update (this=EAX). mode loaded once into a local (volatile m_mode), `bool allowStart` via if/else, switch(m_mode) re-read; cases 1,2 -> Func_1544C0, 4 -> Func_154800, 5 -> Func_154A70, 6 -> cue-bank ifs and return; tail call Func_152F30. Stand-in for 0x152F30 must take this in EAX and copy to ESI: write `char *q = (char*)this + g_x` (pointer derived from this), used after the call.
0x001CB480 | 0x12E | NONMATCHING | 6 | PoolElemInit. Calls/stores match in order; the game zeroes m_info then m_handle through two inlined pair stores with fresh zero regs (xor edx / xor ecx, this=EAX copy of EBP) and stores m_16c before the alloc pushes; ours merges zeros into EBX (forceinline) or schedules them early (plain inline).
0x0014A0D0 | 0x12F | NONMATCHING | 8 | CVehicleSoundSlot::Set (virtual slot 1). Frame (0x3E8, out[12][20]), prologue, branch structure, regs of this=EBP/src=ESI match. Left: GetEngineParams arg set-up order (src before out), loop register homes (game: EDI walker for second voice set, EBX reloaded voice, gain+counter on stack; ours EBX walker / EDI voice; depends on the Update3D stand-in's saved registers). Good permuter candidate.
0x001CD620 | 0x122 | NONMATCHING | 8 | CSoundPlayer::Update. Convention matches (this=EDI, XMM0, ret 0xC; CONV_STACK(time) keeps the dead middle stack slot). Left: the game walks the channels via a pointer to handleB (esi=+0x2324, lea eax,[esi-0x20] for Update), busy test setne/test al, keep flag test/ja, free-stack store operand order [edi+ecx] vs [ecx+edi]. The `(flags & 1) > 0` form gives ja but moves this to ESI.
0x00142550 | 0x140 | NONMATCHING | 3 | CAmbientLoop::Init (now bool; returns m_bankA == 0). Body matches in order; the game has an `and esp,-8` provider frame and shared fail epilogue, ours gets `sub esp,0xC` (aligned entry via the real CAmbientSlots::Reset). Not tried: ALIGN_UNTRUSTED_CALL / making Init a provider.
0x001486D0 | 0x149 | not-attempted | 0 | out of budget (needs FindListener, SetParams out-of-line, `and esp,-16` frame; see ctxpack).

Counts: matched 1 / attempted 5 / assigned 6. TU progress after: audio_020 31/36, audioengine 49/63 (no regression: 49 before), audio_014 17/28 (17 before).

New matching rules
- A callee taking `this` in EAX whose caller holds this in ESI: stand-in should derive a pointer from this (`q = (char*)this + g_x`) used after calls, so this arrives in EAX and is copied (0x152F30).
- Updating a stand-in's use of a float param (before vs after call) can flip the *caller's* register for `this` (CSoundPlayer::Update this EDI vs EAX via the Func_1CDBC0 stand-in): re-run convprobe match after touching callee stand-ins of a function others call.
- A middle unused stack param is compacted away under LTCG (ret 0xC -> ret 8); `CONV_STACK(p)` in the body keeps the slot without code.
- Two enginesoundcfg.h / audio014.h names collide (CSoundCurve): `#define CSoundCurve CSoundCurveCfg` around the include of audio/engineaudio.h.
- Unused-this/arg-compaction: a pinned PIN_METHOD makes the function standard thiscall (ECX + all four stack args), which is not the game's convention.

Split corrections: none.

Merge items (include/ additions/changes)
- include/audio/musicplayerdata.h: added CMusicPlayerImpl::Func_1544C0, Func_154A70 (this on stack), Func_154800, Func_152F30 (this=EAX).
- include/audio/musicplayer.h: added CMusicPlayer::Update() (0x153E50).
- include/audio/soundparams.h: added CVoice::Func_1CC700(float), CSoundPlayer::Func_1CDBC0(float).
- include/cg1/audioengine.h: added Rw1F9050 (5 ints, cdecl). PoolElemInit's SPoolElem is now defined in src/cg1/audio/audioengine.cpp (header keeps the opaque decl; the harness stub struct was removed).
- include/audio/audio014.h: CAmbientLoop::Init now returns bool (only audio_014 src/harness use it); added g_menuBankPath (0x3EC270), VehicleSlotEngineStep(params, slot, src) (0x149270, not decompiled).
- Removed harness stand-ins now real in src: CSoundPlayer::Update (audioengine.drv.cpp), PoolElemInit stub, CVehicleSoundSlot::Set (audio_014.drv.cpp), CAmbientLoop::Init (audio_014.standins.cpp). New stand-ins: audio_020.standins.cpp (Func_1544C0/154A70/154800/152F30, CInput::StartPressed this=EDX), audio_014.standins.cpp (GetEngineParams, LimitParamChange, VehicleSlotEngineStep, EvaluateCurves, Update3D, CSoundBankList::Load, g_menuBankPath), audioengine.drv.cpp (Rw1F9050, CVoice::Func_1CC700, CSoundPlayer::Func_1CDBC0).

Proposed symbols.csv rows
0x00153E50,CMusicPlayer::Update,function,thiscall-eax,likely,p112_aud,per-frame music control (mode step; Start restarts)
0x001544C0,CMusicPlayerImpl::Func_1544C0,function,stdcall,likely,p112_aud,mode 1/2 step of CMusicPlayer::Update (this on stack)
0x00154800,CMusicPlayerImpl::Func_154800,function,thiscall-eax,likely,p112_aud,mode 4 step
0x00154A70,CMusicPlayerImpl::Func_154A70,function,stdcall,likely,p112_aud,mode 5 step (this on stack)
0x00152F30,CMusicPlayerImpl::Func_152F30,function,thiscall-eax,likely,p112_aud,tail of CMusicPlayer::Update
0x001CB480,PoolElemInit,function,custom,likely,p112_aud,voice pool element init (effects=EAX scaled=ECX elem=ESI)
0x0014A0D0,CVehicleSoundSlot::Set,function,thiscall,likely,p112_aud,virtual slot 1 of vtable 0x3AD190: per-frame engine voices
0x00149270,VehicleSlotEngineStep,function,custom,likely,p112_aud,src=EAX slot=EDI params=EBX; not decompiled
0x001CD620,CSoundPlayer::Update,function,custom,likely,p112_aud,this=EDI b=XMM0 3 stack args ret 0xC
0x001CC700,CVoice::Func_1CC700,function,custom,likely,p112_aud,this=EAX d on stack ret 4 (per-voice update)
0x001CDBC0,CSoundPlayer::Func_1CDBC0,function,custom,likely,p112_aud,this=EAX d=XMM0 (3D listener update)
0x00142550,CAmbientLoop::Init,function,thiscall-eax,likely,p112_aud,returns bool (m_bankA==0)
0x003EC270,g_menuBankPath,data,,likely,p112_aud,char* to menu sound bank path (value 0x3AD1E8 "sound\generic.awd")

Context-pack corrections
- 0x14A0D0 is CVehicleSoundSlot::Set (virtual slot 1); the pack labels it AccumulateVoiceJitter ("already declared audio014.h:135" is 0x149150, a callee).
- 0x40B7F4 is &g_soundMgr.m_banks (CSoundBankList::Load's `this`), not kMenuSound.
- 0x3EC270 is a char* variable (value 0x3AD1E8), not "g_boostGainVolume+4".
- Pack reports 0x1CD620 `ecx(fwd 0x1cad10)` as a register input: artifact, `this` is EDI only; middle stack arg (+8) is unused but kept (ret 0xC).
- CPlayerChannel::Update reads as regs[eax ecx]: only EAX is the input.
- Pack lists 0x153E50 as 0x12C bytes; real size 0x114.
