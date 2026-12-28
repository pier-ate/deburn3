# vw2: one class instead of private views (frontend, hud, app, game, assets)

## Merged

- `SFeLoaderData` is `CB3FrontEnd` (`app/feloadtask.h`): the loader, satnav, globe, background, world map, movie files, `gameobj.cpp`.
- `CFeCamera`, `SFeViewport` and `g_feCamera` were the front end's movie (`g_frontEnd.m_movie`), its stream buffer is `CFeStreamBuffer` (`cg1/streambuffer.h`).
- 26 `...PageStorage` classes of `frontend/screenmgr.h` are gone: `CScreenPlace` keeps the room of an online screen, and the size of
  `g_screenMgr` is checked. `frontend/online/screenclasses.h` has the classes.
- Screen fields moved from views into the screen classes: pause, records select, replay, rewards, settings (menu, gameplay, audio),
  event finished, play video, autosave.
- Local copies of `CFont`, `CFontGlyph` (6 files) and `CPromptTextView` (`hud/prompttext.h`); `CNetPlayerNameView` is `CB3NetworkPlayer`;
  `CRaceObjMainView`; the pads seen as `SPausePad`, `SPausePlayer` and `COnlineNavView`; `CB3MultiplayerWinsComponent` has its position, size and numbers.
- `gameobj.cpp`: members instead of `RaceField` for the players' pads and times, the names in LoadStep and the bank counters.

## Private on purpose

- `CB3OnlineLoginToLobbyPageStorage`, `CChoiceView`, `CExtrasList`: the symbols of matched functions name them.
- `RaceField` in `gameobj.cpp`: Init (0x15A60) and the LoadStep switch lose their match with members. In Update (0x165F0) the frame
  timer (+0x2E198, +0x2E1C0, +0x2E1CC) must stay; the frame step (+0x705C) was put back with it and not tried alone.
- The three `FeInlinePromptText` helpers: their statements are in a different order.
- `hudscore.cpp`'s `crashSetup2P`, `SessionMode()` of the pause menu, the function tables read by hand (known before).

## Still private, not tried

`CSignInScreenView`, `CSignInListView`, `CFriendsScreenView`, `SEaDobView`, `SEaFormView`, `SGoalScreenView`, `SSongView`, `CNameEntryView`,
`SRaceTimeView`, `SCarSlotView`, `CUnlockMenuView`, `COnlinePlayerInput` (it is `CPad`), and the views in `flowscreens.h`, `flowviews.h` and
`screenviews.h`. No corona view was found in these folders; the streak views are in `src/render/streaks.cpp`.

## Watch in the full link

- StrikeSpriteDraw (0x5C380) depends on the symbol number of `g_2dScratch`, which moves when the headers of `hud/hudwidget.h` grow.
  Its driver now has a pad (`SNumberPad`); the full link may need its own.

## Names that mislead

- `FeCameraSetup`, `FeCameraSetupScaled`, `DrawFeCameraSprite` draw the movie. The pause menu's `m_local` meant online.
- `ExtrasList().Close()` opens the screen.
- `SStreamArena` in `vehiclemodel.cpp` is `CFeStreamBuffer`.
- `config/symbols.csv`, `name_renames.csv` and `class_renames.csv` still have the old `...PageStorage` and `CFeCamera` names.
