# xa2 (round 10): the lines the quality map still flags in cg1, core, net, eaonline, app, game, profile, input and assets

333 files, 240 flagged lines in 49 of them at the start. 23 closed in the source, 11 close with the five proposed member names, 206 stay open.

## Closed

| File | Lines | What | Proof |
|---|---|---|---|
| `include/core/matrix.h` | 6 | cases 0 to 2 of `GetQuat` and `GetQuatOf` are `MATRIXAXIS_X`, `_Y`, `_Z` | the four assignments above the switch choose the row with the largest element on the diagonal |
| `src/assets/headlines.cpp` | 6 | the crash events as rank + place in the rank (`CRASHRANK_`, `CRASHEVENT_FIRST_` / `LAST_` a region) | the ids in `g_crashEventIds` decode to `1G0<rank><0 to J><US, EU or AS>..`: in all five ranks USA 0 to 5, Europe 6 to 13, Far East 14 to 19 |
| `src/net/netsession.cpp` | 2 | `carColour` is read through `SLobbyPlayerFlags`, not by a byte offset | same code |
| `src/eaonline/protoaries.cpp` | 2 | three pointers of `ProtoAriesPeek` are compared with `NULL` | they are pointers |
| `src/input/padassignment.cpp` | 1 | `PADPORT_EMPTY` | `cg1/input/pad.cpp` writes 0 for a port without a controller |
| `src/cg1/online/buddyclient.cpp` | 1 | `BUDDYMSG_NO_ERROR`, moved from `buddyapi.h` to `sharedvalues.h`, which both sides see | the callbacks get `BuddyMsgT::iCode` (`buddyapi.cpp:298`) |
| `src/cg1/math/intersection.cpp` | 1 | `IntersectSegmentTriangle`: corner0 to corner2, along, share1, share2; the comment names the paper's letters | the formula |
| `src/net/networkplayer.cpp` | 1 | `SPoseTail`: +0 is `pad00` | `UnpackFull` 0x103FB0 fills the record from +4 on; nobody reads it. `SPoseTailPack` has the racer's place there |
| `audioengine.cpp`, `state2d.cpp`, `core/assign.h` | 3 | comments that only looked like work notes, reworded | |

Also corrected: the comment of `IsGameDataMsgType` (`sessionresults.cpp`). It is the PS2 version's `ShouldWeEncryptMessageContents`.

## Proposed member names

5 names, 11 flagged lines: `build/coord/xa2_members.csv`. The weakest is `CB3MenuFlowFSM::m_menuFlowType` (its header is not of this area); `SLobbyGameParams::m_password` rests on the same layout in `SLobbyRequest`.

## Proposed names of globals and functions (not renamed)

| Now | Proposed | Proof |
|---|---|---|
| `g_499E48` | `g_perfMonGameFrequency` | PS2 `CGtPerfMon::Construct` is one store, called from `CB3Game::Construct`; its variable stands beside the one that is `g_appCallback` 0x499E4C here |
| `IsGameDataMsgType`, `g_netTypeHook` | `ShouldEncryptMessage`, `g_shouldEncryptMessage` | PS2 `CB3NetworkManager::ShouldWeEncryptMessageContents(int)`, handed to `CGtNetworkMessage::SetEncryptMessageContentsFunction` |
| `NETMSGTYPE_NAT_5` | `NETMSGTYPE_NAT_FINALISE` (probably) | PS2 `NATFinaliseMessageArrivedCallback` is empty, and here type 5 gets `NullFunction` |

Not flagged, but easy: `SStreamVoiceFile` (`audioengine.cpp`) m104 to m12c have the names of `RwaStreamFile`. `include/world/trafficaxle.h` and `src/vehicle/playercarphysics.cpp` still declare `IntersectSegmentTriangle` with v0, v1, v2, t, u, v.

## Open

"Written only" means: the whole `.text` was searched for the offset (from the object, from its owner and as an absolute address), and only writers were found.

