# vw5: one class instead of private views (frontend, hud, game), after vw2

## Merged

- `COnlinePlayerInput` is `CPad` (`game/input.h`).
- Online pages: `CFriendsScreenView` (`playerlist.h`), `SEaDobView` and `SEaFormView` (`createaccount.h`), `CSignInScreenView` and
  `CSignInListView` (`signin.h`) are the page classes, whose layouts are now written out.
- Views of `flowscreens.h`, `flowviews.h`, `screenviews.h` are the screen classes of `screenmgr.h`: `CExtrasSlide`, `CRewardsCarView`,
  `CMovieScreen`, `CPopupView(Ex)`, `CScreenView0D78`, `0D10`, `2A08` and `0B8`. Their accessor functions are gone: `g_screenMgr.m_...`.
- `CEventView` is `CEventRequest`, `CLobbySlot` / `g_pickedSeriesSlot` its `m_series`.
- `SGoalScreenView`, `SSongView`, `CNameEntryView`: the stats, EA Trax and names pages have their cells and tables, made of `CFeGrid`,
  `CFeStyledCell`, `CFeTextCell` (`frontend/fegrid.h`) and `CFeIconData` (`cg1/feicondata.h`, new). `sprites.cpp` uses the same classes.
- `SRaceTimeView` is `CTimeWidget`; `SRaceTimeRacer` and `CTimeRacer` are `CRaceProgress`. `hud/hudwidget.h` was not touched.
- `SCarSlotView` and `CUnlockMenuView` no longer exist.

## Renamed

- `FeCameraSetup` -> `SetupMovieSprite`, `FeCameraSetupScaled` -> `SetupMovieSpriteWithBorder`, `DrawFeCameraSprite` -> `DrawMovieSprite`,
  `CFeCameraCtx` -> `SMovieSpriteData`; `ExtrasList().Close()` -> `OpenExtrasList()`.
- `CFeTextBoxParams::a`, `b` -> `firstLine`, `lastLine`; `CRaceProgress::m284` -> `timeLeft`.

## Private on purpose

- `CChoiceView`, `CExtrasList`, `CB3OnlineLoginToLobbyPageStorage`: the symbols of matched functions name them.
- `CSeriesNextView` (`flowviews.h`): nothing in `src/` uses it any more, only `port/gamegaps/series_alias.cpp`. Delete both together.
- `RequestCars()` in `flow/carselect.cpp`: the request keeps `SCarId`, this state copies whole `CgsID`s.

## Not done

- Not looked at: `CEventCars` (methods on `g_eventRequest`), `CSeriesView`, `CMemCardMasterView`, `CMemCardSlaveView`, `CTeamCrashSetupView`,
  `CPeerScreenView`, `SStatsView`, `CWorldRaceView`, the two `CRacerVtView`.
- Most members still named by offset are only written, or their use does not say what they are; they keep their names.

## Names that mislead

- `CFeTextBoxParams::scale` is the room between two lines. `fecamera.cpp` draws the movie.
- Many notes and confidence values in `config/symbols.csv` are out of date ("not decompiled", "nonmatching" on matched functions).
