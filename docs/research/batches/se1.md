# se1: second reading of sd5, sd2, sd3 and sc5's first readings (36 files)

Evidence: `build/coord/second_se1.json` (31 files). HOLDS 18, FIXED 13, OPEN 5. Only comments changed. `commentcheck.py` shows CODE rows for some of these files: all come from the renames that another
agent made in the tree at the same time. The fingerprints were taken after those renames; a later rename makes them stale. No build, no run of the game.

| Verdict | Files |
|---|---|
| HOLDS | trackregion.h, oneplayerstage.cpp, splitscreenstage.cpp, carviewcamerastop.cpp, trackpointslot.h, enginedsp.h, vehiclesoundpool.h, vec2multiply.cpp, vec2subtract.cpp, voptionsselect.h, helpbar.h, eventsummary.h, buddydisplay.cpp, carview.h, postevent.h, playerlist.h, eventhandlers.cpp, netmsgsnapshot.cpp |
| FIXED | events.h, progressiondata.h, loadtextbank.cpp, padanybutton.cpp, wreckloops.cpp, camerakey.cpp, campath.cpp, helpbar.cpp, buddydisplay.h, crashtally.h, playerlist.cpp, texanim.cpp, netmsgpeers.cpp |
| OPEN | uipaths.h, assets_s401.cpp, emitterspec.h, carstats.cpp, gamebrowserview.h |

## Corrections and their proof

- events.h: the example id "0E0301EUC4V1" is no event; g_events[39] is "0C0301EUC4V1". The races of a Grand Prix count from 0 ("000006.."); crash events count to 0J. "NEW" needs no medal, and an event that the last race opened has it too (IsNewRace, profile.cpp:1726).
- progressiondata.h: PrgData.bin's set 0 has seven groups; the last (0A0600USC3V1 ..) has five races that are not in g_events.
- loadtextbank, padanybutton, wreckloops, camerakey, campath: they did not say what they are for. In the exe only their own start-up functions refer to these copies.
- helpbar.cpp, UpdateFrame: g_crashSceneActive is set in the opening flight too (crashmode.cpp:89), not only in the aftermath (:264).
- buddydisplay.h: the table has offline friends as well (buddydisplay.cpp:580).
- crashtally.h: TallyStartRow is in crashtally.cpp:392, not in crashtallysprites.cpp. The same in screens/resulttally.cpp:142 and fetally.h:1, corrected there.
- texanim.cpp: m_texAnimTick and m_texAnimPhase are the water's (trackmesh.cpp:374).
- netmsgpeers.cpp: a state per player, failed ones too (ENatState, netsession.h:100), not a list of players who can be reached.
- playerlist.cpp:122: the comment beside the renamed ShowPlayers.
- In OPEN files: uipaths.h (order of the locations: by region), satnav.h:276 (the same false "race event"), gamebrowserview.h (its reason, a double SOnlineRow, no longer exists: neither header defines it).

## What the OPEN files need

- uipaths.h (and satnav.h): SEventPath -> SLocationPath; the table is already g_locationPaths. vehiclelist.cpp's unread g_satNavPaths has the type too.
- assets_s401.cpp: a name. Nothing reads its two constants; its twin is src/game/movielengths.cpp, so perhaps src/assets/movielengths.cpp.
- emitterspec.h: SVoice is CPlayerChannel (cg1/audioengine.h), SEmitterPlace is CSoundParams (audio/soundparams.h); use those. SEmitterPlace's `b46` is m_ignoreVolumeOption; SBalance holds volume, frequency, left and right, so another name.
- carstats.cpp -> carview.cpp: it holds CB3CarViewComponent; CB3CarStatsComponent is in carstatbars.cpp.
- gamebrowserview.h: CLobbyScreenView and findgame.cpp's Lobby() mean the game browser, not the lobby. Better include online/gamebrowser.h and drop the file (not tried).

Wishes: m_texAnimTick, m_texAnimPhase -> m_waterTick, m_waterFrame; m_icons2 -> m_headsetIcons; PollFriendPrompt, PollFriendRequestPrompt -> PollAddingFriend, PollRevokeQuestion; CNetMsgPeers and CNetMsgData into a header (second copies in snapshothandlers.cpp); CFeFrontEnd (postevent.h) is a view of g_frontEndShared.

## The four possible mistakes (all CONFIRMED in source and disassembly)

- 0x157CE0: the place within the region (0x158120) is the index at 0x157E33-0x157E49; the region's start is not added. Nothing reads the table: no effect.
- 0xAA8F9: sets the state to browsing and shows "retrieving games"; no request follows. After an error while searching m_count is 0 and accept does nothing; after one while joining accept takes the unseen chosen row.
- 0x1BBF8C, 0x1BBFCA: "RI" is stored as a byte and read with movsx (also 0x1BBE85, 0x1BBED5). It is the lobby's id, not the number of lobbies, that must be below 128 (row 257 says "more than 127 lobbies"). From 128 to 255 it is negative: "joining failed" for a friend in no game (friendslist.cpp, LobbyGameInfoCb).
- 0x1BC031: only sets the error and never calls m_onlineCb; the box has no OK and PollJoinMessage waits for nothing else, so it stays. Whether the server ever sends such an answer: not known.

New mistakes: none.
