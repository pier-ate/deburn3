# ea3b: EA online SDK, lobbysession / lobbytracker remainder, protohttp, rankquery start (2026-11-28)

Files: src/eaonline/{lobbysession,lobbytracker,protohttp,rankquery}.cpp, include/eaonline/{lobbysession,lobbytracker,protohttp,rankquery}.h,
harness/eaonline/{lobbysession,lobbytracker,protohttp,rankquery}.{drv,standins.nogl}.cpp. Nothing committed.
`progress.py eaonline`: EA online SDK 118 matched / 140 attempted / 433 (this batch +11 MATCH, was 107 when started).
One TU: `python tools/harness.py src/eaonline/<tu>.cpp harness/eaonline/<tu>.drv.cpp harness/eaonline/<tu>.standins.nogl.cpp --show`.

## Results

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x21AFE0 | 187 | MATCH | 4 | LobbySessionAddInfo, static helper, record in EDI / length in ESI (the compiler gives a same-TU static the register convention) |
| 0x21B470 | 235 | MATCH | 2 | LobbySessionOnMsg (lobby handler 3): 4cc constants are written in reading order ('down', 'time', 'conn') |
| 0x21B560 | 98 | MATCH | 1 | LobbySessionCreate |
| 0x21B5D0 | 499 | MATCH | 2 | LobbySessionSend (state 1 connect, 2 auth, 3 TOS, 4 spam/share) |
| 0x21B7D0 | 90 | MATCH | 1 | LobbySessionTransition (event table at .rdata 0x3702F4 as a static const signed char [][3]) |
| 0x21B830 | 37 | MATCH | 2 | LobbyTrackerSetCells (`uCols` copied to a local, `i != uCols`) |
| 0x21B860 | 0x230 | NONMATCHING 51 | 3 | LobbyTrackerOnView: only the switch compare tree (game roots it at 'over', ours at 'time') |
| 0x21BBA0 | 122 | NONMATCHING 67 | 3 | LobbyTrackerCreate: argument kept in EDI / copied to EBP (game re-reads the stack argument) |
| 0x21BC50 | 0x100 | MATCH | 1 | LobbyTrackerSetView (strcmp intrinsic) |
| 0x21BD40 | 0xC2 | MATCH | 1 | LobbyTrackerSetColumn |
| 0x219020 | 137 | NONMATCHING 9 | 4 | ProtoHttpCreate: EBX/EBP swapped between the ssl and buffer pointers |
| 0x2190B0 | 36 | MATCH | 1 | ProtoHttpDestroy |
| 0x219930 | 0xD2 | MATCH | 1 | ProtoHttpStatus (4cc selectors done/data/mode/head/body/date/code) |
| 0x219A00 | 0x13F | MATCH | 1 | ProtoHttpRecv (cmovg from `if (n > max) n = max` on ints) |
| 0x21A2B0 | 85 | MATCH | 3 | RankQuerySelect: the shared tails come from fallthrough `case -99: iCur = iCount;` into -95 and `case -98: iCur = 0;` into -94 |
| 0x21A330 | 138 | MATCH | 1 | RankQueryFreeSlot |
| 0x21A500 | 0xC4 | NONMATCHING 44 | 4 | RankQueryCreate: register homes (EDX/ECX/EBX) |

Not attempted (budget): rankquery 0x21A280 (hash helper, EAX = hash, EDX = string, register convention: static helper candidate), 0x21A3C0, 0x21A460,
0x21A5D0, 0x21A6E0, 0x21A770, 0x21A860, 0x21ABF0, 0x21AC60, 0x21ACA0, 0x21AD80, 0x21ADF0, the two large ones; protohttp 0x219EB0 (not ProtoHttp: a
rankquery list-complete check, `list count == word [q+0x9A]` then callback with 'list'), 0x2190E0 / 0x219570.
Totals: 11 MATCH of 17 attempted in this batch (lobbysession 10/10 in the TU).

## Structures

- `LobbySessionT` (0x8F8, include/eaonline/lobbysession.h): +4, +8 (arg of Create), aState[16] +0x1C, +0x5C iDepth, +0x60 iStatus (1 running / 2 ok / 3 failed),
  +0x68/+0x6C handler handles (3 = message, 5 = poll), +0x70 request handle, +0x74 iPending, +0x78 cb, +0x7C user, +0x20C GTAG string,
  +0x294/+0x298 info, +0x29C name, +0x6D4 request record (0x200), +0x8F5 flag byte (1 = authenticate on connect). `LobbySessionMsgT`: +8 type 4cc, +0xC code, +0x10 text.
- `LobbyTrackerT`: +0 pApi (the Create argument), +4 flags (bit 1 = view loaded), +8 request state (1 view, 2 column), +0xC result/row size, +0x10
  pNames (`LobbyTrackerNameT` 0x68: iParam, iWidth, name[0x30], desc[0x30]), +0x14 pCols (8 bytes each), +0x18 view name[12], +0x24 uRows, +0x26 uCols, +0x28 uCol.
  `LobbyTrackerMsgT`: +0xC code, +0x10 text. Reply codes in OnView: 0 ok, 'time' -7, 'uviw' -2, else -1.
- `ProtoHttpT` (0x140): +0 ssl, +0x108 state (5 receiving, 6 done, 7 failed), +0x10C mode, +0x110 code, +0x114 date, +0x11C head, +0x120 body,
  +0x124 buffer, +0x128 size, +0x12C read, +0x130 end, +0x134 body received.