| Place | Known | Tried |
|---|---|---|
| `cg1/netpeers.h`, `netpeers.cpp` | all written only, by Reset, Construct, Prepare, Release, PreparePortMap | PS2 `CGtNATDataManager`, `CGtNatDataEntry`: the maps have functions, no members. `m_testState` 7 becomes 6, but nothing sets 7 |
| `cg1/networkheadset.h`, `.cpp` | written only; `m_8120` and `m_8164` are tested, but never get anything but 0 and -1 | PS2 `CGtNetworkHeadset`, no members |
| `net/netsession.h`, `.cpp`, `sessionresults.cpp` 110, 167, 228 | written only. `m_9A58` = 0xFFFF is a clock stamp "none"; `m_30DCC` is cleared beside `m_voip`; `m_30E08` is 0, then 9 in Prepare | perhaps the state of the PS2's sign-in, not proven |
| `cg1/lobbyclient.h` m_168, m_478, m_4a4, m_4a8 | set once, in the constructor | no reader |
| `app/appstate.h` m_25f2, m_25f3, m_25fc, m_2609, m_260c | the last two are cleared by `LoadStep` only | no reader |
| `core/valuedb.h` m_c14, m_c18, m_c1c | stand behind the buffer of 0xC00 bytes, cleared by `CB3Game::Init` | PS2 `CGtCommsToolBase`: a connection to a development PC; no members |
| `input/options.h` m_33, m_38; `game/input.h` m_b80, m_b88 | 0; -1 for each player | the PS2's dead time is for each controller, so it is not that |
| `app/carviewer.cpp` m_234, m_290, m_294; `feloader.h` m_250; `racetask.h` m_1c8; `savedevice.h` m_12C; `xnetlink.h` m_2c; `savegame.h` m_68 | one or two writers with a constant | no reader. m_234 stands behind the four button latches |
| `net/sessionresults.cpp` 266 to 284, `LobbyLoginErrorTextId` | nothing on the Xbox sets the kind; only 9 shows by its text what it is (no network device), and one name of nine would not help | PS2 `GetAdapterErrorString` |
| the same, 399, 546, 564, 566 | four numbers without a text of their own ("reconnect?") | EA's codes -1 and -109 behind 1 and 15 have no name either; nothing makes 16 |
| the same, 582, `case 7` | no message has the type 7 | nobody registers it |
| `game/memorymanager.cpp`, types 3 and 20 | nothing asks for them | searched the callers |
| `app/onlinestage.cpp`, steps 3 to 5 and 8 to 23 | empty steps | nothing sets them |
| `profile/profiles.cpp` 145, error 2 | the device of the Xbox never has it; reported as 3, which nobody hears | `savestate.h` says the same |
| `cg1/audio/audioengine.cpp` 580, `mode == 2` | the only mode there is: two voices a channel | one caller, `vehicleaudiomgr.cpp:133` |
| the same, 974 and 2241 | step 0 of a fade: the first frame; the number is its meaning | |
| `game/eventrecords.cpp` 464, `stage == 0` | the first stage of a series, an index | |
| `cg1/string/wstring.cpp` 157 to 174 | the number of the argument `%0` to `%4` is its meaning | |
| `cg1/string/unicode.cpp` | the number of bytes that are left, as in Unicode's own ConvertUTF | |
| `eaonline/cryptmd5.cpp` 19 | a, b, c, d and X are the letters of RFC 1321 | |
| `g_3C83D0`, `g_3F7B10`, `g_unread3F84C0`, `g_unread3F8360` | constants without a reader; the last two are the same pair (0.35, 0.2333) in two files, so it comes from a header | |

## Checks

progress.py over the whole tree, with the other agents' work of that hour in it: 4254 of 4254, EA 433 of 433, no ERROR, no DRIFT. renamemembers.py, dry run: 5 of 5 rows, nothing left
in doubt. datacheck.py did not run through (another agent's build held a file), and no full link was made: both are still to be done.

## Possible mistakes of the original

None that is new. Crash event 89 (`CrashEventHelpTextId` 0x157C20) is in `original-bugs.md`; its id is 1G0409EUC4V1, so it does stand among Europe's.
