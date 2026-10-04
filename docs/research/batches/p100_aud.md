p100_aud report
va | size | status | attempts | note
0x00149FE0 | 0xe6 | NONMATCHING | 7 | CVehicleSoundSlot::Play; register shape right (this ESI, kind BL, counter EBP, voiceB walk EDI); only the inlined voice-record alloc differs (game reloads g_numFreeVoices for the returned pointer and does add eax,base / or [eax+0x37]; ours CSEs the second index)
0x00149CC0 | 0xe9 | MATCH | 4 | CVehicleSoundBank::Release
0x00147EA0 | 0xea | NONMATCHING | 4 | AmbientSlotStartA; only the dead m_voice=-1 default store remains in ours (game drops it)
0x00147F90 | 0xea | NONMATCHING | 1 (shares A's 4) | AmbientSlotStartB; same
0x00140EF0 | 0xef | MATCH | 1 | CSfxPlayer::PlayBoostLoss (BOOSTLOSS id 0x5585572C7804B600, volume global 0x3EC268)
0x00147700 | 0xf4 | NONMATCHING | 4 | CAmbientSlot::Release; only the order differs: game stores +0x110/+0/+0x124 then loads voice (+0x10); ours loads first
TU counts after: audio_014 12/18, C_vt_003AD188 37/38 (no regressions).

New rules / findings
- ICF: two non-LTCG library stand-ins with the same body (RwSoundStop vs RwSoundStopHandle) fold and give "addresses map inconsistently"; give each a distinct trailing store.
- A stand-in for CSoundPlayer::Play must copy soundcore.standins.h's full PlayImpl (5 player-field uses) or this/params come out ESI/EDI swapped.
- A CVoiceSlotPool::Alloc stand-in (this=EAX) must use this only before the first opaque call and return a global, else this goes to ESI.
- CONV_STACK(slot) alone gave EBP for a stack param used after the call; reading its first field into a local before building the CSoundParams made it EBX like the game.
- A dead CSoundParams default store (m_voice=-1) is dropped by the game but kept by us when the real store is after a branch (open, for the permuter).

Split corrections: none.

Merge items (include/, additions only)
- include/audio/audio014.h: AmbientSlotStartA/B declarations (__stdcall free functions, 0x147EA0/0x147F90).
- include/audio/vehicleaudiomgr.h: CVehicleSoundSet::Load(char, CgsID, int) non-virtual member (0x148EE0, shared base of both Play overrides; not yet decompiled, stand-in in harness/audio/audio_014.standins.cpp).
- include/audio/sfxplayer.h: CSfxPlayer::PlayBoostLoss().
- src/audio/C_vt_003AD188.cpp now defines float g_boostLossVolume = 0.8f (0x3EC268).
- harness: removed CAmbientSlot::Release stand-in (audio_014.standins.cpp) and CVehicleSoundSlot::Play (audio_014.drv.cpp); added Rw*Handle, Load, Play, Alloc stand-ins and CVehicleSoundBank virtuals.

symbols.csv rows
0x00149FE0,CVehicleSoundSlot::Play,function,thiscall,likely,p100_aud,vtable 0x3AD190 slot 0; ret 0x10
0x00149CC0,CVehicleSoundBank::Release,function,thiscall,likely,p100_aud,vtable 0x3AD148 slot 4
0x00148EE0,CVehicleSoundSet::Load,function,thiscall,likely,p100_aud,shared by Play 0x149510 and 0x149FE0; ret 0x10
0x00147EA0,AmbientSlotStartA,function,stdcall,likely,p100_aud,plays slot sound at +0xCC into +0xC0
0x00147F90,AmbientSlotStartB,function,stdcall,likely,p100_aud,plays slot sound at +0xD0 into +0xC4
0x00140EF0,CSfxPlayer::PlayBoostLoss,function,thiscall,likely,p100_aud,BOOSTLOSS cue; this=EAX; caller 0x4CD13
0x003EC268,g_boostLossVolume,data,,likely,p100_aud,float 0.8
(only if not already present)

ctxpack gaps: 0x148EE0 shown as '?' with no decl (it is a CVehicleSoundSet member); CAmbientSlot field map lacked +0xC0..+0x124; the 0x39C310 rdata CgsID was not decoded (BOOSTLOSS).
