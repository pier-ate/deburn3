Batch p21_aud report (Sonnet). Matched 8 of 10 assigned (all 10 attempted).

va | size | status | attempts | note
0x00135040 | 0x1f7 | MATCH | 5 | CSoundMgr::Init (this=EDI). Struct stores in the game's odd order; SetCount inlined via a forceinline copy; stand-ins needed this=EDI trick (see rules)
0x00135240 | 0x10e | MATCH | 3 | CSoundMgr::Start (this=EAX). TryAcquire called out of line for lock 0x3F9D04 and hand-inlined for 0x3FA67C
0x00135350 | 0x142 | NONMATCHING | 8+ (24-permutation brute force on four stores, see below) | CSoundMgr::ApplyOptions (this=EAX, options=EBX). Only differs in store/load scheduling (g_sfxScaleB load placed after the volume stores) and loop regs (count in EDX not ESI, byte load order)
0x001C9DE0 | 0x6c | NONMATCHING | 8 | CSoundBankList::Unload. Only 4 lines differ: free-list push loads [this+0x30] into EDX then ECX; game uses ECX for both. Tried Free/Raw structs, local prev/old, direct list->free->head, self-referential struct, forceinline unlink+push helper
0x001CA530 | 0x6d | MATCH | 4 | CSoundMgr::UpdateEngine. Needed the stand-ins right (see rules)
0x001CA710 | 0x6d | MATCH | 4 | CSoundMgr::ResumeVoices (this=ECX, PIN_METHOD in the driver; pool stand-ins mimic real shape)
0x001CB900 | 0x70 | MATCH | 2 | declared as CStreamVoice::Func_1CB900b (bool, this=ESI); Rw20C2D0/Rw1F9350 stand-ins call g_fp
0x001C9580 | 0x73 | MATCH | 2 | CMemStream::Read; shares forceinline AlignedSize with Write
0x001CCDD0 | 0x74 | MATCH | 3 | CVoice::IsPlaying (same code as CSound3D::IsPlaying; harness symbol is ?IsPlaying@CVoice@@QAE_NXZ)
0x001C9500 | 0x75 | MATCH | 3 | CMemStream::Write

Files touched
  src/cg1/audio/audioengine.cpp   (+ Write, Read, IsPlaying, Unload, Func_1CB900b, ResumeVoices, UpdateEngine)
  harness/cg1/audio/audioengine.drv.cpp (cases 25..31, stand-ins for 0x20C2D0, 0x1F9350, 0x1CB7E0, 0x1CE0B0/0x1CE980/0x1CE1B0, 0x1CD620, 0x1CAD10; PIN_METHOD ResumeVoices)
  src/audio/soundmgr.cpp (new), harness/audio/soundmgr.drv.cpp (new), harness/audio/soundmgr.valuedb.cpp (new, includes vehicleaudio.valuedb.cpp)
  progress.py: audioengine 30/32 (FindSound pre-existing NONMATCHING + Unload), soundmgr 2/3. Re-ran audio_002, C_vt_003AD188, input_001, camera_008, audio_015, vehicleaudio*: counts unchanged (9/15, 7/13, 5/7, 2/3, 34/35, 3/3, 1/1; camera_008 0/1 was already NONMATCHING).

New matching rules
- A helper the game writes as several early `return`s (AlignedSize: !align / !rem / pad) must be a __forceinline static function with those returns: the result then lands in one register (ECX) with `jmp` joins. Open-coding it with a local `pad`/`step` gave an extra ESI temp (CMemStream::Write/Read, 0x1C9500/0x1C9580).
- `bool f(){ unsigned char t = x & m; return t > 0; }` is what gives `xor al,al; cmp al,t; sbb eax,eax; neg eax`. `!= 0` and `(bool)t` give setne. Keep `unsigned char fl = flags; if (fl & 0x40) { fl &= 0x80; ... return fl > 0; }` (modify in place) to get `this` in EAX in CVoice::IsPlaying; the first form (separate locals) put `this` in ECX.
- `int refs = (unsigned char)byte; if (refs > 0) { byte = refs - 1; }` gives `movzx eax; test eax,eax; jle`; an unsigned char local gives `test al,al; jbe`.
- A member whose `this` the game keeps in ECX/EAX but ours lands on the stack (ret N+4, `mov ebp,[esp+0xc]`): the callee stand-ins are wrong, not the function. UpdateEngine/ResumeVoices got `this` on the stack until the player/pool stand-ins had the game's registers; PIN_METHOD (declared convention) fixes a thiscall target whose game convention is ECX (ResumeVoices).
- A stand-in's `this` register: ESI arrives directly if the stand-in never writes ESI. To push `this` to EDI make a local with MORE uses than `this` live across the calls (it takes ESI): OpenEngine 0x1CA4A0 stand-in needed `x` used 7 times, `this` 4 times. To get `this` into EAX for a callee stand-in use `this` once before the opaque call and never after (0x1CB7E0).
- Pool-style callee (CAudioStreamPool::SetPaused 0x1CE1B0, this=EBX, pause on the stack): write the stand-in as the real loop calling a per-element member stand-in (`CAudioStream::SetPaused`, CONV_STACK(pause), this=ESI); an inlined body put `this` on the stack.
- Identical-bodied cdecl stand-ins (AudioListenerPrepareA/B, AudioSetListenerMode) are folded by ICF ("addresses map inconsistently"): give each its own sink and a different tail.
- Struct stores to a stack config block (SSoundConfig, 0x135040) are emitted in a permutation of source order: copying the game's emitted order into the source (m_28, m_2c, surround, m_30, m_34, m_40, m_44, m_38, m_3c, m_1c, m_10) reproduced it exactly; the first four fields (11, table, 2, 4) must be written BEFORE the DSP Init call.
- `CListenerSet::SetCount(1)` inlined into a caller needs a forceinline copy with the same body (loop bound = the count param, `m_count==1` re-read); open-coding the count=1 case hoists the m_listeners[0] load above the m_count store.
- Volume-store scheduling in ApplyOptions (0x135350): the game's order (levelA store, B load, volume, volume2, mul, levelB store) was not reproduced by any of the 24 orders of the four statements via struct-field stores; input_001's global-store form does produce it, so the original probably wrote globals-like members; unresolved.

