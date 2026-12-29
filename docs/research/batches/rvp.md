# rvp: second reading of the menu flow (rv7's 35 files)

**22 HOLDS, 13 FIXED, 0 OPEN.** Only comments changed, and one missing space in preeventvideos.cpp:99. `commentcheck.py`: rv7's 13 CODE rows in the folder and no more; `progress.py --no-map` for src/frontend/flow and src/frontend/screens: every function matches. No full link. Evidence: `build/coord/second_rvp.json`.

| Verdict | Files |
|---|---|
| HOLDS | flow: enterfromgame, makecurrent, title, titlesequence, logovideos, language, mainmenu, pausewait, pause, replay, drivermenu, options; screens: titlescreen, raceintro, languageselect, modeselect, resulttitle; felist.h, menuoption.h, fegrid.h, tip.h, screens/backgroundopen.h |
| FIXED | eventcars.cpp; flow: menuflow, loading, raceintro, carselect, preeventvideos; screens: mainmenu, loadingscreen, playvideo; menustates.h, menuflow.h, fescreen.h; femode.h (only rv7's evidence text) |

## Can a newcomer follow the menus from menustates.h, menuflow.h and menuflow.cpp?

Not before: menuflow.h listed the states, but neither how a step goes nor what follows what. Its head now has one step from SetState to the result, the usual ways (start, event, after it, online) and who moves the machine from outside. With that, yes. False there before:
- UPDATE is not "once a frame": every simulation step and once more for each picture (gameobj.cpp, about 1057, 1230, and 1269 while loading).
- NOTIFY carries the pad only for results below RESULT_BACK (fefade.cpp:318) and also comes while a screen stays up (gameplaysettings.cpp:122, onscreenkeyboard.cpp:569, netsession.cpp:921, the SAVEEVENT_ of saveflow.cpp:88).
- Several players begin with the kind of game; the names are a side step (flow/twoplayer.cpp).

## Other corrections and their proof

- **carselect.cpp:40** HSPCCAR24 and 25 race against special cars, not an ordinary class (:61-64, eventcars.cpp:76). **raceintro.cpp:32** a pause ends only when player 0 made it (gameobj.cpp:1190).
- **loading.cpp:29** leaving sets EVENTSTATE_MENUS also before an event. **loadingscreen.cpp:137** main() does not draw four fifths of the bar: it passes -1, and the bar creeps to three quarters (viewsetup.cpp:513).
- **screens/mainmenu.cpp:45** no scroll text; StopMovie ends only the movie's sound (feloadtask.cpp:568). **playvideo.cpp:57** 0x64BD0 is the awards' state, no screen.
- **fescreen.h:9** SOUND_SELECT is in soundids.h; `onVoice` takes a voice instead of a channel (sfxplayer.cpp:557). **eventcars.cpp** "drawing" cars meant choosing them at random.
- Outside my list, the same false statement: **src/assets/main.cpp:38** RenderLoadingFrame is in render/viewsetup.cpp.

## The claims to check

- **0x66490: CONFIRMED** (from the code, not seen in play). 0x6687A-0x668A3 look up the class of player 1's car; if it is special, 0x668B1/0x668BD compare the id at 0x559650, which holds player 2's car by then. Player 1 with HSPCCAR22 (should be SUPR) and player 2 with a sports car: the default arm gives MSCL, the lower class is taken, so the opponents get muscle cars. Only on the split screen, not in Crash Party.
- **Five states that nothing enters: CONFIRMED.** Each id is once in default.xbe, in the table (InGameCheat 0x38A920, Event 0x38A9D0, NFSConfirm 0x38AA30, ProfileRename 0x38AAB0, LanguageSelect 0x38AB90). SetState with a variable id (friends, trainingvideo, g_initialMenuState) only gets ids of other states.
- **rv7's code changes: all only another spelling.** The style, movie, kind, result and message names have the old numbers; the hint tables the same values in the same order; `padAssigned[0]` is the old 0x4AED47.

New possible mistakes of the original: none.

## Wishes (explained where they are used)

As rv7's: `FlowCheckSessionEnd` -> `FlowGoToResults`; `FlowStepA`.. by what they do; `kTextIdsA` -> `kTrackHintTexts`; moviescreen.cpp holds the main menu's update.
