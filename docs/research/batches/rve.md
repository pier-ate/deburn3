# rve: second reading of rv2's 21 files (modes, player cameras, boost bar)

**7 HOLDS, 12 FIXED, 2 OPEN.** `commentcheck.py`: other code only where a macro and three parameters were renamed (`crashmodestate.cpp`, `onlineturncrash.cpp`);
both files and the five that share a harness with the first still match. No full link.

| Verdict | Files |
|---|---|
| HOLDS | roadrage2p.cpp, onlinerace.cpp, requestcamerastate.cpp, keytrackstate.cpp, rollingstartcamerastate.cpp, placement.cpp, placement.h |
| FIXED | onlineroadrage.cpp, onlineturncrash.cpp, racestats.h, debugcamerastate.cpp, introcamerastate.cpp, crashmodestate.cpp, movetreeleaf.cpp, flowstates.h, incamerastate.h, rollingstartcamerastate.h, boostbar.cpp, boostbar.h |
| OPEN | watchownstate.cpp, onlinecrashtour.cpp |

## Corrections and their proof

- **crashmodestate.cpp**: `g_score0/1` are no scores. 0x738748 and 0x739798 are `g_flowRecords[0/1].m_numCrashed` (+0x1038); the only writes are 0x125B71 and 0x125BAC
  (wreckparts.cpp:420, 425), the only reads those of StartAftermathCamera. The flight goes to the player whose crash set off more cars. Now `g_numCrashed0/1`.
  Event 0x19 does not "show the crash again": it is a still view of the largest group of wrecks (crashcamera.cpp, UpdateReplay 0x165F30).
- **introcamerastate.cpp, flowstates.h**: the clip Intro.kfs belongs to crash events. Only they set `g_crashSceneActive` (crashmode.cpp:87 and 262, onlinecrash.cpp:57,
  onlinecrashtour.cpp:88; no other store of 1 to 0x752D80). Other events, and the online Crash Party, show the view behind the car. The same slip in `include/camera/cameratuning.h:270` is corrected too.
- **debugcamerastate.cpp, flowstates.h**: nothing found enters the debug state (0xBA38E615 only in the table, 0x3A1CBC) or the editor's.
- **incamerastate.h**: also included by game/gameobj.cpp:51. **rollingstartcamerastate.h**: 12 sets of three places (carviewcamera.cpp:105-150).
- **movetreeleaf.cpp**: `m_slackSq` is the leaf's own, (parent's radius - its radius) squared (spheretree.cpp).
- **racestats.h**: in a road rage bus, tram, trailer, wall and aftertouch are all not counted (profile.cpp:259-305), not just the trailer; the last store is at 0x242BE.
- **boostbar.h**: `m_full` has three sources: onlinemode.cpp:237, crashpickups.cpp:183, onlineroadrage.cpp:455. **boostbar.cpp**: Reset sets level 2 in crash events.
- **onlineroadrage.cpp**: OnTakedown acts only when a pursuer takes down a runner; pursuers do have an end on point-to-point tracks (score.cpp:3275); 0x29800 is not in slot 1.
- **onlineturncrash.cpp**: AcquireForOwner takes a block of memory for the current memory mode (as game/locks.cpp:113); OnCrashStart's `result` is the cause of the crash;
  STATE_WATCH is the wait for the replay to load (StartReplay then sets MODE_STATE_RACING).

## OPEN (comments corrected, not recorded)

- **src/race/watchownstate.cpp**: the name reads "watch own state". It holds CB3PlayerCameraStateOutro; suggested `src/race/outrocamerastate.cpp`, like its siblings.
- **src/gamemodes/onlinecrashtour.cpp**: there is no tour in it. It holds Double Impact, CB3OnlineCompCrashLogic; suggested `src/gamemodes/onlinecompcrash.cpp`.
- Outside my list: `include/gamemodes/gamemode.h:263-265` says "a replay runs behind the results" of STATE_WATCH; it is the wait for the replay to load.
  STATE_OWN_REPLAY also restarts the winner's replay. Weaker names: crashmodestate.cpp and keytrackstate.cpp do not end in `camerastate`, as playerflow.h:141 says they do.

## Possible mistakes of the original game (read in the code, not seen in play)

- Double Impact: the owner's wait for the order of the next round probably ends at once. `m_messageDelivered` is set by any delivered status message, also the earlier 8, and
  is cleared only in Prepare; ClearPendingMessages may then drop the order.
- Online road rage: the time limit is uninitialised for a track that is not in the list.
- Boost bar Reset: level 2 in crash events, but the size, rate and multiplier of level 0; `m_pending` and `m_carried` are not reset.
