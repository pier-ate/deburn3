# rf2: raw offsets of the screens, the menu flow and the online pages become members

Folders: `src/frontend/` and `include/frontend/` without the widgets. Counts from `tools/qualitymap.py`:

| | before | after |
| --- | --- | --- |
| lines with raw offsets, my folders | 1098 | 188 |
| fields named by their offset, my folders | 833 | 795 |
| lines with raw offsets, whole tree (this branch) | 3310 | 2399 |

The tool does not count the `Raw<>` / `At<>` / `RawAt<>` helpers: 387 lines outside the widgets still use them, nearly all on widgets.
Full `progress.py`: 4252/4254 game functions, 433/433 EA. The two others are "symbol ambiguous" in the branch's base (0x1CC700, 0x1E3D0). `datacheck.py`: 83 rows, as before.

**Views merged into the real classes:** SOnlineCell and the other table cells, CMaskScreenView, SBoardRowReset, CResultEntry, SPromptText, CModeTitle, SSelectionView, SMenuRange, the lobby room's SMenu* views, CCarShowView/State, SCarouselScreenView, CSessionIface, all `SFlowState1xx` but SFlowState180, CFlowAwardView, CTourSetupView, SMainMenuView, SProfileScreenView, SSimpleScreenView, SNameEntryFlow, SScreenState, SMenuSelectTail, CDetailView, CMovieGainsView, CCarUnlockView, CExtrasCreditsState, SListMenuView.
**Views left:** CMovieScreen, CScreenView2A08, CCarUnlockScreen, CExtrasSlide, CRewardsCarView (in FUNCTION signatures); CUnlockMenuView, CEventView, CChoiceView, CExtrasList, CExtrasMode, CPopupView, STourSetup, CActivateView, SGoalScreenView, SFlowState180, CSignInListView.

**Left, and why**
- `loadscreen.cpp` (45): the racer's result block from +0x16D0 (`racers.h`, rf3). `satnav.h` (13): a widget's accessors.
- Fields missing in classes of others: CNetSession +5, +0x9344, +0x9704, +0x9A38..40, +0x9A56, +0x30DCB; CLobbyClient +0x6BC; SProfileRecord +0x40, 44, 200..208, 334..340; CNetPlayer +0x4B0..; g_raceState +0x1124, 1794..17C8; g_game +0x2E181/183, +0x2D7C0/4, +0x2E0C0/4; widgets: text +0x30/34, heading +0x20/24, prompts +0xAC, table +0xC, carousel +0x248/24C, background +0x10, keyboard +0x30D4/320C.
- `flow/worldmap.cpp` (8): with members two loads in 0x66C40 swap (marked ONLY-MATCHING).
- Session casts (+0x1B8 / +0x1BC) are `CStageBase::mode` / `owner`; each file has its own interface for the mode. About 420 places still compare `g_feFade.m_phase` with a number.

**Likely mistakes in the original**
- CB3LobbyPage's Open gives the no-car text 0x100 characters and the options text 2 (swapped). 0x759F0 compares rounds played with the lap count.
- CB3CrashNavState on result 0x49 writes `g_profileResets = m_profileResets` (looks reversed). Crash tour clears `tracks[m_index]` in a loop over `i`.

**Likely wrong names**
- "Ping" (GetPlayerPing, LobbyInfoT::m_ping, OnlineAveragePing) is shown under "RANK"; SetPlayerHeadsetStatus sets the rank text; CLobbyClient::CancelRequest (0x1BB020) returns the number of games found; 0x813B0 "Close" opens the page.
- `CMenuItem::enabled` means "can't be picked". `SMenuHeader` is CFeListPos. CFeTexDict::m_textureId is the root sprite. CVehicleDb holds events. `CRaceProgress::finished` is probably a team flag in road rage. The krReadyIcon.. names are guesses.
- g_eventRequest +0x118 is one event record seen as four types. SFeLoaderData (feloadtask.h) is a view of CB3FrontEnd; `feloadtask.cpp` still uses offsets into it.
- `g_menuFlow` offsets that now have members: app/feloadtask.cpp (+0x968), game/gameobj.cpp, net/joinhandlers.cpp and online/uploadresultsstart.cpp (+0x6B1 = `m_onlineLoginToLobby.m_uploadResults`).

Files outside my folders, changed additively or for a renamed member: feloader.h, packedtexture.h, eventrequest.h, series.h, gameobj.cpp, onscreenkeyboard.cpp.