- `RankQueryT` (0x310): +0 api, +4 product[11], +0x24 pSlots, +0x28 slot count 4, +0x30..0x3C key ints, +0x50 four `RankSlotT` (0xB0): +0 owner, +0x24 data,
  +0x28 list (closed by LobbyApiCloseList(api, index + 6, list)), +0x9E/0xA4/0xA6/0xA8 ushort keys (0xFFFF free), +0xAA/0xAC/0xAE short ranges (-1).

## Matching rules found

- A same-TU `static` helper called with register arguments gets the register convention (0x21AFE0: record EDI, length ESI): confirms ea2b.
- Local frame order: a 12-byte local declared with the same size as another is placed first-declared at the HIGHER address; a game frame with an
  unexplained 4 byte pad above the locals (0x21AFE0: `sub esp,0x18` for 12 + 8 bytes) was reproduced by making the 8 byte output a 12 byte array declared before the 12 byte struct.
- Multi-char constants: the 4cc in the game's `cmp eax, 0x646F776E` is written `'down'` (first letter = high byte); `'nwod'` gives the byte-swapped value.
- Store order of the last two assignments (`pCallback` then `pUser`) decides which argument is loaded first (0x21B5D0).
- VC drops a switch case whose body equals the default; a case reached only through a fallthrough (`case -99: iCur = iCount;` into the next case) produces
  the shared-tail jump table of the game (0x21A2B0). A 4-case switch is rooted at its 2nd case value, a 3-case one at its 2nd as well.
- `memset(p->arr, 0, n * sizeof)` with a loaded count gives `rep stosd` + `rep stosb` (0x21BBA0, 0x21A500); a constant 12 byte memset gives 3 dword stores.
- `if (iA > iMax) iA = iMax;` on ints gives `cmovg` at /G6 (0x219A00).
- A function that returns 0 on one path and the pointer on another with `pResult = 0; ... pResult = p; return pResult` gives the `xor eax,eax` before the alloc check (0x21BBA0).

## Merge items

- ea3b-1: include/cg1/lobbyclient.h declares `ProtoHttpRefT`; include/eaonline/protohttp.h has `ProtoHttpT`: types differ only by name (C linkage).
- ea3b-2: config/symbols.csv ProtoHttpDestroy/Status/Recv rows are `guess`; 0x219930 selectors are 'done' 'data' 'mode' 'head' 'body' 'date' 'code'.
- ea3b-3: local prototypes (not from lobbyapi.h / tagfield.h / netconnxbox.h, owned by ea3e) in lobbysession.cpp, lobbytracker.cpp: TagFieldSetHex 0x213AB0 (record, len, name, data, bytes),
  TagFieldSetText 0x213D00 (record, len, name, value), TagFieldGetListItem 0x213EC0 (data, buf, len, default, index, ','), LobbyApiRequest 0x216500 (api, 4cc, record, cb, user),
  LobbyApiConnect 0x216F50 (api, name, port, 0, 0, timeout), LobbyApiGetRecord 0x216460, EaAtoi 0x243A41. They belong in tagfield.h / lobbyapi.h once ea3e is done.
- ea3b-4: unresolved callbacks pushed by address: 0x21B2A0 (session request reply), 0x21BA90 (tracker column reply) are stand-ins only.

## Proposed symbols.csv rows

0x0021AFE0,LobbySessionAddInfo,func,"esi=len edi=record",likely,ea3b,"static: adds XUID/MID/PURCHBAN/XFLAGS/MAC tags"
0x0021B470,LobbySessionOnMsg,func,cdecl,likely,ea3b,"lobby handler 3: 'conn' / 'disc'"
0x0021B7D0,LobbySessionTransition,func,cdecl,likely,ea3b,"event table 0x3702F4"
0x0021B830,LobbyTrackerSetCells,func,cdecl,likely,ea3b,
0x0021B860,LobbyTrackerOnView,func,cdecl,likely,ea3b,"reply to 'sviw' request"
0x0021BBA0,LobbyTrackerCreate,func,cdecl,likely,ea3b,
0x0021BC50,LobbyTrackerSetView,func,cdecl,likely,ea3b,"VIEW tag"
0x0021BD40,LobbyTrackerSetColumn,func,cdecl,likely,ea3b,"PERS / SLOT tags"
0x0021A2B0,RankQuerySelect,func,cdecl,likely,ea3b,"-100..-94 index commands"
0x0021A330,RankQueryFreeSlot,func,cdecl,likely,ea3b,
0x00213AB0,TagFieldSetHex,func,cdecl,likely,ea3b,"(record,len,name,data,bytes)"
0x00213D00,TagFieldSetText,func,cdecl,likely,ea3b,"(record,len,name,value)"
0x00213EC0,TagFieldGetListItem,func,cdecl,likely,ea3b,"(data,buf,len,default,index,delim)"
0x00216500,LobbyApiRequest,func,cdecl,likely,ea3b,"(api,4cc,record,cb,user)"
0x00216F50,LobbyApiConnect,func,cdecl,likely,ea3b,
0x00243A41,EaAtoi,func,cdecl,likely,ea3b,"atoi"

(0x21B560/0x21B5D0 names and the existing ProtoHttp*/RankQuery* rows are already in symbols.csv; only addresses not yet there are listed.)

## Context-pack notes

No ctxpack named for this batch; the 4cc strings (0x3b15b4 etc.) were read with xbedata `--as str`. xbedis does not stop at int3 padding, so `awk '/int3/{exit}'` was used.
