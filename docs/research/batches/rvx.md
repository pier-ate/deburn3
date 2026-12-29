# rvx: second reading of rv14, the flag of a track, and the wishes for names of rv14 and rv8

| Verdict | Files |
|---|---|
| HOLDS (34) | the files of `build/coord/reviews_rv14.json` but the three below |
| FIXED (3) | `cg1/fs/savedevice.cpp`, `cg1/savedevice.h`, `input/menuinput.cpp` |
| OPEN (0) | none |

`kPad` in menuinput.cpp and menurepeat.cpp: **only another spelling** (20, 24, 25, 3, 2, 0, 1); both and savedevice.cpp still match. Not done again: the triangles and planes of hull.cpp.

- savedevice.cpp:252 a failed Read also sets the unit's state (:279), so Poll shows it, not only m_error. savedevice.cpp:417, savedevice.h:50: a look at unfinished reading counts as a failure (below). menuinput.cpp:497: StopRumble stops the players' pads, not all.
- False, not corrected (not my files): `assets/idlist.h` "up to 256 IDs with one flag word": there are two arrays of 128, +0x008 and +0x208; the second says for tracks that cars drive on the right (read at 0x1AAEBA; 1 for US and EU, 0 for Asia), so "probably" at racers.h:436 can go. `app/appstate.h:12,35` `showA` draws nothing, see the list. `world/eventmarkers.h:99` m_3B8 "never used": it is the number of laps (0x1A8E1). `game/input.h:289` "no callers": 0xB1435, 0xB14CF.

## Checked

1. **A track's `enabled` = no laps: CONFIRMED.** Written only by loading `Tracks/tlist.bin` (gameobj.cpp:745). SetWorldTrackID makes m_pointToPoint of it (0x1AAE7A), the online menus fix the laps at 1, the multiplayer screen leaves such tracks out. On the disc exactly the eight P tracks have 1, the other 28 have 0. "Unlocked" is `g_calculatedData.m_trackOpen`. An ID that is not in the list counts as 1.
2. **0x157C20, event 89: CONFIRMED, everybody can see it.** Its table byte 0x157CC9 leads to text 0xA7D "..IN THE USA". The event is Crash au Van, and text 0xA70 says that it opens junction 91, inside Europe's 86 to 93. Shown for an open junction (worldmap.cpp:90).
3. **0x1B57A0, 0x16EF0, 0x17C50, rumble after a pause: CONFIRMED in the code, can happen.** The pause clears the motors, UpdateRumble sends only a changed value. The one steady rumble is that of spinning wheels before the start (localplayercar.cpp:457). START does not pause a race then, but it does a crash event (crashmode.cpp:271); read, not tested. A jolt that a pause interrupts loses its rest too.
4. **0x1CBF30, no free voice: CONFIRMED in the code, no way to it found.** No test before `lea ebp,[eax+8]` (0x1CBF65). There are two voices; a crash event takes both, and leaving the menus gives theirs back (CB3FrontEnd::Release, StopMovie). LoadMovie forgets a voice without giving it back for a film without sound (feloadtask.cpp:498), but the screens call StopMovie before they change the film; not every order was followed.
5. **0x1B3850, OpenFailed: CONFIRMED in the code; whether it happens is UNCLEAR.** The result is what the caller left in ECX (0x1B38A8). It needs an unusual error while a file is opened at once (water.cpp:705, RenderWare), such as a damaged disc.

New, probably never seen: 0x1B4F47 WaitIO lets ERROR_IO_PENDING pass, but GetOverlappedResult sets ERROR_IO_INCOMPLETE (0x1D19CD), so SAVEPOLL_LOOK turns running input or output into an error. All who read or write use SAVEPOLL_WAIT.
`original-bugs.md:134` lists SetRumbleEnabled as a mistake of the game: it is only our wrong name.

## Names (nothing renamed)

| Address | Old | New | Judgement |
|---|---|---|---|
| 0x4CFAEC, 0x4CFB10 | `g_raceStartTime`, `g_raceStartTime2` | `g_player1LastInputTime`, `g_player2LastInputTime` | AGREE; only writers found. `slot0Time`, `slot1Time` (b3game.h) are the same: `slot0LastInputTime`, `slot1LastInputTime` |
| 0x1AE2A0 | `CB3World::BeginFrame` | `RenderOneView` | AGREE, draws one view |
| 0x1B57A0 | `SetRumbleEnabled`, `rumbleEnabled` | `SetRumblePaused`, `rumblePaused` | AGREE, true stops the motors |
| 0x1B5650 | `CXInputPad::ResetRumble(reset)` | `StopMotors(stop)` | AGREE; also `CPadDeviceVt::EnableRumble` (padassignment.cpp:26), the same slot |
| 0x1575A0 | `CIdList::IsEnabled`, `enabled` | `IsFlagged`, `flags` | AGREE; split into `flags[128]` and `flags2[128]`, then b3world.cpp:803 needs no `+ 0x80` |
| 0x1CE000 | `CSoundFormatHolder::FormatTime` | `NumSamples` | AGREE, compared with m_startSample |
| two files | `SVoiceRaw::slotId` | `memoryAddress` | AGREE (voicepool.cpp:44, audioengine.cpp:1460) |
| onlinestage.cpp:56 | `CNetRaceCar::ai` | `m_player` | BETTER: as in SEntNetworkRacer, the same field (+0x1A98) |
| racetask.h:98 | `CLapSource` | `CEventHeader` | BETTER: 0x735524 is CB3GameData::m_header (+0x564), so that type exists; give it `m_crashBreakerCars` (+0x3AC) and `m_numLaps` (m_3B8) |
| 0x4D075C, 0x4D13AC | `g_viewModeA`, `g_viewModeB` | `g_viewModePlayer1`, `g_viewModePlayer2` | AGREE |
| 0x4A4B91 | `CAppState::showA` | `camerasRun` | BETTER than `showRace`: its four readers outside the setter only step the cameras (0x17167, 0x1A1C0, 0x1ACDC, 0x20B1A) |
| 0x4A1C77, 0x4A1C76 | `g_reqPauseState`, `g_reqPauseHold` | `g_heldFrameRuns`, `g_reqStepFrame` | AGREE |
| 0x21790 | `WaitDiscReady` | `InitPadsFilesAndSound` | AGREE, waits for nothing |
| 0x1D9420 | `RwCameraSetup` | `RwCameraShowRaster` | AGREE; needs the `extern "C"` and the types of main.cpp:39 |
| file | `app/invalidids.cpp` | `app/cpumonitors.cpp` | AGREE; its function 0x13B20 stands in mathcopies.cpp |
