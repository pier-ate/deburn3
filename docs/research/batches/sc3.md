# sc3: second reading of sb3, first reading of more online screens

Second reading (`build/coord/second_sc3.json`): 22 HOLDS, 1 FIXED, 2 OPEN. First reading (`reviews_sc3.json`): 13 recorded, 7 read only.
Only comments were changed.

| Verdict | Files |
|---|---|
| FIXED | flow/connectionfailed.cpp: the byte at +0x18 (cleared at 0xB51DD) had no explanation; no reader found |
| OPEN | flow/gamelobby.cpp, lobbyflow.h. Corrected in gamelobby.cpp: its "players' cards" are the report on a player (CB3OnlineFeedbackPage) or his statistics; m_raceArgs are car colours. They need PlayerCardResult(2) → PlayerScreenResult(2), m_raceArgs → m_carColours, and one class for CLobbyFlowState and CB3OnlineLobbyState (menuflow.h) |
| HOLDS | the other 22 |

## The five possible mistakes (source and disassembly)

- **0x6D100 WRONG.** LobbyApiGetInfo('self') gives a fixed place inside the lobby object (0x2164CB), never 0. No crash; the arm never runs.
- 0x6C920, 0xB31D0, 0xB3C40, 0xA6820 CONFIRMED, all reachable. Rows for original-bugs.md; the last three are new:

| Address | Part | What the code does | What a player would see | Readers |
|---|---|---|---|---|
| 0x6C920, 0xA4CB0 | Menus, online | "Back" after a friend's lobby refused the player is handled for no screen (0x6CA3D) | An empty menu that can't be left | 2 |
| 0xB31D0 | Menus, online | The 720 frames of waiting for the sign-in are not set back for a new try | After a wrong pass code a later try can be given up early | 2 |
| 0xB3C40, 0xB4590 | Menus, online | "Read the message now?" yes, "leave the game?" no goes on connecting although the sign-in stopped before its end | With an unread Live message: an error after up to 15 seconds, back to the main menu | 2 |
| 0xA6820, 0x8F580 | Menus, online | Cuts the last character of a downloaded text that is already ended | The news lack their last character, mostly a line end; the second page is never opened | 2 |
| 0xA4CB0 | Menus, online | The box "joining" of a friend's lobby shows CANCEL, but nothing asks for the answer | Cancel does nothing | 1 |
| 0xB0E50, 0xB22DB | Menus, online | "My leaderboard" puts the cursor two rows above the player's own; for the first two of a list longer than five it falls below 0 | The wrong row is marked; for those two none, and down does nothing | 1 |
| 0x901E2 | Menus, online | Terms that failed to load while the player waits are read through a null pointer | Nothing: the page is never opened | 1 |

## sb3's wishes

AGREE with all, but: ConnectEventPromptResult → ConnectLinkErrorResult too; FlowState170_ShowEventPrompt and _ShowLobbyError → ShowSignInLinkError and
ShowSignInLobbyError; SLobbyRequest +0x14 → `flagsAndColour` (the top byte is the colour).

## First reading: read, not recorded

| File | Needs |
|---|---|
| nameentry.cpp, .h | SItem, m_pos, m_count → CMenuItem, CFeListPos m_list (0x90FC0 casts them) |
| gamefilter.cpp, rankingchoice.cpp, .h | UpdateScroll (0xAB750, 0xB2B90) → ChangeValue: nothing scrolls |
| playerstats.cpp, .h | CListCell, CTitleCell, CTitleMark → the known CFeStyledCell, CFeTextCell, CFeTextBoxParams; m_cellA, m_cellB → m_captionCells, m_valueCells |

Not read: playerlist, gamebrowser, friendslist. False claims corrected: rankingchoice.cpp is not the records' first screen; rankings.cpp 0xB2350 waits for
OK, not "back"; crashboard.h SetMask sets the button prompts; playerstats.cpp "leave for the next screen"; nameentry.h and createaccount.h now say
the game never opens them; playerstats.h: m_workText is never set.
