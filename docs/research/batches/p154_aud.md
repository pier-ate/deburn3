Batch p154_aud report

va | size | status | attempts | note
0x00142B00 | 0x173 | MATCH | 2 | CAmbientLoop::UpdateVoices (this=ESI): CVec4 vel; vel = *(CVec4*)... (assignment = movaps) was the fix
0x0013F840 | 0x17D | NONMATCHING | 8 | SelectStreamGroupLevels(SStreamGroupSet*) (EAX). game indexes g_streamGroupDefs[tracks[k]*15+g] per access (no entry pointer), keeps n/best/worst/found in memory, countdown 15 beside g, src pointer spilled; ours: entry pointer, AL/DL swapped in the mask loop, sub-based pointer walk
0x001CA820 | 0x17D | MATCH | 3 | LoadChannelLayer (src/cg1/audio/audioengine.cpp). load kind (o[0]) AFTER the first Rw call; params stores scale, extra, param; if/else with a call in each arm for Rw1F6370(1,6/5)
0x00149B30 | 0x185 | NONMATCHING | 4 | CVehicleSoundBank::Stop. frame, switch, calls, spills all match; only the dead per-entry counter (game: plain `inc dword [mem]` in a stack slot, no volatile) and the entry-pointer lea differ (ours needs volatile -> load/inc/store)
0x00148820 | 0x18A | MATCH | 2 | CAmbientSlot::UpdateParamsB(float) (this=ESI, ret 4). write the clamps into params.m_volume / m_frequency directly
0x00140610 | 0x194 | MATCH | 2 | CSfxPlayer::Func_140610(pos, other, car) (sibling of 0x140480). duck time is UNconditional and the HUMAN car's cue is halved (mulss 0.5 when human)

Counts: 4 MATCH of 6 (2 NONMATCHING). progress.py: audioengine 53/68 (was 52/67), audio_014 19/32 (was 17/29), C_vt_003AD188 40/42 (was 39/40); no regressions.

New matching rules
- A dead local counter that the game keeps in memory with plain `inc dword [esp+N]` could not be reproduced: non-volatile gets deleted, volatile gives load/inc/store (0x149B30). Unsolved.
- Source with `Entry *e = &entries[i]` and the game's single `lea eax,[edx+edi]` entry pointer: the compiler folds the address into [eax+edi+0xd] (0x149B30).
- CVec4 `v; v = *(CVec4*)p;` (assignment) gives movaps load+store where the copy-construct gives integer moves; here the game used movaps (0x142B00), consistent with RULES.
- A late-loaded flag the game keeps in a register for the whole function (`mov ebp,[esi]` right before a call, then 4 tests) = ONE local read at that point; reading o[0] at each use (or before the first call) changes the whole allocation (0x1CA820).
- `x ? 6 : 5` as an argument gives setne/add; the game's `je push 6 / push 5` = if/else with the call in each arm (0x1CA820).

Split corrections: none.

