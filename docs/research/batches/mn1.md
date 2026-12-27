# mn1: member names for the front end (include/frontend, src/frontend)

`build/names/mn1.csv`: 648 rows (542 sure, 106 likely): 466 members, 129 methods, 35 globals, 18 functions, no constants. The folders have about 2525 unnamed member declarations (pads and vtable fillers included) and 950 function and global identifiers, so most of the rest stays by offset. The list was checked by script: the old name exists, the new one is free in the class, its bases, heirs and method bodies. Nothing was compiled.
Largest groups: the widgets in `CWidgetMgr` (`m_w..`), the pages in `CScreenMgr` (`m_s..`), the states in `CB3MenuFlowFSM`; named after their classes.
Slots: `CScreen` Slot0/1 = Update/Release, `CFeWidget` Slot0 = UpdateFrame (four heirs have another Update), boards Slot2/3 = AddRow/ReplaceRow, debug entries Decrease/Increase/Activate/FormatText.
Globals: a rename can move .bss (sorted by a hash of the name), so try them apart from the members. Many `g_fe_` names are `IN_OBJECT` macros, some defined again in src/app, audio, net, render, vehicle: change every copy.

**Wrong types and overlaps (not in the list)**
- Pointers held in `int`: `CB3VOptionsSelectComponent` +0x0C/+0x10, `CB3PostEventComponent` +0x130, `CFeRowItem` +0x08, `CB3TableComponent` +0x10, `CMaskScreenView` +0x44, `SMenuBody`/`COption` +0x10 (table of bool per choice), `SEaDobView` +0xCC/+0xD4. Float held in `int`: `CB3TitleScreenComponent` +0x2C, `CB3PostEventComponent` +0x13C. `SBoardStyle` +0x24 is a `CFont *` declared float.
- `CFeTextRecord` / `SBoardStyle` pivot and scale are two `CVec2`, declared as four scalars.
- Unions: `CSpriteDef` +0x2C text flash against +0x2F vehicle class, +0x30 vehicle number, +0x31; `CB3PostEventComponent` +0x140 and +0x1C8; `g_fe_467730` list position in one user, text pointer in another.

**Names of ours that are wrong**: `ApplyDecrease` 0x8A2B0 adds a board row, `ApplyIncrease` replaces one (Slot3 0x8A2F0); `CMenuItem::enabled` true means locked; the comment of `m_49` in crashboard.h (it shows two players side by side).

**Raw offsets that should become members** (read through `RawAt`, `Raw<>`, `At<>`)
- Board pages (`CScreenItemI14` heirs): +0x08 anchor, +0x10 pivot, +0x18 size (CVec2), +0x20/+0x21 bool back/accept allowed, +0x24 int state, +0x28 float auto-leave time, +0x2C float countdown, +0x30 text buffer, +0x38 u64 button mask.
- `CB3OnScreenKeyboardComponent`: +0x0C cursor, +0x1C bool masked, +0x1E bool cursor shown, +0x20 float blink time, +0x30D4 text, +0x30DC label sprites[75], +0x320C int maximum length.
- `CB3ProfileMessageBoxComponent`: +0x0C list position, +0x0E count, +0x10 items[5], +0x38 labels[5], +0x4C bar, +0x88 panel, +0x8C text, +0x90 mode.
- `CB3PromptsComponent`: +0x10 u64 mask, +0x1C text sprites[11], +0x48 button sprites[11], +0xA8 float slide timer, +0xAC bool hidden.
- `CB3OnlineLobbyPage`: +0x50 player name, +0x12E0 `SLobbyGameInfo`, +0x13A7 bool is host, +0x13A8 bool parameters changed, +0x13AC int state. `CB3OnlineJoinGamePage`: +0x15A4 password, +0x1B10 room id, +0x1B14 bool list arrived, +0x1B15 state.

**Unknown**: `CFeFade` +0x19FE and +0x1F4 (written only); `CFrontEndRequest` +0x60, +0x64, +0xE0; `CMovieScreen` +0x0C to +0x0F; `CB3OnlineGameOptionsPage` +0x6F0 (a number from 1 to 6: laps or rounds?), +0x6FC; `CB3OnlinePlayerStatsPage` +0x24 to +0x40; `g_fe_57C390` (friends or players met?), `g_fe_463C67`, `g_fe_5A3749`, `g_fe_559668`.
Only skimmed, so a second pass would pay: lobbyroom.cpp, messagereply.cpp, newsandterms.cpp, gamebrowser.cpp, the end of pausemenu.cpp, the vehicle select widget.
