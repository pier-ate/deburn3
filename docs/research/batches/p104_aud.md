p104_aud report

va | size | status | attempts | note
0x00140DF0 | 0xfc | MATCH | 1 | CSfxPlayer::PlayBoostGain (this=EAX); id 0x558557275C523400, volume global 0x3EC26C (g_boostGainVolume = 1.0f); Play twice, flag 0x10 on each
0x001551E0 | 0xe2 | MATCH | 2 | Func_1551E0 __stdcall(char*); two vcalls slots 36/37 on g_session+0x1B8, 7-entry switch; `bool multi=false; if(..==1) multi = ..>1;` gives setg/test/je
0x00143190 | 0x103 | MATCH | 2 | CSoundCurve::Eval(a=XMM0,b stack) this=ESI; needed statement-by-statement float chain (variants sep2)
0x00147CE0 | 0x108 | NONMATCHING | 6 | CAmbientSlot::Retire; 4 diff lines: game stores +0x124 and [this]=0 before loading m_voice(+0x10), ours loads it first (same as 0x147700)
0x0014A2D0 | 0x10a | MATCH | 2 | CVehicleSoundSlot::Stop (virtual slot 3); store order looped, priority, maxDistance; id/bank loaded via a local id pointer
0x00148400 | 0x116 | MATCH | 1 | CAmbientSlot::UpdateParams(rateMul, volMul) this=EAX ret 8; params.m_sound stays 0 (sound only supplies the sample rate)
TU counts after: audio_014 15/22, audio_020 29/34, C_vt_003AD188 38/39 (no regressions). Matched 5 / attempted 6 / assigned 6.

New matching rules
- Float expression with a memory operand the game loads first: break it into separate statements (hi = m_08; hi = hi*p2; hi = hi*m_20; ...) to stop the compiler commuting operands.
- `setg al; test al,al; je` vs `jle` for `if (a==1 && b>1)`: a bool local assigned in the inner if (`multi=false; if(a==1) multi=b>1; if(multi)`) reproduces the setcc form.
- CSoundParams store order: write m_looped, m_priority, then m_maxDistance to get the game's byte stores before the float store (0x14A2D0).

Split corrections
- 0x1551E0 size is 0xE2 (ends 0x1552C2), jump table 0x1552C4-0x1552DF follows. 0x140DF0 is 0xFC but 0x140EE8 ret ends the code (0x140EEC int3).
- 0x145F60 (calls 0x147CE0 per slot, loop over 16 slots at +0xF0) is not in audio_014.cpp's FUNCTION list; CAmbientSlots::ReleaseAll 0x146280 calls 0x147700, not 0x147CE0.

Merge items (headers, additions only)
- include/audio/sfxplayer.h: CSfxPlayer::PlayBoostGain() 0x140DF0
- include/audio/audio014.h: struct CSoundCurve (Eval 0x143190); CAmbientSlot::UpdateParams 0x148400, CAmbientSlot::Retire 0x147CE0; extern int g_activeAmbientSlots (0x4A1DC8; no src definition yet, harness drv defines it)
- src/audio/C_vt_003AD188.cpp defines float g_boostGainVolume (0x3EC26C) next to g_boostLossVolume (not in a header)
- harness: removed Func_1551E0 stand-in from audio_020.standins.cpp (now real); removed CVehicleSoundSlot::Stop stub from audio_014.drv.cpp; added FindBankSound/StartVoice/CVoice::SetParams stand-ins to audio_014.standins.cpp; audio_020.drv.cpp defines g_session (fake vtable)

symbols.csv rows
0x00140DF0,CSfxPlayer::PlayBoostGain,function,thiscall,likely,p104_aud,boost bar cue played twice; this=EAX; caller 0x4CC8A
0x003EC26C,g_boostGainVolume,data,,likely,p104_aud,float 1.0
0x00143190,CSoundCurve::Eval,function,thiscall,likely,p104_aud,this=ESI a=XMM0 b stack ret 4; callers 0x148BEC 0x149FCA
0x00147CE0,CAmbientSlot::Retire,function,thiscall,likely,p104_aud,this=EDI; Release plus g_activeAmbientSlots--; callers 0x145F85 0x1461AD 0x147CA3
0x0014A2D0,CVehicleSoundSlot::Stop,function,thiscall,likely,p104_aud,virtual slot 3 of 0x3AD190
0x00148400,CAmbientSlot::UpdateParams,function,thiscall,likely,p104_aud,this=EAX ret 8; caller 0x1476DF
0x004A1DC8,g_activeAmbientSlots,data,,low,p104_aud,dec'd by 0x147CE0 when slot+0x120==7

Context pack gaps
- Pack gave no name/semantics for 0x3EC26C (found next to g_boostLossVolume) and did not say 0x145F60 is missing from the TU source.
- 0x1551E0's vcall slot types (g_session+0x1B8 object, +0x1BC record) are not in any header; defined locally in audio_020.cpp.
