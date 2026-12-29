# rvs: second reading of rvq's audio files, first reading of other audio files

## Part 1: second reading (`build/coord/second_rvs.json`)

| File | Verdict | What changed |
|---|---|---|
| trackaudio.cpp | FIXED | PlayCarNudge / PlayCarCrash are for local players' cars (1488-1545) and pairs of traffic cars, props too; what clears m_hornSkipped; parameter `type` -> `part` |
| trackaudio.h | FIXED | one side of a contact can be a prop; `part` |
| trafficaudio.cpp, .h | FIXED | "the seventeenth wreck has no sound" was wrong: entitytable.cpp:1971 takes the lowest free place of 64, so a later wreck in the same place finds its loop (trafficaudio.cpp:559); the crash sound needs a crashing local player; m_racerLevels goes up by 0.01 and down by 0.1 |
| soundcurve.cpp | FIXED | Init registers the whoosh's values (Sound/Boost.cfg) too |
| playerengine.cpp | FIXED | rvq had nothing to correct; two mistakes of the game now noted (below) |
| vehicleaudioai.cpp | HOLDS | |

**Mistake checks: all four CONFIRMED.**
- **0x14E780, 0x14FC30**: `movsx edx, word [part+0x2B8]` (0x14EA5B, 0x183B34, 0x183E79) and ESI at 0x125AB6 are the part's number; both functions test it as a type. In 18 of the 107 car models of the disc a part gets the wrong sound (`python build/coord/rvs_parts.py`), e.g. COMP/Car9, HEVY/Car10, SUPR/Car3.
- **0x151B70, 0x151D30**: `[esp+0xC]` is cleared at the start of each player's turn (0x151BB5) and tested after the loop (0x151CD3); EBX the same at 0x151D77. The last player decides.
- **0x1512C0**: 0x1513AA reads `[eax+0xC]`, the test for no voice is at 0x1513BA.

## Part 2: first reading (`build/coord/reviews_rvs.json`)

- **Recorded (12)**: sfxplayer.cpp/.h, soundids.h (85 ids decoded, `build/coord/rvs_ids.py`), sound3d.h, vehiclesoundslots.cpp, soundmgrservice.cpp, ambientloop, ambientslots, tyresounds, tyresoundstop, headerconstants (.cpp), and **pointsounds.cpp again**: it was recorded with a false statement (next line).
- **rvo's "m_voice is only read and cleared" is WRONG**: 0xC07B6 pushes g_sfx for 0x142020, which stores the voice at +4 (0x142146): the car viewer's static noise. StopVoice does stop it. Corrected in pointsounds.cpp, sfxplayer.h, ambientaudio.h; **the row 0x411564 of original-bugs.md must go**.
- **Comments corrected, not recorded**: audiogame.h (sets are not for "near" cars; m_quiet), vehiclesoundset.cpp (stale heading), dspfilter.cpp (Create's Commit sends nothing).
- **What they need**: audiogame.cpp the meaning of surface flag 0x200; audiogame.h the renames of CAudioGame1150/1A90; vehiclesoundset.cpp names for the surface kinds (272) and m_3c, m_44; dspfilter.* and b3xboxfx.cpp the DSP's parameter ids and descriptor; enginedsp.cpp g_soundEngineTable2; vehiclesoundpool.h its first 8 bytes; vehicleaudiomgr.cpp, soundmgr.h m_6b5c, m_6b60, m_6b65; soundparams.h m_mixer's rename. musicplayer.h, musicplayerdata.h and vehicleaudiomgr.h need a comparison with their .cpp files.

## All rename wishes for audio

| Address | Old | New | Reason | Verdict |
|---|---|---|---|---|
| CSoundListener +0x68, listener.cpp | `m_gain`, `SetLevel`, `SetListenerLevel` | `m_dopplerFactor`, `SetDopplerFactor`, `SetListenerDoppler` | RwaPhysListener.dopplerFactor | AGREE; two functions, so two names |
| SListenerObj +0x64 | `m_gain` | `m_rolloffFactor` | holds the rolloff, 0.01 | AGREE |
| CListenerSet +0x10 | `m_mixer` | `m_physListener` | the hardware's listener | AGREE |
| CEngineAudioSource +0x19BC | `m_player` | `m_slot` | rivals have one too | AGREE |
| 0x1CA5A0 | `CSoundMgr::IsIdle` | `ReleaseSlots` | frees banks and voices, asks nothing | AGREE |
| CMusicPreset | `m_pad08` | `m_length` | rvo | AGREE, on rvo's word |
| 0x1462B0 | `FxSoundSub` | `KeepWreckNoise` | keeps or gives a loop | AGREE |
| 0x146530 | `AmbientSlotUpdate` | `UpdateWhoosh` | only the whoosh | AGREE |
| 0x142990 | `AmbientLoopStart` | `StartCrashVoices` | starts the two crash voices | AGREE; 0x142CD0 `AmbientLoopStartSkid` -> `StartSkidVoice` with it |
| 0x142020 | `CSfxVoiceOwner::PlayStart` | `CSfxPlayer::PlayStaticNoise` | the object is g_sfx; the second view can go | mine |
| CSfxPlayer +0x04 | `m_voice` | `m_noiseVoice` | the same | mine |
| 0x142160 | `CSfxPlayer::StopVoice` | `StopStaticNoise` | the same | mine |
| audiogame.h | `CAudioGame1150`, `CAudioGame1A90` | `CTrackAudio`, `CAmbientSlots` | the same objects; needs one definition each | mine |
| 0x149270, 0x149150 | `VehicleSlotEngineStep`, `AccumulateVoiceJitter` | `ShakeEngineOffRoad`, `ShakeEngineAfterShift` | what they do | mine |
| files | countsounds, engineslew, ambientreset + ambientaudio.h | takedownrows, engineparamlimit, carscrape | contents | AGREE; engineslew also holds career data |

## New possible mistakes of the original (from the code, not heard in play)

1. **0x135F40**: with surround sound the gear change is made 1.2 times louder in every other call, and the function runs in every frame while the recordings load: its volume (1 at most) depends on the loading time.
2. **0x136610**: the slip factors on volume and pitch are never put back to 1, so the voices after a wheel on loose ground keep them.
3. **0x1407B0**: SPEED UP (award 0x83) is of the kind "bad news" and gets BAD; the branch with its own sound (0x140A8C, the only call of PlaySpeedUp) is never reached.
4. Rows of original-bugs.md to correct: **0x142690** (not "after 16 wrecks" but once 16 places of the pool have had a loop); **0x140D30** (both callers stay below the level without a pitch: no effect).
