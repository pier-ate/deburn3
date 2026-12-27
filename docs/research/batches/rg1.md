# rg1: the front end's last raw offsets become members

Folders: `src/frontend/` and `include/frontend/`. Counts from `tools/qualitymap.py`:

| | before | after |
| --- | --- | --- |
| lines with raw offsets, front end | 821 | 16 |
| fields named by their offset, front end | 574 | 586 (split padding adds some) |
| lines with raw offsets, whole tree (this branch) | 1205 | 400 |

Full `progress.py`: 4254/4254 game functions, 433/433 EA. `datacheck.py`: 83 rows, as before.

**Views merged:** SBuddyRowText/Cell/Dim/Table (CFeStyledCell, CFeGridCell, CFeGridMetric, CFeGrid), CPickView (CB3MyBurnoutTrainingPage), SScreenBF44View (CB3MyBurnoutProgressPage), P23Raw, SOnlineFilter (SLobbyFilter), SFlashDrawCtx (CFeFlashParams), satnav's FeLoaderRaw. The rows of resulttally.cpp (CRowQueue) and the two results of postevent.cpp (CB3FinishedScore, SNetSlot) are typed.

**Headers outside the front end, additive:** SNetSlot::name, CSeriesView's points and orders, CVehicle::kind, CViewTarget::m_camera, CTexture::mipLevels / numSurfaces, CB3FrontEnd::m_movieClock and m_232, CSnapSession::m_owner, `g_turnBasedChallenge` (racetasks.h, over g_game+0x2E0D0).

**Left, and why**
- ONLY-MATCHING: flow/worldmap.cpp (8), joingame.cpp (2), twoplayernames.cpp:128, onscreenkeyboard.cpp:482 (`&sprite.invSize` loses 0xCF640).
- rankings.cpp:697 (2). drivermenu.cpp:261: a pointer behind the end of SStatsView. rewardtext.cpp:413: byte +0x37 of a sprite, meaning unknown.
- Fields named by offset: no reader is known, or they are only cleared. Many flagged lines are false (`m_fade`, `m_0B`).
- Not merged: SMenuBody = COption = SEaEntry = COptionsItem (signed and unsigned bytes differ, 40 files), CTitleCell = SSongRow, SStatsList = CFeGrid with its cells, SMenuHeader = CFeListPos with the fields crossed.
- `carview.h` must not include core/matrix.h (it changes other widgets), so CFeShowCar::m_matrix is `CVec4[4]`; the same holds for app/feloadtask.h in background.cpp (0xBA6A0).

**Likely wrong names or types**
- SLobbyPlayerInfo::style is the voice state, `flag2` the red team. friendslist.h `m_messageText` is a char buffer.
- `g_onlinePlayers` holds CPads (COnlinePlayerInput is a view of one). CLapCounter is a view of CB3TurnBasedCrashChallenge, whose m_race / m_numRaces are its lap[1] / numLaps[1]; in postevent and scoreboard m_numRaces is the number of players.
- CVehicle (vehicledb.h) and CSeriesInfo (series.h) are the same event record; m_10 says whether the event wins a car.
- The show cars (g_feShowCars) are the race's AI drivers (CAIDriverSlot). CTexture = CPackedTexture; SBuddyIcon = CFeIconData.
- CIconCell::pivot is the size and m_18 the pivot. `CFeSpriteDef *` parameters and results in postevent are often UTF-16 texts.
- fefade.cpp: `g_game.pauseRequest` gets 1 / 0 for "pad attached" where other code stores a player number.
- crashselect, nameentry and friendslist each write out CB3ScrollVSelectComponent::Setup. cg1/online/lobbyclient.cpp still uses `m_gameName + 0x20 / +0x40`.
- `progress.py` prints 4254/4254 even when a file does not compile (it keeps the old result): look for ERROR lines too.
