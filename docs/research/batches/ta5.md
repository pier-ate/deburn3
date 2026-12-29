# ta5: second reading of 45 files (app, assets, audio, camera, game, gamemodes, net, eaonline)

Records: `build/coord/reviews_ta5.json`, 45 files (5 of them FIRST: `eaonline/netthread` and `netutil`, both halves, and `lobbyapi.cpp`).
None read and left out. Checks: `commentcheck.py` shows one CODE row of mine, two parameter names of a prototype in
`src/eaonline/buddyapi.cpp`, and one address gone (a stray comment line in `netsession.cpp`); `progress.py --no-map` was run for these two
files only, and every function still matches.

## Claims that were false or out of date, corrected

| File | Was | Is |
|---|---|---|
| audio/soundmgr.h | the layouts of the manager and the music player contradict each other | they do not: the manager names members of the player (+0x5FC, +0x62D) and of CAudioGame (+0x3D28, +0x3D3D) once more |
| audio/carscrape.h | `kMenuSound` is a sound id | the place is CSoundMgr::m_banks; nothing uses the macro |
| src/audio/vehicleaudiomgr.cpp | g_sfxVolumeStep belongs to another file | defined in this one |
| src/audio/audiogame.cpp | TODO: two headers define CVehicleSoundSlot | only one does |
| src/app/onlinestage.cpp | steps 2 to 5 do nothing | 3 to 5; 7 to 23 go straight to the end part |
| app/feloader.h | Render draws "the lobby's 3D pass" | the 3D car, on four screens |
| app/feloadtask.h, app/carviewer.h | old function names (LoadMovie, StreamReady, OnlinePad) | OpenMovieSound, OpenMovieFile, ViewerPad.. |
| src/assets/events.cpp | names satnav.d80e0.cpp, which is gone | reworded |
| src/net/networkplayer.cpp | called by ResetNetworkTime, which does not exist | CNetSession::ResetForNewEvent |
| src/eaonline/buddyapi.cpp | BuddyUtf8ToAnsi(.., iLen, iArg) | iDefault (42 = '*', for characters the table lacks), iTable |

Said for the first time: the fields of BuddyEventT, what m_channelPan, m_gain and m_pitch of CSoundParams do, the pairs of
g_soundFilterOutputs, the four members of CCamOut that are only copied, the icon at the start of g_game.

## Outside my files

- `include/frontend/screenmgr.h` 1391 and 1392 still say `g_frontEnd.StreamReady` and `g_frontEnd.LoadMovie`: now OpenMovieFile and OpenMovieSound.

## Wishes for names (no file waits for them)

| Now | Better | Why |
|---|---|---|
| BuddyEventT::iA, iB, iC, iD, iE | iType, iKind, iCode, uTime, uFlags | as in BuddyMsgT, the same record |
| kMenuSound (audio/carscrape.h) | remove | unused and wrong |
| CB3SoundScrape::time, levelA, levelB | m_fade, m_value, m_volume | as in CLayeredLoop, the same object |
| BuddyApiPresence's iArg, BuddyApiConnect's iAddr | pStatus, pHost | they are pointers (check the bytes: the types are int) |
| g_bootAxis..Data, SBtVertex (carviewer.cpp) | g_viewerAxis..Data, SAxisVertex | an old reading |

## Possible mistakes of the original (not in original-bugs.md)

- 0x21F630 BuddyClientUpdate, the answer to 'RADD' / 'RADM' with an error (list full, for one): it frees the buddy's record, but not the
  roster entry that BuddyApi has made for it (`pEntry` with its message list). The same at 0x21D9F0 BuddyClientClearFlags when the server
  takes a friend away ('RNOT' with CHNG D). A few dozen bytes each time; the player sees nothing. Read in the code, probably.
