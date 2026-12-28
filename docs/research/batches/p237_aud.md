Batch p237_aud report

va | size | status | attempts | note
0x001401F0 | 0x287 | MATCH | 8 | CSfxPlayer::Func_1401F0 (src/audio/C_vt_003AD188.cpp); this on the stack, ret 4
0x001481A0 | 0x256 | NONMATCHING | 8 | CAmbientSlot::UpdateParamsC (audio_014.cpp); 10 diff lines: FindListener arg order (edx before ecx), dot-product shuffle schedule, sound-data pointer chain registers
0x00154800 | 0x23c | NONMATCHING | 7 | CMusicPlayerImpl::Func_154800 (audio_020.cpp); structure/jump table/conv same, ~40 lines differ in scratch registers only
0x00153BE0 | 0x232 | not-attempted | 0 | tool-call budget used up on the other three

Progress (no regressions): audio_014 23/40, audio_020 31/41, C_vt_003AD188 42/45 (was 41).

New matching rules
- Two-dword inline compare of a CgsID read through a pointer: copy to a local `struct Id { unsigned lo, hi; }` and compare id.lo/id.hi (game loads both halves into registers before the compares); `unsigned __int64` and two direct `*(unsigned*)` loads give cmp-with-memory instead (0x1401F0).
- Else-arm order for `if (n == 0) A(); else B();` decides which call falls through: game's jne to B = write the == 0 arm first (0x1401F0 PlayGameShut/PlayPlayerLeft).
- A byte counter tested `cmp al,bl; jbe` = `if ((unsigned char)x > 0)`; plain `if (x)` gives je (0x1401F0 +0x69).
- Reload of a global in each arm (g_netSession.m_numPlayers) instead of a local keeps ESI out of the prologue (0x1401F0).
- Stand-in with this=EDI: add a local (`int k = (int)path`) used across several g_fp() calls so it takes ESI (CAudioStream::LoadBank stand-in, audio_020).
- A stand-in whose this must be in EAX but whose convention comes out all-stack: use `this` alone first (g_sink = (int)this; g_fp();) before the stack params.
- Doppler block (0x1481A0): `_mm_mul_ps(vel.v, _mm_load1_ps(&speed))` directly (not CVec4::operator*(float)) reproduces the speed spill slot reuse; copy the listener pos/vel through one CVec3f temp; params frame (0x88) needs that temp.
- CGameMode-style CNetSession global in a driver: define raw storage + /alternatename (extern "C" char X[]; char X[]) because CNetSession carries a CLobbyClient with virtuals.

Split corrections
- 0x154800 is 0x23C bytes (ends 0x154A3B ret, jump table at 0x154A3C..0x154A6B); the task listed 0x26c. 0x153BE0 ends 0x153E12 (jump table 0x153E14, byte table 0x153E34), task listed 0x26d.

Merge items (include/)
- include/audio/sfxplayer.h: added `void Func_1401F0();` to CSfxPlayer (before PlayTimerTick).
- include/audio/audio014.h: added `void UpdateParamsC(float level);` to CAmbientSlot (0x1481A0).
- src/audio/C_vt_003AD188.cpp now includes net/netsession_min.h and audio/sound3d.h; src/audio/audio_020.cpp includes cg1/audioengine.h and declares `extern bool g_fe_5A3759;` locally (also in app/racetask.h).
- harness: harness/audio/audio_020.standins.cpp: removed the Func_154800 stand-in (now real), g_sfxScaleDefaults[10] -> [11], added g_fe_5A3759, g_gameMode, CVoiceList::CountKind1 (pinned), CAudioStream::LoadBank stand-ins; Play stand-in reordered. Anyone including audio_020.cpp as a callee (harness/frontend/flow/flow_013.*) gets the real Func_154800 body, which now needs g_fe_5A3759/g_gameMode/g_numLocalRacers/g_audioStreamPool/CountKind1/LoadBank/SetMixVolumes/Resume: not checked by me (grep harness for '#include .*audio_020.cpp').
- harness/audio/C_vt_003AD188.drv.cpp: added g_mode_4D4C28, g_netEventSink/Arg, g_netSession raw storage, g_soundRandom, CVoice::Stop, CSfxPlayer::PlayCountdownTick10 stand-ins.
- harness/audio/audio_014.drv.cpp: calls UpdateParamsC.

symbols.csv rows (not already present, to be checked by coordinator)
0x001401F0,CSfxPlayer::Func_1401F0,func,thiscall_stack_ret4,medium,p237_aud,per-frame cue tick (cooldowns, test voices, lobby join/leave cues)
0x001481A0,CAmbientSlot::UpdateParamsC,func,member_esi_stack_ret4,medium,p237_aud,doppler pitch of voice at +0xC8
0x00153E34,jt_Func_153BE0_bytes,data,-,medium,p237_aud,byte index table of the 0x153BE0 switch (jump table 0x153E14)
0x00154A3C,jt_Func_154800,data,-,high,p237_aud,12-entry switch table of CMusicPlayerImpl::Func_154800

Pack gaps / errors
- ctxpack gave CSfxPlayer as the this-type of 0x1401F0 without saying it (field offsets in "other" only); the caller 0x13EFDB passes g_audioGame+0x3440.
- ctxpack listed `Func_154800` as already declared but did not say a driver stand-in for it existed in harness/audio/audio_020.standins.cpp (duplicate would break the case).
- tools/harness.py --only did not filter the printed diffs (whole TU printed); I used a wrapper that cuts the block before the target status line (build/agent_p237_aud/blk.py).
- The pack's 0x1481A0 callee list lacked CListenerRef layout (+0x30 pos, +0x3C vel); pseudo-C for it was nearly empty (SSE not decompiled).
