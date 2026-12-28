# tv5: the claims of the menu screens and their flow checked against the code

Read: every `.cpp` in `src/frontend/screens`, `src/frontend/flow` and directly in `src/frontend` (about 100 files), and what
they use of `screenmgr.h`, `flowscreens.h`, `loadscreen.h`, `fecommon.h`, `scorestate.h`. Not read in full: `menuflow.h`,
`frontendrequest.h`. **About 400 claims checked, about 120 false or misleading** (counted by hand while reading: approximate):

| Kind | False | Of these new since `1e592264c` |
|---|---|---|
| comment | ~40 | ~12 |
| local, parameter, macro | ~38 | ~8 |
| function, method | ~18 | 0 |
| member | ~10 | 0 |
| constant (`kr`, or the wrong list) | ~7 | 1 |
| global | ~5 | 0 |
| enum constant | 2 | 1 |

Also 680 uses of `TEXT_` compared by a script with `tools/gametext.py`: 0 false.

The worst ones (corrected in place, or a row in the csv):
- `instant` of `CScreen::MakeCurrent`, the pause menu and the results screen was **the wrong way round**: true starts with
  `PHASE_START`, in which the bars slide in first; false goes straight to the fade. Now `slideIn`.
- `QueueSeriesRow` queues the medal (rd2's finding is right).
- `g_carNameIds` / `g_carDescIds` hold how a car is earned and that award's title, not its name and description.
- "Goal" in `driverdetails.cpp` means one of 30 statistics.
- `friends.cpp` called the friends list `LOBBY` and the join screen `ROOMS`.
- `CScreenMgr::m_onlineCrashRecordsMenu` (+0x6E20) holds the menu of a **track's** tables (opened by 0xB4650), and
  `m_onlineTrackRecordsMenu` (+0x9500) the crash event's (0x967D0). The two names must be exchanged in one step, so they are not
  in the csv; `rankings.cpp` has a comment.

`build/names2/tv5.csv`: 37 rows, all sure.
Unclear, left as they are: `CIdList::IsEnabled` for a track (perhaps "point to point", `b3world.cpp:797`); `BUDDYSTATE_6` (probably
"appear offline"); the save events 0x32 (probably "not formatted"), 0x37, 0x39, 0x3A; the prompt bit 0x80000000 of the two-player
menu; `kPicturePosition` / `kPictureSize` in `newprofile.cpp`, `saveprofile.cpp`, `autosave.cpp` (probably the message box's).
`src/camera/cartables.cpp:34-37` (not my folder) still says "name" and "description". Every edited file matches; no full link.
