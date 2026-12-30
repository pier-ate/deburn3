# pc2: the lobby files, and texts whose first user is a function of a later file

Follows `pc1b.md`. Block S is .rdata 0x3A8304-0x3B1684; tools `build/agent_pc1/order.py`, `causes.py`, `build/agent_pc2/nb.py`, `ps2.py`.

## Result

Relink of pa2's full compile of 12:26 (`build/agent_pa2/t5/full`, all agents' files) with my last two changed files replaced: `build/relink/pc2d`. Objects in the game's
order, by `order.py`:

| Block | pc1's last link (`pc1c`) | pa2's compile of 11:53 (`t3`: with the lobby files, pb1, pa1) | now (`pc2d`) |
|---|---|---|---|
| S | 1,524 of 1,809 | 1,549 | **1,560** (249 out: about 220 class tables and 29 others) |
| S, runs of equal distance | 365 | 365 | 343 |
| A | 604 of 605 | 605 | 604 of 604 found, one run (the array 0x3EBDCC became 28 variables, so its row has no name to find) |
| B | 233 of 233 | 233 | 233, one run |
| P | 494 of 787 | 484 | 489 |
| K | 342 of 405 | 335 | 335 |

K and P are lower than after pc1. The K rows that fell out are other agents' (constants of hudmanager, loadingstrip, satnav, fe3d, aituning, gamedata); t3 has the same 335. The P rows were not looked into.

Functions: 4,255 match in that link. One is lost, 0xB4B10 SubmitRanking, a known load-order tie (`ltcgfull` pads): the pads must be chosen again (`tools/tiepads.py`).

## The rule found

A text belongs to the first file in link order that has it. Many texts with a "wrong first user" stand among the texts of a **later** file, and the function that
reads them is an earlier one. In these cases the text belongs to a small function of the later file that the linker expanded into the caller; our caller had the body
written out. The PS2 maps have the function under that name in five of the six cases.
Under `/Ob1` a plain function is never expanded across files: the definition must be `extern inline`, or `extern __forceinline` where the whole link leaves a call
(AcceptTerms: the harness expanded `extern inline`, the link did not). Two bodies must keep a helper with parameters, or the registers change (0x97EE0).

## What was changed

