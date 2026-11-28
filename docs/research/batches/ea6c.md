# ea6c: EA online SDK consolidation (2026-11-28)

Scope: the unapplied symbols.csv rows and merge items of ea1-ea5b, ea3e, ea6a and ea7a; one name per EA function in
src/eaonline, include/eaonline, harness/eaonline and the game headers. No commit.

## Result

- **No MATCH lost.** EA: every src/eaonline TU rebuilt (`progress.py --force eaonline`): 216 matched / 261 attempted,
  0 lost against the start snapshot build/ea6c/progress_before.json (193 kept) and against the pre-edit build
  build/ea6c/online_before.json (210 kept; it already had ea7a's TUs). Game: the 66 TUs matching `online` (cg1/online,
  frontend/online, online/, eaonline) and frontend/widgets/C_vt_003AB560 were built before and after the game-side edits:
  0 lost, 0 gained (672 + 5 MATCH kept; build/ea6c/{online,ab560}_{before,after}.json, comparer build/ea6c/cmp.py).
- tuscore.py --save was not usable: 154 of the 157 game TUs that include the changed headers had no harness DLL left in
  build/harness ("no dll/map"), so the before/after builds above replaced it. The other 90 includers (frontend/screens,
  gamemodes, net, vehicle, ...) only include the headers: their changes are renamed C-linkage declarations they never
  call, which cannot change code (every call site of a renamed or retyped function is in the rebuilt set).
- Port: `portbuild.py --link` with B3_PORT_EXE=deburn3_ea6c.exe: 523 of 523 TUs compile, 0 errors (port/online/offline.cpp
  included); the link is the usual tally run (3051 unresolved, 0 duplicates; no exe written; build/port/deburn3.exe untouched).
- symstarts.py: no MISALIGNED/MID/FALLIN rows. docrefs.py: no EA rows in the NAME tier.

## Tools (new)

- **tools/identrename.py** MAP PATH.. [--exclude S ..] [--apply]: simultaneous whole-identifier renames (also the
  `_Name` annotation form), optional per-file scope per rule; keeps CRLF/LF. The maps used are build/ea6c/ea_map*.txt
  and build/ea6c/game_map.txt.
- **tools/symedit.py** --append ROWS / --set 0xVA field=value / --edits FILE [--apply]: append rows for new addresses
  and correct fields of existing rows, keeping symbols.csv's CRLF and order.

## symbols.csv

- 205 rows appended: every csv-format row proposed in ea2b, ea3a, ea3b, ea3e, ea4a, ea4b, ea5a, ea5b, ea7a that had no
  row, plus every src/eaonline `// FUNCTION:` without a row (source `ea6c`), plus 0x1B9070 DirtyMemAlloc, 0x1B9050
  DirtyMemFree, 0x1FEDC0 OnlineFree, 0x216190 LobbyApiLogout, 0x31AA8B XOnlineTaskClose, 0x339323 XNetDnsRelease.
  ea7a's 18 rows replaced the ea6c placeholders of its functions (its names/notes).
- 19 existing rows corrected (build/ea6c/symedits.txt): 0x211E70 BuddyApiBlockEx -> BuddyApiLookup, 0x213C50
  TagFieldSetFlags -> TagFieldSetDate (0x2136E0 TagFieldSetFlags added), 0x214820 Crt_214820 -> SocketLookupFree,
  0x216330 LobbyListCreate -> LobbyApiOpenList, 0x216500 LobbyApiSend -> LobbyApiRequest, 0x21B0D0/0x21B0F0/0x21B100
  LobbySessionGetState/GetId/GetError -> GetResult/GetState/GetInfo, 0x21B7D0 LobbySessionSetHandler ->
  LobbySessionTransition, 0x21BC50/0x21BD40/0x21BE10/0x21BE40/0x21BEA0 LobbyTrackerSetKind/Request/LobbyPollOp/
  GetString/Ready -> SetView/SetColumn/GetRowSize/GetCell/GetRows, 0x21C070 LobbyListFlush -> LobbyListClear, 0x215530
  NetConnDisconnect -> NetConnClose, 0x2109F0 XlUserGetRecord -> XlUserStatus, 0x2113D0 BuddyIsJoinable ->
  BuddyRosterIsJoinable, 0x211690 BuddyApiUpdate convention stdcall -> cdecl.
