# ud4: round 7, the menu headers, screens and widgets

17 files: 9 HOLD, 8 FIXED, 0 OPEN. Comments only; `commentcheck.py`: 0 files with other code. Evidence: `build/coord/second_ud4.json`. No build, no full link.

Three had no record yet (`fetally.h`, `posteventpage.h`, `filmmenu.cpp`); earlier readers had read them (sc2, sc1, sa3), so this is the second reading. The other 14 were read where they had changed.

| File | Verdict |
|---|---|
| `carview.h`, `fefade.h`, `rewardtext.h`; `raceresults.cpp`, `filmmenu.cpp`, `lapboard.cpp`, `resulttally.cpp`, `prompts.cpp`, `rewardtext.cpp` | HOLDS |
| `fetally.h`, `menuflow.h`, `posteventpage.h`, `satnav.h`, `screenviews.h`, `toursetup.h`, `widgetmgr.h`; `screens/worldmap.cpp` | FIXED |

## Corrections

| Where | Was | Is, and the proof |
|---|---|---|
| `fetally.h` | "the rows of the tally"; m_root and m_parent are layers; m_texDict; mode 1 has no caller | the big texts and icons; nodes (`crashtally.cpp`, Open and TallyOf); m_spritePool; mode 1 is written out for "HEARTBREAKER" (TallyShowPrompt) |
| `menuflow.h`, party crash | picks the round's vehicles | its crash junctions (`partycrash.cpp`, OnMessage) |
| `menuflow.h`, m_lobbyId | "also the id of the lobby" (left from the old name m_message) | the lobby entered last; written in `onlinemenu.cpp:187`, `joingame.cpp:192`, `gamebrowser.cpp`, read in `signin.cpp:235` |
| `menuflow.h`, rankLimit | 1..3 | RANKLIMIT_, 0 = any (`findgame.cpp`, `gamefilter.cpp:43`) |
| `posteventpage.h` | the file ends at 0x89950; a board of lap times | 0x88890, where `lapboard.cpp` begins; an online race's results by total time |
| `satnav.h`, Prepare | opens the picker | opens the map of a region (`satnav.cpp:1370`) |
| `screenviews.h` | defines the filter; four screens | the filter is in `menuflow.h`; three |
| `toursetup.h` | three writers | the online lobby too (`gamelobby.cpp:464`) |
| `widgetmgr.h` | silent on prompt bits 0x200 and 0x400000 | both show "CHANGE VOICE OUTPUT" (`prompts.cpp`, CreateTalkPrompt) |
| `screens/worldmap.cpp` | "Driver Details" has no name | HINT_DRIVER_DETAILS |

## Wishes, for later

- `screens/worldmap.cpp`, Update: HINT_ names for 0x800000105 and 0x800000101, DJMENU_ for the modes 1 to 3; `prompts.cpp` and `posteventpage.cpp`: HINT_ names for the mask 0x419E9003.
- `fetally.h`: m_layerA, m_layerB -> m_textLayer, m_iconLayer; m_dict -> m_pool. `menuflow.h`: PlayerScreenResult2, ApplyResult -> ApplyOptionsResult.
- `gamebrowser.h:101` and `screenmgr.h:1482` name `screenviews.h` for SLobbyFilter; it still brings it in, but the definition is in `menuflow.h`.

Mistakes of the original game: none new (0x6B380, 0xB6BB0 are listed in `original-bugs.md`).
