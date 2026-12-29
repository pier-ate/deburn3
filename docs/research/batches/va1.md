# va1: round 8, names for the bare numbers of the front end

Area: `src/frontend`, `include/frontend`, `src/online`, `include/online`. 46 files changed. After the last change every function of `src/frontend` and `src/online`
matches (`progress.py --no-map`: 4254 of 4254, no ERROR, no DRIFT); outside files that include the headers were checked too: `app/feloadtask.cpp`,
`gamemodes/crashmode.cpp`, `audio/musicplayer.cpp`. No full link was made. Evidence per file: `build/coord/second_va1.json`.

## Named, with the proof

| New name | Where | Proof |
|---|---|---|
| `HINTS_ON_B`, `HINTS_ON_A` | `frontend/widgetmgr.h`; prompts.cpp, posteventpage.cpp, boardbase.cpp | the masks 0x419E9003 and 0x1C00020681C hold exactly the HINT_ bits that prompts.cpp tests below them |
| `STYLE_LOADING_SCREEN` = 6 | `CB3BackgroundComponent` | set in loadingscreen.cpp only; `Open` treats it as STYLE_BLACK |
| `ITEM_YES`, `ITEM_NO`, `ITEM_CONTINUE` .. `ITEM_SLOT_3` | `CB3ProfileMessageBoxComponent` | `FillItems` (0xD19F0) writes the item texts in this order |
| `LINE_CONGRATULATIONS` .. `LINE_CAR_NAME` | `frontend/rewardtext.h` | `BuildTexts` gives each of the five its text |
| `ROW_RACING` .. `ROW_ASIA` | `CB3RecordsSelectPage` | texts of the two pages (`LayoutChoicePage`) |
| `STATTEXT_NAME`, `STATTEXT_FIGURE` | `CB3MyBurnoutRewardsStatsPage` | the two halves of `FormatStatText` (0x81BB0) |
| `CREDITKIND_` 0 to 11 | credits.cpp | the texts of all 706 lines of `g_creditLines` |
| `PLACE_1ST` .. `PLACE_3RD` | raceresults.cpp | medal and text set in each case |

Names that were there already and are now used: `SAVEEVENT_NOT_FORMATTED`, `SAVEEVENT_UNUSABLE_PROFILE` (new this round in `gamemodes/savestate.h`, not mine),
`KICKREASON_`, `BUDDYSTATE_`, `DJMENU_`, `LANGUAGE_`, `FINISH_NONE`, `RECORDTABLE_`, `PROMPTTYPE_`, `PROMPTSTYLE_GOLD`, `STYLE_PATTERN`, `HINT_`.
carselect.cpp and worldmap.cpp now include `audio/musicplayerdata.h`, formattext.cpp `frontend/flow.h`.

Locals and parameters: `FeInlinePromptText` in postevent.cpp (as in eventsummary.cpp), `mode` -> `player` in `FeRecordRowText` and `FeResultRowText`,
`DrawTextSpriteCb` (`shiftFirst`, `shiftLast`, `topColour` ..), `rosterName` -> `foundName` in friendslist.cpp.

## Stays a number

- Save events 0x37 and 0x39: never sent on the Xbox, the meaning is not known (comments added).
- States that no code sets: autosave 4, loading a profile 3, 5, 7, pause menu 5, the sat-nav's 4, new profile 0x12, connect 1 and 3. Commented.
- Link errors 3 to 6 and results 0x1C and 0x29 in connect.cpp, result 0x47 in afterrace.cpp, rows 9 to 11 in raceresults.cpp: nothing gives them.
- prompts.cpp: the text numbers have no names in `core/textids.h` (another area).
- `m_0B`, `m_68`, `m_10C`, `m_1938`, `m_940`, `m_808`, `g_fe4A1D68`: written, never read; no meaning known.
- Raw offsets marked ONLY-MATCHING (flow/worldmap.cpp, joingame.cpp, rankings.cpp, onscreenkeyboard.cpp).

## Not done

- `m_background.Open(0)` and `Open(1)` stand in about 60 files of the front end; they mean `STYLE_DARK_MOVIE` and `STYLE_MOVIE`. One mechanical replacement, better done
  by a script than by hand.

## For the rename at the end

| Old | New | Proof |
|---|---|---|
| `DJMENU_MAP_1`, `DJMENU_MAP_2` | `DJMENU_GLOBE`, `DJMENU_MAP` | screens/worldmap.cpp sets 1 on PAGE_GLOBE and 2 on the region's map |
| `rep[20]`, `rep[21]`, `rep[22]` | `kMenuXAgain`, `kMenuYAgain` .. (`game/input.h`) | friendslist.cpp: 21 is Y, 22 is X; for all three see menurepeat.cpp:23 |
| 0x12 in `EOnlineError` | a name for "cannot be joined" | friendslist.cpp:628, -110 of the library in `BuddyRosterJoinGame` |
| 0 and 4 of `XlUserGetError` | names in `cg1/xnetlink.h` | signin.cpp: no error; the state has just changed |
| `m_layerA`, `m_layerB`, `m_dict` (`fetally.h`) | `m_textLayer`, `m_iconLayer`, `m_pool` | what the class puts on each layer and takes from the pool |
| `ApplyResult` (`menuflow.h`) | `ApplyOptionsResult` | its caller is the options screen |
| texts 0x13D, 0x148, 0x2F2, 0x2ED, 0x258, 0x146 | names in `core/textids.h` | the HINT_ name beside each in prompts.cpp |

## Possible mistakes of the original

None that `original-bugs.md` or an earlier report does not have.
