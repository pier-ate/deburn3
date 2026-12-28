# num0: shared lists of names for bare numbers (2026-12-29)

For whoever replaces the remaining numbers. The table of all lists, new and old, with their headers is in
[CONTRIBUTING.md](../../CONTRIBUTING.md) "Numbers that have a name"; the helpers of the menus are below it.

## New or completed lists

| List | Header | Proof of the meanings |
|---|---|---|
| `TEXT_`, 912 texts, `TEXT_NONE` = 0xF90 | `core/textids.h` | the American text bank (`tools/gametext.py`) |
| `SOUND_`, 84 ids | `audio/soundids.h` | the id itself: the name in base 40. Checked by `tools/test_numbernames.py` |
| `CFeFade::EPhase`, `EResult` (3 and the keyboard's 0x1A..0x2C) | `frontend/fefade.h` | `CFeFade::Update` and the keyboard |
| `GAMESTATE_`, `GAMEMODE_`, `SINGLE_`, `MULTI_`, `EVENTSTATE_`, `ONLINETYPE_`, `OFFLINETYPE_` | `game/gamemodes.h` | writers, and the values that the mode classes return |
| `DRIVERKIND_` | `vehicle/driverkind.h` | writers of `m_driverKind` |
| `NETMSGTYPE_` 1..0x14 | `net/netmsg.h` | `RegisterMessageType` calls |
| `CAMSTATE_`, `MCSTATE_`, `STATEID_NONE` | `race/playerflow.h`, `gamemodes/savestate.h`, `cg1/statemachine.h` | the ids decode to names |
| `kMenuState..`, moved out of `flow.h` | `frontend/menustates.h` | as before; now every file with `menuflow.h` has them |

Private lists of the same texts in `hudwidget.h`, `positionwidget.h`, `timerwidget.h`, `fetext.h`, `question.cpp`, `languageselect.cpp`, `crashrecorder.cpp` are gone.

## What was replaced

`tools/numbernames.py --apply`: 2,941 numbers in about 220 files. 905 in `strings[..]`, 681 other texts, 440 phases, 421 sound ids, 82 menu states, the rest modes,
driver kinds, camera and memory-card states and message types. It takes a number only at places it knows (docstring), only if the header is included further
up, and compares old and new token by token before it writes. `--check REV` repeats that proof against git.

## How to go on

- Text: `python tools/gametext.py 0x4A5` (`--offset`, `--find`). No name yet: add one to `textids.h`, in the order of the numbers.
- Id: `python tools/numbernames.py --id 0x...` or `--id NAME`.
- After adding names run `python tools/numbernames.py <files>`: it shows what it can fill in, and under "without a name" what it cannot.
- `python tools/qualitymap.py --show FILE` has the two new checks, "bare numbers" and "short names".

## Left for the folders

- `m_phase` copied into a local (`int phase = g_feFade.m_phase;`), all `m_state` of single classes, and `g_feFade.m_result`: 0, 1 and 2 mean something else in each screen.
- Menu entries: `MENU_` enums stand in cheatmenu, filmmenu, gameplaysettings, training and vibration `.cpp`; their values differ, so they stay private.
- Tables of texts for tracks and crash events in `src/camera/`: numbers in data, not touched by the tool.
- `const CgsID kFoo = 0x..;` with an address behind it keeps its number: it is an object of the game's data.
- The first argument of score messages (`msg` in combo, score, primarymessage) looks like a text number but is a row of a table.

## Not proven, so without a name or marked in the header

- `DRIVERKIND_TRAFFIC_5`: compared together with 4, nobody writes 5.
- `GetOnlineGameModeType() == 1` (`case 1` in musicplayer.cpp, `BuildEventDjBankPath`): no mode answers 1. Offline types 2 and 5 likewise.
- `g_game.state` 2 and 3: they seem to leave the program. Network message 7: nobody registers it.
- `g_language`: 0 and 1 English, 3 German, 4 French, 5 Spanish, 6 Italian, 10 Dutch, 11 Swedish; 2 and 7 to 9 unknown. No list made.
- 0x649 in a text number is the distance between two runs of texts, not a text.

## Checks

progress.py: 4254 of 4254, EA 433 of 433, no ERROR or DRIFT. datacheck: the same rows as before. No full link was made.
The quality map reads the staged files: draw it again after `git add` (bare numbers go from 5,870 lines to about 4,500).
