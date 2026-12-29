# rvg: second reading of ten files after the renames of rn1

**3 HOLDS, 5 FIXED, 2 OPEN.** Only comments changed. `commentcheck.py` shows no CODE row for these files; `progress.py --no-map`: crashmodecamerastate 2/2, onlineturncrash 22/22,
onlinecompcrash 13/13, onlinecrash 10/10, networkcarphysics 13/13. No full link. Evidence for the eight that hold: `build/coord/second_rvg.json`.

| Verdict | Files |
|---|---|
| HOLDS | include/traffic/carview.h, src/race/outrocamerastate.cpp, src/camera/camerashake.cpp |
| FIXED | src/vehicle/networkcarsetup.cpp, include/vehicle/cartables.h, src/traffic/trafficwreck.cpp, include/camera/flowblend.h, src/race/crashmodecamerastate.cpp |
| OPEN | src/gamemodes/onlinecompcrash.cpp, src/gamemodes/onlineturncrash.cpp |

The new names of rn1 in these files are true, and the old ones are gone from `src/`, `include/` and `harness/`. What the second readers asked for is done.

## Corrections and their proof

- **networkcarsetup.cpp** Prepare "placed at the origin": it is the received state (m_netMatrix) that is reset, not the car's own matrix.
- **cartables.h**: the tables are also those of loose parts and props (b3world.cpp:143-148); the range 0x3B1108-0x3B1204 took in 0x3B11A0 and 0x3B11C8, the racers' tables (modelbase.h).
- **trafficwreck.cpp**: "It has nothing to do with the recording of a race" only excused the name CopySnapshot. Now: the tilt is copied too, and InitCrashRecord then clears it (entitytable.cpp, 0x120BA0).
- **flowblend.h**: Begin's argument `t` is the address of the pose (playerflow.cpp:645, camerashake.cpp:48), not a time; `m_04` is CFlowState::m_posed (playerflow.h:204).
- **crashmodecamerastate.cpp**: StartAftermathCamera is not only for split screen (crashmode.cpp:254); g_afterClipLoaded is about Data\After.kfs (playerflow.cpp:154); five comments behind
  includes named things that this file does not use.
- **onlinecompcrash.cpp, onlineturncrash.cpp, and the same text in onlinecrash.cpp**: ClearOnlinePadShort "in every frame of STATE_SEND_RESULT, so that a press during the crash does not count
  as Continue". The state lasts one frame (UpdateSendResults always returns true, onlinemode.cpp), and clearing `held` stops no press (CPadRepeat::UpdateBody, input.h:87: without auto-repeat
  a press needs `last` below the threshold; `pressed` is not cleared). "Active online player" was the old name of g_padOfPlayer1.
- **onlineturncrash.cpp**: the second Continue leaves for the menus on every console after the last round, not only on the owner's (line 159); AllowRestartButton: m_onlineStage is "an online event
  runs" (netsession_min.h:385), not a local session. **onlinecompcrash.cpp** AllowRestartButton: also true while the owner is at the results (STATE_RESULTS_OWNER).

## What the OPEN files need

**`CLobbyIface::IsConnected` is a wrong name** (modec.h:85, slot 52, 0x1BC7F0). It is `CLobbyClient::AmIInGame` (lobbyclient.h:281; the body returns m_inGame, lobbyclient.cpp:1979), and
onlinestage.cpp:234 writes the same test with that name. Five uses: onlinecompcrash.cpp, onlinecrash.cpp, onlineturncrash.cpp, onlinemode.cpp (two). After the rename both files hold.
In the same view slot 24 is called `GetUserId`; the full class has `GetGameID` (0x1BC800).

Smaller wishes, which keep nothing open: `ClearOnlinePadShort` -> `ReleaseAcceptButton` (three files); `m_04` -> `m_posed` in flowblend.h and players.h.

## Seen outside my list, not changed

- raceslots.cpp:203 and roadrage.cpp:166: the camera of a player who has finished "goes round the car". It stands still ahead on the road (CAMEVENT_OUTRO, roadsidecamera.cpp:273).
- carviewer.cpp:62 still says "the active online player's pad" (`ActiveOnlinePad`): it is player 1's.

## Possible mistake of the original game (read in the code, not tried)

- The five online modes clear `held` of the accept button when they send the result, which has no effect on the next press; probably `pressed` was meant.
