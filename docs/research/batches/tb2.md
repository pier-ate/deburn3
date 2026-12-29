# tb2: second reader of ta2's front-end headers

Only comments changed. **3 HOLDS, 6 FIXED, 0 OPEN.** Evidence: `build/coord/second_tb2.json`.

| File | Verdict |
|---|---|
| `include/frontend/fecommon.h` | FIXED (one addition) |
| `include/frontend/fetext.h` | FIXED |
| `include/frontend/onscreenkeyboard.h` | FIXED |
| `include/frontend/raceresults.h` | HOLDS |
| `include/frontend/savescreen.h` | HOLDS |
| `include/frontend/trackselector.h` | FIXED |
| `src/frontend/newtarget.cpp` | HOLDS |
| `include/frontend/textpanel.h` | FIXED |
| `include/frontend/screenmgr.h` | FIXED; every page class compared with its file |

`commentcheck.py` shows a row for `screenmgr.h`. It comes from another agent's uncommitted change there (`CB3MyBurnoutExtrasPage::Item` became `CMenuItem`); my part of the
diff is comments only. If that file changes again, its fingerprint has to be taken again.

## False before, with the proof
- `fetext.h`, also `fefade.h:2` and `postevent.h:12`: the string pool is not "per-frame"; `CFrontEndShared::Reset` and `Restart` empty it (`fefade.cpp`).
- `onscreenkeyboard.h`: the `|` stands at the cursor, not behind the text (`PlaceTextCursor` 0xCFF40); passwords are typed here too.
- `trackselector.h`, also `widgets/trackselector.cpp:54`: 0x80790 is no function; the call is at 0x807A2 in `OpenDetail` 0x80730.
- `textpanel.h`: `SetupStyledTextInline` is the arm with a shadow in `BuildText`, not a caption.
- `screenmgr.h`:
  - `CResultBoardPage::m_shownTime` counts only once everyone has finished (`UpdateAutoLeave` 0x8B0B0).
  - `CB3AutoSavePage::m_stateTime` is not reset between saving and `STATE_SAVED_HOLD` (`autosave.cpp`).
  - The soundtrack page's `m_soundtrack` is the number of the soundtrack (`soundtrack.cpp:98`), not "option values".
  - `CB3MoviePage::m_fadeTime` is the second from which the film darkens (`background.cpp`, `UpdateFrame`).
  - The sound page's `m_leaving` is set by A and B only, not by START (`soundoptions.cpp`).
  - The new profile's `m_slot` is set only for a used slot (`newprofile.cpp:358-405`).
  - `CB3NFSConfirmPage` is the question about unsaved progress; YES ends the program (`flow/yesno.cpp`).
  - `m_onlineCrashResults`: "during" was wrong, and nothing opens it (0x565010 is only in the title table at 0xC8951).
  - Smaller ones: `BuildVoiceRow`, `ToggleOnlinePresence`, the records' second page (regions), the keyboard results of the rename page, `m_saveCount`
    (no reader), states that no code sets (`STATE_SCROLL`, `PHASE_VIEWING`), the crash modes of `CB3MultiplayerGameOptionsPage`.

## Seen, not changed
- `fefade.h:192` says `m_nextLayer` is "bumped by 5"; the widgets take different numbers of layers (`carousel.cpp:121` takes 4, `scrollvselect.cpp:104` 2).
- A better member name for a later round: `m_leaving` of the sound page is what the controller page calls `m_accepted`.

New mistakes of the original game: none. Those met on the way are in `original-bugs.md` already.
