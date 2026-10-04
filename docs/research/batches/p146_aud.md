Batch p146_aud report

va | size | status | attempts | note
0x0014E960 | 0x110 (pack: batch said 0x160; ends at 0x14EA70) | NONMATCHING | 3 | body, both jump tables, pos copy match; only the Func_14E780 call differs (that callee's own convention is NONMATCHING: ours type=ESI, flag=DL; game type=EDX, flag=CL)
0x001372F0 | 0x162 | NONMATCHING | 4 | body/order/convention (this=ECX, racer on stack, ret 4 via PIN_METHOD) match; only the 0x137D90 call differs (game racer=EAX, va=ECX; ours va=EAX, racer=EBX because UpdateVoiceC itself is NONMATCHING). 0x136120 stays MATCH.
0x0013DCA0 | 0x16D | NONMATCHING | 5 | calls/callee-pop shape match; float scale/temp scheduling differs (frame 0x3c vs 0x4c; game keeps 3.0/1.0 in XMM0/XMM4 stored into four operator*(float) temps early, builds both CVec4 from XMM1/XMM2)
0x00142990 | 0x170 | NONMATCHING | 8 | same instruction set and registers; CSoundParams default stores are interleaved with push ebx / stack-arg load in the game, ours schedules most before the push
Counts: 0 matched / 4 attempted / 4 assigned. progress.py: audio_015 9/17, vehicleaudio 7/15, audio_014 17/29 (no regressions).

New matching rules
- A member that the game reaches with this=ECX + a stack arg (0x1372F0) needs PIN_METHOD in the driver (R1 declared convention) once it is defined in src; the old stand-in's PIN_METHOD must be kept when replacing the stand-in by the real body, else this arrives in EAX and the matched caller 0x136120 regresses.
- Wheel-array pointers: compute `base = &car->m_wheels[k]` once and use base[0], base[1] (game shares one k*0xC0 add); indexing m_wheels[1+k] and m_wheels[k] separately duplicates the multiply.
- `if (m_timer == 0.0f)` gives ucomiss/lahf/test ah,0x44/jp (no ja/jb).
- Two identical inner switches under an outer switch (byte-index outer table 0,0,0,0,0,1,1; two 8-entry dword inner tables) reproduce by writing the inner switch twice with duplicated case bodies; the shared `test dl,dl` block comes from `if (m_a->m_type != 0)` in one arm and `if (m_b->m_type != 0)` in the other (read the type into a signed char local BEFORE the CVec4 copy to get dl loaded first).

Split corrections
- 0x0014E960: size is 0x110 (0x14E960-0x14EA70), not 0x160; the jump tables 0x14EA70..0x14EAC0 follow it.

Merge items (include/ additions only)
- include/audio/vehicleaudiomgr.h: CEngineLayers::Update(const CRacer*) (0x13DCA0); extern g_layerScaleA/g_layerScaleB (0x3EC208/0x3EC20C floats, 1.0/3.0, .data not const); struct CVec4 fwd decl; UpdateLayerGroup (0x13DE10 stand-in decl, __stdcall, wheels=EAX grounded=ECX + 8 stack); VehicleAudioFunc137460 (stdcall va,racer), VehicleAudioFunc137AF0 (racer=ECX, va=ESI), CRacerSound::Func137950 (this=ECX racer, va stack).
- include/audio/audio014.h: AmbientLoopStart(CAmbientLoop*) __stdcall (0x142990).
- include/audio/trackaudio.h: CCueCar/CCueEmitter/CTrackCue types, g_cueTable (0x73767C), CTrackAudio::Func_14E960, Func_14E7D0 (this+t on stack, cue=ESI, pos=EDI), Func_150480 (this=EAX,pos=EDX,t=XMM0, flag stack).
- Harness: vehicleaudio.drv.cpp gained stand-ins for 0x13DE10/0x137460/0x137AF0/0x137950, defines g_slotCars/g_layerScaleA/B/g_worldTime and removed the old CVehicleAudio::UpdateCommon stand-in (now real; vehicleaudioai.drv.cpp keeps its own CVehicleAudioAI view stand-in). audio_015.callees.cpp: stand-ins for Func_14E510/14E7D0/150480. audio_014.drv.cpp calls AmbientLoopStart.
- Any other harness that defines CVehicleAudio::UpdateCommon or links src/audio/vehicleaudio.cpp must drop its stand-in (grep'd: only vehicleaudio.drv.cpp).

Proposed symbols.csv rows
0x0014E960,CTrackAudio::Func_14E960,func,thiscall(this=EAX;cue=ECX),low,p146_aud,two-level dispatch on cue emitter types
0x0014E7D0,CTrackAudio::Func_14E7D0,func,custom(this+t stack;cue=ESI;pos=EDI;ret 8),low,p146_aud,callee of 0x14E960 not decompiled
0x00150480,CTrackAudio::Func_150480,func,custom(this=EAX;pos=EDX;t=XMM0;flag stack;ret 4),low,p146_aud,callee of 0x14E960 not decompiled
0x0073767C,g_cueTable,data,,medium,p146_aud,byte table indexed by CCueCar::m_220[2]
0x001372F0,CVehicleAudio::UpdateCommon,func,thiscall(this=ECX;racer stack;ret 4),high,p146_aud,
0x0013DCA0,CEngineLayers::Update,func,custom(this=EBX;racer=EDI),medium,p146_aud,
0x0013DE10,UpdateLayerGroup,func,custom(wheels=EAX;grounded=ECX;8 stack;ret 0x20),low,p146_aud,0x6C0 bytes not decompiled
0x00137460,VehicleAudioFunc137460,func,stdcall(va;racer;ret 8),low,p146_aud,not decompiled
0x00137AF0,VehicleAudioFunc137AF0,func,custom(racer=ECX;va=ESI),low,p146_aud,not decompiled; and esp,-16 frame
0x00137950,CRacerSound::Func137950,func,thiscall(this=ECX racer;va stack;ret 4),low,p146_aud,not decompiled
0x00142990,AmbientLoopStart,func,stdcall(loop;ret 4),medium,p146_aud,plays 2 pitched voices (2.0x/2.05x rate)
0x003EC208,g_layerScaleA,data,,medium,p146_aud,float 1.0 in .data (non-const)
0x003EC20C,g_layerScaleB,data,,medium,p146_aud,float 3.0 in .data

Context pack gaps
- 0x14E960/0x13DCA0 packs had no struct for the callee 0x13DE10's 8 stack args; had to read call sites by hand.
- Pack gave 0x14E960 size 0x160 in the batch list but 0x110 in the body (the tool's own note; the batch list is wrong).
- Pack did not warn that vehicleaudio.drv.cpp already holds a stand-in for the function being defined (UpdateCommon) that must be deleted; nor that 0x142990's caller (0x142690) had no definition (driver call added by hand).
- Stand-in lookups for tail callees (14E510) only found harness/physics/corona.drv.cpp, not usable in audio_015's TU.
