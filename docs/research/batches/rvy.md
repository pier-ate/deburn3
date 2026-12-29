# rvy: second reader of rvv's 17 front-end files

**12 HOLDS, 5 FIXED, 0 OPEN.** Evidence: `build/coord/second_rvy.json`. tip.cpp and rewardimage.cpp (renamed locals) still match in
the harness; the others have only other comments. No full link was made.

| Verdict | Files |
|---|---|
| HOLDS | pictures.cpp/.h, vlist.cpp/.h, tableselect.cpp, controllerremoved.cpp/.h, replaysymbol.cpp/.h, resultheading.h, bottompanel.cpp, drivermenu.cpp |
| FIXED | totalwins.h, textpanel.cpp, tip.cpp, resultheading.cpp, rewardimage.cpp |

## Corrections
- textpanel.cpp:53 "a plain line": `g_2dTextDrawB[1]` is Draw2DTextShadowB (celltext.cpp:12, sprites.cpp:1623), a line with a black shadow. The same words in `include/frontend/textpanel.h:32` corrected too (not one of the 17 files).
- totalwins.h: says since when the wins count: flow/mainmenu.cpp:114 sets both to 0 when MULTIPLAYER is chosen. A draw counts for both.
- resultheading.cpp:181: the jump to the end follows m_finished, which the table also sets by itself (postevent.cpp:2434, 3052), not only when the player skips it.
- tip.cpp, rewardimage.cpp: local `tex` holds the root node: `root`. rewardimage.cpp: `empty` holds the number's digits: `buf`; no text table is named "Off"; g_junctionMarkerPos and g_junctionMovieAnchor belong to the satellite map (satnav.cpp:2234).
- rvv's evidence for tableselect.cpp lacked lobbypage.cpp, playerlist.cpp (first line 1) and lobbyroom.cpp (0).

## The original game's mistakes (nothing changed)
**Two hints never appear: CONFIRMED** (0xEDDC0). 0xEDE9D divides by 14, but 15 hints stand from 0x8D6 on; 0xEDEDE divides by 10, but 11 stand from 0x904 on. Missing: **0x900 "BURNOUT CRASH EVENTS?"** and **0x922 "DODGING THE HEARTBREAKER?"**, each with its two lines. Harmless.

**Hang 1, autosave and SAVEEVENT_LOAD_FAILED (0x36): CONFIRMED.** Byte table 0x707CC sends 0x36 to 0x707BB, which does nothing; the slave flow stands in its failed step and nobody starts it again, so "Autosaving" stays. It needs a read error of the hard disk: not in normal play.

**Hang 2, SAVEEVENT_DEVICE_ERROR in 0x7DBD0 (new profile) and 0x7FC60 (save page): CONFIRMED.** Tables 0x7DEA0 and 0x7FFA8, entry 5, go to 0x7DD70 and 0x7FDDB: the box is closed, the state becomes "unusable" (0x10, 0xD) and no new box opens. Only 0x31 (no device) leads out (0x7DE54, 0x7FF1B), and 0xD1660 gives no answer without a box, so B does nothing.
A player can probably get in without a damaged disk (rvv: only with one). From the code, not tried in play:
- a failed save leaves the unit in state 13 (0x1B498C-0x1B49A8), and Poll (0x1B4CF0) keeps it there;
- the check at 0x21D60 then reports a device error unless m_error (0x4D1FC0) is 1, 2, 3 or 9. It is 0 if slot 3 holds a save;
- SelectUnit (0x1B44F0), which clears the state, is called only from the save page (0x7F75B), not from the new-profile screen.

So: hard disk too full, a profile in slot 3 and a free slot, a new profile whose save fails, then CONTINUE. On the save page it is rarer (after a failed autosave).

**rvv's hang of the autosave screen itself (0x70400, not found): the code is as described, the route is not.** SAVEFLOW_CHECK_FAILED cannot lead there: after a save was found, Poll fails only with error 9, and that goes to "not found" in the flow. Only "no device" (flow/autosave.cpp:105) leads there, which a hard disk does not normally give.
**New:** the autosave flow drops SAVEEVENT_DEVICE_ERROR (0x64580, table 0x648E4), so RETRY after a failed autosave can also stay at "Autosaving" for ever, under the same conditions as hang 2.
