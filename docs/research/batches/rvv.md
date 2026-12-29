# rvv: second reader of rv13; the menus' names; 17 small files of the front end

**Part 1: 39 files of rv13: 27 HOLD, 11 FIXED, 1 OPEN** (`build/coord/second_rvv.json`, 38 entries). **Part 2: 17 files** (`build/coord/reviews_rvv.json`).

| FIXED | Proof |
|---|---|
| flow/worldmap.cpp; flow/crasheventtitle.cpp | a save from the PROFILE menu also raises g_profileResets (savegame.cpp:98); the game mode ends the screen too (crashmode.cpp:166) |
| screens/soundoptions.cpp, vibration.cpp | one row on the split screen too (line 97); rows are controllers, not players (menuinput.cpp:276) |
| screens/gameplaysettings.cpp, crashselect.cpp | MENU_SELECT = 4 is kMenuAccept (game/input.h), now MENU_ACCEPT; parameter `tex` is the parent node, now `parent` |
| screens/newprofile.cpp, records.cpp | Release reloads no profile (ResetSaveFlows only goes idle); the garage is not the "car viewer" (rewardscarpage.cpp:1) |
| screens/soundtrack.cpp, eventsetup.cpp | "any pad": GetPads(pads, 0) gives player 1's (menuinput.cpp:248); nothing sets STATE_SCROLL |
| include/frontend/medalprogress.h | a bare address as source; now g_calculatedData |

OPEN: screens/choicescreen.cpp (CChoiceView describes CB3RecordsSelectPage a second time; file name). Same false statements also corrected in screenmgr.h (crash junction page) and totalwins.cpp, .h (rv11's remark; the .cpp waits for the name of g_teamCrashWins).
Checks: 3 CODE rows in src/frontend: rv13's in worldmap.cpp, `parent`, `MENU_ACCEPT`; progress.py on the last two and drivermenu.cpp: all match. No full link. Not done: resulttally.cpp (half read), listpos, passcode, gradientbar, scrollbar, trackselector, scrolltext, the large widgets.

## Possible mistakes of the original

- **0x70400 autosave: CONFIRMED.** Reports 0x2E, 0x2F, 0x31 to 0x33, 0x39, 0x3A go to 0x705F7 (table 0x707CC): box closed, state 3, both save flows idle (0x706B1, 0x706C5). Update (0x6FDA0) leaves state 3 only by an answer from a box that is not open: the player is stuck. Reached if a slot's file can't be looked up for another reason than "not found" (profiles.cpp:208, saveflow.cpp:184): a damaged disk, not normal play.
- New, same condition: SAVEEVENT_LOAD_FAILED (0x36) does nothing in that screen's STATE_SEARCH, so "Autosaving" stays. And 0x7DBD0, 0x7FC60: SAVEEVENT_DEVICE_ERROR in the search closes the box and opens no message; later reports are ignored: stuck. (flow/autosave.cpp drops this report, table 0x648E4.) From the code, not tried.
- 0x7CF30, 0x7F1E0 (from the matching source) and 0x7D8B0 (entry 12 = 0x7DA07, sets prompts only): CONFIRMED; never reached, the Xbox sends neither report.
- 0x66C40: CONFIRMED (0x6716D stores the member into 0x44CFC0, compared at 0x6721D); no effect, nothing writes the member.
- 0x6B380: CONFIRMED (0x6B530 reads [esi+0x18] each time round); reached whenever Party Crash is set up a second time.
- New: 0xEDDC0, hints on the loading screen: 15 and 11 texts, but `% 14` (0xEDE9D) and `% 10` (0xEDEDE): "BURNOUT CRASH EVENTS?" (0x900) and "DODGING THE HEARTBREAKER?" (0x922) never appear. Always, harmless.

## Names (AGREE; **bold** = my better name)

| Address | Old | New, reason |
|---|---|---|
| -; 0x674A0; 0x67330 | FLOW_MSG_2; FlowOptionsResult; FlowCheckSessionEnd | FLOW_MSG_LEAVE (is STATEMSG_LEAVE); FlowPauseMenuResult; FlowGoToResults: what they do |
| 0x557880 | CFeFade g_feFade; CFeTexDict m_texDict | CFrontEndShared g_frontEndShared (holds far more than the fade); **CFeSpritePool m_spritePool** (Alloc, Free of sprites) |
| 0x4D4798, 0x4D4960 | g_special; g_teamCrashWins, teamcrashtally.h | **g_splitScreenStage** (its class says so); g_twoPlayerWins, twoplayerwins.h (never Team Crush) |
| 0x6B7A0, 0x6B830 | FlowStepA, B (postevent) | **AskToConfirm** (also for "retry"), **OpenPostEventPage** |
| 0x6C8B0, 0x6C720 | FlowStepC, D, DEnter (twoplayer) | **OpenEventMenu, OpenKindMenu, OpenKindMenuOnEnter**, as in singleevent.cpp |
| 0x64BD0, 0x655A0, 0x65BF0 | FlowStepA, B, C (awards) | **ShowNextAwardTakedowns, ..Race, ..Crash**, after ORDER_ |
| - | CScreenI12; CScreenItemI14; CScreenItemI15 | **CScreenPlain** (three unlike pages); **CResultBoardBase**; **CCheatItem** (entries of the debug menu) |
| -; 0x38FC00; - | CB3MyBurnoutState::FROM_MAIN_MENU = 0; kTextIdsA; kSoundFeStart | **FROM_OWN_SCREEN = 0, FROM_MAIN_MENU = 2** (0 is "back from an entry"); kTrackHintTexts; SOUND_SELECT (same id) |
| 0x780D0, 0x6B380, 0x7E660 | screens/moviescreen.cpp; flow/crashtour.cpp; screens/choicebox.cpp | mainmenuupdate.cpp; partycrash.cpp; profilemenu.cpp: their screens |
| - | driverdetails.cpp (both); goalgroups.cpp; titledpage.cpp | stats.cpp; trophies.cpp; **newtrophy.cpp** (one at a time) |
| 0x813B0, 0x816D0 | extras.cpp, extrasmenu.cpp; PrepareExtrasPage, ShowExtrasPicture, CExtrasList | rewards.cpp, rewardsmenu.cpp; PrepareRewardsPage, ShowRewardsPicture, **CB3MyBurnoutRewardsPage** (the same object) |
| - | kNumUnlockables; IsLocked; padRumble[0x14] | **kNumCrashEventIds** (exists, same value); IsCrashEventLocked; [4], then the options |
| - | m_done (extras state); Item::textId; CB3BootMemoryCardPage m_page, m_result; CB3EventPointsPage::PAGE_ | m_filmRunning; text; m_answer, m_message; SUMMARY_ (same three values) |
| 0x7F040, 0x89950, 0x877D0 | OpenNameEntry; ChoiceViewShow, CChoiceView, choicescreen.cpp; ScreenSetMask, CMaskScreenView | PrepareProfileSavePage; ShowRecordsSelect, CB3RecordsSelectPage, **recordsselect.cpp**; SetPageButtons, CPostEventView |
| 0x7BDD0; - | FormatBankText; m_loadingScreenLeft (offlinemodes.h:198) | new wishes: **FormatCountOf** (writes "a of b"); **m_titleClosed** (FeExitScreen closes the event's title) |