Split corrections
- None. 0x135040-0x1354A0 (soundmgr.cpp) holds exactly Init, Start (0x135240) and ApplyOptions (0x135350); nothing else. 0x13534e-0x135350 is padding.

Merge items (headers, additions only, all done in the tree)
- include/audio/soundmgr.h: forward decls CGameOptions/CFileDevice/CEngineDsp; AudioCreateListener (0x1F7150), AudioListenerPrepareA/B (0x1F77C0/0x1F7810); struct SSoundConfig (0x4C); externs g_sfxBankPath 0x3EBFC8, g_sfxVolumeCfg 0x3EBFD4, g_sfxVolumeGroup 0x3EBFD8, g_soundEngineTable 0x3EBFE0, g_soundEngineTable2 0x47A064; CSoundMgr::Init/Start/ApplyOptions/OpenEngine(0x1CA4A0, this=EDI ret 0x10)/InitEngine(0x1CA350, this=ESI ret 4).
- include/audio/soundparams.h: CSoundPlayer::Update(float b, float sfxVolume, float time, float d) 0x1CD620 (this=EDI, b=XMM0, rest stack, ret 0xC).
- include/audio/trackaudio.h: CStreamVoice::Func_1CB900b (bool, 0x1CB900) and Func_1CB7E0 (0x1CB7E0, this=EAX).
  MERGE: Func_1CB900 (void) already declared in this header is the same function as Func_1CB900b; it returns true (mov al,1). Change the existing declaration to bool and drop Func_1CB900b (callers ignore the result). Not done because existing declarations are not to be changed.
- include/camera/enginedsp.h: CEngineDsp::Init(void *effects) 0x1526A0 (this=ESI, effects=EAX).
- include/cg1/audioengine.h: Rw20C2D0(void*, int) and Rw1F9350(int, int) cdecl externs.
- include/audio/listener.h: extern C_vt_003AD188 g_listenerCtl[2] (0x411E80).
- MERGE (savegame.cpp): src/game/savegame.cpp declares `void ApplyAudioOptions(CAudioOptions*, const SGameOptions*)` at 0x135350 as a free function; it is really CSoundMgr::ApplyOptions(const CGameOptions*) (this=EAX, options=EBX). Its callers 0x16568 and 0x189A9 should call g_soundMgr.ApplyOptions(...). Also CAudioOptions (== g_soundMgr) is a CSoundMgr.
- MERGE (soundparams.h): CVoice and audio/sound3d.h's CSound3D are the same object; the code is defined as CVoice::IsPlaying.
- Globals the final link needs an owner for (declared extern in src/audio/soundmgr.cpp only): g_audioLockA (CLock 0x3FA67C), g_audioLockB (CLock 0x3FA69C), g_sfxVolumeStep (float 0.01, 0x3EC064; a .data global, not a pooled literal).

