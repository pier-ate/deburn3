Batch p105_aud report

va | size | status | attempts | note
0x001357E0 | 0x117 | NONMATCHING | 4 | CVehicleAudioAI::Init: this in EDI/bank in ESI (game this=ESI, bank=EDI); slot search forms slot via lea [i*0xd0+0x40ED88]
0x00149A10 | 0x11a | MATCH | 1 | CVehicleSoundBank::Update (Release(); per-entry stream/voice stop; Unload bank)
0x00148080 | 0x107 (pack said 0x11c; jump table at 0x148188 follows) | NONMATCHING | 4 | AmbientSlotStartHorn: pushes of ESI/EDI placement + CSoundParams store schedule; calls/convention match
0x00146360 | 0x11e | NONMATCHING | 5 | NextHornSoundId(bool in BL, state in ESI): convention + body to counter update match; game shares n>=36 / '0'+n tail, ours duplicates
0x00149150 | 0x11f | MATCH | 2 | AccumulateVoiceJitter(racer=EDI, state=ECX, acc=EBX) (leaf, three-reg convention came out on its own)
0x0013F2C0 | 0x124 | MATCH | 1 | CAudioGame::StartTakeLoop (this=EDI)

Counts: 3 matched / 6 attempted / 6 assigned. TU progress: audio_014 17/26, vehicleaudioai 6/9, C_vt_003AD188 39/40 (no regressions).

New rules / observations
- 0x146360: an uninitialised local read on the fall-through of an if/else-if chain compiles to a load of its (shared) stack slot; two such locals of non-overlapping lifetime share one slot ([esp+3]).
- A leaf with 3 pointer params and no calls (0x149150) gets ECX/EBX/EDI direct (EAX/EDX used as temps): no stand-in tricks needed, just call it from the driver.
- Out-of-line CgsIDToString + open-coded trim loop `for (p=&buf[11]; *p==' ' && p>=buf; p--) *p=0` is what 0x146360 does (CgsIDToTrimmedString is NOT called out of line there).
- CAudioGame at 0x40E120 is also named g_vehicleAudioMgr in the pack: the +0x3D30/+0x3D34 fields (0x13F2C0 this=EDI) show the 0x40E120 object is CAudioGame, not just CVehicleAudioMgr.
- kMenuSound (0x40B7F4) is really &g_soundMgr.m_banks (this of CSoundBankList::Load/FindSound), not a CgsID.

Split corrections: none. 0x148080 is 0x107 bytes (ends 0x148187), followed by a 5-entry jump table 0x148188-0x14819B.

Merge items (header additions only)
- include/audio/vehicleaudiomgr.h: CVehicleAudioAI::InitCommon(CgsID,int) declaration (0x136F80, shared with CVehicleAudio::InitCommon; the AI view needs its own member declaration; the harness defines a stand-in).
- include/audio/audio014.h: AmbientSlotStartHorn (0x148080), CVoiceJitter, g_voiceJitterAmp/Period/Base (0x3EC2EC/0x3EC2F0/0x3EC2F4), AccumulateVoiceJitter (0x149150).
- include/audio/audiogame.h: CAudioGame::StartTakeLoop (0x13F2C0). m_3d30 is really a float (3.0f stored through a cast) and m_3d34 a CSoundHandle*/CVoice*.
- src/audio/audio_014.cpp declares `extern float g_breakerRandScale;` locally (fx/fxtypes.h clashes with physics/corona.h).
- Harness: removed CVehicleAudioAI::Init stand-in from harness/audio/vehicleaudioai.drv.cpp and CVehicleSoundBank::Update from audio_014.drv.cpp (now real); added audio_014.cgsid.cpp (real valuedb_001), CSoundBankList::FindSound stand-in in audio_014.standins.cpp, CSoundHandle::Stop stand-in in C_vt_003AD188.audiogame.cpp.

Proposed symbols.csv rows
0x00146360,NextHornSoundId,func,custom(bl=high;esi=state),high,src/audio/audio_014.cpp,picks next horn variant id (traff_horn14 / truck_horn12)
0x00148080,AmbientSlotStartHorn,func,stdcall,high,src/audio/audio_014.cpp,starts horn voice of an ambient slot
0x00149150,AccumulateVoiceJitter,func,custom(edi=racer;ecx=state;ebx=acc),high,src/audio/audio_014.cpp,sine jitter of engine voice level
0x0013F2C0,CAudioGame::StartTakeLoop,func,thiscall(edi),high,src/audio/C_vt_003AD188.cpp,looped take cue (+0x3D34 handle +0x3D30 timer)
0x003EC2EC,g_voiceJitterAmp,data,,medium,src/audio/audio_014.cpp,float 250
0x003EC2F0,g_voiceJitterPeriod,data,,medium,src/audio/audio_014.cpp,float 1.2
0x003EC2F4,g_voiceJitterBase,data,,medium,src/audio/audio_014.cpp,float 0.5

Context pack gaps
- 0x148080 size (pack header said 0x11c, true end 0x148187); pack did not say the +0x40E120 object is CAudioGame.
- 0x146360 had no type/decl for the callee struct (state+0xD1/+0xD2) and no hint it returns a CgsID in EDX:EAX.
- kMenuSound label is the bank list, not a CgsID.
