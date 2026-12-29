# xa1: round 10 in the front end and `src/online`

112 flagged files, 260 flagged lines: 24 closed, 3 wait for one proposed member name, 233 open. 133 of the open lines are two fields, `CFeWidget::m_0B` and `CB3BackgroundComponent::m_68`.
Evidence per file in `build/coord/second_xa1.json`. No full link was run.

## Closed

| Where | What | Proof |
|---|---|---|
| `flow/worldmap.cpp` (8) | the search for the picked event is typed (`numSets`, `groups[k]`, `challenges[j].stages->event`, `m_stages[t]`). Two expressions still count in bytes, with `sizeof` / `offsetof` | matches. Of 96 forms only those with both of these in bytes do |
| `online/joingame.cpp` (2), `online/rankings.cpp` (2), `widgets/onscreenkeyboard.cpp` (1) | the member's address instead of a number | match; the odd arithmetic stays, for the bytes |
| `widgets/messagebox.cpp` (3) | `MSGBOX_TEXT_USUAL_PANEL` = 1 | `LayoutPrompt`: like `MSGBOX_TEXT`, but without `FEPANEL_OTHER_TEX`; no other difference in the file |
| `widgets/scrollvselect.cpp` (4) | `ROW_SELECTED`, `ROW_NEIGHBOUR`, `ROW_FAR`, `ROW_AT_EDGE` | distance from `m_centreRow` = 3 of 7 rows; `kFarRowColour`, `kEdgeRowColour` |
| `widgets/satnav.cpp` (2) | `NO_ENTRY_TEXT` = 0 | `BuildEventListEntry` shows nothing for a row with this text id |
| `screens/posteventpage.cpp` (1) | `PROMPTROW_NONE` = 0 | the bit of the row is not set in `m_promptRows` |
| `flow/signin.cpp` (1) | `FAILURE_NONE` = 0 | `m_failure` has lobby error codes (-5, -6, -12 as in `CNetSession::ErrorTextId`); with 0 no message is shown. Nothing sets it |

## Proposed member names (1, `build/coord/xa1_members.csv`)

`CB3MenuFlowFSM::m_968` -> `m_menuFlowType`: the PS2 prototype's `CB3FrontEnd::Construct` calls `SetMenuFlowType(EB3MenuFlowType)`, and the Xbox's stores 0 here. xa2 proposes the same row: keep one of the two.

## Open

Who reads a field was looked up in the source, where every function matches, and for `m_0B` also in the machine code (`build/coord/xa1_scan.py`: all byte accesses at +0x0B).

| Field or place | What is known, what was tried |
|---|---|
| `CFeWidget::m_0B` (106 lines, `include/frontend/feheap.h:36`) | false when a widget is registered and each time it opens; nothing sets it to true. `satnav.cpp:1396` reads it only as a zero, for the bytes. The PS2 base class `CB3MenuComponentBase` has `Construct`, `Prepare`, `Release`, `IsActive`, `GetMenuPhase`, `GetSceneLayer`, `GetScene`, `GetStringBuffer`, `GetLeadTimeScale`: no method that names a second flag |
| `CB3BackgroundComponent::m_68` (27, `widgetmgr.h:337`) | false in `Open`, behind the flags of the movie; no method of the PS2 class fits |
| `m_08`, `m_808`, `m_10` of the rewards, driver and debug menus (`screenmgr.h:438, 648, 1058`) | -1 when the screen opens, between the entries and `m_vSelect.Setup`, in all three. Perhaps "the entry shown" as `m_shown` elsewhere, but nothing shows it |
| `CB3MyBurnoutRewardsCarPage::m_08`, `m_0C` (`screenmgr.h:990`) | 0 in `Show`, two stores side by side: perhaps one 64-bit id |
| `m_940` (soundtrack), `m_170`, `m_179` (crash tally), `CB3OnlineEndOfRaceState::m_28`, `CB3VListComponent::m_10`, `CB3CarViewComponent::m_c4`, `m_1934`, `m_1938` (`gamebrowser.h`) | only a start value (0 or -1) |
| `CB3SatNavComponent::m_260`, `m_6fc`, `m_714`, `m_718` | only cleared, in `Prepare` |
| `CB3TabbedDisplayComponent::m_10C` (`widgetmgr.h:487`) | only set to true, in `Setup` |
| `CFeArrowCell::m_38` (`onscreenkeyboard.h:45`) | 0; the draw function does not read it. `CFeKeyCell` has `fixedSize` in front of `enabled`, this one `m_38` in front of `visible`: a likeness, no proof |
| save events 0x37 and 0x39 (`flow/autosave`, `loadprofile`, `newprofile`, `saveprofile`, `savesearch`; `screens/autosave`, `newprofile`, `profilemenu`, `saveprofile`, `savesearch`) | nothing sends 0x37; 0x39 only for the report 0x11, which nobody makes. The pages take them like neighbours that differ from page to page |
| states that no code sets: `flow/autosave.cpp` 4 (three times), `flow/loadprofile.cpp` 5, 3, 7, `screens/loadprofile.cpp:249` 9, `screens/newprofile.cpp` 0x12 (three times), `screens/pausemenu.cpp:577` 5, `widgets/satnav.cpp:4424` 4 | their arms are empty or equal to others. The PS2 maps have the names of the enums, not of the values |
| `flow/connect.cpp` 0x1C, 0x29, states 0, 1, 3 | none of these handlers runs on the Xbox |
| link errors 3 to 6 (`connect.cpp:98, 139`, `signin.cpp:191, 329`) | `m_errorKind` is always 0, and the texts of these kinds all say "ERROR" |
| `flow/afterrace.cpp:532` 0x47, `flow/postevent.cpp:162` 4 | results that no screen gives there |
| `raceresults.cpp:1437` 9 to 11 | lists that nothing fills |
| `online/lobbypage.cpp:635` 1 and 3 | `GetVoiceIcon` never gives them |
| `widgets/chatdisplay.cpp:78` 0 | nobody passes it. The file's constants say `kTypingBox..`, but no proof of that word was found |
| `screens/groupboard.cpp` 1 to 5, twice | numbers of players in a team: the number is the meaning |
| `g_fe4A1D68` (satnav), `g_unread406250`, `g_unread406258` (`src/online/lobbyerrorbox.cpp`), `g_unread4093F0` (`iconwindows.cpp`) | globals that nothing reads; no proof for a name |

No field in the area is untouched, so none becomes `pad`. Mistakes of the original: none found.
