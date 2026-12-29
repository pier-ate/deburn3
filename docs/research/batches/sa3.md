# sa3: second-reader reviews, menus and game modes (round 4)

24 files have a record in `build/coord/reviews_sa3.json`: 14 new, 10 changed files whose earlier review is renewed (for those only the
changes were read, except `menuflow.h`). Code changed in awards, rewards, stats, newtrophy and prompts (names for bare numbers only): each
file still matches, 4254 of 4254 and 433 of 433. No full link.

## Read, but not recorded

| File | Needs |
|---|---|
| flow/awards.cpp, screens/newtrophy.cpp, screens/awarddebug.cpp | the renames below; comments and numbers are done |
| flow/postevent.cpp, screens/posteventpage.cpp and .h | `g_postEventScratch` is two different things; "mask" names |
| screens/stats.cpp | its lines are called "goal" (GoalRowClear, GoalArrowsFirst ..) beside real goals; `ExtrasSetHelp` |
| widgets/prompts.cpp | the direction pad is called "flag box"; three helpers without a caller; most text numbers have no TEXT_ name |
| flow/films.cpp, screens/filmmenu.cpp | `SFilmMenu` is a second description of CB3MyBurnoutExtrasPage (0x7B970): merge |
| include/gamemodes/onlinemodeglobals.h | second views CPlayerCarView, CNetPlayerCtl, CPlayerKey, CLobbyIface; doubled CNetMsgGameModeStatus |
| include/gamemodes/gamemode.h | CRacerSlot / g_racerSlots are CCarEntity's g_playerSlots under another name |

Not finished: `screens/worldmap.cpp`, `widgets/postevent.cpp`, `widgets/satnav.cpp`, `include/frontend/satnav.h`.

## Rename wishes

| Where | Old | New | Why |
|---|---|---|---|
| awards.cpp (static) | FlowBBegin, FlowBFaderSetup, FlowBFader, FlowBTitle, FlowBMovie | BeginMovieScreen, SetUpMovieBackground, StartMovieBackground, ShowMovieTitle, PlayAwardMovie | "B" says nothing |
| awards.cpp (static) | FlowABeginB, FlowCTitle | BeginSeriesMovieScreen, ShowCrashTourTitle | same |
| awards.cpp | kPlayMovieA.., kPlayMovieB.. | kUnlockedFilm.., kSeriesFilm.. | the three unlocked films, the films of the series |
| 0x64920 | FlowRequestState | LeaveAwards | leaves the award screens |
| 0x38E9BC | g_feStepTextIds | g_targetGroupTitles | titles of the four groups of targets |
| CB3MyBurnoutDevelopmentPage | m_goal | m_signature | number of a signature takedown |
| 0x467730 | g_postEventScratch | g_postEventPagePos and g_saveSearchText | a CFeListPos and a text pointer |
| posteventpage.h | SMaskViewArg, MaskViewArg | SPostEventViewArg, PostEventViewArg | the class is CPostEventView |
| 0x87C30, 0x87CB0 | PromptConfirm, PromptSelect | AskNotAllFinished, AskQuit | what they ask |
| prompts.cpp, 0xD45E0 | m_flagBox, m_flagBoxText, m_flagBoxFlags, AddFlagBoxHint | m_dpad, m_dpadText, m_dpadArrows, AddDpadHint | it draws the direction pad |
| fx/fxtypes.h, 0x55A288 | g_breakerTotals | g_screenMgr.m_crashAftermath.m_limit | second name of the same bytes |

Without a caller: FlowStartMovie, FindCar (awards.cpp), RacerFlags (resulttally.cpp), FreeSpriteLayer, FreeSpriteInLayer, FindPrevHint, FindNextHint (prompts.cpp).

## False claims

- Corrected: newtrophy.cpp (shows the targets of a group), menuflow.h (three file names, m_filmRunning), savesearch, awards, awarddebug, memorymanagerxbox.h, screenmgr.h.
- Elsewhere, left alone: `include/game/savegame.h` line 230 calls 0x1E180 "the unlock-movie count"; it is the highest group of 20 crash events with an unlocked one. `src/profile/profile.cpp`, same function: "after a race" should be "after a crash event".

## Possible mistakes of the original, new (only read in code)

- **0x73490 QueueMultiplierRows**: two players share the kinds of the rows, but the pause before a heartbreaker is placed by each player's own
  count. One has a "x2" (or "x4"), the other a heartbreaker: the pause takes the row of the first one's multiplier. Meant: one order for both.
  The player sees no big icon for that multiplier; the amounts are right. Fairly sure.
- **0x7E660 ProcessLoadPageCardEvent**: a device error closes the message box and opens none, so LOAD PROFILE can't be left (as in 0x7DBD0, 0x7FC60). Only with a faulty hard disk. Fairly sure. Without a device it gives the bytes of a save as "blocks" to free.
