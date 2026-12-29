# tb1: second reader of ta1's six files

Read whole, with callers, readers and writers. Only comments changed; `commentcheck.py` has no row for these files.
**3 HOLDS, 3 FIXED, 0 OPEN.** Evidence: `build/coord/second_tb1.json`.

| File | Verdict |
|---|---|
| `src/frontend/flow/yesno.cpp` | HOLDS |
| `src/frontend/online/gameoptions.cpp` | FIXED |
| `src/frontend/online/lobbypage.cpp` | FIXED |
| `include/online/lobbyerrorbox.h` | HOLDS |
| `include/frontend/online/boardinput.h` | HOLDS |
| `include/frontend/online/onlinetable.h` | FIXED |

## Corrections and their proof

- **gameoptions.cpp, header**: it read as if the screen showed "CREATE" and "CONFIRM". `m_acceptText` is only stored (in `OpenOnlineGameOptions`),
  nothing in the source reads it; the prompt is `HINT_CONTINUE`, "Continue" (`prompts.cpp:390`).
- **gameoptions.cpp, `OpenScreenPickTail`, `IdListIsEnabled`**: "probably point-to-point" and "counts as enabled". The flag of a track means
  that it has no laps (`include/assets/idlist.h`, `CIdList::flags`).
- **gameoptions.cpp, `PickRandomTrackB`**: "without the enabled/name filters" now says what they are (`tracksetup.cpp`, `PickRandomTrackA`).
- **gameoptions.cpp, `SelectOnlineTrack`**: the state of the laps' row is wrong only when the limit of players does not fit the mode:
  `SetItemEnabled(ROW_LAPS, BodyDisabled(..))` closes the row, rightly, in the usual case.
- **gameoptions.cpp, `m_oldMode`**: said for both functions what follows from the 0. Also "page-0 options" for the names of the modes.
- **lobbypage.cpp, `UpdateNATData`**: "kicks the later one" is not so in a pair with this console (`b == 0`): there always the other one.
- **lobbypage.cpp, `RebuildList`**: `foundSelf` is not about the own player; it compares with `m_playerName`, whose menu was opened.
- **lobbypage.cpp, `UpdateVoIP`**: `case 1` and `case 3` are values that `GetVoiceIcon` (`voicepeers.cpp:20`) never gives.
- **onlinetable.h**: `flexible` said where it is true, not what it does (`MeasureSpriteGrid`, `sprites.cpp:1508`); the result boards use
  `PrepareRowBackgrounds`; `CFeIconData` is in `cg1/feicondata.h`.

## Wishes, not in these files or not comments

- `gameoptions.h`, `m_acceptText`: add "nothing reads it".
- `lobbypage.cpp`: rename the local `foundSelf` to `menuPlayerHere`; `gameoptions.cpp`: `IdListIsEnabled` to `TrackHasNoLaps`.
- `original-bugs.md`, row 0x9BF20: "and the other way round" says too much. The row is opened wrongly only for a track without laps and a
  mode that the limit of players does not allow.

## Possible mistakes of the original game (read in the code, not tried)

- **0xA3D80 `BuildGameOptionsText`**: with the series lock "Same as Host", a guest looks the host up with `FindPlayer` and reads the car
  without a test for null (`OnlinePlayerVehicle(host)`, +0x4D8). `CheckCarClassLimit` (0xA3C40) has that test. If the host is known to
  the lobby but not (yet, or any more) in the session's list, the game reads through a null pointer. Whether that happens is not known.
