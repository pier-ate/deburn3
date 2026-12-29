# sb1: first-reader reviews, the menu screens

25 files recorded (`build/coord/reviews_sb1.json`). Checks: `progress.py` on each changed .cpp: all its functions match. The files that include the changed headers were not all built again (only comments and parameter names changed there). No full link. The next one also covers: removed unused helpers and externs in `loadscreen.cpp` and `scoreboard.cpp`, `g_tourCarColours[8]` now `g_eventRequest.m_region`, 280 lines under `#if 0` gone from `worldmap.cpp`, numbers replaced by enumerators.

## Read, not recorded

| File | What it needs |
|---|---|
| src/frontend/loadscreen.cpp, include/frontend/loadscreen.h | another file name: it fills in the results of a race, there is no loading screen in it |
| src/frontend/goalslot.cpp | the function and file name (below) |
| screens/mainmenuupdate.cpp | names for the tables kPlayMovie1 .. B |
| screens/moviegains.cpp | the stand-in class CCarUnlockScreen merged into CB3CarAwardPage; a file name (caraward) |
| screens/lapboard.cpp, include/frontend/afterrace.h | SSortRecord is a second view of SOnlineBoardRow |
| screens/scoreboard.cpp | reads well now; not recorded because nothing opens it, so no behaviour could be followed |
| include/frontend/fefade.h | m_carSlotsWait; colours without a known use (0x60, 0x140, 0x160) |
| include/frontend/screenmgr.h | read to line 620 and in parts; several comments corrected |
| nameentryflow.h, vehiclepick.h | file names that fit: save screen, crash junction |
| toursetup.h, onlineflowscreens.h | second views of CEventRequest and CB3OnlineSelectTrackPage: merge |
| screenload.h, menudesc.h | read only, no behaviour followed |

Not read: flow.h, flowviews.h, posteventpage.h, and the files that wait for sa3's renames (awarddebug, filmmenu, newtrophy, posteventpage, stats).

## Rename wishes

| Address | Old | New | Reason |
|---|---|---|---|
| file | loadscreen.cpp/.h | raceresults.cpp/.h | see above |
| 0x627B0 | FindGoalSlot (goalslot.cpp) | NextNewTarget | finds the next takedown target that was reached |
| - | g_goalGroupTable | g_targetGroup | group 0-3 of each takedown target |
| g_frontEndShared+0x19FC | m_carSlotsWait | m_loadPictureWait | the loading screen waits for its picture |
| g_frontEndRequest+0x39C | m_dirty | m_creditPending | money not yet credited |
| 0xB95B0 | CB3AwardTextComponent::Init | CB3BackgroundComponent::Init | it sets up the background |
| 0x38FE70, 84, 98, C0, E8 | kPlayMovieB, TextB, Arg3, Movie3, Movie4 | kSeriesFilms, kSeriesTitles, kSpecialEventRegions, kSpecialEventFilms, kPostcardFilms | tables by kind |
| 0x38FF10, 60, 70, 98, A4, B0 | kPlayMovie2, 1, 5, A, TextA, HelpA | kSignatureFilms, kTrophyFilms, kHeadlineFilms, kUnlockedFilms, -Titles, -Helps | the same |
| static | IsTeamModeSession_61E40, ActivateModeFlag38, S004SetupFull, FeFaderAlign89DC0 | IsTeamSession, PlayersTakeTurns, SetupBackdrop, AlignStack | addresses in names |

## False claims corrected

- `frontendrequest.h`: m_used is not "rows already shown" but the counts before the race; m_carColour is the rival's car's colour.
- `fefade.h`: m_carSlotsWait has nothing to do with the car slots. `screenmgr.h`: the World Tour screen picks no vehicle; m_onlyCar is never "the first of a locked class"; "LOADING" stands where the comment said the prompt shows.
- `boardinput.cpp`: the others leave for the lobby, not the menus. `loadscreen.cpp`: takedown targets, not "car classes".
- Never opened, as far as calls and references show: CB3CrashResultsPage (scoreboard.cpp) and the CHEATS menu, whose three switches nothing reads.

## Possible original mistakes

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x62DE0 | CCarSlots::Set | Returns early when the slot already holds the car, so a new colour is not stored | The colour stored each time | After changing only the colour, the car's icon in the results still has the old one | read in the code |
| 0x8B440 | BoardRowText | The row of a team's name is set only for 1 to 5 players; else a loop's last value is used | 0 and 6 too | Road Rage with everyone in one team: a team's name in a wrong row; not known whether that can be started | read in the code |
