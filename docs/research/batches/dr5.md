# dr5: long functions of the menus, HUD, audio and network; profile, core, input and app

Comments only, continuing dr1 and dr3. About 60 comments were wrong and are corrected (app 12, input 5, profile 9, audio 9, hud 2, menus and cg1 about 25). `commentcheck.py`: 0 files with other code, no address gone. `progress.py` on 20 files, most of them touched: all 204 functions match.

- **Done**: every function over about 95 lines in src/frontend (outside online), src/hud, src/audio, src/cg1 and src/net compared with its comments, the steps of the long state machines named; src/ and include/ of profile, core, input and app read from the top; a line on their role for the last audio and maths types.
- **Left**: shorter functions of the first five folders (dr3 read their head comments); steps 2 and 3 of screens/autosave.cpp are not told apart; the `...PageStorage` twins in some file heads (dr3).

## Wrong names, not in dr1 or dr3

1. Input: `CInput::StartPressed` is the Black button; `MenuPressed16/17` the triggers; `SExitPad::m_pressure` (pause menu) is START.
2. Awards: `RefreshMenuLists`, `NextList0..6`, `m_list0..7` are what a race just won; `NextOpenCup` finds a newly completed group of takedown targets; `QueueTakedownRows` queues the crash multipliers.
3. Crash events called something else: `foundVehicle`, `m_regionIsVehicle`, `FindVehicleIdByKey`, `car` in FeFindRowSource, `replay` in CB3HUDPrimaryMessage::Refresh.
4. Globe and map: `m_regionFinished` / `m_finished` count gold medals; `carCount` in satnav's UpdateEntryView is a texture.
5. Friends list: `m_online` and `online` count those who are offline; `m_names` and `m_states` are crossed.
6. Audio: `FadeOutStream` starts a stream; `SetTrafficAudioParams`, `CTrafficAudioParams`, `CTrafficAudioCar`, `audioParam` are mass and suspension.
7. Profile: `SEventRecords::times` are crash totals; `InsertTime` / `MergeTimes` also take distances; `m_onlineSlamPercent` is the slams' share; `g_saveFlowMasterObject` is the slave; `key` of SaveMenuKey, NameEntryKey and FeProfileMenuKey is an event of the save system.
8. `Present2D` sets the 2D drawing state; `g_2dState8F` is the z test; `boostLow` in UpdateSmallMessage is heavy damage.

## Likely mistakes in the code (the original's, or our reading)

1. `NextList2` (new special events) uses the length of the next list, so events after the first can be left out.
2. The effects volume stops at 5 (`> 5`), the music goes to 0 (`>= 5`). `m_carHornVolume` is registered but never read.
3. The sound at DAMAGE CRITICAL plays SPEEDUP, then BAD. FeFindRowSprite shows the online opponent's crash total as points.
4. IsCarEarned leaves `earned` false for kinds 12 and 13; the test of unlock flag 0x20 without flag 4 is probably reversed; LoadMovie has two equal arms for a flag no movie has.
