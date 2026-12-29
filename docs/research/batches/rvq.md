# rvq: second reading of rvo's two files, first reading of more audio files

Second reading: 2 files, both FIXED (`build/coord/second_rvq.json`). First reading: 7 files (`build/coord/reviews_rvq.json`). Only comments changed; `commentcheck.py` shows no code
row for src/audio and include/audio. trackaudio, trafficaudio, soundcurve and vehicleaudioai were built again and match. No full link.

## Second reading

| File | Corrected, and the proof |
|---|---|
| musicplayer.cpp | Pause: its last part never runs, no bank name contains "EATraxD" (0x15346E-0x1534DB; the names come from OpenSong and Pause only). SetSoundtrack does not start the song; OpenSong opens only a player's own song at once; the DJ speaks before an event and on the cars page only in the World Tour; between two songs of a race an ident can come. Same in musicplayerdata.h |
| vehicleaudio.cpp | of nine boost volumes only "AI Boost In Volume" is heard (the other addresses occur only in the registrations, in scaling or in a branch never reached); rows of the skid curves by surface; skids are silent on gravel, half as loud on metal and snow; the boost start. Two comments in vehicleaudiomgr.h |

## First reading

| File | False or missing before |
|---|---|
| trackaudio.cpp, .h | the bank belongs to the event, not the track (Prepare); `g_payloadSoundCfg` is not the tracks' path; "m = marathon" had no evidence; PlayWorldContact's factor 10 and 15 m/s; members that are only set |
| trafficaudio.cpp, .h | the whoosh starts at a point ahead of the player (`m_lead`); a train gets no "cartar" sound; the horn table is by rhythm, not by type; the large skid is for trucks, not vans; FxSoundSub comes for every wreck in every frame (b3world.cpp:597) |
| soundcurve.cpp | rv9's question: Eval gets mph from the traffic (0x1489B0) and m/s from an engine (0x149DB0) |
| vehicleaudioai.cpp | also the cars of players on other consoles (networkcarsetup.cpp:128-146); "bass" members no longer exist |
| playerengine.cpp | nothing |

## Possible mistakes of the original (from the code, none seen in play)

1. **0x14E780, 0x14FC30**: the sound of a loose or lost part tests 0-6 as part types (doors, bonnet and boot large; bumpers small), but every caller passes the part's number in its model (wreckparts.cpp:413, corona.cpp:1952 and 2004). The size is wrong when a model lists its parts in another order; I did not look at the models.
2. **0x151B70, 0x151D30**: with two players on the screen the first one's steam or fire loop starts and stops in every frame, unless the second one's car steams or burns too.
3. **0x151990**: a crash without the sticking horn can suppress it in the next crashes too (`m_hornSkipped`).
4. **0x145F60**: with two players the search for cars no longer near takes one player's list with the other's count.
5. **No free voice, a crash of the game**: 0x1512C0 (heartbeat, read at 0x1513AA before the test at 0x1513BA), 0x142B00 and 0x135DC0 (second voice), 0x146FA0 (a train's voices). Like rvo's claim 3.
6. **0x147700** Release does not take a train off `g_activeTrains` as Retire does: the count can grow over the events, and with it which train squeaks.

## Not recorded, and what is left

- **Wait for a rename** (rv9, rvo): engineslew.cpp, countsounds.cpp, listener.cpp/.h, enginesoundcfg.cpp, engineaudio.h, soundmgrshutdown.cpp, dspimage.h.
- **ambientreset.cpp**: resets the scraping sounds of a car, nothing ambient. Wish: `carscrape.cpp`; ambientaudio.h with it.
- **Read, not followed far enough**: vehicleaudiomgr.cpp (m_6b5c, m_6b60, m_6b65 unexplained), enginedsp.cpp, musicplayer.h, musicplayerdata.h, vehicleaudiomgr.h, audiogame.h, soundparams.h, and the files of constants only (ambientloop, ambientslots, tyresounds, tyresoundstop, headerconstants), soundmgrservice.cpp.
- **Not read whole**: audiogame.cpp, sfxplayer.cpp/.h, vehiclesoundset.cpp, vehiclesoundslots.cpp, dspfilter.cpp/.h, b3xboxfx.cpp, sound3d.h, soundids.h, soundmgr.h, vehiclesoundpool.h.

Other wishes (nothing waits for them): `FxSoundSub` (0x1462B0) -> `KeepWreckNoise`; `AmbientSlotUpdate` (0x146530) -> `UpdateWhoosh`; `AmbientLoopStart` (0x142990) -> `StartCrashVoices`; `type` of PlayBodyPartHit and PlayPartRemove -> `part`.
