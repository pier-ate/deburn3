p155_aud report
va | size | status | attempts | note
0x00151D30 | 0x189 | NONMATCHING | 8 | CTrackAudio::Func_151D30; structure/convention match; induction pointer racer+0x44 vs game racer+0x48; g_audio3EC410 load/push scheduling
0x0014E7D0 | 0x18E | NONMATCHING | 8 | CTrackAudio::Func_14E7D0; only reg choice (ECX vs EAX for emitter pointer, EDX vs ECX for pushed t); 0x14F3E0/0x14F690 stand-ins unverified
0x00137460 | 0x192 | MATCH | 3 | VehicleAudioFunc137460 (needed `if (voiceA) return;` before params, volume store between priority and looped)
0x00137950 | 0x197 | MATCH | 4 | CRacerSound::Func137950 (m_bc=0 before params; m_sound before boost local; boost*0.25 then +0.25 as two statements)
0x00142CD0 | 0x19D | NONMATCHING | 8 | AmbientLoopStartSkid; instruction set/sound pick match; CSoundParams default-store scheduling around push ebx/ebp and CRandom step differs (same family as 0x142990)
0x00150480 | 0x19F | NONMATCHING | 8 | CTrackAudio::Func_150480; convention, flow, out-of-line ctor match; XMM allocation differs (game hoists 1.0 into XMM4; ours spills)

Matched 2 / attempted 6 / assigned 6. progress.py audio_014 19/33, audio_015 9/20, vehicleaudio: no regression (UpdateCommon was already NONMATCHING).

New matching rules
- A 'CSoundParams ctor out of line (this=EAX)' in a function that also needs inlined asm helpers (ClampF): do not use #pragma inline_depth(0) (it also out-lines ClampF / At<>): use raw storage + a static __declspec(noinline) ConstructSoundParams helper (already in audio_015.cpp); that gave the right convention and edx preserved.
- A custom-convention member (this=EAX,pos=EDX,t=XMM0) needs a driver caller from a noinline helper without aligned locals (FadeCaller) only in combination with the helper; the convention was fixed by the noinline ctor helper, not by the caller.
- Early `if (x->m_voiceA) return;` before the CSoundParams local gives push esi/edi after the test (0x137460).
- Uninitialised bool declared before a loop and assigned inside it reproduces `mov ebx,[esp+0x10]` for zero iterations (0x151D30).

Split corrections: none.

Merge items (headers, additions only)
- include/audio/vehicleaudiomgr.h: added VehicleAudioFunc137600 decl (0x137600, racer=EAX, va on stack, ret 4) and `extern float g_aiBoostOutVolume;`
- include/audio/audio014.h: added AmbientLoopStartSkid (0x142CD0), `struct CRandom; extern CRandom g_random40FBB8;`
- include/audio/trackaudio.h: added Func_14F690, Func_14F3E0, `extern float g_audio3EC410;`; CHANGED Func_150480 last param int -> bool (all other callers are stand-ins/removed; src callers pass literals).
- Definitions needed in ltcgfull: g_aiBoostOutVolume (0x47A020), g_random40FBB8 (0x40FBB8, inside g_soundMgr), g_audio3EC410 (0x3EC410); harness drivers define them.

Proposed symbols.csv rows
0x00137460,VehicleAudioFunc137460,function,stdcall,high,p155_aud,starts timed voice pair (va and racer on stack)
0x00137600,VehicleAudioFunc137600,function,custom(eax racer; stack va; ret 4),medium,p155_aud,tail of 0x137460 (not decompiled)
0x00137950,CRacerSound::Func137950,function,custom(ecx racer; stack va; ret 4),high,p155_aud,releases timed voices and restarts boost-level voice
0x00142CD0,AmbientLoopStartSkid,function,stdcall,high,p155_aud,starts skid voice for CAmbientLoop
0x0014F3E0,CTrackAudio::Func_14F3E0,function,custom(eax pos; ecx this; xmm0 t),low,p155_aud,not decompiled
0x0014F690,CTrackAudio::Func_14F690,function,custom(eax pos; stack this,t; ret 8),low,p155_aud,not decompiled
0x0047A020,g_aiBoostOutVolume,data,,medium,p155_aud,float volume used by 0x137950 for non-player racers
0x0040FBB8,g_random40FBB8,data,,medium,p155_aud,CRandom (a,b) inside g_soundMgr
0x003EC410,g_audio3EC410,data,,medium,p155_aud,float 0.8 track loop volume
0x0039CBE0,kFadeSoundId,data,,medium,p155_aud,CgsID 0x5950A10FDA1B4380 bank sound id used by 0x150480

Context pack gaps
- 0x142CD0 had no `this` struct: it is CAmbientLoop (fields 0x0C/0x10/0x14 = skid sounds set by 0x142550); pack gave none.
- 0x137460/0x137950 racer struct (CRacerStart) and 0x137600 callee were not identified; 0x39CBE0 is a CgsID constant (pack only showed dword).
- Pack listed 0x150480/0x14E7D0/0x151D30 existing stand-ins only as "no stand-in"; they were in harness/audio/audio_015.callees.cpp (removed, replaced by real definitions plus new stand-ins for 0x14F690/0x14F3E0).
