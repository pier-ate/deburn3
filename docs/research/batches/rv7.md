# rv7: the front end, how the menus work and the screens that everybody sees

**35 files reviewed**, evidence in `build/coord/reviews_rv7.json`: 17 states of `flow/`, 8 pages of `screens/`, `eventcars.cpp`, 9 headers. The way through
the menus is now at the top of `include/frontend/menuflow.h`: state, page, widgets, fade, result, next state.

## Read, not recorded

| File (frontend/) | Needs |
|---|---|
| flow.h, fefade.h/.cpp, screenmgr.h, widgetmgr.h, feheap.h, flow/inevent.cpp, flow/resulttitle.cpp, flow/singleevent.cpp | the renames below |
| toursetup.h; vehiclepick.h, flowviews.h, flowscreens.h | one type with CEventRequest; real names for the stand-in types and FlowStepA..D |
| femisc.h; component.h | who reads g_keyboardClosed; only includes cg1/childgroup.h: could go |
| loadscreen.h, flow/worldmap.cpp, flow/postevent.cpp, screens/moviescreen.cpp | a full reading |

## Wishes for renames

| Address | Old | New | Reason |
|---|---|---|---|
| - | FLOW_MSG_2 | FLOW_MSG_LEAVE | the same message as STATEMSG_LEAVE |
| 0x674A0 | FlowOptionsResult | FlowPauseMenuResult | handles the pause menu's results |
| 0x67330 | FlowCheckSessionEnd | FlowGoToResults | what it does |
| - | CFeTexDict, m_texDict | CFeSpriteView, m_spriteView | holds layers of sprites, no textures |
| - | CFeFade, g_feFade | CFrontEndShared, g_frontEndShared | colours, sprites, texts and result; the fade is a small part |
| 0x4D4798 | g_special | g_twoPlayerStage | any race of two players on a split screen |
| 0x6B7A0 .. | FlowStepA..D | by what each does (A asks before leaving) | letters |
| - | CScreenI12, CScreenItemI14, CScreenItemI15 | by their pages | numbers |
| - | CB3MyBurnoutState::FROM_MAIN_MENU (0) | check | the main menu passes 2 |
| 0x780D0 | file screens/moviescreen.cpp | mainmenuupdate.cpp | 0x780D0, 0x78160, 0x782C0 are the main menu's |
| - | kTextIdsA; kSoundFeStart | kTrackHintTexts; SOUND_SELECT | loadingscreen.cpp's hints; the same sound twice |

## False claims corrected

- menuflow.cpp: the ids of the states are encoded names, not unknown hashes. enterfromgame.cpp: not the return to the menus. replay.cpp: not at loading.
- flow.h: what FLOW_MSG_2 carries (b = the next state); language 8 is Chinese. Sounds: at most once in a frame, not "once per screen"
  (`docs/CONTRIBUTING.md` still says "once for each screen").
- loadingscreen.cpp: the picture does not stay behind. loading.cpp: the frame is drawn in render/viewsetup.cpp. Style 6 of the background has a user, the loading screen.
- felist.h named the wrong file; menuoption.h: a range sees the low bytes of two shorts, only the difference counts. flow/mainmenu.cpp wrote to g_game at a raw offset; it is `input.padAssigned[0]`.

## Possible mistakes of the original (from the code, not tried in the game)

- 0x66490: the class of a special car is looked up by the car chosen last, so player 1's special car can give opponents of the wrong class.
- 0x776D0: choosing Swedish on the language screen does nothing. Harmless: nothing enters that screen.
- 0x38FC1C: hint 0 of the cars is a track's text (TROPICAL DRIVE?). Whether a picture CARS00 exists is not known.
- States that nothing enters (their ids stand only in the table): LanguageSelect, Event, InGameCheat, NFSConfirm, MyBurnoutProfileRename.

## Checks

`progress.py --no-map --jobs 2 frontend`: 4254 of 4254, EA 433 of 433; only comments changed after it, and modeselect.cpp was built again. `commentcheck.py`: 13 CODE rows
in the folder, all names for numbers, the pad write above and hint tables with one entry in a line. `datacheck.py --report` was run but its rows were not compared with an earlier run. No full link.
