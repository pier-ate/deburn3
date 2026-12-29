# sb3: first reading of the online menus

25 files recorded in `build/coord/reviews_sb3.json`. Code changed in three files (`flow/signin.cpp`, `flow/connectionfailed.cpp`,
`flow/gamelobby.cpp`: raw offsets and numbers became members and names); they match in the harness, no full link was made.

**The path:** main menu, `connect.cpp` (only passes on), `signin.cpp` (sign-in, connecting, terms, results), online menu, list of lobbies,
`lobbyroom.cpp`, then `creategame.cpp`, `joingame.cpp` or `findgame.cpp`, `gamelobby.cpp`, the race, `afterrace.cpp`, `signin.cpp`.

## Read, not recorded

| File | What it needs |
|---|---|
| flow/connect.cpp, signin.cpp, lobbyroom.cpp, onlinemenu.cpp, findgame.cpp, rankings.cpp | the names below |
| online/connecting.cpp and .h, signin.cpp and .h, lobbylist.cpp and .h, joingame.cpp and .h, lobbyroom.cpp and .h | the names below |
| onlinefe.h, lobbypage.h, gameoptions.h, screenclasses.h, newsandterms.cpp and .h | read, claims not all compared with the code |

Not read: online/ accountform, accountdetails, crashboard, friendslist, gamebrowser, gamefilter, gameoptions (part), lobbypage, messagereply,
nameentry, playerlist, playerstats, rankingchoice, rankings, with their headers; flow/ afterrace (part), twoplayer, stats, cheatmenu, formattext.

## Wishes for names

| Address | Now | Better | Why |
|---|---|---|---|
| 0x6EC60, 0x6ECC0, 0x6EE90 | FlowState17C_6EC60, _6ECC0, _ShowEventPrompt | ConnectFirstResult, ConnectSecondResult, ShowConnectLinkError | address names |
| 0x6E0C0 to 0x6E480 | FlowState170_Mode0 to 7 | SignInConnecting-, Account-, Terms-, LoginFailed-, LinkError-, LobbyError-, Upload-, LobbiesResult | numbers do not follow m_sub |
| flow/lobbyroom.cpp; 0x564490 | FlowState130_Mode0Result, _PromptResult, _PromptResult2; g_screenBDF4 | OpenLobbyResult, OpenLobbyReportResult, OpenLobbyStatisticsResult; g_lobbyRoomScreen | the same |
| flow/onlinemenu.cpp; findgame.cpp | FriendsScreen; SFlowState180, CLobbyScreenView | PlayersScreen; members of CB3OnlineOptimatchState | the players met; second descriptions |
| CB3OnlineLoginToLobbyState; CB3OnlineRankingsState | m_message; m_pick | m_lobbyId; m_returnMode | the lobby's number; the table to go back to |
| 0x96120; 0x210CC0 | Activate2; SessionHelper_210CC0 | ActivateConnecting; XlUserLaunch | skips the network's start; second name |
| sign-in page +0x68 | end of m_password | a flag of its own | read as one by flow/signin.cpp |
| SLobbyRequest +0x14; lobbylist.h | c; m_pos, m_last, m_cells | flags; CFeListPos m_list, CMenuItem m_items | known types |
| joingame.h | SOnlineListEntry1, m_listA, m_listB | SListedGame, m_received, m_shown | what they hold |

## False claims corrected

- creatinggame.cpp, onlinescreens.h, onlinefe.h: the maker of a game does not join it with a password; he is in it and only sends his car.
- connectionfailed.cpp: `hasCode` is "the network cable is plugged in".
- flow/signin.cpp: "make an account first when there is no name" tests the chosen entry and never happens; so newaccount.cpp is never entered.
- connect.cpp: its handlers never run. online/signin: the 12 seconds are for all tries together. Not mine: screenmgr.h says SubmitRanking is in lobbyerrorbox.cpp; it is in submitranking.cpp.

## Possible mistakes of the original (all read in the code only; none is in original-bugs.md)

| Address | What the code does | Probably meant | What a player would see | How sure |
|---|---|---|---|---|
| 0x6C920, 0xA4CB0 | "back" after a friend's lobby could not be entered is not handled (SUB_LOBBIES); with an older list of lobbies OK goes to that list, which is not drawn | back to the friends | an empty menu | fairly |
| 0xB31D0 | the wait for the sign-in is not set back for a new try | 12 seconds each | after wrong pass codes it may give up early | certain in code |
| 0xB3C40, 0xB4590 | "read the message now?" yes, then "leave the game?" no, goes on as signed in | signing in again | perhaps a failed connection | not checked in the library |
| 0xA6820 | the last character of the news text is cut off | the end mark behind it | usually nothing | probably |
| 0x6D100 | SetTitleKey gets 0 if the lobby has no record of the player | a test | a crash, if it can happen | the read: certain |
