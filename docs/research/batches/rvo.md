# rvo: second reading of rv9's audio files

19 files: 4 HOLDS, 15 FIXED, 0 OPEN. First reading: 2 files. All comments except one local's name; every function still matches.

| File | Verdict | What was corrected, and the proof |
|---|---|---|
| enginevoicemove.cpp, enginedecel.cpp, soundmgrpause.cpp, caralarms.cpp | HOLDS | |
| musicstream.cpp | FIXED | file states 1 and 2 explained (cg1/hddfile.h:14-17) |
| musicstream.h | FIXED | MUSICF_HELD: soundmgrpause.cpp reads it too |
| shuffle.cpp | FIXED | first line: the DJ's pieces, not songs (only caller: ShuffleDjOrder, musicplayer.cpp) |
| musicpreset.h | FIXED | +0x08, `index`, `isBuiltIn` described (musicplayer.cpp, frontend/screens/soundtrack.cpp) |
| enginecurves.cpp | FIXED | address behind the second table: 0x3A0B60 |
| enginesoundcfg.h | FIXED | two per car model, not one per car (vehiclesoundset.cpp:183-187); only CVehicleSoundBank looks at the layer kinds; the channels are the sound player's |
| engineemitter.cpp | FIXED | local `aBigger` -> `leftLouder`; a held voice is placed too |
| enginedspupdate.cpp | FIXED | parameter 12 is read behind the layer's outputs (0x159301-0x159315), harmless |
| enginedecel.h | FIXED | vehicleaudio.cpp sets start values only; playerengine.cpp loads (0x136210) |
| timerticks.cpp | FIXED | stale TODO: `CRaceProgress::crashing` exists (game/racers.h); callers named |
| pointsounds.cpp | FIXED | StopVoice is not about points (carstats.cpp) and never finds a voice |
| proximityaudio.cpp, .h | FIXED | only players on this console, only while they boost; not "all cars" |
| layeredloop.cpp | FIXED | named two members that no longer exist; when a layer fades; where `crashing` comes from |
| layeredloop.h | FIXED | only players' cars feed the loops (trackaudio.cpp:1042, 1483-1530); also fades when slow |

Same false statement corrected elsewhere: `soundmgr.h` (flag 0x10 is "held", not "stopped"); `input/options.cpp`, `input/options.h`, `vehicleaudiomgr.cpp` ("without the DJ the song repeats": the next song follows, musicstream.cpp:188-198).

## Claims checked

1. `CSoundListener::m_gain` is the Doppler factor: **CONFIRMED**. Only writer in the game: Reset 0x13FA60 (1.0, or 0 in a crash event); it is RwaPhysListener +0x68, read by DeviceEndFrame 0x20AF70 (SetDopplerFactor) and _rwaPhysListenerHear 0x1F7BC0 (times the speed).
2. Whoosh 0x155FD0 shares its times between two players: **CONFIRMED** (0x15616B-0x15618C, 0x1562C2). One player under a roof, one in the open: it repeats every 0.5 s. Its pitch is 1.2-1.6, the constants say 0.8-1.2.
3. Car alarms without a free voice: **CONFIRMED in the code**, not seen in play. Play 0x1CD8D0 returns 0, 0x15207C stores it untested, 0x1521A2 hands it to SetParams, which reads it.
4. Effects volume never below a tenth (0x135740): **CONFIRMED**; perhaps meant.

## New possible mistakes of the original (from the code, not heard in play)

- A racer's horn is silent: 0x137E20 starts it with volume 0, and SetParams 0x1CC3E0 gets volume -1 (leave as is).
- "BoostOut" sounds only for local players: 0x137950 returns without the loops, which only they get; the registered volume `g_aiBoostOutVolume` is never used.
- `CSfxPlayer::m_voice` (0x411564) is only read and cleared: StopVoice, called at the car change, does nothing.

## Wishes (no file waits for them)

- `CSoundListener::m_gain` -> `m_dopplerFactor`; `SListenerObj::m_gain` (+0x64) -> `m_rolloffFactor` (it holds the rolloff, 0.01).
- `CMusicPreset::m_pad08` -> `m_length`; timerticks.cpp could use `progress.crashing` instead of +0x18FA.
- `CVehicleAudio::m_bc`, `m_id88`: written, no reader known.

Not recorded: trackaudio.cpp (read in parts) and trafficaudio.cpp (not read); both need a whole first reading.