Proposed config/symbols.csv rows
0x00135040,CSoundMgr::Init,func,this=edi,matched,src/audio/soundmgr.cpp,opens engine; 1 listener; registers Master Sfx Volume
0x00135240,CSoundMgr::Start,func,this=eax ret=al,matched,src/audio/soundmgr.cpp,takes locks 3F9D04/3FA67C; loads generic bank; StopAll; ApplyOptions
0x00135350,CSoundMgr::ApplyOptions,func,this=eax options=ebx,likely,src/audio/soundmgr.cpp,NONMATCHING (store scheduling); was ApplyAudioOptions
0x001CA350,CSoundMgr::InitEngine,func,this=esi stack4 ret 4,guess,disasm,takes SSoundConfig (0x4C)
0x001CA4A0,CSoundMgr::OpenEngine,func,this=edi stack16 ret 0x10,guess,disasm,returns bool; args = m_6b54 m_6b58 0x801C0 0x400E0
0x001CB7E0,CStreamVoice::Func_1CB7E0,func,this=eax,guess,disasm,per-frame voice update (active flag +0x194)
0x001CD620,CSoundPlayer::Update,func,this=edi b=xmm0 stack12 ret 0xC,guess,disasm,player per-frame update (16 channels)
0x001526A0,CEngineDsp::Init,func,this=esi effects=eax,guess,disasm,creates the two engine DSP filters
0x0020C2D0,Rw20C2D0,func,cdecl,guess,disasm,RW audio; called per item by CStreamVoice::Func_1CB900b
0x001F9350,Rw1F9350,func,cdecl,guess,disasm,RW audio stream call (handle 0)
0x001F7150,AudioCreateListener,func,cdecl,guess,disasm,returns listener handle; args (0 4 0 0)
0x001F77C0,AudioListenerPrepareA,func,cdecl,guess,disasm,
0x001F7810,AudioListenerPrepareB,func,cdecl,guess,disasm,
0x0040B314,g_soundMgr.m_surround,data,,guess,src/audio/soundmgr.cpp,
0x003FA67C,g_audioLockA,data,,likely,src/audio/soundmgr.cpp,CLock (busy owner pad value); taken by CSoundMgr::Start
0x003FA69C,g_audioLockB,data,,likely,src/audio/soundmgr.cpp,CLock; taken by CSoundMgr::Init (value+pad go into SSoundConfig)
0x003EC064,g_sfxVolumeStep,data,,likely,src/audio/soundmgr.cpp,float 0.01 (.data)
0x003EBFC8,g_sfxBankPath,data,,likely,src/audio/soundmgr.cpp,-> "sound\generic.awd"
0x003EBFD4,g_sfxVolumeCfg,data,,likely,src/audio/soundmgr.cpp,-> ../export/ValueDB/Sound/Voice.cfg
0x003EBFD8,g_sfxVolumeGroup,data,,likely,src/audio/soundmgr.cpp,-> Sound/Voice
0x003EBFE0,g_soundEngineTable,data,,guess,src/audio/soundmgr.cpp,config table in SSoundConfig +4
0x0047A064,g_soundEngineTable2,data,,guess,src/audio/soundmgr.cpp,config table in SSoundConfig +0x28
(Existing rows to update: 0x001CA530 UpdateEngine, 0x001CCDD0 IsPlaying, 0x001CA710 ResumeVoices, 0x001C9DE0 Unload -> matched/NONMATCHING as above; add 0x001C9500 CMemStream::Write and 0x001C9580 CMemStream::Read, this=ebx stack8 ret 8, matched; 0x001CB900 CStreamVoice::Func_1CB900b this=esi, matched.)

Context pack errors / gaps
- 0x135350: "first reads ecx@13535c" is just `push ecx` reserving the outgoing float slot, not an argument (convention is eax=this, ebx=options only).
- 0x135350 is the out-of-line, struct-field version of CGameOptions::ApplySound (0x20860): +0x62D8/+0x62E4/+0x68F8/+0x6900/+0x6904/+0x6810/+0x683C/+0x63A4 are g_sfxVolume/g_sfxVolume2/g_sfxLevelA/B/g_soundMono/g_sfxAltMixer/g_sfxMixFlagsB/g_sfxMixFlagsA (0x4115E8 etc. = g_soundMgr + offset). The pack listed them as unnamed offsets.
- 0x135040/0x135240: the pack marked 0x3FA67C-0x3FA688 and 0x3FA69C-0x3FA6A8 as "g_3FA66C+0x..?"; they are two CLock objects (busy, owner, pad, value) with the TryAcquire body inlined; 0x3F9D04 is a third CLock passed by address.
- 0x1526A0 (callee) convention: this=ESI is g_soundMgr+0x6910 = g_engineDsp (0x411C20), effects=EAX; pack said "no decl".
- ctxpack gave no hint that a callee's stand-in `this` register decides the caller's own `this` home (UpdateEngine/ResumeVoices/Start); a "callee conv vs ours" SAME/DIFF table per stand-in (convprobe match) would have saved most of the iterations.
- tools/variants.py cannot vary a block that needs a preceding static helper (block must start with the function); and 24 permutations in one call exceed the tool timeout (ran in the background).