- Conflicts settled: 0x21C540 NetTimeGetSeconds (ea4b, owner TU) over NetTimeNow (ea4a); 0x243A41 stays `atoi`
  (CRT, esc666) over EaAtoi; 0x214C20 SocketNtohl (ea4b, dirtynetxbox) over ea7a's EaNtohl; 0x2162F0
  LobbyApiDelHandler (pairs with LobbyApiSetHandler; was LobbyApiFn_2162F0 / game LobbyApiCancelId); 0x2208D0 /
  0x221250 SocketCreate / SocketDestroy (DirtySock's names: EaNetStart + EaCallbackAdd / the reverse, ea7a's reading;
  ea5a had BuddyClientNetStop / BuddyNetShutdown, netconnxbox DirtyNetInit / DirtyNetShutdown).

## Renames (one name per address)

EA side (build/ea6c/ea_map.txt .. ea_map5.txt): EaMemAlloc/EaMemFree -> DirtyMemAlloc/DirtyMemFree (0x1B9070/0x1B9050);
EaFree, EaFree1FEDC0, SocketFree and the netconnxbox/xluserxbox/protohttp `DirtyMemFree` (all call 0x1FEDC0, never
0x1B9050: checked per caller) -> OnlineFree; EaFn243210/EaGetTick -> NetConnElapsed; NetConnHostStatus -> SocketNtohl;
EaQueueCreate/Next/Destroy -> EaTableCreate/Pop/Destroy; EaFn222410 -> EaCacheDestroy; EaFn221470 -> ProtoAriesDestroy;
LobbyListSetQueue/QueueOf -> LobbyListSetUser/GetUser; NetTimeNow -> NetTimeGetSeconds; BuddyClientCopyText ->
BuddyUtf8ToAnsi; LobbyApiFn_216190 -> LobbyApiLogout; LobbyApiFn_2162F0 -> LobbyApiDelHandler; buddyclient's
EaNetHookRemove/EaNetHookB/EaNetClose/EaNetFn21C900 -> EaCallbackAdd/EaCallbackRemove/EaNetStart/EaNetStop (ea7a);
protoaries' EaFn2262F0/226330/226460/226480/2264E0 -> EaSecretGet/EaSecInit/EaSecPacketLen/EaSecSign/EaSecDecrypt;
eaonline_221e80's EaFn2267E0/226800/2268A0 -> EaDnsCreate/EaDnsDestroy/EaDnsAddHost; EaMemCpy/EaAtoi -> strncpy/atoi
(CRT; stand-ins kept with the CRT signatures because the harness DLL links no CRT); 0x31AA8B XNetDnsRelease /
XNetCloseSocket -> XOnlineTaskClose, 0x339323 XNetFreeBuffer/XnetDnsRelease -> XNetDnsRelease (ea7a's reading).

Game side (build/ea6c/game_map.txt, over src/include/harness/port minus eaonline and the user files): the symbols.csv
corrections above plus LobbyApiCancelId -> LobbyApiDelHandler, LobbyApiRemove -> LobbyApiCloseList, LobbyFree4B0 ->
LobbyTrackerFree, BuddyRosterGetFlags -> BuddyRosterClearFlags; include/cg1/buddyclient.h BuddyApiSet{State,Msg,Event,
Roster}Callback now return int (ea3a-1; the one caller, online_007, ignores the result; its driver stand-ins follow).

Headers instead of local prototypes: buddyclient.cpp includes eaonline_21c5c0.h + eaonline_221e80.h (BuddyClientT::pTable
is an EaTableT *, keys passed as `pRec->aName`); lobbyapi.h includes eaonline_221e80.h + protoaries.h (LobbyApiT::pProto
ProtoAriesT *, pIdle EaCacheT *, slot pQueue EaTableT *); LobbyListSetUser/GetUser moved into lobbylist.h as `void *`
(LobbyListT::iUser34 -> pUser; ea4b merge item); tagfield.h gained TagFieldSetHex/SetText/GetListItem (0x213AB0/0x213D00/
0x213EC0) and lobbysession.cpp / lobbytracker.cpp include it.

## Not done (merge items left)

- **Deferred game renames:** 0x216460 LobbyApiGetInfo -> LobbyApiGetRecord and 0x21B0A0 LobbyApiDestroySession ->
  LobbySessionDestroy: frontend/flow/flow_019.cpp calls both and harness/frontend/flow/flow_019.drv.cpp (a user file with
  local edits) defines the LobbyApiGetInfo stand-in. Apply with `tools/identrename.py` once that file is free.
- **Return/parameter types not changed on the game side:** BuddyApiAdd 0x211C20 stays `int` (the game's C_vt_003ABF94 reads
  its eax through BuddyTranslateError: the game was compiled against an int prototype even though the library falls off
  the end without a return), BuddyRosterClearFlags 0x2117A0 stays `unsigned` in cg1/buddyclient.h (callers read eax),
  XlUserFn_210C40 keeps `int value` in cg1/netconn.h (an XlUserEntryT * needs the type in cg1 and casts at the game call sites).
- **cg1 headers including include/eaonline:** not clean: the game types are LobbyApiRefT / BuddyApiRefT / XlUserRefT
  with `void *list`, the EA ones LobbyApiT / BuddyApiT with typed members; including both in one TU gives C2733 on every
  differently typed declaration. Needs a type unification pass (typedef the game names to the EA structs).
- **0x1B35F0** (DvdFTell, ICF-folded `[x+0x18]` getter) keeps four call-site names (BuddyListCount, DirtyGetCount,
  LobbyApiCancel, LobbyRequestGetId): ICF folded distinct source functions, so one name per caller module is right.
- Local prototypes still in: protoaries.cpp (EaSec* with void * arguments: header needs EaSecT/EaSecretT casts), eaonline_221e80.cpp
  (EaDns*: EaCacheT::pHandle would become EaDnsListT *), lobbysession/lobbytracker/rankquery's LobbyApi* (void *pApi), the
  DirtyMemAlloc/DirtyMemFree/OnlineFree prototypes (no shared allocator header: a candidate include/eaonline/dirtymem.h).
  NetConnElapsed is `int` in eaonline_221e80.cpp and `unsigned` in netconnxbox.h.
- **TU renames not made:** eaonline_21c3e0 is LobbyList's last two functions + a hex parser + NetTime (no single module:
  probably a split question, 0x21C3E0/0x21C3F0 belong to lobbylist.cpp's object), eaonline_221e80 (hash table + cache)
  has no proven DirtySock module name; renaming would move src/include/harness files and progress keys for no evidence
  gain. config/tu_split_eaonline.csv descriptions updated instead (ea12, ea13, ea15, ea16, ea21, ea22).
- **Split (ea7a):** ea8 0x21AE50-0x21AFE0 now points at src/eaonline/lobbysession.cpp (static helpers of 0x21B1A0); the row
  index is kept. Also likely: 0x2208D0-0x221320 (SocketCreate, 0x220900 socket+FIONBIO = DirtySock SocketOpen, 0x2209B0
  SocketClose, 0x220F90 'xmap'/'xdns' = SocketControl, 0x221050 lookup, 0x221250 SocketDestroy) is DirtySock's
  dirtynetxbox socket layer at the end of the buddyclient row ea14, not buddy code: rename BuddySock* -> Socket* and split
  when someone checks the call graph.
- Data for the final link (ea5b): g_aEaCharMap 0x370558, g_aCharMapSigned 0x370A78, g_auArc4Crc 0x370658, g_pcMd5Hex 0x3C5ECC.

## Files

tools/identrename.py, tools/symedit.py (new); config/symbols.csv, config/tu_split_eaonline.csv; include/eaonline/
{buddyclient,lobbyapi,lobbylist,eaonline_21c3e0,netconnxbox,tagfield}.h; src/eaonline/{buddyapi,buddyclient,dirtynetxbox,
eaonline_21c3e0,eaonline_221e80,eaonline_226500,lobbyapi,lobbysession,lobbytracker,netconnxbox,protoaries,protohttp,tagfield,
xluserxbox}.cpp; harness/eaonline/*.standins.nogl.cpp + buddyclient/lobbyapi/eaonline_21c3e0 drivers; include/cg1/
{buddyclient,lobbyclient,netconn,peerjoin}.h; the game TUs and
drivers listed by `python tools/identrename.py build/ea6c/game_map.txt src include harness port --exclude eaonline/` (src/cg1/online/*,
src/frontend/online/*, src/frontend/widgets/C_vt_003AB560.cpp, harness/cg1/online/*, harness/frontend/online/*,
harness/online/statkeys.drv.cpp, harness/frontend/flow/flow_019.lobbyapi.nogl.cpp: none, it only had a deferred name),
port/online/offline.cpp. Not touched: the four user files.
