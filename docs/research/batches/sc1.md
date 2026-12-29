# sc1: second reader of sb1, the menu screens
25 files: 24 HOLD, 1 FIXED, 0 OPEN (`build/coord/second_sc1.json`). First reader: 2 of 4 headers recorded (`build/coord/reviews_sc1.json`). Checks: `commentcheck.py`; `progress.py --no-map` on worldmap, posteventpage, soundoptions, vibration, resulttally and multiplayeroptions: all match. No full link, no whole-tree run.

## Corrections and their proof

| File | Was | Is | Proof |
|---|---|---|---|
| screens/worldmap.cpp (FIXED) | m_musicMode "is only compared here"; the flow asks for m_songChosen | Update sets the mode; both belong to the music player: m_djMenuMode, m_djDone | worldmap.cpp:235-237, 333-335, 429-430; `g_musicPlayer` = g_soundMgr+0x62D8 (musicplayer.h), +0x5FC, +0x62D; read in musicplayer.cpp:905-951. All four direct references to 0x411C15 are writes |
| fefade.h (not recorded by sb1) | m_loading: the loading screen opens "as soon as no other is up" | the next Update clears it, whatever is up | fefade.cpp:359-365 |
| evidence of carselect.cpp | bare 4 = "the music mode" | DJMENU_CARS | musicplayerdata.h:125 |

## Task 1: what sb1 removed

- No `// FUNCTION:` line is among the removed lines. The lines gone from worldmap.cpp stood under `#if 0`; `0x004D423A` still stands in the live Update.
- loadscreen.cpp: `SetColourF/P/I` are used nowhere. `g_feSpriteViewMemory` and `kColourScale` keep their addresses at the definitions (fefade.cpp:80, 410). `g_tourCarColours[8]` is
  0x463BB0 + 0x20 = `m_region`; the macro lives on in flow/gamelobby.cpp and track/tournament.cpp.
- scoreboard.cpp: the four externs are declared or defined elsewhere (boardinput, groupboard, cg1/render2d/sprites.cpp). Only bare comments are lost: 0x3EBCA8/AC and 0x54FF40.

## Task 2: possible mistakes, ready rows

0x62DE0 CONFIRMED (0x62E6F jumps past the store at 0x62ECD; slots are emptied only at start-up, gameobj.cpp:538; set at every event start, eventrecords.cpp:176-201). 0x8B440: the missing
default is real (0x8BAFC, 0x8BBDF), sb1's effect is WRONG: the name lands below the last row, and the table draws only `numRows` lines (widgets/table.cpp:166, 239; 0x1C35B0).

| Address | Part | What the code does | What a player would see | Readers |
|---|---|---|---|---|
| 0x62DE0 | Menus | When a slot gets the car it already has, its new colour is not stored | The car's icon in the standings of a Grand Prix, a Crash Party or online games can still have the colour of an earlier event | 2 |
| 0x8B440 | Online menus | The row of a team's name is worked out only for 1 to 5 players; for 0 or 6 a loop's last value is used | Nothing: that name lands below the last line. With six in one team its name would be missing, but the lobby starts no game without both teams | 2 |

## Task 3: rename wishes

AGREE with all of sb1's (NextNewTarget stands beside NextNewTargetGroup in carslots.cpp; PlayersTakeTurns returns IsTurnBased). New ones:

| Where | Old | New | Reason |
|---|---|---|---|
| g_soundMgr+0x68D4, +0x6905 (soundmgr.h, flow/worldmap.cpp) | m_musicMode, m_songChosen | m_djMenuMode, m_djDone | the music player's members; soundmgr.h's comments go with them |
| CPostEventView+0x4C | m_backKeepsMenus | m_backToReplay | it is set when "back" leads to the replay, and then the bars do slide out (posteventpage.cpp:233-239, 487) |
| 0x87CB0, 0x87C30, 0x88170, 0x88230 | PromptSelect, PromptConfirm, PollSelectPrompt, PollConfirmPrompt | AskQuit, AskLeave, PollQuitPrompt, PollLeavePrompt | PROMPT_QUIT and PROMPT_LEAVE |

## Task 4: first reader

- Recorded: flow.h, flowviews.h.
- OPEN screenmgr.h: read whole; about 100 function addresses looked up, all right. Corrected: the files of 0x75DB0 (question.cpp) and 0xB4B10 (submitranking.cpp), what CB3EventFinishedPage
  and CB3BootMemoryCardPage are, parameters called `x`, `a`, `flag`. Needs: the names above; the soundtrack page's members compared.
- OPEN posteventpage.h: comments rewritten. Needs: SSortRecord merged into SOnlineBoardRow, the names above.
