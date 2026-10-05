p201_aud report
================
va       | size  | status       | attempts | note
0x13F3F0 | 0x21e | NONMATCHING  | 7 | CAudioGame::UpdateTakeLoop (this=EDI). Everything matches except the duck store: game does mulss [-0.92]; addss; store g_audio3EBFD0 before reloading the timer, ours folds r*-0.92+1 into `1 - r*0.92` (subss) and stores later.
0x151490 | 0x224 | MATCH        | 3 | CTrackAudio::Func_151490(const CVec3f *pos /*EAX*/, bool flag /*CL*/, float t); this and t on the stack, ret 8.
0x14CEC0 | 0x226 | NONMATCHING  | 4 | CAudioGame1150::Release (this is g_trackAudio). Only scheduling: game hoists the next loop's voice load/cmp above the previous loop's two m_sounds zero stores.
0x149DB0 | 0x22a | NONMATCHING  | 6 | EngineListenerResponse(gainOut=EBX, pitchOut=EDI, slot stack, src=EAX) __stdcall. Body/x87/calls match; params homes differ (src EDI, gainOut stack, ret 8 vs ret 4) and listener vector copy scheduling.
matched 1 / attempted 4 / assigned 4. progress.py: audio_015 10->11, C_vt_003AD188 40/43 (unchanged), audio_014 22/37 (unchanged), camera_007 0/1 (unchanged).

New matching rules
- Float exprs fed to `fabs()` (CRT intrinsic, not core/maths.h Abs) are computed in x87 and interleaved with SSE (fld a; ...; fmul dword b; ...; fabs; fstp): 0x149DB0 first |dist*cos|. The Abs() helper gives the `movss [slot]; fld; fabs; fstp` form instead; both appear in the same function.
- A CTrackAudio member helper (Jitter 0x14A6B0) is out of line elsewhere but inlined at 0x151490: write the RNG step + `r*scale*amount*2+1-amount` by hand (MATCH). Keep the sound pointer in a local (`CSound *sound = FindBankSound(..)`), else LTCG re-reads params.m_sound into ESI and pushes ESI at entry.
- PlaceVoice 0x1CA9A0 is __stdcall (ret 8): declared __stdcall in include/camera/emitterspec.h; a plain declaration gives a caller-pop stand-in/`add esp,8` call.

Split corrections: none.

Merge items (headers, additions only)
- include/audio/audiogame.h: CAudioGame::UpdateTakeLoop (0x13F3F0); extern float g_audio5A8558 (0x5A8558 .data, 0.0) and g_audio3EC22C (0x3EC22C .data, 2.0).
- include/camera/emitterspec.h: extern void __stdcall PlaceVoice(SVoice*, const SEmitterPlace*) (src/camera/camera_007.cpp's local plain extern removed; harness/camera/camera_007.drv.cpp stand-in made __stdcall).
- include/audio/audio014.h: CSoundCurve::EvalPitch (0x1432A0, this=EDX, a=XMM0, b stack, ret 4; not decompiled, stand-in in harness/audio/audio_014.doppler.cpp); EngineListenerResponse declaration.
- include/audio/trackaudio.h: CTrackAudio::Func_151490.
- CAudioGame1150 is CTrackAudio (g_trackAudio 0x40F270): TODO(merge) one type. CAudioGame1150::Release is now defined in src/audio/audio_015.cpp; harness/audio/C_vt_003AD188.release.cpp keeps its own stand-in (different harness TU).
- 0x40B830 (g_soundMgr+0x520) = CListenerSet::m_listeners[0] = C_vt_003AD188 control; +0xC active flag, +8 CSoundListener; listener +0x30 pos, +0x3C vel, +0x54 facing.

Files touched: src/audio/{audio_015,C_vt_003AD188,audio_014}.cpp, src/camera/camera_007.cpp (decl line only), harness/audio/{audio_015.drv,C_vt_003AD188.drv,C_vt_003AD188.audiogame,audio_014.drv}.cpp, new harness/audio/audio_014.doppler.cpp, harness/camera/camera_007.drv.cpp.

Proposed symbols.csv rows
0x0013F3F0,CAudioGame::UpdateTakeLoop,function,thiscall-edi,medium,p201_aud,take-loop timer +0x3D30 fades the take cue volume and g_audio3EBFD0 duck
0x00151490,CTrackAudio::Func_151490,function,custom-pos-eax-flag-cl-stack-this-t,high,p201_aud,starts the car-alarm style one-shot (bank sound 0x4ED677740EA40000)
0x00149DB0,EngineListenerResponse,function,stdcall-eax-ebx-edi,medium,p201_aud,doppler/distance pitch+gain of a vehicle sound slot via curve at slot+0x9C
0x001432A0,CSoundCurve::EvalPitch,function,custom-edx-xmm0-stack,low,p201_aud,not decompiled; called by 0x149DB0
0x005A8558,g_audio5A8558,data,,low,p201_aud,.data float 0.0 take-loop fade point
0x003EC22C,g_audio3EC22C,data,,low,p201_aud,.data float 2.0 take-loop fade length

Pack gaps (for ctxpack)
- 0x14CEC0: pack did not say CAudioGame1150 is the CTrackAudio object (+0x20 etc. are CLayeredLoop voices); found via g_trackAudio 0x40F270 = +0x1150.
- 0x1CA9A0 convention (__stdcall) was not in a header; only an extern in camera_007.cpp.
- 0x149DB0: callee 0x1432A0 undecompiled with this=EDX had no declaration; the caller (0x149730) is not decompiled so the driver call shape came from the caller disassembly (ebp = slot pushed, eax = src, edi/ebx = outs).
- Notes for ctxpack: the `[0x40b830]` read was labelled g_soundMgr+0x520 but it is a CListenerSet slot holding the C_vt_003AD188 control.