| Text or datum | Change |
|---|---|
| 19 lobby rows | openrankquery, rankrequests, rankresults and lobbyservices.cpp are part of lobbyclient.cpp; 0x1BD9D0-0x1BDEF0 are in buddyclient.cpp, with the constants 0x3A78D4 and 0x3A78F0 |
| "Offline" 0x3B1654 | `CBuddyClient::GetPresenceText` in buddyclient.cpp, expanded into 0xBBB90 (PS2: CGtBuddiesPS2DirtySock::GetPresenceText) |
| "TYPE" 0x3B1390, "language" 0x3B13BC, "PERS" 0x3B143C | `CLobbyClient::ReportMessage` in lobbyclient.cpp, expanded into 0x97EE0 |
| "TOS" 0x3B1530 | `CLobbyClient::AcceptTerms` in lobbyclient.cpp in front of 0x1BA6A0, expanded into 0xA5AA0 |
| "0.0.0.0" 0x3B12F0 | `CNetPlayer::Release` in netpeers.cpp, expanded into 0x102470 (PS2: CGtNetworkPlayer::Release) |
| cad.cfg's path 0x3AC8B4 | `g_cadCfgPath` is crashdirector.cpp's (PS2: kpcCADPropertiesFile); `g_aiPhysicsMonitorId` 0x3EBDC0 and 0x3EBDC4 in front of it are aicarphysics.cpp's (PS2: _gnAIPhysicsMonitorID) |
| "&lt;html&gt;" 0x3B137C | lobbyclient.cpp 0x1BD6F0: the text "&lt;!DOCTYPE" is declared first |
| 0x3EBDCC-0x3EBE38 | entitytable.cpp: 28 single variables instead of an array (pa2's change). Its harness needs no symbol pads any more for the tie 0x112E70 |
| "D:\" 0x3B12E4 | `CDvdFile` 0x1B3620-0x1B3B40 is in dvddevice.cpp, with the device (one file on the PS2, GtFileSystemPS2DVD.cpp) |
| "us" 0x3AC228 | newaccount.cpp: `default` is the second case of the switch |
| `bstpsl0%i` 0x3AE824 | ambientvoice.cpp: the condition the other way round, "bstpss0%i" first |
| no text | `CMusicStream::Init` 0x155720 is in shuffle.cpp; its four levels are that file's own constants, and the invented reader `UnplacedConstants411` is gone |

`link_order.csv`, `row_functions.csv` and two rules in `row_rules.csv` follow (by hand: `filerows.py --write` stops at 0x06FCF0-0x074680, "9 classes for 10 rows", which was so
before). `header_profiles.csv` needed no change; `tu_split.csv` and `file_moves.csv` still name the old files.

## Rows that stay, with what is known

| Text | Belongs to | Why not done |
|---|---|---|
| "check" 0x3B1088, "finish" 0x3B1090 | the file of 0x19AAC0 (markerboard.cpp; PS2: CB3StartFinishLine::Prepare and CB3SplitTimeCheckpoint::Prepare) | tried: with the start and finish line's Prepare as a function, in either file, CB3GameData::Prepare 0x18B250 no longer unrolls its first loop (18 forms; the checkpoints' alone matches). Taken back |
| "GtCommVa%04d" 0x3B12C0 | valuedb.cpp's Register / RegisterFloat, expanded in five files | not tried: seven copies in 0x10C5F0 share one buffer; the riskiest of the list |
| default.cfg's path 0x3AAEE4, its folder 0x3AAF14 | probably carmeshdraw.cpp (PS2: B3VehicleReflectivityData.cpp, kpcVehicleMaterialPropertiesPath / File), with g_vehicleMaterialDir 0x3E7BBC and Cfg 0x3E7BC0 of skids.cpp | pa1/pa2 have the file. ".cfg" 0x3AAEDC comes from the dropped SetPath, whose body is not known |
| radialblurmask 0x3AAFE8 | the speed blur functions 0x40F90-0x42AD0 of viewrender.cpp (PS2: CB3RadialBlur::Prepare), expanded into 0x2EBE0 | viewsetup.cpp is pa1's |
| COMPCAR1 0x3AB404 | a file between hud/timer and 0x5F0A0, probably CB3CarIcon2dObject::Prepare, expanded into 0xEB5E0 and 0xED280 | not tried |
| "%d.%d.%d.%d" 0x3AC804 | netsession.cpp's file; ipaddress.cpp and playeraddress.cpp would then be constants only (rows 347, 348) | not tried |
| "sound\" 0x3AEDC0, "%}" 0x3AC810, HEVYCAR5/6 0x3ACC30 | the right file, another order within it | not looked into further; files of pb1 |
| "%s/%s" 0x3AA4F4, " " 0x3AC8D8, "Normal" 0x3AC8DC, "None" 0x3AAE64 | rows 9 and up, entitytable.cpp (two), rows 34-58 | dropped code; nothing says what it was |
| "l*" 0x3B1454, CPAT 0x3B1500 | lobbyclient.cpp, dropped code (between TEXT and ASYNC, between GTAG and BUDDY_SERVER) | body not known |
| DUPL 0x3B1644 | buddyclient.cpp, dropped code behind 0x1BDDB0 | body not known |
| "F" 0x3AC3EC | accountdetails.cpp, between the texts of 0x90BC0 and 0x8F580 | body not known |
| "unknown" 0x3B167C | the last text of the block, behind audioengine.cpp's | file not known |
| car tables 0x3B1108-0x3B1240 | | cause d is gone since pb1's change: they are common objects now and stand out only by their order, like the 222 class tables of cause a |

## For others

- `port/src/cg1/fs/filedevice.cpp` and `dvddevice.cpp` replace files whose border moved (CDvdFile); compare them before the next PC build. No other changed file has a
  replacement except `netpeers.cpp`, which lacks the new `CNetPlayer::Release` if networkplayer.cpp comes from src/. `port/lobbyserver/lobbyserver.cpp` names the old lobby files in a comment.
- The old lobby file names also stand in comments of harness/frontend/online/playerstats.drv.cpp, rankings.b0ac0/b0e50/b1a70.cpp and harness/net/netsession.p434.cpp.

## Checks

- Full harness run (12:20): 4,254 of 4,254, EA 433 of 433, no error, no drift. After it lobbyclient.cpp (the DOCTYPE text) and entitytable.cpp (the 28 variables)
  changed; those two and contactimpulse.cpp were run again and match.
- `datacheck.py --report` ran before those two changes: 75 functions WRONG, 3 ORDER. Five WRONG rows are in files I changed (0x1B3190, 0x102CA0, 0x102FD0, 0x1121F0
  twice). The last four also stand in the main tree's report of 28 December. 0x1B3190 does not, but pc1's link `pc1c`, from before my change, already has
  s_rwFileFunctions at the same place against g_driveNames. The other 70 were not compared with an older report.
- The control relink `pc2bn` is not evidence: its base was deleted while it ran.
- Not run: a full link with the SHA-1, the PC build.