Merge items for header owners (additions only; all done in place)
- include/audio/audio014.h: CAmbientLoop::UpdateVoices (0x142B00), CAmbientSlot::UpdateParamsB (0x148820).
- include/audio/listener.h (appended before #endif): SStreamGroupDef, SStreamGroupOut, SStreamGroupSet, SStreamGroupSlot, extern g_streamGroupDefs[] (0x4191B0), SelectStreamGroupLevels (0x13F840). 0x13F610 (not decompiled) is its caller (passes the pointer on its stack). The array at 0x4191B0 has stride 12 and is NOT g_trailDefs (symbols.csv says 0x418EA0 stride 0x7C: 0x4191B0 is not on a 0x7C boundary from it).
- include/audio/sfxplayer.h: CSfxPlayer::Func_140610.
- include/audio/ambientaudio.h: extern kFallbackSound (0x39C8E8), kCarPosCueB (0x39C360).
- include/cg1/audioengine.h: Rw1F8B10, Rw1F8580, Rw20B450, kRwGuid36EA4C, g_audio3F7B90.
- ltcgfull/final link needs DEFINITIONS (not in src yet, only in harness drivers): g_streamGroupDefs (0x4191B0), kFallbackSound = 0xBF2D5701878A8000 (0x39C8E8), kCarPosCueB = 0xB7FC61C5E1FFF9C0 (0x39C360), kRwGuid36EA4C (16 bytes, 0x36EA4C), g_audio3F7B90 (int 8, 0x3F7B90). Also g_engineDsp is now referenced from audio_014.cpp (declared in camera/enginedsp.h).
- harness: new harness/audio/audio_014.replay.cpp (g_race + CRaceObj::IsShowingReplay stand-in); StartChannel stand-in added to harness/audio/audio_014.standins.cpp; the CVehicleSoundBank::Stop stand-in removed from audio_014.drv.cpp (now in src); LoadChannelLayer stand-in replaced by stand-ins for its callees in harness/cg1/audio/audioengine.drv.cpp.
- The pack's "kMenuSound" label for 0x40B7F4 is wrong (0x40B7F4 = g_soundMgr.m_banks, CSoundBankList).

Proposed config/symbols.csv rows
0x0013F840,SelectStreamGroupLevels,function,custom(eax),medium,p154_aud,picks per group the exclusive/loudest (else quietest) track def and rearms the stream-group slots
0x00142B00,CAmbientLoop::UpdateVoices,function,custom(esi),medium,p154_aud,updates the two pitched ambient voices
0x00148820,CAmbientSlot::UpdateParamsB,function,custom(esi) ret 4,medium,p154_aud,re-applies params to the second looped voice (+0xC4)
0x00140610,CSfxPlayer::Func_140610,function,custom(eax edx) ret 8,medium,p154_aud,positional cue with kCarPosCueB
0x001CA820,LoadChannelLayer,function,custom(eax) cdecl,medium,p154_aud,reads one layer of a sound object into the channel out-fields
0x004191B0,g_streamGroupDefs,data,SStreamGroupDef[],medium,p154_aud,stride 12 [track*15+group] {level volume exclusive}
0x0040DE88,g_streamGroupSlots,data,SStreamGroupSlot[15],medium,p154_aud,stride 0x14 inside g_soundMgr.m_player (+0x2644)
0x0039C360,kCarPosCueB,data,CgsID,medium,p154_aud,used by 0x140610
0x0039C8E8,kFallbackSound,data,CgsID,medium,p154_aud,fallback bank sound in 0x149B30
0x0036EA4C,kRwGuid36EA4C,data,u8[16],low,p154_aud,passed to 0x1F8B10 by 0x1CA820
0x003F7B90,g_audio3F7B90,data,int,low,p154_aud,value 8; address stored in the 0x20B450 block by 0x1CA820
0x001F8B10,Rw1F8B10,function,cdecl,low,p154_aud,3 stack args
0x001F8580,Rw1F8580,function,cdecl,low,p154_aud,2 stack args (result, out)
0x0020B450,Rw20B450,function,cdecl,low,p154_aud,5 stack args; returns the handle

Context pack issues
- 0x13F840 data labels: g_trailDefs[7]+0x38/0x3C/0x40 for 0x4191B0.. are wrong (a 12-byte-stride table at 0x4191B0).
- 0x149B30: "kMenuSound" for 0x40B7F4 should be CSoundBankList (m_banks); the id at 0x39C8E8 is an 8-byte CgsID, pack showed one dword.
- 0x1CA820: 0x1F8B10/0x1F8580/0x20B450 had no decl or stand-in; arg order and the 0x3F7B90 data object needed manual decoding; the pack listed 0x3F7B90 as "g_audio3F7B84+0xc?" (it is a separate int).
- tryfn.py prints the diff of the whole TU's non-matching functions before each label; I used a small filter script (build/agent_p154_aud/t.sh) to isolate one function: tryfn should print only the requested ones.
