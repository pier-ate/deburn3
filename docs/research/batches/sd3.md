# sd3: second reading of sc3, first reading of the last online screens

Second reading (`build/coord/second_sd3.json`): 9 HOLDS, 4 FIXED, 0 OPEN. First reading (`reviews_sd3.json`): 3 recorded, 6 read only.
Only comments were changed; `commentcheck.py` shows no row for these files.

| Verdict | Files and proof |
|---|---|
| FIXED | online/crashboard.cpp:50: krFooterTextTop is the middle of the text, not its top (pivot 0.5, 0.5); the width is that of two columns; online/createaccount.h:29: spamA is "contact me about EA products" (text 0x3D2), spamB "share my info with select EA partners" (0x3D3) |
| FIXED | online/rankings.cpp:250: no clamp, one off the cursor at most (0xB22D2-0xB22DB); flow/twoplayer.cpp:1, 159: opens with the kinds of game; the names' screen opens only from there (screens/twoplayermodeselect.cpp:124) |
| HOLDS | the other 9 |

## The four checks
- **0xA4CB0 CONFIRMED.** The state behind the box (0xA500C-0xA50C1) only asks for the lobby's status; the function's one Poll is at 0xA4E77, in the list.
- **0xB0E50, 0xB22DB CONFIRMED.** Cursor = own - first - 2 in 16 bits (0xB0F0C). For the first two of more than five it starts at 0xFFFE or 0xFFFF and
  loses one more. Down and the triggers do nothing, up only lowers the unseen number, accept opens the statistics of the name chosen before; back works.
- **0x901E2 CONFIRMED.** After a failed download m_termsArrived is 1 and m_termsUtf8 0. The page is never opened.
- **0x6C920, 0x6CA3D CONFIRMED; one way out by button exists.** First: online friends list, JOIN (or an accepted invitation) on a friend who is in a
  lobby but in no game; that lobby is missing from our list or the server refuses; OK. Table 0x6CC20: "back" is handled for sub-states 0, 1 and 4, not for 3.
  No list from before: A gives the empty menu, no button is read. With one: STATE_LIST with nothing drawn; B and Y also end in the empty menu, A enters
  the lobby that is chosen but not visible. Still gets the player out: a lost lobby connection (HandleSessionDrop, 0xFE5F0), so also a pulled cable. An
  invitation does not (read only while the link starts). Not proven: the start message of a game of his own that he has not left (0xFDE90).
  Row 255, suggested: "An empty menu; only a lost connection ends it (if a list of lobbies was loaded before, A still enters the chosen one, unseen)".

## New possible mistakes of the original (one reader, not in original-bugs.md)

| Address | What the code does | What a player would see |
|---|---|---|
| 0xAA8F9 | Game browser: OK on an error goes back to browsing with the text "retrieving games", but asks for nothing | The text stays; the buttons act on an unseen list; back leaves |
| 0x1BC031 | An answer about a friend's game without "G" never reaches the callback | "Joining friend" stays, no button; whether the server sends such an answer is not known |
| 0x1BBF8C, 0x1BBFCA | The lobby's number is cut to a signed char | Lobbies above 127: joining fails or the wrong lobby |
| 0x6ADE0 | The second page's 120 s count from the end of the event | It has 60 s if the first page used all of its time; may be intended |

## First reading: read, not recorded

| File | Needs |
|---|---|
| friendslist.cpp, .h | SEntry → CMenuItem, m_pos and m_count → CFeListPos m_menuList (cast at 0x95510); CBuddyList → methods of CBuddyClient; slots 21 and 22 → kMenuYAgain, kMenuXAgain; PollMute.., LobbyMute.. → ..BlockMail |
| gamebrowser.cpp, .h | SOnlineServiceId, g_lobbyServiceId → SOnlineCarId, g_onlineCarIdWords (a car's id); SLobbyRequest::c → flagsAndColour; m_onlineLoginToLobby.m_message → m_lobbyId |
| flow/afterrace.cpp, afterrace.h | Enter0, Enter1 (0x6AAC0, 0x6AC10) → OpenFirstPage, OpenSecondPage; AdvanceMode (0x6ADB0) → OpenReplay; FlowStartStep (0x6B110) → ReplayDone; OnResultButton, OnButton (0x6AE80, 0x6AF90) → OnFirstPageResult, OnSecondPageResult; UpdateSessionScreen, UpdateResultScreen (0x6A8F0, 0x6A970) → UpdateFirstPage, UpdateSecondPage; StatusMaskA, B (0x6B240, 0x6B2D0) → ButtonsAllAtOnce, ButtonsTakingTurns; FlowLobbyMask (0x6B200) → RoadRageButtons |

More wishes: spamA, spamB → contactMe, shareInfo (also menuflow.h, lobbyclient.h); CloseWidgets (0xABD70) → ShowPlayers.
False claims corrected: friendslist.cpp had X and Y swapped (0x93051 reads slot 21, Y: appear offline; 0x9308B slot 22, X: search); playerlist.h +0x5000 is
+0xD020; afterrace.cpp and menuflow.h:213: m_timer runs from entering the state. For others: lobbyclient.cpp:1275, 1349, 1685 call the password flag
"ranked"; onlinescreens.h:25 says flags 1 and 4 are not known (started, locked).
