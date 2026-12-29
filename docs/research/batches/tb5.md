# tb5: second reader of ta5's and ta4's first readings and of sc6's sound streams; what still has no record

Evidence: `build/coord/second_tb5.json`, 10 files. **1 HOLDS, 9 FIXED, 0 OPEN.** Only comments changed: `commentcheck.py` has no row for these files; `progress.py --no-map` for netthread, lobbyapi and audiostream: every function matches.

| File | Verdict | Corrected, with proof |
|---|---|---|
| `src/track/roaddebugconst.cpp` | HOLDS | the two constants at 0x387C84 have no reference in the whole program |
| `include/eaonline/netthread.h` | FIXED | "Nothing spins": `EaLock` loops (netthread.cpp, `continue`). ta5's evidence named ProtoAries as a user; it is none |
| `src/eaonline/netthread.cpp` | FIXED | true, but EaCallbackAdd, EaNetStart and EaNetStop said nothing; why the handle is 1 first |
| `include/eaonline/netutil.h`, `src/eaonline/netutil.cpp` | FIXED | what the MD5 of memory ranges is for: CPAT and CDEV, lobbysession.cpp:290-295; "not the time", a leftover |
| `src/eaonline/lobbyapi.cpp` | FIXED | iType is not only 0 or an error: 'new0' + n (lobbyclient.cpp:1837); the version goes to '@dir' only ('@tic' gets a fixed text); no code measures a room's ping |
| `include/eaonline/lobbyapi.h` | FIXED | not on my list: the same statement about `iArg`. Its record needs renewing, it is in the json |
| `include/cg1/audiostream.h` | FIXED | the streams are not the music player's alone: feloadtask.cpp:452, caraward.cpp:153-155 |
| `src/cg1/audio/audiostream.cpp` | FIXED | Resume (0x1CE9F0-0x1CEA7E): always STREAM_PLAYING; a second one during a flush clears STREAMF_RESUME. Play's jump table 0x1CE908: state 3 gives false |
| `include/cg1/netconn.h` | FIXED | XlUserGetAcceptedInvite also returns errors (xluserxbox.cpp, end) |

ta3 recorded the last three while I read them; my evidence contains ta3's and replaces those records.

## Original game

- **Wrong row in `original-bugs.md`, 0x215EB0 LobbyApiPingDone:** a failed ping does not reach it as 0. `ProtoPingResponse` returns 0, so the loop in `PingManagerUpdate` ends without a callback. Right: the three tries are never used, and the old delay stays until the ping 30 seconds later.
- 0x1CE6A0 CAudioStream::Play: called again in STREAM_READ_TABLE it returns false for ever. Needs a bank whose table goes past the first 0x800 bytes and that was not opened with LoadBank; whether the disc has one was not looked up. Sure of the code.
- 0x1CE9F0 CAudioStream::Resume: a second call while the flush of a stop is under way loses the request, and the stream pauses. No caller found that does it.
- 0x21C440 NetMd5Digest: for a number without ":" the end is whatever stands in the stack (the slot of pText). Nothing with an honest server.
- 0x210D80: CXNetLink::UpInterface (xnetlink.cpp:137) takes an error of XlUserGetAcceptedInvite for an invitation. Read in the code.

## Files without a valid record, outside the areas of ta1, ta2 and ta3

State when I finished. "wait" = in the "waits" list of `build/rn4/ready.py`.

| Files | Read before | Needs |
|---|---|---|
| `fx/effectsmanager.h`, `.cpp`, `fx/fxtypes.h` | rvu, sa4 (fxtypes: rv10, sa4) | wait: SFxHit*, SFxCar, SPart* are second views; krFxValue*, SFxSteamKind without meaning |
| `physics/partfx.h`, `src/physics/partdamage.cpp` | rv10, sb5 (header only, not compared), sc5 | wait: SPart* views; "part" used for a point, HIT_WEIGHT_3 (sc5) |
| `vehicle/entitytable.h`, `.cpp` | rv4, rvl, sb5 (.cpp to line 1330), sc5 | wait: CHull defined twice, CDebugShape, CHullPairBlock; then the .cpp whole |
| `vehicle/snapshotbuffer.h` | rv4, rv10, sb5 | wait: f60 to f74, probably a CMemStream |
| `vehicle/vehiclesim.h` | rvu, sb5 | wait: CGearboxGears is a second view of CGearbox |
| `world/texanim.h` | rv9, rvt, sc5 | wait: merge CTexAnim with CStaticInstance, CTexAnimSet with CStaticWorld |
| `gamemodes/gamemode.h`, `onlinemodeglobals.h` | rv2, rv5, rv11, sa3 (the second: rvr, sa3) | wait: CRacerSlot / g_racerSlots are g_playerSlots; CPlayerCarView, CNetPlayerCtl, CPlayerKey, CLobbyIface are second views |
| `src/app/discerror.cpp` | rv8, sd5 | waits only for RwCameraSetup (is RwCameraShowRaster), which the PC version hooks: say so in a comment, then record |
| `renderware/audio/` rwaconvert.h, rwauuid.h, rwavoiceid.h, rwaxboxwave.h, `convert/rwaconvert.c`; `rw/rwcore.h` | ta6 (FIRST; the .c rv17 in part) | a second reader; three of them have uncommitted changes, so somebody probably has them |
| Recorded, then changed by rn4, 20 files: `assets/progressiondata.h`, `camera/enginedsp.h`, `game/savegame.h`, `track/series.h`, `world/trafficlight.h`, `vehicle/crashdirector.h`, `.cpp`, `localplayercar.cpp`; `src/audio/` dspfilter, engineemitter, vehiclesoundset; `src/eaonline/` lobbytracker, netconnxbox, protossl; `src/net/` netmsgpeers, netmsgsnapshot, snapshothandlers; aftertouchicon, feendview, worldstream | sd5+se1 (first two), rv5+rvi, sa1, rv9+rvn, rvl+sb5+sc5, rv4+rvl; sa5 (audio but engineemitter: rv9+rvo; lobbytracker, netconnxbox), rwb+rwc (protossl), sc5+se1, rvw+rvz; sa2 (icon), sa1 (worldstream); feendview: rv9 and rvt only name the file | only the diff of commit 7bface38f and a sentence in the record: 1 to 9 changed lines in most; more in engineemitter, protossl, dspfilter, series.h, snapshothandlers |

Finished areas: `cg1/networkheadset.h` and `online/friendslist.h`, `.cpp` wait for CBuddyList. Of ta3, eight FIRST files wait for a second reader: feicondata.h, spriteview.h, twodtext.h, unicode.h, wstring.h, soundvoice.cpp, mergerecords.cpp, recordrow.cpp; and `profile/profile.cpp` has changed since its record.
