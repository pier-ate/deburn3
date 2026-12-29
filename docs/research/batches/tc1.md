# tc1: files whose text rn4 changed after their review

Evidence: `build/coord/second_tc1.json`, 25 files: 21 of my list (tb5's last table, with `profile.cpp`) and 4 others with one stale comment each. **14 HOLD, 11 FIXED, 0 OPEN.**
Only comments changed; nothing was built. Every changed place was read with the code round it, and every file and name that a comment of the 21 cites exists. Final link i82, made after rn4, has the original's SHA-1.

| File | Verdict | What changed since the review; what was corrected |
|---|---|---|
| `src/render/feendview.cpp` | FIXED | read whole. "Shows the picture" was false: RwCameraEndUpdate ends in 0x1DDAE0 (xbdevice.c:381), which only forgets the camera. Now: what the sprite does, and that the settings are its members from +0x20 (spriteview.cpp:210) |
| `include/assets/progressiondata.h` | FIXED | took in CSeriesInfo and CSeriesStage; `id` is the class or car, not the event's name (PrgData.bin; worldmap.cpp:153-164) |
| `include/world/trafficlight.h` | FIXED | `lanes`: indexes of g_laneEntries (UpdateLaneLink, trafficcars.cpp) |
| `src/net/snapshothandlers.cpp` | FIXED | read whole. The message gives a state for each console, also "failed" (lobbypage.cpp:985-993), not only who can be reached |
| `src/profile/profile.cpp`, `src/camera/cartables.cpp` | FIXED | g_carUnlockEvents "by rank": the place in it is g_carUnlockArg |
| `src/audio/dspfilter.cpp` | FIXED | "the ids" are SDspParam::offset now |
| `src/world/worldstream.cpp` | FIXED | the path of intersection.cpp |
| `src/game/eventrecords.cpp`, `include/game/b3game.h` | FIXED | CChallengeInfo and CChallengeStage are declared in progressiondata.h, not in series.h |
| `src/frontend/flow/worldmap.cpp` | FIXED | `stages->id` is `stages->event` |
| `src/audio/engineemitter.cpp` | HOLDS | read whole. CSoundParams' constructor writes the same defaults as the lines it replaced (0x15909F-0x159137); CPlayerChannel has state, handleA and flags at +0x2E, +0x14, +0x31, where 0x159060 reads |
| `track/series.h`, `camera/enginedsp.h`, `game/savegame.h`, `vehicle/crashdirector.h` | HOLD | merged types fit all uses; outputBin = EDI, inputBin = stack (0x152963-0x1529AE) |
| `crashdirector.cpp`, `localplayercar.cpp`, `vehiclesoundset.cpp`, `aftertouchicon.cpp` | HOLD | m_crashTime: playercarphysics.cpp:654, 1016, 2946 |
| `lobbytracker.cpp`, `netconnxbox.cpp`, `protossl.cpp` | HOLD | bMsgReported +0x7A7, bQosWanted +0x7A8 (0x214E9C, 0x2153EF); each Socket.. call against buddyclient.cpp |
| `netmsgpeers.cpp`, `netmsgsnapshot.cpp` | HOLD | both messages are declared once, in net/netmsg.h, with the same layout |

The six headers beside them in tb5's table (dspfilter.h, engineemitter.h, lobbytracker.h, netconnxbox.h, protossl.h, worldstream.h) already have valid records.

## Small things left, no comment's fault

- `dspfilter.cpp`: the helper `Push` is called by nobody; removing it needs a build.
- `vehiclesoundset.cpp`, Update: the cast of `m_channels[i]` to `CPlayerChannel *` is no longer needed.
- `b3game.h`: CEventInfo is a second view of CChallengeStage (track, event), and CSeriesView one of CB3ChampionshipChallenge.
- `buddyclient.cpp`: g_pBuddySocks, g_iBuddyXmap and their like still carry the old prefix of the socket layer.

New mistakes of the original game: none found.
