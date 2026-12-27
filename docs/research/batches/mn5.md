# mn5: field names of the front end's screens, flow and online pages

228 names (148 members, 11 methods, 69 functions and globals; 167 sure, 61 likely). Of 324 function and global names without meaning that these folders mention, 69 are named here; most of the rest are vtables or belong to other folders. Rows: `build/names/mn5.csv`; `build/names/mn5_drop.csv` holds four rows of mn1 that are wrong. Sources: the code, the game texts by id (`build/names/mn5_text.py`), `g_feSlotTexNames` for textures, the field names of the result upload (`online/submitranking.cpp`).

**Check before applying.** New names of `.bss` globals (marked "(.bss)", mostly the zero panel pivots) can move data: the name decides the place. `CB3PausePage::m_62` gets the name `m_left` that two views in the same file already use for that field.

**Wrong names of ours that are not in the list**
- `CB3OnlineLoginToLobbyPage`: the last two questions are text 0xB2 "contact me about EA products" and 0xB3 "share my info with EA partners", so `m_agreed`, `m_accepted`, `PollAccept`, `PollTermsPrompt`, `ShowDeclinePrompt` do not fit.
- `OnlineSetLeavePrompt` (0xB01F0) shows the result of muting, `OnlineShowPrompt` (0xAFC00) whether a message was sent, `OnlinePromptCallbackA` / `B` whether a friend was added / messages were blocked; `PollLeavePrompt` of `CB3OnlineOpenLobbyPage` waits for the add-friend answer.
- `STATE_n` of `CB3OnlineOpenLobbyPage`: 1 chat, 3 player menu, 4 adding a friend, 5 typing mail, 6 mail sent, 7 mute question. `CB3OnlinePlayersMenuPage` has the same constants with other meanings, so a list by name cannot rename them.
- `CB3OnlineOptimatchMenuPage::SetRowHeader` / `SetRowLabel` write the game mode and the series lock. `SStatsIcon.cell`: `pivot` holds the size, `m_18` the pivot.
- The browser's list callback has parameters called `m_28`, `m_2c`, `m_44`: crash event low / high word and room id.
- mn1's row for `Func_9BBA0` has the address 0x99BA0; it is 0x9BBA0.

**Duplicates and wrong types**
- `CB3OnlineOptimatchMenuPage` +0x38..+0x5F is one `SLobbyRequest`. `SOnlineListEntry2` is `SOnlineListEntry1` seen 0x10 later. `COptionSink` is `SLobbyGameInfo`. `SEaDate` and `SEaAccount` are one record, also at +0x18 of `SFlowState154`.
- `SMenuSelectTail` is `CCarSlots`, which lacks `int m_loadStep` +0x6B4 and `int m_pictureStep` +0x6B8. `CMovieScreen` is `CB3MoviePage`. `SBoardRowReset::m_34` and `SOnlineBoardRow::m_player` are one pointer.
- The grid {extent, rows, columns, row records, column records, callbacks, work text} is declared under at least eight names (`SFeGrid`, `CListState`, `SStatsList`, `SSongTable`, inside `SGoalScreenView`, ..).

**Raw offsets that should be members**
- `CB3OnlineLobbyPage`: +0x50 `char[]` chosen player; +0x1280, +0x1284 `CFeListPos` scroll bar, pop-up; +0x12E0 `SLobbyGameInfo`; +0x131C `SLobbyGameParams`; +0x1388 `int` rows; +0x138C `int` own row; +0x1394, +0x1398 `int` series lock, other team's; +0x139C `float` last ping refresh; +0x13A0 `int` screen result after the prompt; `bool` +0x13A4 all links up, +0x13A5 all cars allowed, +0x13A7 was the owner, +0x13AA / +0x13AB team has a player.
- `CB3MultiplayerGameOptionsPage`, `CB3SingleEventGameOptionsPage` (checked in the first): +0x08 `CgsID` track, +0x10 `CgsID` crash event, +0x18 `int` opponents, +0x20 `int` mode, +0x24 `CFeListPos`, +0xC8 / +0xCA `u16` opponent range, +0xF0 `CgsID[]` tracks, +0x190 `int[]` their texts, +0x1E0 `int` their count, +0x1E8 `CgsID[]` events, +0x6B0 `int` their count, +0x6B4 / +0x6B8 / +0x6BC / +0x6C0 `int` chosen region / track / event / opponents.
- `CB3OnlineGameOptionsPage`: +0xEC title text, +0xF0 game record, +0xFC `int[4]` regions, +0x120 `CgsID[]` tracks, +0x210 `int` count, +0x218 `CgsID[]` events, +0x6E0 `int` count, +0x94 / +0x96 `u16` lap range, +0x98 `bool[5]` mode not allowed.

**Unknown**: `m_dd` of `CB3CreateAccount2MenuPage` and `m_E0` of `CFrontEndRequest` (written only), `m_1934` / `m_1938` / `m_4c` of the browser, `m_1f4` of `CFeFade`, `g_fe_4A1D4C`, `m_08` of the row icons, the flags in the grid records, `g_fe_467730`, `g_fe_559F70` / `g_fe_55C44C`, the unused bytes of `SBoardRowReset`. The vtable names were left alone. friendslist, eventsetup and worldmap were only searched, not read through.
