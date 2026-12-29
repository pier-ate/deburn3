# ud3: round 7, the buddy client, the headset, online screens and menu flow

Comments only; `commentcheck.py`: 0 files with other code. Nothing was built. Evidence: `build/coord/second_ud3.json`, 17 files. **14 HOLD, 3 FIXED, 0 OPEN, none FIRST.**

| File | Verdict | Correction and proof |
|---|---|---|
| `include/cg1/buddyclient.h` | FIXED | `BuddyApiNameAt` gives the users that the last search found, not the roster (`BuddyClientNameAt`, eaonline/buddyclient.cpp:1063); `BuddyRosterIsNoReply` is BUDDY_NO_REPLY (buddyapi.cpp:539) |
| `include/cg1/networkheadset.h` | FIXED | `m_8120` and `m_8164` only ever get 0 and -1; nothing sets `m_maxTalkTime` or `m_clearPending`; `m_started` and `m_stateTime` are never read |
| `src/frontend/online/friendslist.cpp` | FIXED | read whole. `PollFriendSearch` matches the name against the search's results, not the friends list. Added: the error 0x12, the Decline when an invitation is accepted, the unused part of `LobbyRemoveDone`, the numbers in `EnterBrowse`, two unset locals (below) |
| `include/frontend/online/friendslist.h` | HOLDS | read whole with the .cpp and flow/friends.cpp |
| `xnetlink.h`, `buddypresence.cpp`, `eaonline/buddyclient.h`, `boardinput.h`, `gameoptions.h`, `screenclasses.h`, `gamebrowser.cpp`, `gamefilter.cpp`, `lobbypage.cpp`, `afterrace.cpp`, `films.cpp`, `flow/rankings.cpp`, `flow/signin.cpp` | HOLD | only the changes of rn5, each read with the code round it; the HINT_ names have the same bits as the numbers they replaced |

`networkheadset.h` was read by sb6 and sc6 (as `peerjoin.h`), the friends list by sd3: I count as the second reader of all three.

## Possible new mistake of the original game (not in `original-bugs.md`)

- 0x95510 `CB3OnlineBuddiesMenuPage::BuildFriendMenu`: for a player who was just found by name and is not in the friends list, neither the state (`GetBuddyState` returns an error and
  writes nothing) nor `sameGame` (0x956B8 jumps over the store) is set, but 0x95950-0x95959 test both. The menu can then offer JOIN by chance. Read in the code, not tried.

## Wishes, no reason to wait

- `friendslist.cpp`: `rosterName` -> `foundName`; `rep[21]`, `rep[22]` as names (sd3's kMenuYAgain, kMenuXAgain); `SEntry` -> `CMenuItem`; `PromptMask(0x105, 6)` with HINT_ names, as in `Activate`; 0x12 as a name in `EOnlineError`.
